// oracle.cpp - steers on the TRUE pose relative to the nominal centreline (no sensors), through the real
// wheel model: "is this track drivable by this robot at this speed and noise". Built by tools/oracle/run.sh.
#include "Robot.hpp"
#include "Track.hpp"
#include "Spawn.hpp"
#include <cstdio>
int main(int argc, char** argv) {
    SimConfig cfg = LoadConfig("sim_config.txt");
    float v = argc > 2 ? atof(argv[2]) : 0.08f;
    float M = argc > 3 ? atof(argv[3]) : 0.0f;
    cfg.wall_noise_std_m *= M; cfg.tof_noise_std_m *= M; cfg.wheel_scale_bias_std *= M; cfg.max_speed_bias_std *= M;
    cfg.emerg_on = 0;
    for (auto& name : SplitTrackList(argv[1])) {
        LoadedTrack t = LoadNamedTrack(name);
        int crash = 0, fin = 0, N = 20;
        for (int trial = 0; trial < N; ++trial) {
            std::mt19937 rng(2000 + trial);
            auto active = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
            Robot bot; bot.brain = PidBrain(cfg);
            Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading); float sh = t.spawn_heading;
            if (trial > 0) { std::mt19937 s(777 + trial * 31); RandomSpawn(t, cfg, active, s, sp, sh); }
            bot.Reset(sp, sh, cfg.tof_max_range_m); bot.SampleHardwareBias(cfg, rng);
            for (int s = 0; s < 6000; ++s) {
                // Look-ahead point on the centreline 0.12 m ahead of the body centre.
                auto q = t.guide.At(bot.pos, bot.theta);
                float he = q.heading_err, ce = q.center_err;
                float w = -2.5f * he - 12.0f * ce;
                // curvature feed-forward from the centreline tangent 0.1 m ahead
                Vec2 ahead = bot.pos + Vec2{std::cos(q.tangent), std::sin(q.tangent)} * 0.1f;
                auto q2 = t.guide.At(ahead, bot.theta);
                float kappa = StraightGuide::WrapPi(q2.tangent - q.tangent) / 0.1f;
                float vv = v; w += vv * kappa;
                // Directly command the outer loop's wheel targets (bypass the controller): set brain-free.
                bot.brain.kp = 0; // unused
                float half = 0.5f * w * cfg.track_width_m;
                // Inject via MANUAL-like override: run Step with brain disabled by using emerg off and overwrite.
                bot.v_l = vv - half; bot.v_r = vv + half;
                // emulate Step with fixed command: temporarily set kp etc so brain outputs nothing; simplest:
                // call the motion part through a copy of Step: we use speed via brain hack below
                bot.brain.oracle = true; bot.brain.oracle_l = bot.v_l; bot.brain.oracle_r = bot.v_r;
                bot.Step(active, cfg, rng, t.finish.has_finish ? &t.finish.segment : nullptr);
                if (!bot.alive) { ++crash; if (trial < 3) printf("  %s trial %d crash at s=%.2f t=%.1f\n", name.c_str(), trial, q.s, s*SIMULATION_DT); break; }
                if (bot.finished) { ++fin; break; }
            }
        }
        printf("%-22s v %.3f noise %.1fx: crash %d/%d finish %d\n", name.c_str(), v, M, crash, N, fin);
    }
}
