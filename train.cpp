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
};

enum class EpisodeOutcome { Crashed, Finished, OutOfSteps };

struct EpisodeResult {
    EpisodeOutcome outcome = EpisodeOutcome::OutOfSteps;
    int steps_used = 0;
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

void SignalHandler(int signum) {
    (void)signum;
    g_stop_requested = true;
}

float EvaluateRobot(NeuralBrain& brain, const std::vector<Wall>& track, const Vec2& spawn_pos, float spawn_heading, const SimConfig& cfg, int generation,
                    const FinishLine& finish, EpisodeResult* result = nullptr) {
    std::mt19937 rng(42);
    std::mt19937 track_rng(generation);
    std::vector<Wall> active_track = PerturbTrack(track, cfg.wall_noise_std_m, track_rng);

    Robot bot;
    bot.brain = brain;
    bot.Reset(spawn_pos, spawn_heading, cfg.tof_max_range_m);

    // Four-term fitness: progress, action change, wall-approach rate, crash.
    float progress = 0.0f;               // metres travelled forward (effective, slip-reduced velocity)
    float action_change_penalty = 0.0f;  // sum of squared tick-to-tick change in normalized wheel commands
    float approach_penalty = 0.0f;       // sum of squared closing speed beyond the noise deadband
    float centering_score = 0.0f;        // +squared reward when centered, -squared penalty when hugging a wall
    bool died = false;
    bool finished = false;
    int steps_used = 0;
    const Wall* finish_seg = finish.has_finish ? &finish.segment : nullptr;
    float prev_a_l = 0.0f;
    float prev_a_r = 0.0f;
    float prev_min_dist = 0.0f;

    const int MAX_STEPS = 800;
    const float PROGRESS_WEIGHT = 100.0f;

    for (int step = 0; step < MAX_STEPS; ++step) {
        bot.Step(active_track, cfg, rng, finish_seg);
        steps_used = step + 1;

        if (!bot.alive) {
            died = true;
            break;
        }

        // TERM 1: forward progress; reverse motion earns nothing.
        float forward_v = (bot.last_eff_v_l + bot.last_eff_v_r) * 0.5f;
        if (forward_v > 0.0f) progress += forward_v * SIMULATION_DT;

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

        // Centering: only inside a corridor (both side sensors see a wall). Reward peaks at asym = 0.
        float d_l = bot.dists[0];
        float d_r = bot.dists[2];
        if (d_l < 0.70f && d_r < 0.70f) {
            float asym = std::abs(d_l - d_r);
            if (asym > cfg.centering_deadband_hi) {
                float err = asym - cfg.centering_deadband_hi;
                centering_score -= err * err;
            } else if (asym < cfg.centering_deadband_lo) {
                float good = cfg.centering_deadband_lo - asym;
                centering_score += good * good;
            }
            // asym between lo and hi: neutral
        }

        if (bot.finished) {
            finished = true;
            break;
        }
    }

    // TERM 4: crash. Coefficients 100 / 5 / 2 / 20 are the only tuning knobs.
    float score = progress * PROGRESS_WEIGHT
                - action_change_penalty * 5.0f
                - approach_penalty * 2.0f
                - (died ? 20.0f : 0.0f);
    score += centering_score * cfg.centering_weight;
    if (finished) {
        // Credit the progress forfeited by ending early, at the episode's average forward speed,
        // so finishing always beats running out the clock at the same pace...
        float avg_forward_v = progress / (steps_used * SIMULATION_DT);
        float forfeited_m = avg_forward_v * (float)(MAX_STEPS - steps_used) * SIMULATION_DT;
        score += forfeited_m * PROGRESS_WEIGHT;
        // ...plus a bonus scaled by time saved, so finishing fast beats finishing slow.
        score += cfg.finish_bonus * (1.0f - (float)steps_used / (float)MAX_STEPS);
    }

    if (result) {
        result->outcome = died ? EpisodeOutcome::Crashed : finished ? EpisodeOutcome::Finished : EpisodeOutcome::OutOfSteps;
        result->steps_used = steps_used;
    }
    return score;
}

// Mean score across all training tracks (minimum would be the stricter alternative).
float EvaluateOnTracks(NeuralBrain& brain, const std::vector<LoadedTrack>& tracks, const SimConfig& cfg, int generation) {
    float sum = 0.0f;
    for (const auto& t : tracks) {
        sum += EvaluateRobot(brain, t.walls, t.spawn, t.spawn_heading, cfg, generation, t.finish);
    }
    return sum / (float)tracks.size();
}

static const char* OutcomeName(EpisodeOutcome o) {
    switch (o) {
        case EpisodeOutcome::Crashed: return "crashed";
        case EpisodeOutcome::Finished: return "finished";
        default: return "out-of-steps";
    }
}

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

int main() {
    std::signal(SIGINT, SignalHandler);

    SimConfig config = LoadConfig("sim_config.txt");
    const std::vector<LoadedTrack> tracks = LoadTrackSet(config.train_tracks);
    std::cout << "Training on " << tracks.size() << " track(s), score = mean across tracks:\n";
    for (const auto& t : tracks) {
        std::cout << "  " << t.name << ": " << t.walls.size() << " walls, "
                  << (t.finish.has_finish ? "finish line" : "NO finish line (ends on crash or MAX_STEPS)") << "\n";
    }

    std::string export_folder = "Graphs/training_graphs/generation_to_fitness";
    g_export_xlsx_path = GraphExport::FormTrackXlsxPath(export_folder, TrackSetLabel(config.train_tracks));
    std::cout << "[GraphExport] Initialized training workbook: " << g_export_xlsx_path << "\n";

    std::cout << "=================================================================\n";
    std::cout << "AUTONOMOUS TOF ROBOT - HYBRID SCAN & ADAPTIVE SPEED TRAINER\n";
    std::cout << "=================================================================\n";

    const int POP_SIZE = 64;
    std::vector<Candidate> pop(POP_SIZE);

    NeuralBrain base_brain(config);
    bool resumed = base_brain.Load("best_robot_model.txt");

    if (resumed) {
        std::cout << "Resumed from checkpoint: best_robot_model.txt\n";
        pop[0].brain = base_brain;
        #pragma omp parallel for
        for (int i = 1; i < POP_SIZE; ++i) {
            std::mt19937 init_rng(1000 + i);
            pop[i].brain = base_brain;
            pop[i].brain.Mutate(init_rng);
        }
    } else {
        std::cout << "No checkpoint found. Initializing random population.\n";
        for (int i = 0; i < POP_SIZE; ++i) {
            pop[i].brain = NeuralBrain(config, 1000 + i);
        }
    }

    auto start_time = std::chrono::steady_clock::now();
    int gen = 0;

    Candidate global_best = pop[0];
    float global_best_fitness = -1e9f;

    while (!g_stop_requested) {
        gen++;

        #pragma omp parallel for
        for (int i = 0; i < POP_SIZE; ++i) {
            pop[i].fitness = EvaluateOnTracks(pop[i].brain, tracks, config, gen);
        }

        std::sort(pop.begin(), pop.end(), [](const Candidate& a, const Candidate& b) {
            return a.fitness > b.fitness;
        });

        if (pop[0].fitness > global_best_fitness) {
            global_best_fitness = pop[0].fitness;
            global_best = pop[0];
            global_best.brain.Save("best_robot_model.txt");
        }

        float avg_fitness = 0.0f;
        for (const auto& cand : pop) {
            avg_fitness += cand.fitness;
        }
        avg_fitness /= POP_SIZE;

        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - start_time).count();

        {
            bool exists = false;
            {
                std::ifstream check("training_log.csv");
                if (check.good()) exists = true;
            }
            std::ofstream log_file("training_log.csv", std::ios::app);
            if (!exists) {
                log_file << "gen,best_fitness,avg_fitness,elapsed_s\n";
            }
            log_file << gen << "," << global_best_fitness << "," << avg_fitness << "," << elapsed << "\n";
        }

        g_training_metrics.push_back({gen, global_best_fitness, avg_fitness, elapsed});

        if (gen % 25 == 0) {
            std::cout << "[Gen " << gen << " | " << elapsed << "s] All-Time Best: " 
                      << global_best_fitness << " | Gen Best: " << pop[0].fitness << "\n";
            // Per-track breakdown of the all-time best on this generation's wall perturbation
            for (const auto& t : tracks) {
                EpisodeResult r;
                NeuralBrain b = global_best.brain;
                float s = EvaluateRobot(b, t.walls, t.spawn, t.spawn_heading, config, gen, t.finish, &r);
                std::cout << "    " << t.name << ": " << s << " (" << OutcomeName(r.outcome)
                          << ", " << r.steps_used << " steps)\n";
            }
            WriteTrainingXlsx(g_export_xlsx_path, g_training_metrics);
        }

        // Strict Elitism: Hall of Fame champion produces variants
        pop[0] = global_best;
        for (int i = 1; i < POP_SIZE; ++i) {
            std::mt19937 mutate_rng(gen * 100 + i);
            pop[i].brain = global_best.brain;
            pop[i].brain.Mutate(mutate_rng);
        }
    }

    std::cout << "\n[GraphExport] Finalizing Excel output on shutdown...\n";
    WriteTrainingXlsx(g_export_xlsx_path, g_training_metrics);
    std::cout << "[GraphExport] Saved " << g_training_metrics.size() << " generations to " << g_export_xlsx_path << "\n";

    return 0;
}