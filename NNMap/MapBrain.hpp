#pragma once
#ifdef NNLF
#include "LfNet.hpp"  // JOB 6 experiment: NN-LineFit instead of NN-map (same interface)
#elif defined(NNSLOT)
#include "SlotNet.hpp"  // experiment: one own small layer per point slot, no pooling (docs/results/nnslot)
#else
// MapBrain: the NN-map controller in the simulator. The network, the point map and the output mapping are
// firmware/shared_with_simulator/nnmap.h (included, not copied), so the simulator runs the robot's code.
#include "Types.hpp"
#include "SimConfig.hpp"
#include "../firmware/shared_with_simulator/nnmap.h"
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

// Timing experiment (cfg.nnmap_map_timing 1/2, docs/results/nnmap_timing), simulator only. Each sensor keeps its own
// ring of K-1 points (odometry frame) plus its newest point; a point is added only from a NEW reading (fc_new) and stored
// once the robot moved step_m / turned step_rad since that sensor's last stored point. Odometry runs every tick, so
// Build() moves every point into the current robot frame; age = time since the reading / age_s.
struct TimedMemory {
    static constexpr int K = nnmap::K, S = nnmap::S;
    float ox = 0, oy = 0, oth = 0, t = 0;
    float cx[S], cy[S], ct[S]; unsigned char cvalid[S], have[S];
    float px[S][K - 1], py[S][K - 1], pt[S][K - 1]; unsigned char pvalid[S][K - 1];
    int head[S], stored[S];
    float snap_x[S], snap_y[S], snap_th[S];
    // frozen view (mode 2): the pose and clock of the last new reading
    float fx = 0, fy = 0, fth = 0, ft = 0;

    void Reset() {
        ox = oy = oth = t = 0; fx = fy = fth = ft = 0;
        for (int i = 0; i < S; ++i) { have[i] = 0; head[i] = stored[i] = 0; snap_x[i] = snap_y[i] = snap_th[i] = 0; }
    }
    static float Wrap(float a) { if (a > 3.14159265f) a -= 6.28318531f; if (a < -3.14159265f) a += 6.28318531f; return a; }

    void Observe(const nnmap::Params& P, const float dists[S], const bool* fresh, float enc_l, float enc_r, float dt) {
        float v = 0.5f * (enc_l + enc_r), w = (enc_r - enc_l) / P.track_w;
        float thm = oth + 0.5f * w * dt;
        ox += v * cosf(thm) * dt; oy += v * sinf(thm) * dt; oth = Wrap(oth + w * dt);
        t += dt;
        float c = cosf(oth), s = sinf(oth);
        bool any = false;
        for (int i = 0; i < S; ++i) {
            if (have[i] && fresh && !fresh[i]) continue;  // held reading: no new point
            any = true;
            float d = dists[i];
            unsigned char ok = d < P.map_range_m ? 1 : 0;
            if (!ok) d = P.map_range_m;
            float lx = P.sx[i] + d * cosf(P.sa[i]), ly = P.sy[i] + d * sinf(P.sa[i]);
            cx[i] = ox + c * lx - s * ly; cy[i] = oy + s * lx + c * ly; ct[i] = t; cvalid[i] = ok;
            if (!have[i] || hypotf(ox - snap_x[i], oy - snap_y[i]) >= P.step_m || fabsf(Wrap(oth - snap_th[i])) >= P.step_rad) {
                int h = head[i];
                px[i][h] = cx[i]; py[i][h] = cy[i]; pt[i][h] = t; pvalid[i][h] = ok;
                head[i] = (h + 1) % (K - 1);
                if (stored[i] < K - 1) ++stored[i];
                snap_x[i] = ox; snap_y[i] = oy; snap_th[i] = oth;
            }
            have[i] = 1;
        }
        if (any) { fx = ox; fy = oy; fth = oth; ft = t; }
    }

    // Same layout as nnmap::Memory::Build: newest point of each sensor (slot 0..S-1), then stored points newest first
    // (a just-stored point appears twice, as in Memory).
    void Build(const nnmap::Params& P, float age_s, bool frozen, float enc_l, float enc_r, nnmap::Inputs& in) const {
        float bx = frozen ? fx : ox, by = frozen ? fy : oy, bth = frozen ? fth : oth, bt = frozen ? ft : t;
        float c = cosf(bth), s = sinf(bth), inv = 1.0f / P.norm_m;
        int n = 0;
        auto put = [&](float wx, float wy, float tt, unsigned char ok) {
            float dx = wx - bx, dy = wy - by;
            in.p[n][0] = (c * dx + s * dy) * inv;
            in.p[n][1] = (-s * dx + c * dy) * inv;
            in.p[n][2] = std::min(2.0f, (bt - tt) / age_s);
            in.p[n][3] = ok ? 1.0f : 0.0f;
            ++n;
        };
        for (int i = 0; i < S; ++i) if (have[i]) put(cx[i], cy[i], ct[i], cvalid[i]);
        for (int k = 0; k < K - 1; ++k)
            for (int i = 0; i < S; ++i) {
                if (k >= stored[i]) continue;
                int slot = (head[i] - 1 - k + 2 * (K - 1)) % (K - 1);
                put(px[i][slot], py[i][slot], pt[i][slot], pvalid[i][slot]);
            }
        in.n = n;
        in.wheels[0] = enc_l / P.top_speed;
        in.wheels[1] = enc_r / P.top_speed;
#if NNMAP_XI > 0
        for (int i = 0; i < nnmap::XI; ++i) in.extra[i] = 0.0f;
#endif
    }
};

struct MapBrain {
    HardwareParams hw;
    int timing = 0;               // cfg.nnmap_map_timing (experiment; 0 = the robot's Memory)
    float age_s = 1.218f;
    const bool* fc_new_ptr = nullptr;  // set by Robot::Step under fixed_clock: which readings are new this tick
    TimedMemory tmem;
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
        timing = cfg.nnmap_map_timing; age_s = cfg.nnmap_age_s;
        if (cfg.nnmap_v_min > 0.0f) P.v_min = cfg.nnmap_v_min;  // JOB 10 (saved in the model)  // history spacing (experiments; saved in the model)
        for (int i = 0; i < 3; ++i) {
            P.sx[i] = cfg.sensors[i].x_m; P.sy[i] = cfg.sensors[i].y_m;
            P.sa[i] = cfg.sensors[i].angle_deg * PI_F / 180.0f;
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

    void ResetState() { mem.Reset(); tmem.Reset(); last_enc_l = last_enc_r = 0.0f; last_out[0] = last_out[1] = 0.0f; }

    // Every tick, whatever drives (also while a teacher drives in training).
    void Observe(const float dists[3], float enc_l, float enc_r, float dt) {
        if (timing) tmem.Observe(P, dists, fc_new_ptr, enc_l, enc_r, dt);
        else mem.Observe(P, dists, enc_l, enc_r, dt);
        last_enc_l = enc_l; last_enc_r = enc_r;
    }

    void BuildInputs(nnmap::Inputs& in) const {
        if (timing) tmem.Build(P, age_s, timing == 2, last_enc_l, last_enc_r, in);
        else mem.Build(P, last_enc_l, last_enc_r, in);
    }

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
