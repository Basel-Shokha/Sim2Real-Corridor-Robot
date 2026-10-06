#include "Types.hpp"
#include "Raycast.hpp"
#include "Brain.hpp"
#include "Track.hpp"
#include "Robot.hpp"
#include "SimConfig.hpp"
#include "GraphExportHelper.hpp"
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <chrono>
#include <csignal>
#include <atomic>
#include "xlsxwriter.h"

struct Candidate {
    NeuralBrain brain;
    float fitness = 0.0f;
    float sigma = NeuralBrain::DEFAULT_MUTATION_SIGMA;  // mutation step; only changes under --adapt-sigma
};

// Episodes run per track per generation. Crash-freeness measured over a single episode is a coin
// flip, not a property of the brain, so the curriculum and the checkpoint rule both need several.
// Cost is linear: EPISODES_PER_TRACK x the simulation time per generation.
static const int EPISODES_PER_TRACK = 4;

// Validation episodes, used only to decide what gets checkpointed. Their random streams are fixed
// for the whole run and disjoint from every training episode's: the generation id is one training
// never reaches, and the episode indices start at VALIDATION_EPISODE_BASE, so the sensor/encoder
// noise sequences differ from the four that training reuses every generation. Every candidate for
// the checkpoint meets exactly the same episodes, so one lucky generation cannot buy a save.
static const int VALIDATION_GENERATION = 100000000;
static const int VALIDATION_EPISODE_BASE = 1000;

// --stall-steps: end an episode early (as out-of-steps, not a crash) once the robot has moved less
// than this far over the window. 0 = never; the historical behaviour.
static int g_stall_steps = 0;
static const float STALL_MIN_DISPLACEMENT_M = 0.05f;

enum class EpisodeOutcome { Crashed, Finished, OutOfSteps };

struct EpisodeResult {
    EpisodeOutcome outcome = EpisodeOutcome::OutOfSteps;
    int steps_used = 0;
};

// One track's EPISODES_PER_TRACK runs, collapsed: mean score plus how the episodes ended.
struct TrackResult {
    float score = 0.0f;
    int crashes = 0;
    int finishes = 0;
    int mean_steps = 0;
    EpisodeOutcome outcome = EpisodeOutcome::OutOfSteps;
};

struct GenMetric {
    int gen;
    float best_fitness;
    float avg_fitness;
    long long elapsed_s;
};

static std::vector<GenMetric> g_training_metrics;
static std::string g_export_xlsx_path;
static std::atomic<bool> g_stop_requested(false);

// Run seed. Mixed into every random stream in the run (population init, mutation, per-episode
// sensor/encoder noise and wall perturbation), so that two runs with different seeds are genuinely
// independent samples of the same training procedure, and two runs with the SAME seed under
// different sensor models differ only by the sensor model. Without this the trainer is fully
// deterministic and every "repeat" returns the identical brain.
static unsigned int g_run_seed = 0;

// Cheap integer mix, so nearby seeds do not produce correlated streams.
static inline unsigned int SeedMix(unsigned int a, unsigned int b) {
    unsigned int h = a * 0x9E3779B9u ^ (b + 0x85EBCA6Bu + (a << 6) + (a >> 2));
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
    return h;
}

void SignalHandler(int signum) {
    (void)signum;
    g_stop_requested = true;
}

// episode: which of the EPISODES_PER_TRACK runs this is. It varies both random streams, so the
// same brain meets a different wall perturbation AND a different sensor/encoder noise sequence in
// each run. One episode only ever samples one draw of a stochastic outcome; several sample the
// distribution, which is what makes "does this brain crash here" answerable at all.
//
// STRAIGHT-TRACK REWARD. The goal is: start badly rotated (up to ~80 deg) and possibly off-centre,
// then drive the whole straight PARALLEL to the track and CENTRED between the walls, ignoring wall
// errors. Every metre gained along the track axis is worth
//     PROGRESS_WEIGHT * (1 + parallel_weight * p + center_weight * c)
// where p, c in [0, 1] are Gaussian scores of the heading error and the centre error, measured
// against the track's ground-truth guide (global axis + median-filtered centreline), so a slanted
// wall segment or a bump does not move the target. Tying the bonus to distance, not time, means
// sitting still centred earns nothing and recovering alignment quickly earns the most.
float EvaluateRobot(NeuralBrain& brain, const LoadedTrack& t, const SimConfig& cfg, int generation,
                    int episode = 0, EpisodeResult* result = nullptr) {
    std::mt19937 rng(SeedMix(g_run_seed, 42u + (unsigned)episode * 7919u));
    std::mt19937 track_rng(SeedMix(g_run_seed ^ 0xABCDu,
                                   (unsigned)(generation * EPISODES_PER_TRACK + episode)));
    std::vector<Wall> active_track = PerturbTrack(t.walls, cfg.wall_noise_std_m, track_rng);
    const WallGrid active_grid(active_track);  // walls are fixed for the episode; index them once
    const StraightGuide& guide = t.guide;

    // Spawn: episode 0 is the track file's exact spawn; the others are randomized around the
    // track axis so the brain has to recover from any starting rotation/offset, not memorize one.
    Vec2 spawn_pos = t.spawn;
    float spawn_heading = t.spawn_heading;
    if (episode > 0 && guide.valid) {
        std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
        if (cfg.spawn_heading_random_deg > 0.0f) {
            spawn_heading = guide.axis_angle + unit(track_rng) * cfg.spawn_heading_random_deg * (PI_F / 180.0f);
        }
        StraightGuide::Query q0 = guide.At(t.spawn, spawn_heading);
        if (cfg.spawn_lateral_random_frac > 0.0f && q0.ok) {
            const float TURN_RADIUS = 0.075f;  // farthest chassis corner from the wheel-axle centre
            float room = std::max(0.0f, q0.half_width - TURN_RADIUS);
            // Move to the corridor centre, then offset randomly within the room to turn in place.
            float shift = -q0.center_err + unit(track_rng) * cfg.spawn_lateral_random_frac * room;
            spawn_pos = spawn_pos + guide.n * shift;
        }
    }

    Robot bot;
    bot.brain = brain;
    bot.Reset(spawn_pos, spawn_heading, cfg.tof_max_range_m);
    bot.SampleHardwareBias(cfg, rng);  // a different "build" of the robot per episode

    float progress_score = 0.0f;         // metres along the axis, each weighted by parallel/centre quality
    float backward_m = 0.0f;             // metres lost going backwards along the axis
    float action_change_penalty = 0.0f;  // sum of squared tick-to-tick change in normalized wheel commands
    float approach_penalty = 0.0f;       // sum of squared closing speed beyond the noise deadband
    float wobble_penalty = 0.0f;         // turn-direction reversals, weighted by how hard the new turn is
    int last_turn_sign = 0;              // direction of the last significant turn: +1 left, -1 right
    bool died = false;
    bool finished = false;
    int steps_used = 0;
    const Wall* finish_seg = t.finish.has_finish ? &t.finish.segment : nullptr;
    float prev_a_l = 0.0f;
    float prev_a_r = 0.0f;
    float prev_min_dist = 0.0f;

    const int MAX_STEPS = cfg.max_episode_steps;
    const float PROGRESS_WEIGHT = 100.0f;
    Vec2 stall_anchor = bot.pos;
    const float CHASSIS_HALF_W = 0.5f * cfg.chassis_width_m;
    const float heading_sigma = cfg.heading_sigma_deg * (PI_F / 180.0f);

    float prev_s = guide.At(bot.pos, bot.theta).s;

    for (int step = 0; step < MAX_STEPS; ++step) {
        bot.Step(active_grid, cfg, rng, finish_seg);
        steps_used = step + 1;

        if (!bot.alive) {
            died = true;
            break;
        }

        // TERM 1: quality-weighted progress along the track axis (ground-truth pose, not wheel
        // odometry, so spinning or weaving in place earns nothing).
        StraightGuide::Query q = guide.At(bot.pos, bot.theta);
        if (q.ok) {
            float ds = q.s - prev_s;
            prev_s = q.s;
            if (ds > 0.0f) {
                float p = std::exp(-(q.heading_err * q.heading_err) / (heading_sigma * heading_sigma));
                float free_half = std::max(0.02f, q.half_width - CHASSIS_HALF_W);
                float e = q.center_err / (cfg.center_sigma_frac * free_half);
                float c = std::exp(-e * e);
                progress_score += ds * (1.0f + cfg.parallel_weight * p + cfg.center_weight * c);
            } else {
                backward_m -= ds;
            }
        }

        // TERM 2: quadratic action-change penalty (squared, not abs, to avoid bang-off-bang).
        float a_l = bot.v_l / bot.brain.hw.max_linear_speed;
        float a_r = bot.v_r / bot.brain.hw.max_linear_speed;
        if (step > 0) {
            float d_l = a_l - prev_a_l;
            float d_r = a_r - prev_a_r;
            action_change_penalty += d_l * d_l + d_r * d_r;
        }
        prev_a_l = a_l;
        prev_a_r = a_r;

        // TERM 3: penalize closing on the nearest wall faster than ToF noise can explain.
        float min_dist = std::min({bot.dists[0], bot.dists[1], bot.dists[2]});
        if (step > 0) {
            float d_min = (min_dist - prev_min_dist) / SIMULATION_DT;  // m/s
            if (d_min < -cfg.approach_deadband_mps) {
                float closing = std::min(-d_min - cfg.approach_deadband_mps, 1.0f);
                approach_penalty += closing * closing;
            }
        }
        prev_min_dist = min_dist;

        // TERM 5: wobble. Rotating left, then right, then left again is penalized at every
        // reversal, scaled by the new turn rate (capped), so one big swing costs more than a tiny
        // correction. Turns below the deadband are ignored, so the small steady corrections needed
        // to hold the centre are free, and so is one long turn to recover the starting rotation.
        // The scripted scan (left then right on purpose) is not the network's doing and is skipped.
        if (bot.state == RobotState::NAVIGATING) {
            float omega = (bot.last_eff_v_r - bot.last_eff_v_l) / bot.brain.hw.track_width;  // rad/s
            if (std::abs(omega) > cfg.wobble_omega_deadband) {
                int sign = omega > 0.0f ? 1 : -1;
                if (last_turn_sign != 0 && sign != last_turn_sign) {
                    wobble_penalty += std::min(std::abs(omega), 3.0f);
                }
                last_turn_sign = sign;
            }
        } else {
            last_turn_sign = 0;
        }

        if (bot.finished) {
            finished = true;
            break;
        }

        // A robot that has not moved for the whole window (wedged, or turning on the spot) will not
        // move for the rest of the episode either; stop simulating it.
        if (g_stall_steps > 0 && steps_used % g_stall_steps == 0) {
            float dx = bot.pos.x - stall_anchor.x;
            float dy = bot.pos.y - stall_anchor.y;
            if (dx * dx + dy * dy < STALL_MIN_DISPLACEMENT_M * STALL_MIN_DISPLACEMENT_M) break;
            stall_anchor = bot.pos;
        }
    }

    // TERM 4: crash. Backward metres cost as much as a perfect forward metre earns.
    float score = progress_score * PROGRESS_WEIGHT
                - backward_m * PROGRESS_WEIGHT * (1.0f + cfg.parallel_weight + cfg.center_weight)
                - action_change_penalty * 5.0f
                - approach_penalty * 2.0f
                - wobble_penalty * cfg.wobble_weight
                - (died ? cfg.crash_penalty : 0.0f);
    if (finished) {
        // Credit the score forfeited by ending early, at the episode's average rate, so finishing
        // always beats running out the clock at the same quality...
        float rate = progress_score * PROGRESS_WEIGHT / (float)steps_used;
        if (rate > 0.0f) score += rate * (float)(MAX_STEPS - steps_used);
        // ...plus a bonus scaled by time saved, so finishing fast beats finishing slow.
        score += cfg.finish_bonus * (1.0f - (float)steps_used / (float)MAX_STEPS);
    }

    if (result) {
        result->outcome = died ? EpisodeOutcome::Crashed : finished ? EpisodeOutcome::Finished : EpisodeOutcome::OutOfSteps;
        result->steps_used = steps_used;
    }
    return score;
}

// Weighted mean score across the training tracks. Weights come from the curriculum below:
// a track the champion crashes on is worth more, so selection pressure moves to where it fails.
// With all weights at 1 this is the plain mean. Optionally reports the per-track episodes.
// episodes / episode_base pick which episodes run (validation uses its own range); per_track, when
// given, overrides the episode count track by track (--solved-episodes).
float EvaluateOnTracks(NeuralBrain& brain, const std::vector<LoadedTrack>& tracks, const std::vector<float>& weights,
                       const SimConfig& cfg, int generation, std::vector<TrackResult>* out_results = nullptr,
                       int episodes = EPISODES_PER_TRACK, int episode_base = 0,
                       const std::vector<int>* per_track = nullptr, bool parallel = false) {
    // Every (track, episode) pair is independent, so they can run in any order or in parallel
    // (parallel = true, for a single brain evaluated outside the population loop). The reduction
    // below always sums in track-then-episode order, so the result is the same float either way.
    std::vector<int> first(tracks.size() + 1, 0);
    for (size_t i = 0; i < tracks.size(); ++i) first[i + 1] = first[i] + (per_track ? (*per_track)[i] : episodes);
    const int total = first.back();
    std::vector<float> scores(total);
    std::vector<EpisodeResult> results(total);
    #pragma omp parallel for schedule(dynamic) if(parallel)
    for (int k = 0; k < total; ++k) {
        size_t i = (size_t)(std::upper_bound(first.begin(), first.end(), k) - first.begin()) - 1;
        int e = k - first[i];
        scores[k] = EvaluateRobot(brain, tracks[i], cfg, generation, episode_base + e, &results[k]);
    }

    float sum = 0.0f;
    float weight_sum = 0.0f;
    for (size_t i = 0; i < tracks.size(); ++i) {
        TrackResult tr;
        float track_sum = 0.0f;
        int steps_sum = 0;
        const int n = first[i + 1] - first[i];
        for (int k = first[i]; k < first[i + 1]; ++k) {
            track_sum += scores[k];
            steps_sum += results[k].steps_used;
            if (results[k].outcome == EpisodeOutcome::Crashed) ++tr.crashes;
            else if (results[k].outcome == EpisodeOutcome::Finished) ++tr.finishes;
        }
        // A track counts as crashed if it crashed even once: the goal is a brain that never
        // crashes, so one crash in four is a failure, not a 75% success.
        tr.score = track_sum / (float)n;
        tr.mean_steps = steps_sum / n;
        tr.outcome = tr.crashes > 0 ? EpisodeOutcome::Crashed
                   : tr.finishes == n ? EpisodeOutcome::Finished
                   : EpisodeOutcome::OutOfSteps;

        sum += tr.score * weights[i];
        weight_sum += weights[i];
        if (out_results) (*out_results)[i] = tr;
    }
    return sum / weight_sum;
}

// What the checkpoint is judged on: total crashed episodes first, uniform mean score second.
struct CheckpointScore {
    int crashes = 0;
    float uniform = -1e9f;
    bool BetterThan(const CheckpointScore& o) const {
        return crashes < o.crashes || (crashes == o.crashes && uniform > o.uniform);
    }
};

static CheckpointScore ScoreOf(float uniform, const std::vector<TrackResult>& results) {
    CheckpointScore c;
    c.uniform = uniform;
    for (const auto& r : results) c.crashes += r.crashes;  // total crashed episodes, so 1-in-4 beats 4-in-4
    return c;
}

static void PrintTrackResults(const std::vector<LoadedTrack>& tracks, const std::vector<TrackResult>& results,
                              int episodes, const std::vector<float>* weights) {
    for (size_t i = 0; i < tracks.size(); ++i) {
        std::cout << "    " << tracks[i].name << ": " << results[i].score
                  << " (" << results[i].finishes << "/" << episodes << " finished, "
                  << results[i].crashes << " crashed, " << results[i].mean_steps << " steps avg";
        if (weights) std::cout << ", weight x" << (*weights)[i];
        std::cout << ")\n";
    }
}

// Curriculum: crashing on a track raises its weight, finishing decays it back toward 1, and
// running out of steps holds it. Once nothing crashes, every weight relaxes to 1 and training
// is uniform again -- "fix the failures first, then maximize everything together".
struct Curriculum {
    static constexpr float MAX_WEIGHT = 8.0f;
    static constexpr float CRASH_GROWTH = 1.6f;
    static constexpr float FINISH_DECAY = 0.90f;

    std::vector<float> weights;

    explicit Curriculum(size_t n) : weights(n, 1.0f) {}

    void Update(const std::vector<TrackResult>& results) {
        for (size_t i = 0; i < results.size(); ++i) {
            switch (results[i].outcome) {
                case EpisodeOutcome::Crashed:
                    weights[i] = std::min(weights[i] * CRASH_GROWTH, MAX_WEIGHT);
                    break;
                case EpisodeOutcome::Finished:
                    weights[i] = std::max(weights[i] * FINISH_DECAY, 1.0f);
                    break;
                case EpisodeOutcome::OutOfSteps:
                    break;  // partial credit: neither punish nor forgive
            }
        }
    }

    bool IsUniform() const {
        for (float w : weights) {
            if (w > 1.0001f) return false;
        }
        return true;
    }
};


void WriteTrainingXlsx(const std::string& filepath, const std::vector<GenMetric>& metrics) {
    if (metrics.empty()) return;

    lxw_workbook* workbook = workbook_new(filepath.c_str());
    if (!workbook) {
        std::cerr << "[GraphExport] Error: Failed to create workbook at " << filepath << "\n";
        return;
    }

    lxw_worksheet* worksheet = workbook_add_worksheet(workbook, "Convergence");
    
    lxw_format* header_fmt = workbook_add_format(workbook);
    format_set_bold(header_fmt);

    worksheet_write_string(worksheet, 0, 0, "Generation", header_fmt);
    worksheet_write_string(worksheet, 0, 1, "Best Fitness", header_fmt);
    worksheet_write_string(worksheet, 0, 2, "Avg Fitness", header_fmt);
    worksheet_write_string(worksheet, 0, 3, "Elapsed (s)", header_fmt);

    for (size_t i = 0; i < metrics.size(); ++i) {
        lxw_row_t row = (lxw_row_t)(i + 1);
        worksheet_write_number(worksheet, row, 0, (double)metrics[i].gen, NULL);
        worksheet_write_number(worksheet, row, 1, (double)metrics[i].best_fitness, NULL);
        worksheet_write_number(worksheet, row, 2, (double)metrics[i].avg_fitness, NULL);
        worksheet_write_number(worksheet, row, 3, (double)metrics[i].elapsed_s, NULL);
    }

    lxw_chart* chart = workbook_add_chart(workbook, LXW_CHART_LINE);
    std::string last_row_str = std::to_string(metrics.size() + 1);

    std::string cat_range = "=Convergence!$A$2:$A$" + last_row_str;
    std::string val_range_best = "=Convergence!$B$2:$B$" + last_row_str;
    std::string val_range_avg = "=Convergence!$C$2:$C$" + last_row_str;

    lxw_chart_series* series1 = chart_add_series(chart, cat_range.c_str(), val_range_best.c_str());
    chart_series_set_name(series1, "=Convergence!$B$1");

    lxw_chart_series* series2 = chart_add_series(chart, cat_range.c_str(), val_range_avg.c_str());
    chart_series_set_name(series2, "=Convergence!$C$1");

    chart_title_set_name(chart, "Training Fitness Convergence");
    chart_axis_set_name(chart->x_axis, "Generation");
    chart_axis_set_name(chart->y_axis, "Fitness Score");

    worksheet_insert_chart(worksheet, 1, 5, chart);

    workbook_close(workbook);
}

// Command line, all optional. With no arguments: seed 0, resume from and checkpoint to
// best_robot_model.txt, run until Ctrl+C, checkpoint only on a validated improvement.
//
//   --seed N            run seed; mixed into every random stream (default 0)
//   --gens N            stop after N generations instead of running until Ctrl+C
//   --seconds N         stop after N seconds of wall-clock training (checked between generations)
//   --patience N        convergence stop: end once N generations pass without a new checkpoint
//   --out PATH          checkpoint file to write (default best_robot_model.txt)
//   --resume PATH|none  checkpoint to resume from; "none" starts from a random population
//   --signal-model 0|1  override error_params.txt tof_signal_model
//   --rays N            override error_params.txt tof_rays
//   --quiet             suppress training_log.csv and the xlsx chart (for batch experiments,
//                       which would otherwise have every run append to the same log)
//   --val-episodes N    validation episodes per track that gate every checkpoint (default 16).
//                       The resumed brain is scored on them first, so a run only ever replaces it
//                       with a brain that does better on the same episodes. 0 = the old rule
//                       (save on this generation's training episodes alone).
//
// Search options, all off by default (off = the historical single-parent hillclimb):
//   --recombine MU      next parent = rank-weighted mean of the generation's MU best brains,
//                       instead of the single best; averaging cancels much of the evaluation noise
//   --adapt-sigma       self-adaptive mutation step: each mutant carries its own sigma
//                       (log-normal perturbation of its parent's), and selection picks the step size
//   --stall-steps N     end an episode early once the robot moves < 5 cm over N steps
//   --solved-episodes K population runs only K episodes on a track the champion has finished
//                       cleanly for 10 generations running (the champion's breakdown and the
//                       validation still run every episode)
struct TrainArgs {
    unsigned int seed = 0;
    int gens = 0;                            // 0 = unbounded
    int seconds = 0;                         // 0 = unbounded
    int patience = 0;                        // 0 = never stop for lack of improvement
    std::string out = "best_robot_model.txt";
    std::string resume = "best_robot_model.txt";
    int signal_model = -1;                   // -1 = take it from error_params.txt
    int rays = -1;
    bool quiet = false;
    int val_episodes = 16;
    int recombine = 0;
    bool adapt_sigma = false;
    int stall_steps = 0;
    int solved_episodes = 0;
};

static TrainArgs ParseArgs(int argc, char** argv) {
    TrainArgs a;
    for (int i = 1; i < argc; ++i) {
        std::string k = argv[i];
        auto next = [&]() -> std::string { return (i + 1 < argc) ? argv[++i] : std::string(); };
        if (k == "--seed") a.seed = (unsigned int)std::stoul(next());
        else if (k == "--gens") a.gens = std::stoi(next());
        else if (k == "--patience") a.patience = std::stoi(next());
        else if (k == "--out") a.out = next();
        else if (k == "--resume") a.resume = next();
        else if (k == "--signal-model") a.signal_model = std::stoi(next());
        else if (k == "--rays") a.rays = std::stoi(next());
        else if (k == "--quiet") a.quiet = true;
        else if (k == "--seconds") a.seconds = std::stoi(next());
        else if (k == "--val-episodes") a.val_episodes = std::max(0, std::stoi(next()));
        else if (k == "--recombine") a.recombine = std::max(0, std::stoi(next()));
        else if (k == "--adapt-sigma") a.adapt_sigma = true;
        else if (k == "--stall-steps") a.stall_steps = std::max(0, std::stoi(next()));
        else if (k == "--solved-episodes") a.solved_episodes = std::clamp(std::stoi(next()), 0, EPISODES_PER_TRACK);
        else std::cerr << "Warning: unknown argument '" << k << "' ignored.\n";
    }
    return a;
}

int main(int argc, char** argv) {
    std::signal(SIGINT, SignalHandler);

    TrainArgs args = ParseArgs(argc, argv);
    g_run_seed = args.seed;
    g_stall_steps = args.stall_steps;

    SimConfig config = LoadConfig("sim_config.txt");
    if (args.signal_model >= 0) config.tof_signal_model = (args.signal_model != 0);
    if (args.rays > 0) config.tof_rays = args.rays;
    std::cout << "Run seed " << args.seed
              << " | sensor model: " << (config.tof_signal_model ? "SIGNAL" : "min()")
              << " | rays: " << config.tof_rays
              << " | checkpoint: " << args.out;
    if (args.gens > 0) std::cout << " | stopping after " << args.gens << " generations";
    if (args.patience > 0) std::cout << " | converged after " << args.patience << " generations without a new best";
    if (args.seconds > 0) std::cout << " | stopping after " << args.seconds << " s";
    std::cout << "\n";
    std::cout << "Checkpoint rule: "
              << (args.val_episodes > 0 ? std::to_string(args.val_episodes) + " fixed validation episodes per track"
                                        : std::string("this generation's training episodes (no validation)"))
              << " | search: " << (args.recombine > 1 ? "recombine top " + std::to_string(args.recombine)
                                                      : std::string("single best parent"))
              << (args.adapt_sigma ? ", self-adaptive sigma" : "")
              << (args.stall_steps > 0 ? ", stall cutoff " + std::to_string(args.stall_steps) + " steps" : "")
              << (args.solved_episodes > 0 ? ", " + std::to_string(args.solved_episodes) + " episodes on solved tracks" : "")
              << "\n";
    const std::vector<LoadedTrack> tracks = LoadTrackSet(config.train_tracks);
    std::cout << "Training on " << tracks.size() << " track(s), " << EPISODES_PER_TRACK
              << " episodes each, score = weighted mean across tracks:\n";
    for (const auto& t : tracks) {
        std::cout << "  " << t.name << ": " << t.walls.size() << " walls, "
                  << (t.finish.has_finish ? "finish line" : "NO finish line (ends on crash or MAX_STEPS)");
        if (t.guide.valid) {
            StraightGuide::Query q = t.guide.At(t.spawn, t.spawn_heading);
            std::cout << ", axis " << t.guide.axis_angle * 180.0f / PI_F << " deg, spawn heading err "
                      << q.heading_err * 180.0f / PI_F << " deg, spawn centre err " << q.center_err
                      << " m, half width " << q.half_width << " m";
        } else {
            std::cout << ", NO straight guide (progress reward disabled)";
        }
        std::cout << "\n";
    }

    std::string export_folder = "Graphs/training_graphs/generation_to_fitness";
    if (!args.quiet) {
        g_export_xlsx_path = GraphExport::FormTrackXlsxPath(export_folder, TrackSetLabel(config.train_tracks));
        std::cout << "[GraphExport] Initialized training workbook: " << g_export_xlsx_path << "\n";
    }

    std::cout << "=================================================================\n";
    std::cout << "STRAIGHT WALL TRAINER - PARALLEL + CENTRED REWARD\n";
    std::cout << "=================================================================\n";

    const int POP_SIZE = 64;
    std::vector<Candidate> pop(POP_SIZE);

    NeuralBrain base_brain(config);
    bool resumed = (args.resume != "none") && base_brain.Load(args.resume);

    if (resumed) {
        std::cout << "Resumed from checkpoint: " << args.resume << "\n";
        pop[0].brain = base_brain;
        #pragma omp parallel for
        for (int i = 1; i < POP_SIZE; ++i) {
            std::mt19937 init_rng(SeedMix(g_run_seed, 1000u + (unsigned)i));
            pop[i].brain = base_brain;
            pop[i].brain.Mutate(init_rng);
        }
    } else {
        std::cout << "No checkpoint found. Initializing random population.\n";
        for (int i = 0; i < POP_SIZE; ++i) {
            pop[i].brain = NeuralBrain(config, SeedMix(g_run_seed, 1000u + (unsigned)i));
        }
    }

    auto start_time = std::chrono::steady_clock::now();
    int gen = 0;

    Candidate champion = pop[0];
    Curriculum curriculum(tracks.size());

    // Checkpointing is judged on the UNIFORM mean, never the curriculum-weighted score, so that
    // shifting weights cannot make a worse network look like an improvement. Fewer crashes wins
    // first; the uniform mean only breaks ties.
    //
    // With validation on (the default), both numbers come from the fixed validation episodes, so
    // the brain on disk and every challenger are compared on identical episodes. Judged on each
    // generation's fresh training episodes instead, the saved score is the luckiest draw seen so far
    // and the checkpoint drifts toward luck rather than skill.
    const bool validate = args.val_episodes > 0;
    const int val_episodes = args.val_episodes;
    const int checkpoint_episodes = validate ? val_episodes : EPISODES_PER_TRACK;
    CheckpointScore saved;
    saved.crashes = (int)tracks.size() * checkpoint_episodes + 1;
    int last_save_gen = 0;  // for --patience

    std::vector<TrackResult> track_results(tracks.size());
    std::vector<TrackResult> val_results(tracks.size());
    std::vector<TrackResult> saved_val_results;  // validation breakdown of the brain on disk
    const std::vector<float> uniform_weights(tracks.size(), 1.0f);

    auto run_validation = [&](NeuralBrain& brain) {
        float u = EvaluateOnTracks(brain, tracks, uniform_weights, config, VALIDATION_GENERATION, &val_results,
                                   val_episodes, VALIDATION_EPISODE_BASE, nullptr, true);
        return ScoreOf(u, val_results);
    };

    // The brain resumed from disk is the bar to beat. Without this the first generation's champion
    // would always overwrite it, however much worse it was.
    NeuralBrain last_validated;
    bool have_validated = false;
    if (validate && resumed) {
        saved = run_validation(base_brain);
        saved_val_results = val_results;
        last_validated = base_brain;
        have_validated = true;
        std::cout << "Resumed brain on validation: " << saved.uniform << " (" << saved.crashes
                  << " crashed of " << tracks.size() * val_episodes << " episodes)\n";
        // It is the best brain so far, so --out holds it even if nothing beats it.
        if (args.out != args.resume) base_brain.Save(args.out);
    }

    // --solved-episodes: generations in a row each track has been finished cleanly by the champion.
    const int SOLVED_STREAK = 10;
    std::vector<int> solved_streak(tracks.size(), 0);
    std::vector<int> pop_episodes(tracks.size(), EPISODES_PER_TRACK);

    // --adapt-sigma: log-normal self-adaptation, tau ~ 1/sqrt(number of weights).
    const float SIGMA_TAU = 0.12f;
    const float SIGMA_MIN = 0.005f;
    const float SIGMA_MAX = 0.5f;

    auto time_left = [&]() {
        if (args.seconds <= 0) return true;
        return std::chrono::steady_clock::now() - start_time < std::chrono::seconds(args.seconds);
    };
    while (!g_stop_requested && (args.gens <= 0 || gen < args.gens) && time_left()) {
        gen++;

        for (size_t i = 0; i < tracks.size(); ++i) {
            pop_episodes[i] = (args.solved_episodes > 0 && solved_streak[i] >= SOLVED_STREAK)
                            ? args.solved_episodes : EPISODES_PER_TRACK;
        }
        const std::vector<int>* per_track = args.solved_episodes > 0 ? &pop_episodes : nullptr;

        // pop[0] is last generation's champion and is re-evaluated here alongside its own mutants,
        // on this generation's wall perturbation. Comparing a stale score from an older, easier
        // perturbation against fresh ones is what froze the old champion in place.
        #pragma omp parallel for
        for (int i = 0; i < POP_SIZE; ++i) {
            pop[i].fitness = EvaluateOnTracks(pop[i].brain, tracks, curriculum.weights, config, gen,
                                              nullptr, EPISODES_PER_TRACK, 0, per_track);
        }

        std::sort(pop.begin(), pop.end(), [](const Candidate& a, const Candidate& b) {
            return a.fitness > b.fitness;
        });

        champion = pop[0];

        // Per-track breakdown of this generation's champion, over every training episode: drives
        // the curriculum (and, without validation, the checkpoint decision).
        float uniform_fitness = EvaluateOnTracks(champion.brain, tracks, uniform_weights, config, gen,
                                                 &track_results, EPISODES_PER_TRACK, 0, nullptr, true);

        if (!validate) {
            CheckpointScore now = ScoreOf(uniform_fitness, track_results);
            if (now.BetterThan(saved)) {
                saved = now;
                champion.brain.Save(args.out);
                last_save_gen = gen;
            }
        } else if (!(have_validated && champion.brain.SameWeights(last_validated))) {
            // A champion that is already the validated brain would score the same again.
            last_validated = champion.brain;
            have_validated = true;
            CheckpointScore now = run_validation(champion.brain);
            if (now.BetterThan(saved)) {
                saved = now;
                saved_val_results = val_results;
                champion.brain.Save(args.out);
                last_save_gen = gen;
            }
        }

        curriculum.Update(track_results);
        for (size_t i = 0; i < tracks.size(); ++i) {
            bool clean = track_results[i].outcome == EpisodeOutcome::Finished;
            solved_streak[i] = clean ? solved_streak[i] + 1 : 0;
        }

        float avg_fitness = 0.0f;
        for (const auto& cand : pop) {
            avg_fitness += cand.fitness;
        }
        avg_fitness /= POP_SIZE;

        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - start_time).count();

        if (!args.quiet) {
            bool exists = false;
            {
                std::ifstream check("training_log.csv");
                if (check.good()) exists = true;
            }
            std::ofstream log_file("training_log.csv", std::ios::app);
            if (!exists) {
                log_file << "gen,best_fitness,avg_fitness,elapsed_s\n";
            }
            log_file << gen << "," << uniform_fitness << "," << avg_fitness << "," << elapsed << "\n";
        }

        g_training_metrics.push_back({gen, uniform_fitness, avg_fitness, elapsed});

        if (gen % 25 == 0) {
            std::cout << "[Gen " << gen << " | " << elapsed << "s] Champion (uniform): " << uniform_fitness
                      << " | Weighted: " << champion.fitness
                      << " | Saved: " << saved.uniform << " (" << saved.crashes << " crashed "
                      << (validate ? "validation " : "") << "episodes)"
                      << " | Phase: " << (curriculum.IsUniform() ? "UNIFORM" : "FOCUS");
            if (args.adapt_sigma) std::cout << " | sigma " << champion.sigma;
            std::cout << "\n";
            PrintTrackResults(tracks, track_results, EPISODES_PER_TRACK, &curriculum.weights);
            if (!args.quiet) WriteTrainingXlsx(g_export_xlsx_path, g_training_metrics);
        }

        if (args.patience > 0 && gen - last_save_gen >= args.patience) {
            std::cout << "[Converged] no new best for " << args.patience << " generations (last at gen "
                      << last_save_gen << ").\n";
            break;
        }

        // Next parent: the generation's best brain or, with --recombine, the rank-weighted mean of
        // the MU best (log weights, as in CMA-ES). Under --adapt-sigma the step size is inherited
        // the same way (geometric mean of the parents' sigmas).
        NeuralBrain parent = champion.brain;
        float parent_sigma = champion.sigma;
        const int mu = std::min(args.recombine, POP_SIZE);
        if (mu > 1) {
            std::vector<const NeuralBrain*> top;
            std::vector<float> w;
            float log_sigma = 0.0f, w_sum = 0.0f;
            for (int k = 0; k < mu; ++k) {
                float wk = std::log((float)mu + 0.5f) - std::log((float)k + 1.0f);
                top.push_back(&pop[k].brain);
                w.push_back(wk);
                log_sigma += wk * std::log(pop[k].sigma);
                w_sum += wk;
            }
            parent = NeuralBrain::WeightedMean(top, w);
            parent_sigma = std::exp(log_sigma / w_sum);
        }

        // Elitism within the generation: the winner seeds the next population unmutated at index 0,
        // so it is always re-tested rather than assumed still best. With recombination the mean
        // itself is also kept unmutated, at index 1.
        pop[0] = champion;
        int first_mutant = 1;
        if (mu > 1) {
            pop[1].brain = parent;
            pop[1].sigma = parent_sigma;
            first_mutant = 2;
        }
        for (int i = first_mutant; i < POP_SIZE; ++i) {
            std::mt19937 mutate_rng(SeedMix(g_run_seed, (unsigned)(gen * 100 + i)));
            pop[i].brain = parent;
            pop[i].sigma = parent_sigma;
            if (args.adapt_sigma) {
                std::normal_distribution<float> n01(0.0f, 1.0f);
                pop[i].sigma = std::clamp(parent_sigma * std::exp(SIGMA_TAU * n01(mutate_rng)), SIGMA_MIN, SIGMA_MAX);
            }
            pop[i].brain.Mutate(mutate_rng, pop[i].sigma);
        }
    }

    if (!args.quiet) {
        std::cout << "\n[GraphExport] Finalizing Excel output on shutdown...\n";
        WriteTrainingXlsx(g_export_xlsx_path, g_training_metrics);
        std::cout << "[GraphExport] Saved " << g_training_metrics.size() << " generations to " << g_export_xlsx_path << "\n";
    }
    if (validate && !saved_val_results.empty()) {
        std::cout << "Saved brain on validation (" << val_episodes << " episodes per track"
                  << (last_save_gen == 0 ? ", unchanged from the resumed checkpoint" : "") << "):\n";
        PrintTrackResults(tracks, saved_val_results, val_episodes, nullptr);
    }
    std::cout << "[Done] seed " << args.seed << ", " << gen << " generations, best -> " << args.out
              << " (" << saved.crashes << " crashed " << (validate ? "validation " : "") << "episodes, uniform fitness "
              << saved.uniform << ")\n";

    return 0;
}