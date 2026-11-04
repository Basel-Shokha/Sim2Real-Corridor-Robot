// wheelsim.cpp - the robot's inner loop (firmware wheel PID + DC-motor model) on its own.
//
// It uses the SAME code as the simulator (NN/MotorModel.hpp) and the firmware (wheel_pid.h), with the motor
// and PID values from NN/sim_config.txt (generated from robot_hardware.txt) and NN/error_params.txt.
//
//   wheelsim tune  [--step M/S, default 50 % of max_linear_speed_mps] [--write]
//       Finds Kp/Ki/Kd (feedforward from the motor model) minimising the firmware CAL AUTOTUNE objective
//       (fw::StepCost: rise time + overshoot > 2 % + steady-state error), and checks whether pwm_limit lets the
//       wheels reach max_linear_speed_mps. --write puts the gains into robot_hardware.txt (tag DERIVED).
//   wheelsim synth OUTDIR [--true kL kR sL sR tauL tauR]
//       Writes firmware-format telemetry logs of CAL MAXSPEED, CAL FF and CAL STEP for a known motor, to test
//       tools/fit_motor.py.
//
// Build + run from the repository root:  sh tools/wheelsim/run.sh tune
#include "SimConfig.hpp"
#include "MotorModel.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

struct NoPose { void Integrate(float, float, float, float) {} };

// Control step = the sim's (SIMULATION_DT from sim_config.txt control_period_s, set by LoadConfig).
#define DT SIMULATION_DT

// One firmware-style step test on both wheels: 0.6 s at 0, then a step to v (m/s) for 1.5 s.
// Samples are taken at every wheel-PID tick after the step (like the firmware's capture buffer).
struct StepResult { fw::StepMetrics m[2]; float cost; float tgt; };
static StepResult RunStep(const SimConfig& c, float v, float gain_l, float gain_r) {
    DriveSim d;
    NoPose np;
    float gains[2] = {gain_l, gain_r}, scale[2] = {1, 1}, ground[2];
    float zero[2] = {0, 0}, tg[2] = {v, v};
    for (int i = 0; i < (int)(0.6f / DT); ++i) d.Step(c, DT, zero, gains, scale, np, ground);
    static DriveSim::PidTrace tr[256];
    std::vector<float> t, yl, yr;
    int n = 0;
    float period = c.wheel_pid_period_ms / 1000.0f;
    for (int i = 0; i < (int)(1.5f / DT); ++i) d.Step(c, DT, tg, gains, scale, np, ground, tr, &n, 256);
    // The measurement of PID tick k is the speed over the period before it: the first one after the step
    // still sees 0. Keep the firmware's convention: sample k at time k * period.
    for (int k = 0; k < n; ++k) { t.push_back(k * period); yl.push_back(tr[k].meas[0]); yr.push_back(tr[k].meas[1]); }
    StepResult r;
    r.tgt = fw::MpsToTp(v, DriveSim::MetersPerTick(c), c.wheel_pid_period_ms / 1000.0f);  // ticks per PID period
    r.m[0] = fw::ComputeStepMetrics(t.data(), yl.data(), (int)t.size(), r.tgt);
    r.m[1] = fw::ComputeStepMetrics(t.data(), yr.data(), (int)t.size(), r.tgt);
    r.cost = fw::StepCost(r.m[0], r.tgt) + fw::StepCost(r.m[1], r.tgt);
    return r;
}

static void Report(const char* label, const SimConfig& c, float v, float g) {
    StepResult r = RunStep(c, v, g, g);
    std::printf("  %-34s Kp %.4f Ki %.5f Kd %.4f ff %.1f/%.3f | rise %.3f/%.3f s over %.1f/%.1f %% ss %.1f/%.1f (tgt %.1f) cost %.3f\n",
                label, c.wheel_kp, c.wheel_ki, c.wheel_kd, c.wheel_ff_static, c.wheel_ff_gain, r.m[0].rise, r.m[1].rise,
                r.m[0].over, r.m[1].over, r.m[0].ss, r.m[1].ss, r.tgt, r.cost);
}

static int Tune(SimConfig c, float v, bool write) {
    const float mpt = DriveSim::MetersPerTick(c);
    const float g_nom = c.battery_v / c.motor_nominal_v;
    const float g_low = 6.6f / c.motor_nominal_v;  // low-battery threshold (robot_hardware.txt battery_low_v)
    std::printf("Motor model: k %.5f/%.5f (m/s per PWM), static %.1f/%.1f, tau %.3f/%.3f s, nominal %.2f V, sim battery %.2f V\n",
                c.motor_k_l, c.motor_k_r, c.motor_static_l, c.motor_static_r, c.motor_tau_l_s, c.motor_tau_r_s, c.motor_nominal_v, c.battery_v);
    const float per_s = c.wheel_pid_period_ms / 1000.0f, r50 = per_s / 0.05f;  // PID period in units of 50 ms
    std::printf("Encoder: %.0f ticks/rev, %.3f mm/tick; step target %.2f m/s = %.2f ticks/period; PID period %.0f ms, control %.0f ms\n\n",
                c.enc_ticks_per_rev, mpt * 1000, v, fw::MpsToTp(v, mpt, per_s), c.wheel_pid_period_ms, SIMULATION_DT * 1000);

    // ---- 1. Can the wheels reach max_linear_speed_mps with this clamp?
    float vmax_req = c.max_linear_speed_mps;
    std::printf("PWM clamp check (outer controllers ask each wheel for up to %.2f m/s):\n", vmax_req);
    float worst_needed = 0;
    for (int w = 0; w < 2; ++w) {
        float k = w ? c.motor_k_r : c.motor_k_l, s = w ? c.motor_static_r : c.motor_static_l;
        float v_nom = k * std::max(0.0f, c.pwm_limit - s) * g_nom, v_low = k * std::max(0.0f, c.pwm_limit - s) * g_low;
        float need = s + vmax_req * 1.10f / (k * g_low);  // 10 % headroom for the PID, at the low-battery threshold
        worst_needed = std::max(worst_needed, need);
        std::printf("  %s wheel: at pwm_limit %.0f -> %.3f m/s at %.1f V, %.3f m/s at 6.6 V; at PWM %.0f -> %.3f m/s (6.6 V)\n",
                    w ? "right" : "left ", c.pwm_limit, v_nom, c.battery_v, v_low, c.pwm_max, k * (c.pwm_max - s) * g_low);
    }
    if (worst_needed <= c.pwm_limit) std::printf("  -> OK: pwm_limit %.0f is enough (needs %.0f incl. 10 %% headroom at 6.6 V).\n\n", c.pwm_limit, worst_needed);
    else if (worst_needed <= c.pwm_max)
        std::printf("  -> NOT ENOUGH: the wheels cannot reach %.2f m/s at pwm_limit %.0f. Recommend pwm_limit %.0f "
                    "(10 %% headroom at 6.6 V), or lower max_linear_speed_mps / speed_scale.\n\n", vmax_req, c.pwm_limit, std::ceil(worst_needed));
    else std::printf("  -> NOT REACHABLE even at PWM %.0f: lower max_linear_speed_mps (retrain) or use speed_scale < 1.\n\n", c.pwm_max);

    // ---- 2. Feedforward from the model (what CAL FF would measure): pwm = static + v / k
    SimConfig t = c;
    float k_mean = 0.5f * (c.motor_k_l + c.motor_k_r) * g_nom;
    t.wheel_ff_static = std::max(c.motor_static_l, c.motor_static_r);
    t.wheel_ff_gain = mpt / (per_s * k_mean);  // PWM per tick/period
    if (worst_needed > c.pwm_limit) t.pwm_limit = std::min(c.pwm_max, std::ceil(worst_needed));

    std::printf("Step test %.2f m/s, objective = firmware CAL AUTOTUNE (fw::StepCost):\n", v);
    Report("current gains (robot_hardware.txt)", c, v, g_nom);
    Report("current gains, battery at 6.6 V", c, v, g_low);

    // ---- 3. Search Kp, Ki, Kd: coarse log grid, then coordinate refinement.
    // The firmware objective (fw::StepCost per wheel) averaged over conditions the real robot will see: nominal
    // battery, the 6.6 V low-battery threshold, and +-10 % motor mismatch. On a single nominal step the optimum is
    // pure feedforward (it matches the model exactly), which then misses the target on a flat battery.
    auto eval = [&](float kp, float ki, float kd) {
        SimConfig q = t; q.wheel_kp = kp; q.wheel_ki = ki; q.wheel_kd = kd;
        return (RunStep(q, v, g_nom, g_nom).cost + RunStep(q, v, g_low, g_low).cost + RunStep(q, v, 0.9f * g_nom, 1.1f * g_nom).cost) / 3.0f;
    };
    float best[3] = {c.wheel_kp, c.wheel_ki, c.wheel_kd}, bc = 1e9;
    // The grid is written in Tom's 50 ms units and converted to this period (wheel_pid.h ConvertGains):
    // Kp / r, Ki unchanged, Kd / r^2.
    std::vector<float> KP, KI = {0}, KD = {0};
    for (int i = 0; i < 16; ++i) KP.push_back(0.03f * std::pow(10.0f, i * 2.5f / 15) / r50);       // 0.03 .. 9.5
    for (int i = 0; i < 6; ++i) KI.push_back(0.001f * std::pow(10.0f, i * 2.7f / 5));        // 0.001 .. 0.5
    for (int i = 0; i < 6; ++i) KD.push_back(0.005f * std::pow(10.0f, i * 2.6f / 5) / (r50 * r50));        // 0.005 .. 2
    for (float kp : KP) for (float ki : KI) for (float kd : KD) {
        float cst = eval(kp, ki, kd);
        if (cst < bc) { bc = cst; best[0] = kp; best[1] = ki; best[2] = kd; }
    }
    for (int round = 0; round < 6; ++round)
        for (int j = 0; j < 3; ++j)
            for (float m : {0.7f, 0.85f, 1.15f, 1.4f}) {
                float cand[3] = {best[0], best[1], best[2]}; cand[j] *= m;
                float cst = eval(cand[0], cand[1], cand[2]);
                if (cst < bc) { bc = cst; std::memcpy(best, cand, sizeof best); }
            }
    t.wheel_kp = best[0]; t.wheel_ki = best[1]; t.wheel_kd = best[2];
    Report("tuned (model feedforward)", t, v, g_nom);
    Report("tuned, battery at 6.6 V", t, v, g_low);
    { StepResult r = RunStep(t, v, 0.9f * g_nom, 1.1f * g_nom);
      std::printf("  %-34s rise %.3f/%.3f s over %.1f/%.1f %% ss %.1f/%.1f\n", "tuned, motors -10 %/+10 %", r.m[0].rise, r.m[1].rise,
                  r.m[0].over, r.m[1].over, r.m[0].ss, r.m[1].ss); }
    { SimConfig q = t; Report("tuned, step 0.10 m/s", q, 0.10f, g_nom); Report("tuned, step 0.40 m/s", q, 0.40f, g_nom); }
    std::printf("\nRecommended: wheel_kp %.4g wheel_ki %.4g wheel_kd %.4g wheel_ff_static %.4g wheel_ff_gain %.4g pwm_limit %.0f\n",
                t.wheel_kp, t.wheel_ki, t.wheel_kd, t.wheel_ff_static, t.wheel_ff_gain, t.pwm_limit);
    std::printf("(only as good as the motor model: check the motor_* tags in robot_hardware.txt)\n");
    if (write) {
        std::string cmd = "python3 ../tools/fit_motor.py --set wheel_kp=" + std::to_string(t.wheel_kp) + " wheel_ki=" + std::to_string(t.wheel_ki) +
                          " wheel_kd=" + std::to_string(t.wheel_kd) + " wheel_ff_static=" + std::to_string(t.wheel_ff_static) +
                          " wheel_ff_gain=" + std::to_string(t.wheel_ff_gain) + " pwm_limit=" + std::to_string((int)t.pwm_limit) +
                          " --tag DERIVED --note 'tools/wheelsim tune from the motor model'";
        return std::system(cmd.c_str());
    }
    return 0;
}

// ------------------------------------------------------------------------------------------- synth
static void WriteHeader(FILE* f) {
    std::fprintf(f, "t_ms,tick,mode,state,run,tof_r_mm,tof_f_mm,tof_l_mm,st_r,st_f,st_l,filt_r_mm,filt_f_mm,filt_l_mm,fresh,"
                    "ticks_l,ticks_r,vel_l,vel_r,cmd_l,cmd_r,pwm_l,pwm_r,bat,odo_x,odo_y,odo_th,"
                    "c0,c1,c2,c3,c4,c5,c6,c7,c8,c9,c10,c11,c12,c13,c14,c15,compute_us,period_us\n");
}
// Runs a firmware-like calibration sequence. Each row: the encoder speed over the last tick and the PWM that
// was applied during it (the pairing the firmware's telemetry has).
template <class F>
static void Synth(const SimConfig& c, const char* path, int ticks, F setup) {
    FILE* f = std::fopen(path, "w");
    WriteHeader(f);
    DriveSim d; NoPose np;
    float gain[2] = {c.battery_v / c.motor_nominal_v, c.battery_v / c.motor_nominal_v}, scale[2] = {1, 1}, ground[2];
    float mpt = DriveSim::MetersPerTick(c);
    for (int n = 0; n < ticks; ++n) {
        float tg[2] = {0, 0};
        setup(n, d, tg);
        long long a0 = d.Ticks(0, c), a1 = d.Ticks(1, c);
        d.Step(c, DT, tg, gain, scale, np, ground);
        long long b0 = d.Ticks(0, c), b1 = d.Ticks(1, c);
        std::fprintf(f, "%d,%d,CAL,0,1,0,0,0,0,0,0,0,0,0,0,%lld,%lld,%.4f,%.4f,%.4f,%.4f,%d,%d,%.2f,0,0,0", (int)std::lround(n * DT * 1000), n, b0, b1,
                     (b0 - a0) * mpt / DT, (b1 - a1) * mpt / DT, tg[0], tg[1], d.pwm[0], d.pwm[1], c.battery_v);
        for (int i = 0; i < 16; ++i) std::fprintf(f, ",0");
        std::fprintf(f, ",800,50000\n");
    }
    std::fclose(f);
    std::printf("wrote %s\n", path);
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: wheelsim tune [--step v] [--write] | synth OUTDIR [--true kL kR sL sR tauL tauR]\n"); return 2; }
    SimConfig c = LoadConfig("sim_config.txt");
    std::string cmd = argv[1];
    if (cmd == "tune") {
        float v = 0.5f * c.max_linear_speed_mps; bool write = false;  // same default as the firmware cal_step
        for (int i = 2; i < argc; ++i) {
            if (!std::strcmp(argv[i], "--step") && i + 1 < argc) v = std::atof(argv[++i]);
            else if (!std::strcmp(argv[i], "--write")) write = true;
        }
        return Tune(c, v, write);
    }
    if (cmd == "synth" && argc >= 3) {
        std::string out = argv[2];
        for (int i = 3; i < argc; ++i)
            if (!std::strcmp(argv[i], "--true") && i + 6 < argc) {
                c.motor_k_l = std::atof(argv[++i]); c.motor_k_r = std::atof(argv[++i]);
                c.motor_static_l = std::atof(argv[++i]); c.motor_static_r = std::atof(argv[++i]);
                c.motor_tau_l_s = std::atof(argv[++i]); c.motor_tau_r_s = std::atof(argv[++i]);
            }
        std::printf("true motor: k %.5f/%.5f static %.1f/%.1f tau %.3f/%.3f\n", c.motor_k_l, c.motor_k_r, c.motor_static_l,
                    c.motor_static_r, c.motor_tau_l_s, c.motor_tau_r_s);
        // CAL MAXSPEED: PWM 255 for 1 s, then stop (0.5 s of coast-down is logged too).
        auto T = [&](float s) { return (int)std::lround(s / DT); };  // seconds -> control ticks
        Synth(c, (out + "/cal_maxspeed.csv").c_str(), T(1.5f), [&](int n, DriveSim& d, float*) {
            d.raw_mode = true; d.raw_pwm[0] = d.raw_pwm[1] = n < T(1.0f) ? (int)c.pwm_max : 0; });
        // CAL FF: PWM 0, 5, 10 ... pwm_limit, 300 ms each, then stop.
        int steps = (int)(c.pwm_limit / 5) + 1;
        const int per_step = T(0.3f);
        Synth(c, (out + "/cal_ff.csv").c_str(), steps * per_step + T(0.5f), [&](int n, DriveSim& d, float*) {
            d.raw_mode = true; int p = (n / per_step) * 5; d.raw_pwm[0] = d.raw_pwm[1] = (n / per_step < steps) ? p : 0; });
        // CAL STEP: wheel PID, 0.6 s at 0, then 0.20 m/s for 1.5 s, then 0.
        Synth(c, (out + "/cal_step.csv").c_str(), T(2.5f), [&](int n, DriveSim& d, float* tg) {
            d.raw_mode = false; tg[0] = tg[1] = (n >= T(0.6f) && n < T(2.1f)) ? 0.20f : 0.0f; });
        return 0;
    }
    std::fprintf(stderr, "unknown command\n");
    return 2;
}
