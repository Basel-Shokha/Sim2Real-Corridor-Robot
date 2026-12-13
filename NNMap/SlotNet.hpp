#pragma once
// SlotNet.hpp - "NN-slot" (simulator experiment, build with -DNNSLOT=<U> in NNMap/; docs/results/nnslot/README.md).
//
// Same input as NN-map: the 60 map points (this tick's 3 sensor hits + the 19 stored sets of 3, newest first), each
// point = (x, y, age, valid) where (x, y) is where the reading hit the wall, in the current robot frame. The reading
// and its location are therefore already one thing: the hit point.
//
// What differs from NN-map is the wiring:
//   NN-map : every point goes through the SAME small net (4 -> 16 -> 16), then max + mean pooling over all points
//            (the order of the points is lost), then the head 34 -> 24 -> 16 -> 2.
//   NN-slot: every point SLOT has its OWN small layer of U nodes (4 -> U), connected to that point only (a "locally
//            connected" layer). Nothing is pooled: the 60 x U outputs + 2 wheel speeds go into a fully connected head
//            (60U + 2) -> 24 -> 16 -> 2. So the head knows which slot (which sensor, how long ago) each value came from.
//   Slot order: slot 0..2 = this tick's right / front / left hit, slot 3..5 = the newest stored set (~1 cm ago),
//   ... slot 57..59 = the oldest (~19 cm ago). Empty slots (the first ticks of a run) get the input (0, 0, 0, 0).
//   U = 1 (variant A, exactly "one node per point") or U = 4 (variant B).
//
// Output mapping, training (imitation / DAgger, then evolution strategies) and the map itself are NN-map's.
#include "Types.hpp"
#include "SimConfig.hpp"
#include "../firmware/shared_with_simulator/nnmap.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

namespace nnslot {
using nnmap::FI;   // 4 inputs per point: x, y, age, valid
using nnmap::NP;   // 60 points
using nnmap::NO;   // 2 outputs: speed (sigmoid), turn (tanh)
using nnmap::Inputs;
constexpr int U = NNSLOT;          // nodes per point slot
constexpr int HI = NP * U + 2;     // head input: every slot's U outputs + 2 wheel speeds
constexpr int G1 = 24, G2 = 16;    // head as NN-map's

struct Weights {
    float a[NP][FI][U]; float c[NP][U];        // locally connected layer: each slot its own weights
    float g1[HI][G1]; float d1[G1];            // fully connected head
    float g2[G1][G2]; float d2[G2];
    float g3[G2][NO]; float d3[NO];
};
constexpr int NW = (int)(sizeof(Weights) / sizeof(float));

// Forward pass. h (optional) receives the slot layer, u1/u2 the head layers (kept for the gradient).
inline void Forward(const Weights& W, const Inputs& in, float out[NO], float* hx = nullptr, float* u1o = nullptr, float* u2o = nullptr) {
    float x[HI], u1[G1], u2[G2];
    for (int p = 0; p < NP; ++p) {
        for (int k = 0; k < U; ++k) {
            float z = W.c[p][k];
            if (p < in.n) for (int i = 0; i < FI; ++i) z += in.p[p][i] * W.a[p][i][k];  // only THIS point's inputs
            x[p * U + k] = tanhf(z);
        }
    }
    x[NP * U] = in.wheels[0]; x[NP * U + 1] = in.wheels[1];
    for (int j = 0; j < G1; ++j) { float z = W.d1[j]; for (int i = 0; i < HI; ++i) z += x[i] * W.g1[i][j]; u1[j] = tanhf(z); }
    for (int j = 0; j < G2; ++j) { float z = W.d2[j]; for (int i = 0; i < G1; ++i) z += u1[i] * W.g2[i][j]; u2[j] = tanhf(z); }
    for (int k = 0; k < NO; ++k) { float z = W.d3[k]; for (int i = 0; i < G2; ++i) z += u2[i] * W.g3[i][k]; out[k] = z; }
    if (hx) for (int i = 0; i < HI; ++i) hx[i] = x[i];
    if (u1o) for (int i = 0; i < G1; ++i) u1o[i] = u1[i];
    if (u2o) for (int i = 0; i < G2; ++i) u2o[i] = u2[i];
}

// Imitation loss of one sample (same as NN-map: speed error^2 + 2 x turn error^2) and its gradient.
inline float LossGrad(const Weights& W, const Inputs& in, float tv, float tw_t, Weights* grad, float* pv, float* pw) {
    float x[HI], u1[G1], u2[G2], o[NO];
    Forward(W, in, o, x, u1, u2);
    constexpr float TURN_WEIGHT = 2.0f;
    float sv = 1.0f / (1.0f + expf(-o[0])), tw = tanhf(o[1]);
    if (pv) *pv = sv;
    if (pw) *pw = tw;
    float ev = sv - tv, ew = tw - tw_t;
    float loss = ev * ev + TURN_WEIGHT * ew * ew;
    if (!grad) return loss;
    Weights& G = *grad;
    float dout[NO] = {2.0f * ev * sv * (1.0f - sv), 2.0f * TURN_WEIGHT * ew * (1.0f - tw * tw)};
    float du2[G2], du1[G1];
    for (int i = 0; i < G2; ++i) {
        float a = 0.0f;
        for (int k = 0; k < NO; ++k) { G.g3[i][k] += u2[i] * dout[k]; a += W.g3[i][k] * dout[k]; }
        du2[i] = a * (1.0f - u2[i] * u2[i]);
    }
    for (int k = 0; k < NO; ++k) G.d3[k] += dout[k];
    for (int i = 0; i < G1; ++i) {
        float a = 0.0f;
        for (int j = 0; j < G2; ++j) { G.g2[i][j] += u1[i] * du2[j]; a += W.g2[i][j] * du2[j]; }
        du1[i] = a * (1.0f - u1[i] * u1[i]);
    }
    for (int j = 0; j < G2; ++j) G.d2[j] += du2[j];
    for (int i = 0; i < HI; ++i) {
        float a = 0.0f;
        for (int j = 0; j < G1; ++j) { G.g1[i][j] += x[i] * du1[j]; a += W.g1[i][j] * du1[j]; }
        if (i < NP * U) {  // back into slot p's own weights only
            int p = i / U, k = i % U;
            float dz = a * (1.0f - x[i] * x[i]);
            G.c[p][k] += dz;
            if (p < in.n) for (int f = 0; f < FI; ++f) G.a[p][f][k] += in.p[p][f] * dz;
        }
    }
    for (int j = 0; j < G1; ++j) G.d1[j] += du1[j];
    return loss;
}
}  // namespace nnslot

namespace net = nnslot;  // what NNMap/train.cpp trains

struct HardwareParams {
    float track_width = 0.1242f;
    float max_linear_speed = 0.156f;
};

// The controller in the simulator: NN-map's map memory and output mapping, NN-slot's network.
struct MapBrain {
    HardwareParams hw;
    nnmap::Params P;
    nnslot::Weights W;
    nnmap::Memory mem;
    float last_enc_l = 0.0f, last_enc_r = 0.0f;
    float last_out[2] = {0.0f, 0.0f};
    bool sat = false;

    MapBrain() { Init(1337); }
    explicit MapBrain(const SimConfig& cfg, unsigned seed = 1337) {
        hw.track_width = cfg.track_width_m;
        hw.max_linear_speed = cfg.max_linear_speed_mps;
        P.top_speed = cfg.max_linear_speed_mps;
        P.track_w = cfg.track_width_m;
        P.omega_max = 2.0f * P.top_speed / P.track_w;
        P.v_top = cfg.exp_top_speed_mps; P.wheel_max = cfg.exp_wheel_max_mps;
        if (cfg.nnmap_step_m > 0.0f) P.step_m = cfg.nnmap_step_m;
        for (int i = 0; i < 3; ++i) {
            P.sx[i] = cfg.sensors[i].x_m; P.sy[i] = cfg.sensors[i].y_m;
            P.sa[i] = cfg.sensors[i].angle_deg * PI_F / 180.0f;
        }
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
        using namespace nnslot;
        fill(&W.a[0][0][0], NP * FI * U, FI, 1.0f); for (auto& r : W.c) for (float& b : r) b = 0.0f;
        fill(&W.g1[0][0], HI * G1, HI, 1.0f); for (float& b : W.d1) b = 0.0f;
        fill(&W.g2[0][0], G1 * G2, G1, 1.0f); for (float& b : W.d2) b = 0.0f;
        fill(&W.g3[0][0], G2 * NO, G2, 0.1f); W.d3[0] = W.d3[1] = 0.0f;
    }
    void ResetState() { mem.Reset(); last_enc_l = last_enc_r = 0.0f; last_out[0] = last_out[1] = 0.0f; }
    void Observe(const float dists[3], float enc_l, float enc_r, float dt) {
        mem.Observe(P, dists, enc_l, enc_r, dt);
        last_enc_l = enc_l; last_enc_r = enc_r;
    }
    void BuildInputs(nnmap::Inputs& in) const { mem.Build(P, last_enc_l, last_enc_r, in); }
    void Control(float& v_l, float& v_r) {
        nnmap::Inputs in;
        BuildInputs(in);
        nnslot::Forward(W, in, last_out);
        nnmap::Wheels(P, last_out, v_l, v_r, &sat);
    }
    bool Save(const std::string& fn) const {
        std::ofstream f(fn);
        if (!f) return false;
        f << "topology nnslot " << nnmap::K << " " << nnslot::U << " " << nnslot::G1 << " " << nnslot::G2 << " " << nnslot::NO << "\n";
        f.precision(9);
        const float* w = Flat();
        for (int i = 0; i < nnslot::NW; ++i) f << w[i] << ((i + 1) % 16 ? " " : "\n");
        f << "\nmap " << P.map_range_m << " " << P.norm_m << " " << P.step_m << " " << P.step_rad << "\n";
        return true;
    }
    bool Load(const std::string& fn) {
        std::ifstream f(fn);
        if (!f) return false;
        std::string t1, t2; int k, u, g1, g2, no;
        if (!(f >> t1 >> t2 >> k >> u >> g1 >> g2 >> no) || t1 != "topology" || t2 != "nnslot" || k != nnmap::K || u != nnslot::U
            || g1 != nnslot::G1 || g2 != nnslot::G2 || no != nnslot::NO) {
            std::cerr << "Load: " << fn << " is not an NN-slot model of this shape.\n";
            return false;
        }
        float* w = Flat();
        for (int i = 0; i < nnslot::NW; ++i) f >> w[i];
        std::string tag;
        if (!f || !(f >> tag) || tag != "map" || !(f >> P.map_range_m >> P.norm_m >> P.step_m >> P.step_rad)) {
            std::cerr << "Load: " << fn << " is truncated.\n";
            return false;
        }
        return true;
    }
};
