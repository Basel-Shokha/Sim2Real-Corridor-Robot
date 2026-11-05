// imitate.cpp - warm start for the NN: teach the 5-8-2 network to copy the trained PID controller.
//
// Why: the GA (NN/train.cpp) mutates one champion. Started from RANDOM weights in a 20-30 cm corridor with smoothed
// steering, almost no network earns reward, so the GA has nothing to climb (Nov 2026: 72-76 % crashes, no steering).
// A network that already drives like the PID (1 % crashes) gives the GA something to improve on.
//
// Two builds of this one file:
//   PID folder  (-DIMITATE_COLLECT): the PID drives every training track (noise, random start poses); every
//               navigating tick writes "in0..in4,t_l,t_r" = the NN's inputs and the PID's command / max speed.
//   NN folder   (-DIMITATE_FIT):     fits the network to that data (Adam on mean squared error of the tanh outputs),
//               then DAgger rounds: the NETWORK drives, a firmware copy of the PID (fw::PidCtrl, the same law) labels
//               each tick, the data is aggregated and the network refitted, so it also learns to recover from the
//               states it gets itself into. Writes a normal model file (NeuralBrain::Save format).
//
//   cd PID && g++ -O2 -std=c++17 -fopenmp -DIMITATE_COLLECT -I. -I../firmware/robot_fw ../tools/imitate/imitate.cpp -o collect
//   ./collect data.csv [episodes_per_track]
//   cd NN  && g++ -O2 -std=c++17 -fopenmp -DIMITATE_FIT -I. -I../firmware/robot_fw ../tools/imitate/imitate.cpp -o fit
//   ./fit data.csv out_model.txt [dagger_rounds]
// tools/train.py NN --imitate runs both and then the GA from the result.
#include "Robot.hpp"
#include "Track.hpp"
#include "Spawn.hpp"
#include "controllers.h"
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

struct Sample { float in[5]; float t[2]; };

// The NN's input vector for these readings / encoder speeds (= NN/Robot.hpp NAVIGATING).
static void NnInputs(const float d[3], float enc_l, float enc_r, float range, float vmax, float in[5]) {
    in[0] = d[0] / range; in[1] = d[1] / range; in[2] = d[2] / range;
    in[3] = (enc_l / vmax + 1.0f) * 0.5f; in[4] = (enc_r / vmax + 1.0f) * 0.5f;
}

static std::map<std::string, float> ReadKV(const std::string& path) {
    std::map<std::string, float> m;
    std::ifstream f(path);
    std::string line;
    while (std::getline(f, line)) {
        std::stringstream ss(line.substr(0, line.find('#')));
        std::string k; float v;
        if (ss >> k >> v) m[k] = v;
    }
    return m;
}

static SimConfig Scaled(SimConfig cfg, float M) {  // same noise scaling as evalrun / benchmark
    cfg.tof_noise_std_m *= M; cfg.tof_noise_pct_of_range *= M; cfg.tof_dropout_rate *= M;
    cfg.wheel_slip_coefficient *= M; cfg.encoder_noise_base *= M; cfg.encoder_noise_speed_coeff *= M;
    cfg.wall_noise_std_m *= M; cfg.sensor_angle_bias_std_deg *= M; cfg.wheel_scale_bias_std *= M;
    cfg.max_speed_bias_std *= M;
    return cfg;
}

#if defined(IMITATE_COLLECT)
// ---------------------------------------------------------------------------------------------- collect (PID folder)
int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: collect data.csv [episodes_per_track]\n"); return 2; }
    int eps = argc > 2 ? std::atoi(argv[2]) : 40;
    SimConfig base = LoadConfig("sim_config.txt");
    auto tracks = LoadTrackSet(base.train_tracks);
    PidBrain brain(base);
    if (!brain.Load("best_pid_model.txt")) { std::fprintf(stderr, "cannot load best_pid_model.txt\n"); return 2; }
    // The teacher's RAW output (before smoothing, like the network's), from the firmware copy of the same law.
    fw::Mount m[3];
    for (int i = 0; i < 3; ++i) m[i] = {base.sensors[i].x_m, base.sensors[i].y_m, base.sensors[i].angle_deg};
    const float range = base.tof_max_range_m, vmax = base.max_linear_speed_mps;
    std::vector<std::vector<Sample>> out(tracks.size() * eps);
#pragma omp parallel for schedule(dynamic, 1)
    for (int j = 0; j < (int)out.size(); ++j) {
        const LoadedTrack& t = tracks[j / eps];
        int ep = j % eps;
        SimConfig cfg = Scaled(base, ep % 4 == 3 ? 2.0f : 1.0f);  // a quarter of the episodes at 2x noise
        std::mt19937 rng(5000 + j);
        auto walls = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
        Robot bot; bot.brain = brain;
        Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading); float sh = t.spawn_heading;
        if (ep > 0) { std::mt19937 s(9100 + j); RandomSpawn(t, cfg, walls, s, sp, sh); }
        bot.Reset(sp, sh, cfg.tof_max_range_m); bot.SampleHardwareBias(cfg, rng);
        fw::PidCtrl pid;
        pid.max_speed = brain.hw.max_linear_speed; pid.kp = brain.kp; pid.ki = brain.ki; pid.kd = brain.kd;
        pid.base_speed_frac = brain.base_speed_frac; pid.error_clip_m = brain.error_clip_m;
        pid.integral_limit = brain.integral_limit; pid.d_filter_alpha = brain.d_filter_alpha;
        pid.slowdown_frac = brain.slowdown_frac; pid.SetMounts(m);
        const Wall* fin = t.finish.has_finish ? &t.finish.segment : nullptr;
        for (int s = 0; s < cfg.MaxSteps(); ++s) {
            bot.Step(walls, cfg, rng, fin);
            if (!bot.alive || bot.finished) break;
            if (bot.state != RobotState::NAVIGATING) { pid.ResetState(); continue; }
            Sample smp;
            NnInputs(bot.dists, bot.enc_l, bot.enc_r, range, vmax, smp.in);
            float vl, vr;
            pid.Control(bot.dists, SIMULATION_DT, vl, vr);
            smp.t[0] = std::clamp(vl / vmax, -0.98f, 0.98f);
            smp.t[1] = std::clamp(vr / vmax, -0.98f, 0.98f);
            out[j].push_back(smp);
        }
    }
    FILE* f = std::fopen(argv[1], "w");
    long n = 0;
    for (auto& v : out) for (auto& s : v) {
        std::fprintf(f, "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n", s.in[0], s.in[1], s.in[2], s.in[3], s.in[4], s.t[0], s.t[1]);
        ++n;
    }
    std::fclose(f);
    std::printf("collected %ld PID samples from %zu tracks x %d episodes -> %s\n", n, tracks.size(), eps, argv[1]);
    return 0;
}

#elif defined(IMITATE_FIT)
// ---------------------------------------------------------------------------------------------- fit (NN folder)
static double Fit(NeuralBrain& b, const std::vector<Sample>& data, int epochs, unsigned seed) {
    // Adam on the 66 parameters, mini-batches of 256, mean squared error of the two tanh outputs.
    const int P = 5 * 8 + 8 + 8 * 2 + 2;
    std::vector<float*> prm;
    for (int i = 0; i < 5; ++i) for (int j = 0; j < 8; ++j) prm.push_back(&b.w1[i][j]);
    for (int j = 0; j < 8; ++j) prm.push_back(&b.b1[j]);
    for (int i = 0; i < 8; ++i) for (int k = 0; k < 2; ++k) prm.push_back(&b.w2[i][k]);
    for (int k = 0; k < 2; ++k) prm.push_back(&b.b2[k]);
    std::vector<double> mo(P, 0), ve(P, 0), g(P);
    std::vector<int> idx(data.size());
    for (size_t i = 0; i < idx.size(); ++i) idx[i] = (int)i;
    std::mt19937 rng(seed);
    const double lr = 3e-3, b1 = 0.9, b2 = 0.999, eps = 1e-8;
    long step = 0;
    double loss = 0;
    for (int ep = 0; ep < epochs; ++ep) {
        std::shuffle(idx.begin(), idx.end(), rng);
        loss = 0;
        for (size_t s0 = 0; s0 < idx.size(); s0 += 256) {
            std::fill(g.begin(), g.end(), 0.0);
            size_t s1 = std::min(idx.size(), s0 + 256);
            for (size_t q = s0; q < s1; ++q) {
                const Sample& sm = data[idx[q]];
                float h[8], z[8], out[2];
                for (int j = 0; j < 8; ++j) {
                    float a = b.b1[j];
                    for (int i = 0; i < 5; ++i) a += sm.in[i] * b.w1[i][j];
                    z[j] = a; h[j] = std::tanh(a);
                }
                float dout[2];
                for (int k = 0; k < 2; ++k) {
                    float a = b.b2[k];
                    for (int j = 0; j < 8; ++j) a += h[j] * b.w2[j][k];
                    out[k] = std::tanh(a);
                    float e = out[k] - sm.t[k];
                    loss += e * e;
                    dout[k] = 2.0f * e * (1.0f - out[k] * out[k]);  // d loss / d pre-activation
                }
                // gradients, in the same order as prm
                int p = 0;
                float dh[8];
                for (int j = 0; j < 8; ++j) dh[j] = (dout[0] * b.w2[j][0] + dout[1] * b.w2[j][1]) * (1.0f - h[j] * h[j]);
                for (int i = 0; i < 5; ++i) for (int j = 0; j < 8; ++j) g[p++] += dh[j] * sm.in[i];
                for (int j = 0; j < 8; ++j) g[p++] += dh[j];
                for (int j = 0; j < 8; ++j) for (int k = 0; k < 2; ++k) g[p++] += dout[k] * h[j];
                for (int k = 0; k < 2; ++k) g[p++] += dout[k];
                (void)z;
            }
            ++step;
            double n = (double)(s1 - s0);
            for (int p = 0; p < P; ++p) {
                double gg = g[p] / n;
                mo[p] = b1 * mo[p] + (1 - b1) * gg;
                ve[p] = b2 * ve[p] + (1 - b2) * gg * gg;
                double mh = mo[p] / (1 - std::pow(b1, step)), vh = ve[p] / (1 - std::pow(b2, step));
                *prm[p] = (float)std::clamp((double)*prm[p] - lr * mh / (std::sqrt(vh) + eps), -8.0, 8.0);
            }
        }
    }
    return loss / std::max<size_t>(1, data.size()) / 2.0;
}

// The network drives; the PID law (firmware copy) labels every navigating tick. Returns the new samples.
static std::vector<Sample> Dagger(const NeuralBrain& net, const SimConfig& base, const std::vector<LoadedTrack>& tracks,
                                  const fw::PidCtrl& proto, int eps, int round, int* crashes, int* runs) {
    const float range = net.hw.input_range_m, vmax = net.hw.max_linear_speed;
    std::vector<std::vector<Sample>> out(tracks.size() * eps);
    std::vector<int> crashed(out.size(), 0);
#pragma omp parallel for schedule(dynamic, 1)
    for (int j = 0; j < (int)out.size(); ++j) {
        const LoadedTrack& t = tracks[j / eps];
        int ep = j % eps;
        SimConfig cfg = Scaled(base, ep % 4 == 3 ? 2.0f : 1.0f);
        std::mt19937 rng(77000 + 1000 * round + j);
        auto walls = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
        Robot bot; bot.brain = net;
        Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading); float sh = t.spawn_heading;
        if (ep > 0) { std::mt19937 s(99100 + 1000 * round + j); RandomSpawn(t, cfg, walls, s, sp, sh); }
        bot.Reset(sp, sh, cfg.tof_max_range_m); bot.SampleHardwareBias(cfg, rng);
        fw::PidCtrl pid = proto;
        pid.ResetState();
        const Wall* fin = t.finish.has_finish ? &t.finish.segment : nullptr;
        for (int s = 0; s < cfg.MaxSteps(); ++s) {
            bot.Step(walls, cfg, rng, fin);
            if (!bot.alive) { crashed[j] = 1; break; }
            if (bot.finished) break;
            if (bot.state != RobotState::NAVIGATING) { pid.ResetState(); continue; }
            Sample smp;
            NnInputs(bot.dists, bot.enc_l, bot.enc_r, range, vmax, smp.in);
            float vl, vr;
            pid.Control(bot.dists, SIMULATION_DT, vl, vr);
            smp.t[0] = std::clamp(vl / vmax, -0.98f, 0.98f);
            smp.t[1] = std::clamp(vr / vmax, -0.98f, 0.98f);
            out[j].push_back(smp);
        }
    }
    std::vector<Sample> all;
    for (auto& v : out) all.insert(all.end(), v.begin(), v.end());
    *crashes = 0; for (int c : crashed) *crashes += c;
    *runs = (int)out.size();
    return all;
}

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: fit data.csv out_model.txt [dagger_rounds]\n"); return 2; }
    int rounds = argc > 3 ? std::atoi(argv[3]) : 3;
    std::vector<Sample> data;
    {
        FILE* f = std::fopen(argv[1], "r");
        if (!f) { std::fprintf(stderr, "cannot open %s\n", argv[1]); return 2; }
        Sample s;
        while (std::fscanf(f, "%f,%f,%f,%f,%f,%f,%f", &s.in[0], &s.in[1], &s.in[2], &s.in[3], &s.in[4], &s.t[0], &s.t[1]) == 7)
            data.push_back(s);
        std::fclose(f);
    }
    SimConfig base = LoadConfig("sim_config.txt");
    auto tracks = LoadTrackSet(base.train_tracks);
    NeuralBrain net(base, 4242);
    // Teacher for DAgger: the same PID model and shaping knobs as PID/ (read from its files).
    auto pm = ReadKV("../PID/best_pid_model.txt"), pp = ReadKV("../PID/pid_params.txt");
    fw::Mount m[3];
    for (int i = 0; i < 3; ++i) m[i] = {base.sensors[i].x_m, base.sensors[i].y_m, base.sensors[i].angle_deg};
    fw::PidCtrl pid;
    pid.max_speed = base.max_linear_speed_mps; pid.kp = pm["kp"]; pid.ki = pm["ki"]; pid.kd = pm["kd"];
    pid.base_speed_frac = pp.count("pid_train_base_speed") && pp["pid_train_base_speed"] > 0.5f ? pm["base_speed_frac"]
                                                                                                  : pp["pid_base_speed_frac"];
    pid.error_clip_m = pm.count("error_clip_m") ? pm["error_clip_m"] : pp["pid_error_clip_m"];
    pid.integral_limit = pp["pid_integral_limit"]; pid.d_filter_alpha = pp["pid_d_filter_alpha"];
    pid.slowdown_frac = pp["pid_slowdown_frac"]; pid.SetMounts(m);

    double loss = Fit(net, data, 30, 1);
    std::printf("round 0: %zu PID samples, fit mse %.5f\n", data.size(), loss);
    for (int r = 1; r <= rounds; ++r) {
        int crashes = 0, runs = 0;
        auto more = Dagger(net, base, tracks, pid, 16, r, &crashes, &runs);
        data.insert(data.end(), more.begin(), more.end());
        loss = Fit(net, data, 15, 1 + r);
        std::printf("DAgger round %d: network drove %d runs, %d crashed (%.0f %%); +%zu labels -> %zu, fit mse %.5f\n", r, runs,
                    crashes, 100.0 * crashes / std::max(1, runs), more.size(), data.size(), loss);
        std::fflush(stdout);
    }
    if (!net.Save(argv[2])) { std::fprintf(stderr, "cannot write %s\n", argv[2]); return 2; }
    std::printf("wrote %s\n", argv[2]);
    return 0;
}
#else
#error define IMITATE_COLLECT (PID folder) or IMITATE_FIT (NN folder)
#endif
