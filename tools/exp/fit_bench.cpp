// fit_bench.cpp - compute time per control tick of a LineFit-type controller (JOB 2), single thread.
// Build inside LineFit/ or LineFitHough/:  g++ -std=c++17 -O2 -I. -I../firmware/shared_with_simulator ../tools/exp/fit_bench.cpp -o fit_bench
//   fit_bench MODEL [tracks a,b,c] [episodes per track]
// 1. drives the model on the tracks (1x noise) and records every tick's controller inputs (filtered ToF, encoders);
// 2. replays those inputs into a fresh controller and times Observe + Control (what the firmware runs per tick).
// Prints: ticks, median / mean / 99th percentile microseconds per tick on THIS machine.
#include "Robot.hpp"
#include "Track.hpp"
#include "Spawn.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

struct In { float d[3], el, er; bool nav; };

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: fit_bench MODEL [tracks] [episodes]\n"); return 2; }
    std::string model = argv[1];
    std::string tl = argc > 2 ? argv[2] : "w20_err_A,w20_bumps,t19_straight,o_gaps_20,w20_bend_l";
    int eps = argc > 3 ? atoi(argv[3]) : 4;
    SimConfig cfg = LoadConfig("sim_config.txt");
    LineFitBrain proto(cfg);
    if (!proto.Load(model)) { std::fprintf(stderr, "cannot load %s\n", model.c_str()); return 2; }
    std::vector<std::vector<In>> runs;
    for (const auto& name : SplitTrackList(tl)) {
        LoadedTrack t = LoadNamedTrack(name);
        for (int k = 0; k < eps; ++k) {
            std::mt19937 rng(2000 + k);
            auto active = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
            Robot bot; bot.brain = proto;
            Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading); float sh = t.spawn_heading;
            if (k > 0) { std::mt19937 s(777 + k * 31); RandomSpawn(t, cfg, active, s, sp, sh); }
            bot.Reset(sp, sh, cfg.tof_max_range_m); bot.SampleHardwareBias(cfg, rng);
            const Wall* fin = t.finish.has_finish ? &t.finish.segment : nullptr;
            std::vector<In> run;
            for (int s = 0; s < cfg.MaxSteps(); ++s) {
                bot.Step(active, cfg, rng, fin);
                if (!bot.alive || bot.finished) break;
                run.push_back({{bot.dists[0], bot.dists[1], bot.dists[2]}, bot.enc_l, bot.enc_r, bot.state == RobotState::NAVIGATING});
            }
            runs.push_back(run);
        }
    }
    std::vector<double> us;
    double sink = 0;
    for (int rep = 0; rep < 3; ++rep)
        for (const auto& run : runs) {
            LineFitBrain b = proto;
            b.ResetState();
            for (const In& x : run) {
                auto t0 = std::chrono::steady_clock::now();
                b.Observe(x.d, x.el, x.er, SIMULATION_DT);
                float vl = 0, vr = 0;
                if (x.nav) b.Control(x.d, vl, vr);
                auto t1 = std::chrono::steady_clock::now();
                sink += vl + vr;
                if (rep > 0) us.push_back(std::chrono::duration<double, std::micro>(t1 - t0).count());
            }
        }
    std::sort(us.begin(), us.end());
    double mean = 0;
    for (double u : us) mean += u;
    mean /= std::max<size_t>(1, us.size());
    std::printf("BENCH %s: %zu ticks, median %.2f us, mean %.2f us, p99 %.2f us per tick (host) [%g]\n", model.c_str(), us.size(),
                us.empty() ? 0.0 : us[us.size() / 2], mean, us.empty() ? 0.0 : us[(size_t)(0.99 * (us.size() - 1))], sink > 1e30 ? 1.0 : 0.0);
    return 0;
}
