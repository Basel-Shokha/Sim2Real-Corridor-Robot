// scenarios.cpp - the bridge between the C++ simulator and the batched GPU simulator (gpu/sim.py).
//
// Run inside NN/ (it reads that folder's sim_config.txt / error_params.txt, exactly like evalrun):
//   scenarios OUTDIR --tracks all|train|heldout|a,b --trials N --mults 0,1 [--seed-base 2000]
// Writes
//   OUTDIR/config.json   every simulator parameter the GPU step needs, as LoadConfig() resolved it (defaults,
//                        derived values such as the ToF cone half-angle and GlitchHoldSteps included)
//   OUTDIR/scen.json     one entry per (track, noise multiplier, trial): spawn pose, finish line, this run's
//                        hardware errors (sensor angle bias, wheel scale, pack scale, motor mismatch)
//   OUTDIR/walls.bin     float32 x1 y1 x2 y2 per wall, the jittered walls of every scenario back to back
// The scenarios are generated with the SAME random streams as tools/tune/evalrun.cpp (rng 2000 + trial for the wall
// jitter and the hardware errors, 777 + trial*31 + track for the random spawn), so the GPU simulator drives exactly
// the situations the C++ benchmark drives; only the per-tick noise (ToF noise, dropout, latency jitter) differs.
#include "Robot.hpp"
#include "Track.hpp"
#include "Spawn.hpp"
#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <vector>

static SimConfig Scaled(SimConfig cfg, float M) {  // identical to evalrun.cpp / benchmark.cpp
    cfg.tof_noise_std_m *= M; cfg.tof_noise_pct_of_range *= M; cfg.tof_dropout_rate *= M;
    cfg.wheel_slip_coefficient *= M; cfg.encoder_noise_base *= M; cfg.encoder_noise_speed_coeff *= M;
    cfg.wall_noise_std_m *= M; cfg.sensor_angle_bias_std_deg *= M; cfg.wheel_scale_bias_std *= M;
    cfg.max_speed_bias_std *= M;
    return cfg;
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: scenarios OUTDIR [--tracks ..] [--trials N] [--mults 0,1] [--seed-base 2000]\n"); return 2; }
    std::string out = argv[1], set = "all", mults_s = "0,1";
    int trials = 20, seed_base = 2000;
    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--tracks" && i + 1 < argc) set = argv[++i];
        else if (a == "--trials" && i + 1 < argc) trials = std::atoi(argv[++i]);
        else if (a == "--mults" && i + 1 < argc) mults_s = argv[++i];
        else if (a == "--seed-base" && i + 1 < argc) seed_base = std::atoi(argv[++i]);
    }
    SimConfig base = LoadConfig("sim_config.txt");
    std::vector<std::string> names;
    if (set == "train") names = base.train_tracks;
    else if (set == "heldout") names = base.heldout_tracks;
    else if (set == "all") { names = base.train_tracks; names.insert(names.end(), base.heldout_tracks.begin(), base.heldout_tracks.end()); }
    else names = SplitTrackList(set);
    std::vector<LoadedTrack> tracks = LoadTrackSet(names);
    std::vector<float> mults;
    for (auto& m : SplitTrackList(mults_s)) mults.push_back(std::stof(m));
    // per-track noise cap, as evalrun
    std::map<std::string, float> cap;
    { std::ifstream cf("sim_config.txt"); std::string ln;
      while (std::getline(cf, ln)) {
          if (ln.rfind("max_noise_mult", 0) != 0) continue;
          ln = ln.substr(14); ln = ln.substr(0, ln.find('#'));
          for (auto& item : SplitTrackList(ln)) { size_t e = item.find('='); if (e != std::string::npos) cap[item.substr(0, e)] = std::stof(item.substr(e + 1)); }
      } }

    const SimConfig& c = base;
    FILE* fc = std::fopen((out + "/config.json").c_str(), "w");
    if (!fc) { std::fprintf(stderr, "cannot write %s\n", out.c_str()); return 2; }
    std::fprintf(fc, "{\n");
    auto F = [&](const char* k, double v, bool last = false) { std::fprintf(fc, "  \"%s\": %.9g%s\n", k, v, last ? "" : ","); };
    F("dt", SIMULATION_DT); F("max_steps", c.MaxSteps()); F("glitch_hold_steps", c.GlitchHoldSteps());
    F("tof_max_range_m", c.tof_max_range_m); F("tof_min_range_m", c.tof_min_range_m);
    F("tof_noise_std_m", c.tof_noise_std_m); F("tof_noise_pct_of_range", c.tof_noise_pct_of_range);
    F("tof_dropout_rate", c.tof_dropout_rate); F("tof_rays", c.tof_rays); F("tof_cone_half_angle_rad", c.tof_cone_half_angle_rad);
    F("tof_signal_model", c.tof_signal_model); F("tof_latency_s", c.tof_latency_s); F("tof_latency_jitter_s", c.tof_latency_jitter_s);
    F("tof_delay_steps", c.tof_delay_steps); F("tof_glitch_threshold_m", c.tof_glitch_threshold_m);
    for (int i = 0; i < 3; ++i) {
        char k[32];
        std::snprintf(k, sizeof k, "sensor%d_x", i); F(k, c.sensors[i].x_m);
        std::snprintf(k, sizeof k, "sensor%d_y", i); F(k, c.sensors[i].y_m);
        std::snprintf(k, sizeof k, "sensor%d_deg", i); F(k, c.sensors[i].angle_deg);
    }
    F("chassis_front", Robot::ChassisFront(c)); F("chassis_rear", Robot::ChassisRear(c)); F("chassis_width", c.chassis_width_m);
    F("wheel_offset_from_center_m", c.wheel_offset_from_center_m); F("wheel_length_m", c.wheel_length_m);
    F("wheel_width_m", c.wheel_width_m); F("track_width_m", c.track_width_m);
    F("wheel_model", c.wheel_model); F("encoder_model", c.encoder_model);
    F("wheel_radius_m", c.wheel_radius_m); F("enc_ticks_per_rev", c.enc_ticks_per_rev);
    F("wheel_kp", c.wheel_kp); F("wheel_ki", c.wheel_ki); F("wheel_kd", c.wheel_kd);
    F("wheel_ff_static", c.wheel_ff_static); F("wheel_ff_gain", c.wheel_ff_gain);
    F("pwm_limit", c.pwm_limit); F("pwm_max", c.pwm_max);
    F("motor_k_l", c.motor_k_l); F("motor_k_r", c.motor_k_r); F("motor_static_l", c.motor_static_l); F("motor_static_r", c.motor_static_r);
    F("motor_breakaway_l", c.motor_breakaway_l); F("motor_breakaway_r", c.motor_breakaway_r);
    F("motor_tau_l_s", c.motor_tau_l_s); F("motor_tau_r_s", c.motor_tau_r_s);
    F("sim_substeps", c.sim_substeps); F("wheel_pid_period_ms", c.wheel_pid_period_ms);
    F("wheel_slip_coefficient", c.wheel_slip_coefficient); F("battery_v", c.battery_v); F("motor_nominal_v", c.motor_nominal_v);
    F("speed_scale", c.speed_scale); F("max_linear_speed", c.max_linear_speed_mps);
    F("steer_smooth", c.steer_smooth); F("steer_tau_s", c.steer_tau_s); F("steer_turn_accel", c.steer_turn_accel);
    F("steer_lin_accel", c.steer_lin_accel); F("steer_max_step", c.steer_max_step);
    F("emerg_on", c.emerg_on, true);
    std::fprintf(fc, "}\n");
    std::fclose(fc);

    FILE* fw = std::fopen((out + "/walls.bin").c_str(), "wb");
    FILE* fs = std::fopen((out + "/scen.json").c_str(), "w");
    std::fprintf(fs, "{\"tracks\": [");
    for (size_t ti = 0; ti < tracks.size(); ++ti) std::fprintf(fs, "%s\"%s\"", ti ? ", " : "", tracks[ti].name.c_str());
    std::fprintf(fs, "],\n\"scenarios\": [\n");
    long woff = 0; bool first = true;
    for (int ti = 0; ti < (int)tracks.size(); ++ti)
        for (float M : mults) {
            auto it = cap.find(tracks[ti].name);
            if (it != cap.end() && M > it->second + 1e-6f) continue;
            for (int k = 0; k < trials; ++k) {
                const LoadedTrack& t = tracks[ti];
                SimConfig cfg = Scaled(base, M);
                std::mt19937 rng(seed_base + k);
                auto active = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
                Robot bot;
                Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading);
                float sh = t.spawn_heading;
                if (k > 0) { std::mt19937 srng(777 + k * 31 + ti); RandomSpawn(t, cfg, active, srng, sp, sh); }
                bot.Reset(sp, sh, cfg.tof_max_range_m);
                bot.SampleHardwareBias(cfg, rng);
                for (auto& w : active) { float v[4] = {w.p1.x, w.p1.y, w.p2.x, w.p2.y}; std::fwrite(v, 4, 4, fw); }
                const Wall& f = t.finish.segment;
                std::fprintf(fs, "%s{\"track\": %d, \"mult\": %g, \"trial\": %d, \"woff\": %ld, \"nw\": %d, \"x\": %.7g, \"y\": %.7g, \"h\": %.7g,"
                             " \"fin\": [%d, %.7g, %.7g, %.7g, %.7g], \"sab\": [%.7g, %.7g, %.7g], \"ws\": [%.7g, %.7g], \"pack\": %.7g,"
                             " \"mm\": [%.7g, %.7g], \"noise\": [%.7g, %.7g, %.7g, %.7g]}",
                             first ? "" : ",\n", ti, M, k, woff, (int)active.size(), bot.pos.x, bot.pos.y, bot.theta,
                             t.finish.has_finish ? 1 : 0, f.p1.x, f.p1.y, f.p2.x, f.p2.y,
                             bot.sensor_angle_bias_deg[0], bot.sensor_angle_bias_deg[1], bot.sensor_angle_bias_deg[2],
                             bot.wheel_scale_l, bot.wheel_scale_r, bot.pack_scale, bot.motor_mismatch[0], bot.motor_mismatch[1],
                             cfg.tof_noise_std_m, cfg.tof_noise_pct_of_range, cfg.tof_dropout_rate, cfg.wheel_slip_coefficient);
                first = false;
                woff += (long)active.size();
            }
        }
    std::fprintf(fs, "\n]}\n");
    std::fclose(fs); std::fclose(fw);
    std::printf("%d tracks, %ld walls -> %s\n", (int)tracks.size(), woff, out.c_str());
    return 0;
}
