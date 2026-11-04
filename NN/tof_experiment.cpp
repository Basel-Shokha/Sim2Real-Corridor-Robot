// tof_experiment -- measurement harness for the ToF sensor model comparison.
//
// Three subcommands, matching the three questions asked of the sensor model:
//
//   cost          wall-clock cost of one generation-equivalent workload, min() vs the signal
//                 model, at a given ray count.
//   eval          run a saved brain over the training tracks under a chosen sensor model and
//                 report crash rate / completion rate / mean completion time. Used to benchmark
//                 min()-trained and signal-trained brains under the SAME (signal) model.
//   conservatism  walk a real trajectory and compare the two models' NOISELESS readings at
//                 identical poses, to test whether min() reads short (obstacles appear earlier
//                 than reality, erring safe) or long (erring unsafe).
//
// Everything writes CSV to stdout so the driver script can aggregate per seed.
#include "Types.hpp"
#include "Raycast.hpp"
#include "Brain.hpp"
#include "Track.hpp"
#include "Robot.hpp"
#include "SimConfig.hpp"
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <cmath>
#include <algorithm>

// Must match train.cpp, since "cost per generation" is defined by the trainer's workload.
static const int POP_SIZE = 64;
static const int EPISODES_PER_TRACK = 4;

struct Args {
    std::string cmd;
    std::string model = "best_robot_model.txt";
    int signal_model = 0;
    int rays = 3;
    int trials = 50;
    unsigned int seed = 0;
};

static Args ParseArgs(int argc, char** argv) {
    Args a;
    if (argc > 1) a.cmd = argv[1];
    for (int i = 2; i < argc; ++i) {
        std::string k = argv[i];
        auto next = [&]() -> std::string { return (i + 1 < argc) ? argv[++i] : std::string(); };
        if (k == "--model") a.model = next();
        else if (k == "--signal-model") a.signal_model = std::stoi(next());
        else if (k == "--rays") a.rays = std::stoi(next());
        else if (k == "--trials") a.trials = std::stoi(next());
        else if (k == "--seed") a.seed = (unsigned int)std::stoul(next());
        else std::cerr << "Warning: unknown argument '" << k << "' ignored.\n";
    }
    return a;
}

struct EpisodeOut {
    bool crashed = false;
    bool finished = false;
    int steps = 0;
};

static EpisodeOut RunEpisode(const NeuralBrain& brain, const LoadedTrack& t, const SimConfig& cfg,
                             std::mt19937& rng) {
    std::vector<Wall> active = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
    const Wall* finish = t.finish.has_finish ? &t.finish.segment : nullptr;

    Robot bot;
    bot.brain = brain;
    bot.Reset(Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading), t.spawn_heading, cfg.tof_max_range_m);
    bot.SampleHardwareBias(cfg, rng);

    EpisodeOut out;
    for (int s = 0; s < cfg.max_episode_steps; ++s) {
        bot.Step(active, cfg, rng, finish);
        out.steps = s + 1;
        if (!bot.alive) { out.crashed = true; break; }
        if (bot.finished) { out.finished = true; break; }
    }
    return out;
}

// -------------------------------------------------------------------------------------------
// cost
// -------------------------------------------------------------------------------------------
static int CmdCost(const Args& a, SimConfig cfg, const std::vector<LoadedTrack>& tracks) {
    cfg.tof_signal_model = (a.signal_model != 0);
    cfg.tof_rays = a.rays;

    NeuralBrain brain(cfg);
    if (!brain.Load(a.model)) {
        std::cerr << "cost: could not load " << a.model << "\n";
        return 1;
    }

    // One generation = POP_SIZE brains, each over every track, EPISODES_PER_TRACK times. Run it
    // single-threaded on purpose: OpenMP scheduling noise would swamp the difference we are
    // measuring, and the ratio between the models is what matters, not the absolute number.
    auto t0 = std::chrono::steady_clock::now();
    long long steps_total = 0;
    for (int p = 0; p < POP_SIZE; ++p) {
        for (const auto& t : tracks) {
            for (int e = 0; e < EPISODES_PER_TRACK; ++e) {
                std::mt19937 rng(a.seed + (unsigned)(p * 1000 + e));
                steps_total += RunEpisode(brain, t, cfg, rng).steps;
            }
        }
    }
    auto t1 = std::chrono::steady_clock::now();
    double secs = std::chrono::duration<double>(t1 - t0).count();

    // model,rays,seconds_per_generation,total_steps,us_per_step
    std::cout << (a.signal_model ? "signal" : "min") << "," << a.rays << ","
              << std::fixed << std::setprecision(4) << secs << ","
              << steps_total << ","
              << std::setprecision(4) << (secs * 1e6 / (double)std::max(1LL, steps_total)) << "\n";
    return 0;
}

// -------------------------------------------------------------------------------------------
// eval
// -------------------------------------------------------------------------------------------
static int CmdEval(const Args& a, SimConfig cfg, const std::vector<LoadedTrack>& tracks) {
    cfg.tof_signal_model = (a.signal_model != 0);
    cfg.tof_rays = a.rays;

    NeuralBrain brain(cfg);
    if (!brain.Load(a.model)) {
        std::cerr << "eval: could not load " << a.model << "\n";
        return 1;
    }

    int crashes = 0, finishes = 0, trials = 0;
    double finish_time = 0.0;

    for (const auto& t : tracks) {
        for (int i = 0; i < a.trials; ++i) {
            // Evaluation seeds are deliberately independent of the training seed, and identical
            // across the models being compared, so both brains meet the same test episodes.
            std::mt19937 rng(900000u + (unsigned)i * 7919u + (unsigned)(&t - tracks.data()) * 104729u);
            EpisodeOut o = RunEpisode(brain, t, cfg, rng);
            ++trials;
            if (o.crashed) ++crashes;
            else if (o.finished) { ++finishes; finish_time += o.steps * SIMULATION_DT; }
        }
    }

    // trials,crashes,crash_rate_pct,finishes,completion_rate_pct,mean_finish_time_s
    std::cout << trials << "," << crashes << ","
              << std::fixed << std::setprecision(3) << (100.0 * crashes / std::max(1, trials)) << ","
              << finishes << ","
              << (100.0 * finishes / std::max(1, trials)) << ","
              << (finishes ? finish_time / finishes : -1.0) << "\n";
    return 0;
}

// -------------------------------------------------------------------------------------------
// conservatism
// -------------------------------------------------------------------------------------------
static int CmdConservatism(const Args& a, SimConfig cfg, const std::vector<LoadedTrack>& tracks) {
    NeuralBrain brain(cfg);
    if (!brain.Load(a.model)) {
        std::cerr << "conservatism: could not load " << a.model << "\n";
        return 1;
    }

    // Noiseless config for the probe: we are comparing the two models' geometry and peak
    // selection, not their noise. Any difference here is structural.
    SimConfig probe = cfg;
    probe.tof_noise_std_m = 0.0f;
    probe.tof_noise_pct_of_range = 0.0f;
    probe.tof_dropout_rate = 0.0f;
    probe.tof_rays = a.rays;

    // The trajectory itself is driven by whichever model the brain was trained under, so that the
    // poses sampled are ones the robot actually visits.
    SimConfig drive = cfg;
    drive.tof_signal_model = (a.signal_model != 0);
    drive.tof_rays = a.rays;

    long long n = 0, min_shorter = 0, min_longer = 0, equal = 0, signal_dropout = 0;
    double sum_diff = 0.0, sum_abs = 0.0, max_min_longer = 0.0;

    // A signal-model dropout reports max range, so it swamps the mean difference. Track the
    // subset where BOTH models actually see a wall separately: that isolates how much the two
    // disagree about a surface they both detect, from how often the signal model detects nothing.
    long long n_both = 0, both_min_longer = 0;
    double sum_diff_both = 0.0, max_min_longer_both = 0.0;

    for (const auto& t : tracks) {
        for (int i = 0; i < a.trials; ++i) {
            std::mt19937 rng(500000u + (unsigned)i * 7919u);
            std::vector<Wall> active = PerturbTrack(t.walls, drive.wall_noise_std_m, rng);
            const Wall* finish = t.finish.has_finish ? &t.finish.segment : nullptr;

            Robot bot;
            bot.brain = brain;
            bot.Reset(Robot::SpawnAxle(drive, t.spawn, t.spawn_heading), t.spawn_heading, drive.tof_max_range_m);
            bot.SampleHardwareBias(drive, rng);

            for (int s = 0; s < drive.max_episode_steps; ++s) {
                // Sample both models at this exact pose, noiselessly, before stepping.
                for (int k = 0; k < 3; ++k) {
                    SensorMount mount = drive.sensors[k];
                    mount.angle_deg += bot.sensor_angle_bias_deg[k];

                    std::mt19937 dummy(1);   // unused: noise and dropout are off in `probe`
                    SimConfig pm = probe; pm.tof_signal_model = false;
                    SimConfig ps = probe; ps.tof_signal_model = true;

                    float d_min = SampleToFSensorAtMount(bot.pos, bot.theta, mount, active, pm, dummy);
                    float d_sig = SampleToFSensorAtMount(bot.pos, bot.theta, mount, active, ps, dummy);

                    ++n;
                    double diff = (double)d_sig - (double)d_min;   // >0 means min() reads SHORTER
                    sum_diff += diff;
                    sum_abs += std::abs(diff);

                    bool sig_maxed = d_sig >= probe.tof_max_range_m - 1e-4f;
                    bool min_maxed = d_min >= probe.tof_max_range_m - 1e-4f;
                    if (sig_maxed && !min_maxed) ++signal_dropout;

                    if (!sig_maxed && !min_maxed) {
                        ++n_both;
                        sum_diff_both += diff;
                        if (diff < -1e-4) {
                            ++both_min_longer;
                            max_min_longer_both = std::max(max_min_longer_both, -diff);
                        }
                    }

                    if (diff > 1e-4) ++min_shorter;
                    else if (diff < -1e-4) {
                        ++min_longer;
                        max_min_longer = std::max(max_min_longer, -diff);
                    } else ++equal;
                }

                bot.Step(active, drive, rng, finish);
                if (!bot.alive || bot.finished) break;
            }
        }
    }

    double N = (double)std::max(1LL, n);
    // samples,mean_signal_minus_min_m,mean_abs_diff_m,pct_min_shorter,pct_min_longer,pct_equal,
    // pct_signal_dropout_where_min_sees_wall,worst_min_longer_m
    std::cout << n << ","
              << std::fixed << std::setprecision(5) << (sum_diff / N) << ","
              << (sum_abs / N) << ","
              << std::setprecision(2)
              << (100.0 * min_shorter / N) << ","
              << (100.0 * min_longer / N) << ","
              << (100.0 * equal / N) << ","
              << (100.0 * signal_dropout / N) << ","
              << std::setprecision(4) << max_min_longer << ","
              // ... and the same, restricted to samples where both models see a wall.
              << n_both << ","
              << std::setprecision(5) << (n_both ? sum_diff_both / (double)n_both : 0.0) << ","
              << std::setprecision(2) << (n_both ? 100.0 * both_min_longer / (double)n_both : 0.0) << ","
              << std::setprecision(4) << max_min_longer_both << "\n";
    return 0;
}

int main(int argc, char** argv) {
    Args a = ParseArgs(argc, argv);
    SimConfig cfg = LoadConfig("sim_config.txt");
    const std::vector<LoadedTrack> tracks = LoadTrackSet(cfg.train_tracks);

    if (a.cmd == "cost") return CmdCost(a, cfg, tracks);
    if (a.cmd == "eval") return CmdEval(a, cfg, tracks);
    if (a.cmd == "conservatism") return CmdConservatism(a, cfg, tracks);

    std::cerr << "usage: tof_experiment <cost|eval|conservatism> [--model PATH] [--signal-model 0|1]\n"
              << "                      [--rays N] [--trials N] [--seed N]\n";
    return 2;
}
