#pragma once
#ifdef NNLF
#include "LfNet.hpp"  // JOB 6 experiment: NN-LineFit instead of NN-map (same interface)
#elif defined(NNSLOT)
#include "SlotNet.hpp"  // experiment: one own small layer per point slot, no pooling (docs/results/nnslot)
#else
// MapBrain: the NN-map controller in the simulator. The network, the point map and the output mapping are
// firmware/robot_fw/nnmap.h (included, not copied), so the simulator runs the robot's code.
#include "Types.hpp"
#include "SimConfig.hpp"
#include "nnmap5.h"  // BONUS: own copy with 5 sensors (S = 5), not the firmware file
namespace net = nnmap;  // what NNMap/train.cpp trains (LfNet.hpp: nnlf)
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

struct HardwareParams {
    float track_width = 0.1242f;
    float max_linear_speed = 0.156f;
};

struct MapBrain {
    HardwareParams hw;
    nnmap::Params P;
    nnmap::Weights W;
    nnmap::Memory mem;
    float last_enc_l = 0.0f, last_enc_r = 0.0f;
    float last_out[2] = {0.0f, 0.0f};  // raw network outputs of the last Control (diagnostics)

    MapBrain() { Init(1337); }
    explicit MapBrain(const SimConfig& cfg, unsigned seed = 1337) {
        hw.track_width = cfg.track_width_m;
        hw.max_linear_speed = cfg.max_linear_speed_mps;
        P.top_speed = cfg.max_linear_speed_mps;
        P.track_w = cfg.track_width_m;
        P.omega_max = 2.0f * P.top_speed / P.track_w;
        P.v_top = cfg.exp_top_speed_mps; P.wheel_max = cfg.exp_wheel_max_mps;  // experiments only (0 = off)
        if (cfg.nnmap_step_m > 0.0f) P.step_m = cfg.nnmap_step_m;
        if (cfg.nnmap_v_min > 0.0f) P.v_min = cfg.nnmap_v_min;  // JOB 10 (saved in the model)  // history spacing (experiments; saved in the model)
        for (int i = 0; i < 3; ++i) {
            P.sx[i] = cfg.sensors[i].x_m; P.sy[i] = cfg.sensors[i].y_m;
            P.sa[i] = cfg.sensors[i].angle_deg * PI_F / 180.0f;
        }
        for (int i = 0; i < 2; ++i) {  // BONUS side sensors
            P.sx[3 + i] = cfg.extra[i].x_m; P.sy[3 + i] = cfg.extra[i].y_m;
            P.sa[3 + i] = cfg.extra[i].angle_deg * PI_F / 180.0f;
        }
        Init(seed);
    }

    float* Flat() { return reinterpret_cast<float*>(&W); }
    const float* Flat() const { return reinterpret_cast<const float*>(&W); }

    // Random start: weights ~ N(0, 1/fan_in); the output layer small, speed bias so it starts at ~half speed.
    void Init(unsigned seed) {
        std::mt19937 rng(seed);
        auto fill = [&](float* w, int n, int fan_in, float gain) {
            std::normal_distribution<float> d(0.0f, gain / std::sqrt((float)fan_in));
            for (int i = 0; i < n; ++i) w[i] = d(rng);
        };
        using namespace nnmap;
        fill(&W.a1[0][0], FI * H1, FI, 1.0f); for (float& b : W.c1) b = 0.0f;
        fill(&W.a2[0][0], H1 * H2, H1, 1.0f); for (float& b : W.c2) b = 0.0f;
#if NNMAP_H3 > 0
        fill(&W.a3p[0][0], H2 * H3, H2, 1.0f); for (float& b : W.c3p) b = 0.0f;
#endif
        fill(&W.g1[0][0], HI * G1, HI, 1.0f); for (float& b : W.d1) b = 0.0f;
        fill(&W.g2[0][0], G1 * G2, G1, 1.0f); for (float& b : W.d2) b = 0.0f;
#if NNMAP_GX > 0
        fill(&W.gx[0][0], G2 * GX, G2, 1.0f); for (float& b : W.dxb) b = 0.0f;
#endif
        fill(&W.g3[0][0], GL * NO, GL, 0.1f); W.d3[0] = 0.0f; W.d3[1] = 0.0f;
    }

    void ResetState() { mem.Reset(); last_enc_l = last_enc_r = 0.0f; last_out[0] = last_out[1] = 0.0f; }

    // Every tick, whatever drives (also while a teacher drives in training).
    void Observe(const float dists[nnmap::S], float enc_l, float enc_r, float dt) {
        mem.Observe(P, dists, enc_l, enc_r, dt);
        last_enc_l = enc_l; last_enc_r = enc_r;
    }

    void BuildInputs(nnmap::Inputs& in) const { mem.Build(P, last_enc_l, last_enc_r, in); }

    void Control(float& v_l, float& v_r) {
        nnmap::Inputs in;
        BuildInputs(in);
        nnmap::Forward(W, in, last_out);
        nnmap::Wheels(P, last_out, v_l, v_r, &sat);
    }
    bool sat = false;  // the last Control's requested turn was cut by the wheel ceiling (experiments)

    bool Save(const std::string& fn) const {
        std::ofstream f(fn);
        if (!f) return false;
        f << "topology nnmap " << nnmap::K << " " << nnmap::FI << " " << nnmap::H1 << " " << nnmap::H2 << " "
          << nnmap::G1 << " " << nnmap::G2 << " " << nnmap::NO;
        if (nnmap::GX > 0) f << " gx " << nnmap::GX;  // experiments only (NNMAP_GX)
        if (nnmap::H3 > 0) f << " h3 " << nnmap::H3;  // experiments only (NNMAP_H3)
        if (nnmap::XI > 0) f << " xi " << nnmap::XI;  // experiments only (NNMAP_XI)
        f << "\n";
        f.precision(9);
        const float* w = Flat();
        for (int i = 0; i < nnmap::NW; ++i) f << w[i] << ((i + 1) % 16 ? " " : "\n");
        f << "\nmap " << P.map_range_m << " " << P.norm_m << " " << P.step_m << " " << P.step_rad << "\n";
        if (P.v_min > 0.0f) f << "v_min " << P.v_min << "\n";  // JOB 10 experiment
        return true;
    }

    bool Load(const std::string& fn) {
        std::ifstream f(fn);
        if (!f) return false;
        std::string t1, t2;
        int k, fi, h1, h2, g1, g2, no;
        if (!(f >> t1 >> t2 >> k >> fi >> h1 >> h2 >> g1 >> g2 >> no) || t1 != "topology" || t2 != "nnmap"
            || k != nnmap::K || fi != nnmap::FI || h1 != nnmap::H1 || h2 != nnmap::H2 || g1 != nnmap::G1
            || g2 != nnmap::G2 || no != nnmap::NO) {
            std::cerr << "Load: " << fn << " is not an NN-map model of this shape.\n";
            return false;
        }
        if (nnmap::GX > 0) {
            std::string tg; int gx = 0;
            if (!(f >> tg >> gx) || tg != "gx" || gx != nnmap::GX) { std::cerr << "Load: " << fn << ": head layer size differs.\n"; return false; }
        }
        if (nnmap::H3 > 0) {
            std::string tg; int h3 = 0;
            if (!(f >> tg >> h3) || tg != "h3" || h3 != nnmap::H3) { std::cerr << "Load: " << fn << ": per-point layer size differs.\n"; return false; }
        }
        if (nnmap::XI > 0) {
            std::string tg; int xi = 0;
            if (!(f >> tg >> xi) || tg != "xi" || xi != nnmap::XI) { std::cerr << "Load: " << fn << ": extra head inputs differ.\n"; return false; }
        }
        float* w = Flat();
        for (int i = 0; i < nnmap::NW; ++i) f >> w[i];
        std::string tag;
        if (!f || !(f >> tag) || tag != "map" || !(f >> P.map_range_m >> P.norm_m >> P.step_m >> P.step_rad)) {
            std::cerr << "Load: " << fn << " is truncated.\n";
            return false;
        }
        if (f >> tag && tag == "v_min") f >> P.v_min;
        return true;
    }
};
#endif  // NNLF / NNSLOT
