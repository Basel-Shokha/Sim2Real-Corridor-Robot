// equiv_test.cpp - sim vs firmware equivalence test.
//
// Runs simulator episodes (noise on, encoder_model 1, so the logic sees realistic inputs), records every
// tick's inputs as the robot would have them (raw ToF readings after the sensor model, encoder speeds) and
// the simulator's wheel commands, then feeds the SAME inputs to the firmware's fw::RobotLogic
// (firmware/shared_with_simulator/controllers.h) and compares the outputs tick by tick.
//
// Built once per controller folder (see run_equiv.sh); run from inside that folder so it loads that
// folder's config and trained model:
//   cd NN      && g++ -std=c++17 -O2 -DCTRL_NN      -I. -I../firmware/shared_with_simulator ../tools/equiv/equiv_test.cpp -o equiv && ./equiv
//   cd PID     && g++ -std=c++17 -O2 -DCTRL_PID     ...
//   cd LineFit && g++ -std=c++17 -O2 -DCTRL_LINEFIT ...
// Optional: --dump FILE writes the recorded inputs/outputs as CSV (the "recorded inputs" for replaying
// on the robot with the firmware's EQTEST command is a future extension; the CSV documents them).
#include "Robot.hpp"
#include "Track.hpp"
#include "controllers.h"
#include "wheel_pid.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>

#if defined(CTRL_NN)
static const char* MODEL = "best_robot_model.txt";
static const fw::Mode MODE = fw::Mode::NN;
#elif defined(CTRL_PID)
static const char* MODEL = "best_pid_model.txt";
static const fw::Mode MODE = fw::Mode::PID;
#elif defined(CTRL_LINEFIT)
static const char* MODEL = "best_linefit_model.txt";
static const fw::Mode MODE = fw::Mode::LINEFIT;
#elif defined(CTRL_NNLF)  // NN-LineFit: build in NNMap/ with -DNNLF=1 (the model file holds "topology nnlf")
static const char* MODEL = "best_nnmap_model.txt";
static const fw::Mode MODE = fw::Mode::NNLINEFIT;
#elif defined(CTRL_NNMAP)
static const char* MODEL = "best_nnmap_model.txt";
static const fw::Mode MODE = fw::Mode::NNMAP;
#else
#error define CTRL_NN, CTRL_PID, CTRL_LINEFIT, CTRL_NNLF or CTRL_NNMAP
#endif

struct TickRec { float raw[3], enc_l, enc_r, v_l, v_r; int state; };

int main(int argc, char** argv) {
    const char* dump = nullptr;
    bool time_ticks = false; std::vector<float> tick_us;
    // --replay RUNLOG.csv OUT.csv: feed a real run's logged inputs (firmware run log, LOG GET) to the logic configured
    // from THIS folder's sim files and write what the simulation would have commanded (tools/analyze_run.py).
    const char* replay_in = nullptr; const char* replay_out = nullptr;
    float lf_window_m = -1.0f; bool lf_fallback = false;  // LineFit variants to exercise (--lf-window-m X, --lf-fallback)
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--dump") && i + 1 < argc) dump = argv[i + 1];
        else if (!strcmp(argv[i], "--lf-window-m") && i + 1 < argc) lf_window_m = (float)atof(argv[i + 1]);
        else if (!strcmp(argv[i], "--lf-fallback")) lf_fallback = true;
        else if (!strcmp(argv[i], "--time")) time_ticks = true;  // host time of each firmware tick (fw::RobotLogic::Step)
        else if (!strcmp(argv[i], "--replay") && i + 2 < argc) { replay_in = argv[i + 1]; replay_out = argv[i + 2]; }
    }

    SimConfig cfg0 = LoadConfig("sim_config.txt");
    cfg0.encoder_model = 1;  // the firmware measures everything from the encoders
    int total_fail = 0;
    // Pass 0: wheel_model simple. Pass 1: wheel_model pid, which also checks every wheel-PID tick (the
    // simulator's inner loop) against a fresh firmware fw::WheelPid fed the same targets and measurements.
    for (int pass = 0; pass < 2; ++pass) {
    SimConfig cfg = cfg0;
    cfg.wheel_model = pass;
    auto tracks = LoadTrackSet(cfg.train_tracks);

    Robot proto;
    proto.brain = decltype(proto.brain)(cfg);
    if (!proto.brain.Load(MODEL)) { std::fprintf(stderr, "cannot load %s\n", MODEL); return 2; }
#if defined(CTRL_LINEFIT)
    if (lf_window_m > 0) proto.brain.window_m = lf_window_m;
    if (lf_fallback) proto.brain.fallback_enabled = true;
#else
    (void)lf_window_m; (void)lf_fallback;
#endif

    // ---- Firmware side, configured from the same files ----
    fw::Mount m[3];
    for (int i = 0; i < 3; ++i) m[i] = {cfg.sensors[i].x_m, cfg.sensors[i].y_m, cfg.sensors[i].angle_deg};
    static fw::NnCtrl nn; static fw::PidCtrl pid; static fw::LineFitCtrl lf; static fw::MapCtrl nnm;
#ifdef FW_HAS_NNLF
    static fw::NnLfCtrl nnlf;
#endif
#if defined(CTRL_NN)
    {
        const auto& b = proto.brain;
        for (int i = 0; i < 5; ++i) for (int j = 0; j < 8; ++j) nn.w1[i][j] = b.w1[i][j];
        for (int j = 0; j < 8; ++j) nn.b1[j] = b.b1[j];
        for (int i = 0; i < 8; ++i) for (int j = 0; j < 2; ++j) nn.w2[i][j] = b.w2[i][j];
        for (int j = 0; j < 2; ++j) nn.b2[j] = b.b2[j];
        nn.max_speed = b.hw.max_linear_speed; nn.input_range = b.hw.input_range_m;
    }
#elif defined(CTRL_PID)
    {
        const auto& b = proto.brain;
        pid.max_speed = b.hw.max_linear_speed; pid.kp = b.kp; pid.ki = b.ki; pid.kd = b.kd;
        pid.base_speed_frac = b.base_speed_frac; pid.error_clip_m = b.error_clip_m;
        pid.integral_limit = b.integral_limit; pid.d_filter_alpha = b.d_filter_alpha;
        pid.slowdown_frac = b.slowdown_frac; pid.SetMounts(m);
#ifdef FW_CONSTSPEED  // firmware/loaded_on_robot (run_equiv_run25_constspeed.sh)
        pid.const_speed = b.const_speed; pid.speed_frac = b.cs_frac; pid.v_min = b.cs_vmin;
#endif
#ifdef FW_HAS_BLIND_START  // gap-aware option (model gap_aware)
        pid.gap.on = b.gap.on; pid.gap.width_m = b.gap.width_m; pid.gap.margin_m = b.gap.margin_m; pid.gap_slow = false;
        pid.SetMounts(m);
#endif
    }
#elif defined(CTRL_NNLF)
    {
        // Firmware values exactly as loaded_on_robot.ino applyParams() sets them for MODE NN-LineFit: the LineFit
        // shaping (lf_*), the model's window, TLS fits, no Hough; the NN-map output mapping.
        const auto& b = proto.brain;
        const auto& L = b.lf;
        lf.SetMounts(m);
        lf.track_width = L.hw.track_width; lf.max_point_range_m = L.max_point_range_m;
        lf.min_fit_spread_m = L.min_fit_spread_m; lf.outlier_m = L.outlier_m; lf.max_parallel_deg = L.max_parallel_deg;
        lf.max_fit_rms_m = L.max_fit_rms_m; lf.cone_half_rad = L.cone_half_rad; lf.cone_from_start = L.cone_from_start;
        lf.window_s = L.window_s; lf.window_m = L.window_m; lf.fit_method = L.fit_method; lf.use_hough = false;
#ifdef FW_HAS_BLIND_START  // start rule: LineFit's fallback PID (gains lf_fb_*, as applyParams g_lf.fb_pid)
        lf.fb_pid.max_speed = L.hw.max_linear_speed; lf.fb_pid.kp = L.fb_kp; lf.fb_pid.ki = L.fb_ki; lf.fb_pid.kd = L.fb_kd;
        lf.fb_pid.base_speed_frac = L.fb_base; lf.fb_pid.error_clip_m = L.fb_clip; lf.fb_pid.integral_limit = L.fb_ilim;
        lf.fb_pid.d_filter_alpha = L.fb_alpha; lf.fb_pid.slowdown_frac = L.fb_slow; lf.fb_pid.v_min = L.cs_vmin;
        lf.fb_pid.gap.on = L.bs.on; lf.fb_pid.gap.width_m = L.bs.width_m; lf.fb_pid.gap.margin_m = L.bs.margin_m;
        lf.fb_pid.gap.speed_frac = L.bs.speed_frac; lf.fb_pid.gap_slow = true; lf.fb_pid.SetMounts(m);
#endif
        nnlf.lf = &lf;
        nnlf.P.top_speed = cfg.max_linear_speed_mps; nnlf.P.track_w = cfg.track_width_m;
        nnlf.P.omega_max = 2.0f * cfg.max_linear_speed_mps / cfg.track_width_m;
        nnlf.SetFlat(b.Flat());
    }
#elif defined(CTRL_NNMAP)
    {
        // Firmware values exactly as robot_fw.ino applyParams() sets them (model_vmax, track_w, mounts, NNMAP_MAP).
        const auto& b = proto.brain;
        nnm.P.top_speed = cfg.max_linear_speed_mps; nnm.P.track_w = cfg.track_width_m;
        nnm.P.omega_max = 2.0f * cfg.max_linear_speed_mps / cfg.track_width_m;
        for (int i = 0; i < 3; ++i) { nnm.P.sx[i] = m[i].x_m; nnm.P.sy[i] = m[i].y_m; nnm.P.sa[i] = m[i].angle_deg * fw::PI_F / 180.0f; }
        nnm.P.map_range_m = b.P.map_range_m; nnm.P.norm_m = b.P.norm_m; nnm.P.step_m = b.P.step_m; nnm.P.step_rad = b.P.step_rad;
        nnm.SetFlat(b.Flat());
    }
#else
    {
        const auto& b = proto.brain;
        lf.SetMounts(m);
        lf.k_heading = b.k_heading; lf.k_center = b.k_center; lf.window_s = b.window_s;
        lf.max_speed = b.hw.max_linear_speed; lf.track_width = b.hw.track_width;
        lf.base_speed_frac = b.base_speed_frac; lf.max_point_range_m = b.max_point_range_m;
        lf.max_aim_offset_rad = b.max_aim_offset_rad; lf.min_fit_spread_m = b.min_fit_spread_m;
        lf.outlier_m = b.outlier_m; lf.acquire_turn_speed = b.acquire_turn_speed;
        lf.max_parallel_deg = b.max_parallel_deg; lf.max_fit_rms_m = b.max_fit_rms_m; lf.cone_half_rad = b.cone_half_rad;
        lf.brake_frac = b.brake_frac; lf.brake_margin_m = b.brake_margin_m;
        lf.front_slow_m = b.front_slow_m; lf.front_stop_m = b.front_stop_m;
        lf.window_m = b.window_m; lf.fallback_enabled = b.fallback_enabled;
        lf.fb_q_low = b.fb_q_low; lf.fb_q_high = b.fb_q_high;
        lf.fb_pid.max_speed = b.hw.max_linear_speed; lf.fb_pid.kp = b.fb_kp; lf.fb_pid.ki = b.fb_ki; lf.fb_pid.kd = b.fb_kd;
        lf.fb_pid.base_speed_frac = b.fb_base; lf.fb_pid.error_clip_m = b.fb_clip; lf.fb_pid.integral_limit = b.fb_ilim;
        lf.fb_pid.d_filter_alpha = b.fb_alpha; lf.fb_pid.slowdown_frac = b.fb_slow; lf.fb_pid.SetMounts(m);
#ifdef FW_CONSTSPEED
        lf.const_speed = lf.fb_pid.const_speed = b.const_speed; lf.speed_frac = lf.fb_pid.speed_frac = b.cs_frac;
        lf.v_min = lf.fb_pid.v_min = b.cs_vmin; lf.cone_from_start = b.cone_from_start;
#if defined(FW_HAS_NNLF) && !defined(LF_HOUGH)
        lf.fit_method = b.fit_method; lf.ransac_thr_m = b.ransac_thr_m; lf.ransac_lines = b.ransac_lines;  // LF-RANSAC
#endif
#ifdef LF_HOUGH  // LineFitHough folder: the firmware's MODE LFH wall finder
        lf.use_hough = true; lf.hough_band_m = b.hough_band_m; lf.hough_search_deg = b.hough_search_deg;
#endif
#ifdef FW_HAS_BLIND_START  // start rule (model blind_start) in the fallback PID
        lf.fb_pid.gap.on = b.bs.on; lf.fb_pid.gap.width_m = b.bs.width_m; lf.fb_pid.gap.margin_m = b.bs.margin_m;
        lf.fb_pid.gap.speed_frac = b.bs.speed_frac; lf.fb_pid.gap_slow = true; lf.fb_pid.SetMounts(m);
#endif
#endif
    }
#endif
    fw::RobotLogic logic;
    logic.nn = &nn; logic.pid = &pid; logic.lf = &lf; logic.nnm = &nnm;
#ifdef FW_HAS_NNLF
    logic.nnlf = &nnlf;
#endif
    logic.p.dt = SIMULATION_DT;
    logic.p.tof_max_range = cfg.tof_max_range_m;
    logic.p.tof_min_range = cfg.tof_min_range_m;
    logic.p.glitch_threshold_m = cfg.tof_glitch_threshold_m;
    logic.p.glitch_max_hold_s = cfg.GlitchHoldSteps() * SIMULATION_DT;
    logic.p.emerg.enabled = cfg.emerg_on; logic.p.emerg.front_m = cfg.emerg_front_m; logic.p.emerg.side_m = cfg.emerg_side_m;
    logic.p.emerg.stop_s = cfg.emerg_stop_s; logic.p.emerg.back_speed = cfg.emerg_back_speed;
    logic.p.emerg.turn_frac = cfg.emerg_turn_frac; logic.p.emerg.back_m = cfg.emerg_back_m;
    logic.p.emerg.turn_max_rad = cfg.emerg_turn_max_rad; logic.p.emerg.max_s = cfg.emerg_max_s;
    logic.p.emerg.track_w = proto.brain.hw.track_width;
    logic.p.steer.enabled = cfg.steer_smooth; logic.p.steer.turn_tau_s = cfg.steer_tau_s;
    logic.p.steer.turn_accel = cfg.steer_turn_accel; logic.p.steer.lin_accel = cfg.steer_lin_accel;
    logic.p.steer.max_step = cfg.steer_max_step;

    if (replay_in) {
        FILE* fi = std::fopen(replay_in, "r");
        FILE* fo = std::fopen(replay_out, "w");
        if (!fi || !fo) { std::fprintf(stderr, "cannot open %s / %s\n", replay_in, replay_out); return 2; }
        char line[4096];
        std::vector<std::string> hdr;
        auto split = [](const char* l) { std::vector<std::string> v; std::string c; for (const char* q = l; *q && *q != '\n' && *q != '\r'; ++q) { if (*q == ',') { v.push_back(c); c.clear(); } else c += *q; } v.push_back(c); return v; };
        if (!std::fgets(line, sizeof line, fi)) return 2;
        hdr = split(line);
        auto col = [&](const char* n) { for (size_t i = 0; i < hdr.size(); ++i) if (hdr[i] == n) return (int)i; return -1; };
        int ci[9] = {col("in_r_m"), col("in_f_m"), col("in_l_m"), col("enc_l_in"), col("enc_r_in"), col("dt_s"), col("out_l"), col("out_r"), col("state")};
        int crun = col("run"), cmode = col("mode");
        for (int k = 0; k < 9; ++k) if (ci[k] < 0) { std::fprintf(stderr, "%s: not a firmware run log (missing columns)\n", replay_in); return 2; }
        std::fprintf(fo, "run,i,sim_l,sim_r,sim_state,robot_l,robot_r,robot_state,match\n");
        long n = 0, bad = 0, skipped = 0; int last_run = -1; long i_run = 0; double maxd = 0;
        while (std::fgets(line, sizeof line, fi)) {
            auto v = split(line);
            if ((int)v.size() < (int)hdr.size()) continue;
            if (cmode >= 0 && std::atoi(v[cmode].c_str()) != (int)MODE) { ++skipped; continue; }  // other controller
            int run = crun >= 0 ? std::atoi(v[crun].c_str()) : 0;
            if (run != last_run) { logic.mode = MODE; logic.Reset(); last_run = run; i_run = 0; }
            float raw[3] = {std::strtof(v[ci[0]].c_str(), nullptr), std::strtof(v[ci[1]].c_str(), nullptr), std::strtof(v[ci[2]].c_str(), nullptr)};
            logic.Step(raw, std::strtof(v[ci[3]].c_str(), nullptr), std::strtof(v[ci[4]].c_str(), nullptr), std::strtof(v[ci[5]].c_str(), nullptr));
            float rl = std::strtof(v[ci[6]].c_str(), nullptr), rr = std::strtof(v[ci[7]].c_str(), nullptr);
            int rs = std::atoi(v[ci[8]].c_str());
            double d = std::max(std::abs((double)logic.v_l - rl), std::abs((double)logic.v_r - rr));
            bool ok = d < 1e-6 && rs == (int)logic.state;
            maxd = std::max(maxd, d); bad += !ok; ++n;
            std::fprintf(fo, "%d,%ld,%.9g,%.9g,%d,%.9g,%.9g,%d,%d\n", run, i_run++, logic.v_l, logic.v_r, (int)logic.state, rl, rr, rs, ok);
        }
        std::fclose(fi); std::fclose(fo);
        std::printf("REPLAY %s: %ld ticks, %ld differ from the sim decision (max |dv| %.3g m/s), %ld rows of another mode skipped\n",
                    MODEL, n, bad, maxd, skipped);
        return 0;
    }

    // Firmware wheel PID, configured from the same values the firmware gets from robot_hardware.txt.
    fw::WheelPidGains wg;
    wg.kp = cfg.wheel_kp; wg.ki = cfg.wheel_ki; wg.kd = cfg.wheel_kd; wg.ff_static = cfg.wheel_ff_static;
    wg.ff_gain = cfg.wheel_ff_gain; wg.pwm_limit = cfg.pwm_limit; wg.pwm_max = cfg.pwm_max;
    float mpt = fw::MetersPerTick(2.0f * cfg.wheel_radius_m, cfg.enc_ticks_per_rev, 1.0f);  // firmware mPerTick
    const float pid_period_s = cfg.wheel_pid_period_ms / 1000.0f;
    long pid_ticks = 0, pid_mismatch = 0;
    static DriveSim::PidTrace tr[64];  // PID ticks per control step: control period / PID period
    FILE* df = dump ? std::fopen(dump, "w") : nullptr;
    if (df) std::fprintf(df, "track,episode,tick,raw_r,raw_f,raw_l,enc_l,enc_r,sim_vl,sim_vr,fw_vl,fw_vr,sim_state,fw_state\n");

    long ticks = 0, mismatches = 0; double max_err = 0.0; int episodes = 0, scans = 0;
    for (const auto& t : tracks) {
        for (int ep = 0; ep < 5; ++ep) {
            std::mt19937 rng(9000 + ep);
            auto walls = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
            Robot bot = proto;
            bot.Reset(Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading), t.spawn_heading, cfg.tof_max_range_m);
            bot.SampleHardwareBias(cfg, rng);
            logic.mode = MODE;
            logic.Reset();
            fw::WheelPid fwpid[2];
            float fw_target[2] = {0, 0};  // targets the firmware would send to its wheel task (previous tick)
            bot.pid_trace = tr; bot.pid_trace_max = 64;
            ++episodes;
            const Wall* fin = t.finish.has_finish ? &t.finish.segment : nullptr;
            for (int s = 0; s < (int)(30.0f / SIMULATION_DT); ++s) {  // 30 s per episode
                bot.pid_trace_n = 0;
                bot.Step(walls, cfg, rng, fin);
                // Wheel-PID ticks inside this Step ran on the targets chosen in this Step (the sim sets
                // v_l/v_r, then runs the inner loop): compare after the outer logic below.
                if (!bot.alive) break;  // the sim returns before the controller on a crash tick
                auto t0 = std::chrono::steady_clock::now();
                logic.Step(bot.raw_dists, bot.enc_l, bot.enc_r, SIMULATION_DT);
                if (time_ticks) tick_us.push_back(std::chrono::duration<float, std::micro>(std::chrono::steady_clock::now() - t0).count());
                if (cfg.wheel_model == 1) {
                    fw_target[0] = fw::MpsToTp(logic.v_l, mpt, pid_period_s);
                    fw_target[1] = fw::MpsToTp(logic.v_r, mpt, pid_period_s);
                    for (int k = 0; k < bot.pid_trace_n; ++k) {
                        for (int w = 0; w < 2; ++w) {
                            int pwm = fwpid[w].Step(wg, true, fw_target[w], tr[k].meas[w]);
                            ++pid_ticks;
                            if (pwm != tr[k].pwm[w] || fw_target[w] != tr[k].target[w]) {
                                if (pid_mismatch < 5) std::printf("PID MISMATCH %s ep%d tick%d wheel%d: sim pwm %d tgt %.4f, fw pwm %d tgt %.4f\n",
                                    t.name.c_str(), ep, s, w, tr[k].pwm[w], tr[k].target[w], pwm, fw_target[w]);
                                ++pid_mismatch;
                            }
                        }
                    }
                }
                double e = std::max(std::abs((double)logic.v_l - bot.v_l), std::abs((double)logic.v_r - bot.v_r));
                bool st_ok = (int)logic.state == (int)bot.state;
                if (e > max_err) max_err = e;
                if (e > 1e-6 || !st_ok) {
                    if (mismatches < 5)
                        std::printf("MISMATCH %s ep%d tick%d sim(%.6f,%.6f,st%d) fw(%.6f,%.6f,st%d)\n", t.name.c_str(), ep, s,
                                    bot.v_l, bot.v_r, (int)bot.state, logic.v_l, logic.v_r, (int)logic.state);
                    ++mismatches;
                }
                if (df) std::fprintf(df, "%s,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d\n", t.name.c_str(), ep, s,
                                     bot.raw_dists[0], bot.raw_dists[1], bot.raw_dists[2], bot.enc_l, bot.enc_r,
                                     bot.v_l, bot.v_r, logic.v_l, logic.v_r, (int)bot.state, (int)logic.state);
                ++ticks;
                if (bot.finished) break;
            }
            if (bot.performed_scan) ++scans;
        }
    }
    if (df) std::fclose(df);
    std::printf("[wheel_model %s] ", cfg.wheel_model ? "pid" : "simple");
    if (cfg.wheel_model) std::printf("wheel PID: %ld PID outputs compared, %ld mismatches. ", pid_ticks, pid_mismatch);
    std::printf("%s: %d episodes (%d with an emergency manoeuvre), %ld ticks, %ld mismatching ticks, max |dv| = %.3g m/s -> %s\n",
                MODEL, episodes, scans, ticks, mismatches, max_err, (mismatches == 0 && pid_mismatch == 0) ? "PASS" : "FAIL");
    total_fail += (mismatches != 0) + (pid_mismatch != 0);
    if (time_ticks && !tick_us.empty()) {
        std::sort(tick_us.begin(), tick_us.end());
        std::printf("host time per firmware tick: median %.2f us, p99 %.2f us, max %.2f us (%zu ticks)\n", tick_us[tick_us.size() / 2],
                    tick_us[tick_us.size() * 99 / 100], tick_us.back(), tick_us.size());
        tick_us.clear();
    }
    }  // pass
    return total_fail == 0 ? 0 : 1;
}
