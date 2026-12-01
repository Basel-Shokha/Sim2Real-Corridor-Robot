#pragma once
// LfNet.hpp - "NN-LineFit" (JOB 6, Dr. Dovrat's idea; simulator experiment, build with -DNNLF in NNMap/):
// a small network whose inputs are LineFit's OUTPUTS instead of a point map, trained exactly like NN-map
// (NNMap/train.cpp: imitation / DAgger with the same teacher, then evolution strategies), same output mapping as
// NN-map (speed = top * sigmoid, turn rate = omega_max * tanh, nnmap::Wheels).
//   inputs (NI = 10): axis known (0/1), heading error to LineFit's axis / 0.5 rad, centre error / 5 cm, left and
//   right wall distance (sideways, from the current readings along the axis) / 20 cm, front reading / 1 m,
//   fit quality (0..1), walls seen / 2, left and right wheel speed (encoders) / top speed
//   -DNNLF_FB: LineFit's fallback PID drives until LineFit has an axis (start-up), the network after that.
//   network 10 -> 16 -> 16 -> 2 (tanh, tanh, linear): 482 weights, ~450 multiply-adds per tick + LineFit itself.
#include "Types.hpp"
#include "SimConfig.hpp"
#include "LineFitCore.hpp"
#include "../firmware/robot_fw/nnmap.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

namespace nnlf {
constexpr int NI = 10, H1 = 16, H2 = 16, NO = 2;
struct Weights { float a1[NI][H1]; float c1[H1]; float a2[H1][H2]; float c2[H2]; float a3[H2][NO]; float c3[NO]; };
constexpr int NW = (int)(sizeof(Weights) / sizeof(float));
struct Inputs { float x[NI]; };
inline void Forward(const Weights& W, const Inputs& in, float out[NO]) {
    float h1[H1], h2[H2];
    for (int j = 0; j < H1; ++j) { float z = W.c1[j]; for (int i = 0; i < NI; ++i) z += in.x[i] * W.a1[i][j]; h1[j] = tanhf(z); }
    for (int j = 0; j < H2; ++j) { float z = W.c2[j]; for (int i = 0; i < H1; ++i) z += h1[i] * W.a2[i][j]; h2[j] = tanhf(z); }
    for (int k = 0; k < NO; ++k) { float z = W.c3[k]; for (int i = 0; i < H2; ++i) z += h2[i] * W.a3[i][k]; out[k] = z; }
}
}  // namespace nnlf

namespace net = nnlf;  // what NNMap/train.cpp trains

struct HardwareParams {
    float track_width = 0.1242f;
    float max_linear_speed = 0.156f;
};

struct MapBrain {
    HardwareParams hw;
    nnmap::Params P;          // output mapping (top speed, omega_max, track) exactly as NN-map
    nnlf::Weights W;
    LineFitBrain lf;          // LineFit itself: odometry, wall points, line fits (its own steering is not used)
    float last_enc_l = 0.0f, last_enc_r = 0.0f, last_d[3] = {0, 0, 0};
    float last_out[2] = {0.0f, 0.0f};
    bool sat = false;

    MapBrain() { Init(1337); }
    explicit MapBrain(const SimConfig& cfg, unsigned seed = 1337) : lf(cfg) {
        hw.track_width = cfg.track_width_m;
        hw.max_linear_speed = cfg.max_linear_speed_mps;
        P.top_speed = cfg.max_linear_speed_mps;
        P.track_w = cfg.track_width_m;
        P.omega_max = 2.0f * P.top_speed / P.track_w;
        P.v_top = cfg.exp_top_speed_mps; P.wheel_max = cfg.exp_wheel_max_mps;
        lf.window_m = 0.346474f;  // LineFit's window: the trained LineFit model's (LineFit/best_linefit_model.txt)
        Init(seed);
    }
    float* Flat() { return reinterpret_cast<float*>(&W); }
    const float* Flat() const { return reinterpret_cast<const float*>(&W); }
    void Init(unsigned seed) {
        std::mt19937 rng(seed);
        auto fill = [&](float* w, int n, int fan_in, float gain) {
            std::normal_distribution<float> d(0.0f, gain / std::sqrt((float)fan_in));
            for (int i = 0; i < n; ++i) w[i] = d(rng);
        };
        using namespace nnlf;
        fill(&W.a1[0][0], NI * H1, NI, 1.0f); for (float& b : W.c1) b = 0.0f;
        fill(&W.a2[0][0], H1 * H2, H1, 1.0f); for (float& b : W.c2) b = 0.0f;
        fill(&W.a3[0][0], H2 * NO, H2, 0.1f); W.c3[0] = W.c3[1] = 0.0f;
    }
    void ResetState() { lf.ResetState(); last_enc_l = last_enc_r = 0.0f; last_out[0] = last_out[1] = 0.0f; last_d[0] = last_d[1] = last_d[2] = 0.0f; }
    void Observe(const float dists[3], float enc_l, float enc_r, float dt) {
        lf.Observe(dists, enc_l, enc_r, dt);
        last_enc_l = enc_l; last_enc_r = enc_r;
        for (int i = 0; i < 3; ++i) last_d[i] = dists[i];
    }
    // LineFit's view of the corridor (as in LineFitBrain::Control, without its steering law).
    void BuildInputs(nnlf::Inputs& in) const {
        float rel = lf.axis_known ? LineFitBrain::Wrap(lf.oth - lf.axis) : 0.0f;
        float left = -1.0f, right = -1.0f;
        if (lf.axis_known && std::abs(rel) < 0.6f) {
            for (int i = 0; i < 3; ++i) {
                if (i == lf.center_idx || last_d[i] >= lf.max_point_range_m) continue;
                float a = rel + lf.mounts[i].angle_deg * (PI_F / 180.0f);
                if (std::abs(std::sin(a)) <= 0.3f) continue;
                float lat = last_d[i] * std::sin(a);
                if (lat > 0.0f) left = left < 0.0f ? lat : std::min(left, lat);
                else right = right < 0.0f ? -lat : std::min(right, -lat);
            }
        }
        float ce = 0.0f;
        if (left > 0.0f && right > 0.0f) ce = 0.5f * (left - right);
        else if (left > 0.0f && lf.corridor_half > 0.0f) ce = left - lf.corridor_half;
        else if (right > 0.0f && lf.corridor_half > 0.0f) ce = lf.corridor_half - right;
        float q = std::max(lf.LineQuality(lf.left_line), lf.LineQuality(lf.right_line));
        float x[nnlf::NI] = {lf.axis_known ? 1.0f : 0.0f, rel / 0.5f, std::clamp(ce / 0.05f, -3.0f, 3.0f),
                             left > 0.0f ? std::min(left, 0.5f) / 0.2f : 2.5f, right > 0.0f ? std::min(right, 0.5f) / 0.2f : 2.5f,
                             std::min(last_d[lf.center_idx], 1.3f), q, 0.5f * (float)lf.walls_seen,
                             last_enc_l / P.top_speed, last_enc_r / P.top_speed};
        for (int i = 0; i < nnlf::NI; ++i) in.x[i] = x[i];
    }
    void Control(float& v_l, float& v_r) {
#ifdef NNLF_FB
        // Start-up fallback (as LineFit itself, LineFitBrain::Control): while LineFit has no axis yet, every
        // LineFit input is blank, so drive with LineFit's fallback PID law on the side readings; the network
        // takes over once the axis is known. Compile-time only: the model file format is unchanged.
        if (!lf.axis_known) { lf.FallbackPid(last_d, lf.dt_, v_l, v_r); sat = lf.sat; return; }
#endif
        // Start rule (BlindStart.hpp, model key blind_start 1): until LineFit has an axis, LineFit's gap-aware PID at the
        // slow start speed; the network once the axis exists.
        if (lf.bs.on && !lf.axis_known) { lf.FallbackPid(last_d, lf.dt_, v_l, v_r, true); sat = lf.sat; return; }
        nnlf::Inputs in;
        BuildInputs(in);
        nnlf::Forward(W, in, last_out);
        nnmap::Wheels(P, last_out, v_l, v_r, &sat);
    }
    bool Save(const std::string& fn) const {
        std::ofstream f(fn);
        if (!f) return false;
        f << "topology nnlf " << nnlf::NI << " " << nnlf::H1 << " " << nnlf::H2 << " " << nnlf::NO << "\n";
        f.precision(9);
        const float* w = Flat();
        for (int i = 0; i < nnlf::NW; ++i) f << w[i] << ((i + 1) % 16 ? " " : "\n");
        f << "\nlinefit_window_m " << lf.window_m << "\n";
        if (lf.bs.on) f << "blind_start 1\nbs_width_m " << lf.bs.width_m << "\nbs_margin_m " << lf.bs.margin_m << "\nbs_speed_frac " << lf.bs.speed_frac << "\n";
        if (lf.bs.jump_m > 0.0f) f << "bs_jump_m " << lf.bs.jump_m << "\nbs_nowall_m " << lf.bs.nowall_m << "\n";  // v2
        if (lf.spread_in_model) f << "min_fit_spread_m " << lf.min_fit_spread_m << "\n";
        return true;
    }
    bool Load(const std::string& fn) {
        std::ifstream f(fn);
        if (!f) return false;
        std::string t1, t2; int ni, h1, h2, no;
        if (!(f >> t1 >> t2 >> ni >> h1 >> h2 >> no) || t1 != "topology" || t2 != "nnlf" || ni != nnlf::NI || h1 != nnlf::H1
            || h2 != nnlf::H2 || no != nnlf::NO) { std::cerr << "Load: " << fn << " is not an NN-LineFit model.\n"; return false; }
        float* w = Flat();
        for (int i = 0; i < nnlf::NW; ++i) f >> w[i];
        if (!f) return false;
        std::string tag; float v;
        while (f >> tag >> v) {
            if (tag == "linefit_window_m") lf.window_m = v;
            else if (tag == "blind_start") lf.bs.on = v != 0.0f;
            else if (tag == "bs_width_m") lf.bs.width_m = v;
            else if (tag == "bs_margin_m") lf.bs.margin_m = v;
            else if (tag == "bs_speed_frac") lf.bs.speed_frac = v;
            else if (tag == "bs_jump_m") lf.bs.jump_m = v;      // v2 jump rule
            else if (tag == "bs_nowall_m") lf.bs.nowall_m = v;
            else if (tag == "min_fit_spread_m") { lf.min_fit_spread_m = v; lf.spread_in_model = true; }
        }
        lf.BsTargets();
        return true;
    }
};
