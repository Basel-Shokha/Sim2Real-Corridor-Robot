// nnmap.h - the NN-map controller (docs/design_nn_map.md), shared by the simulator (NNMap/) and the firmware.
//
// The network does not see only this instant's three readings: it sees a small MAP of where the sensors hit a wall
// recently, drawn around the car (origin = drive-axle midpoint, x forward, y left).
//
// 1. ODOMETRY. The wheel encoders give the pose change of each tick; the pose is integrated in an odometry frame
//    (starts at 0,0,0 where the robot was placed). It drifts, but over the last ~20 cm it is accurate enough.
// 2. POINTS. Every reading is a point: sensor position + reading x sensor direction. A reading beyond map_range_m
//    (no wall there) becomes a point at map_range_m on the sensor axis flagged valid = 0, so "open here" is
//    information, not missing data.
// 3. MEMORY. This tick's three points are always in the map. A copy of them is STORED each time the robot has
//    driven step_m or turned step_rad since the last stored set, keeping the last K-1 sets: the map then covers the
//    same stretch of wall at any speed (at 0.156 m/s and 25 ms, 20 sets one per tick would cover only 8 cm).
// 4. NETWORK (PointNet, Qi et al. 2017). Each point (x, y in the CURRENT robot frame / norm_m, age, valid) goes
//    through the same small net 4 -> 16 -> 16 (tanh); max and mean over all points give 32 numbers that do not
//    depend on the order of the points; with the two wheel speeds (encoders / top speed) they go through
//    34 -> 24 -> 16 -> 2 (tanh, tanh, linear).
// 5. OUTPUT. speed v = top * sigmoid(out0) (0..top: it cannot ask for reverse), turn rate w = w_max * tanh(out1),
//    wheels v -/+ w * track / 2, scaled down together if one would exceed the top speed (keeps the curve).
//    Then the usual steer smoothing and NoReverse, exactly as for the other controllers.
//
// Plain C++ (no Arduino, no heap): the simulator includes THIS file, so sim and robot run the same code.
#pragma once
#ifndef NNMAP_H_INCLUDED  // also guards a second copy of this file (firmware/robot_fw_run25_nnmap/nnmap.h)
#define NNMAP_H_INCLUDED
#include <math.h>
#include <string.h>

namespace nnmap {

// Sizes. The NNMAP_* macros exist for simulator experiments only (docs/results/nnmap_*); the firmware never sets them.
#ifndef NNMAP_K
#define NNMAP_K 20
#endif
#ifndef NNMAP_H1
#define NNMAP_H1 16
#endif
#ifndef NNMAP_H2
#define NNMAP_H2 16
#endif
#ifndef NNMAP_H3
#define NNMAP_H3 0               // > 0: a third shared per-point layer of this size (experiments only)
#endif
#ifndef NNMAP_G1
#define NNMAP_G1 24
#endif
#ifndef NNMAP_G2
#define NNMAP_G2 16
#endif
#ifndef NNMAP_GX
#define NNMAP_GX 0               // > 0: one more head layer of this size after G2 (experiments only)
#endif
constexpr int K = NNMAP_K;       // point sets in the map: this tick's + K-1 stored
constexpr int S = 5;             // BONUS: 0 right 45, 1 front, 2 left 45, 3 right 90, 4 left 90 (the 3 real ones first)
constexpr int NP = K * S;        // points
constexpr int FI = 4;            // per-point inputs: x, y, age, valid
constexpr int H1 = NNMAP_H1, H2 = NNMAP_H2;  // shared per-point layers
constexpr int H3 = NNMAP_H3;
constexpr int HP = H3 > 0 ? H3 : H2;  // width of the last per-point layer (what is pooled)
#ifndef NNMAP_XI
#define NNMAP_XI 0               // > 0: extra head inputs (experiments only, docs/results/nnmap_center): side balance
#endif
constexpr int XI = NNMAP_XI;
constexpr int HI = 2 * HP + 2 + XI;  // head input: max pool + mean pool + 2 wheel speeds (+ XI extras)
constexpr int G1 = NNMAP_G1, G2 = NNMAP_G2, NO = 2;
constexpr int GX = NNMAP_GX;
constexpr int GL = GX > 0 ? GX : G2;  // size of the last hidden head layer

struct Weights {  // order = order in the model file
    float a1[FI][H1]; float c1[H1];
    float a2[H1][H2]; float c2[H2];
#if NNMAP_H3 > 0
    float a3p[H2][H3]; float c3p[H3];
#endif
    float g1[HI][G1]; float d1[G1];
    float g2[G1][G2]; float d2[G2];
#if NNMAP_GX > 0
    float gx[G2][GX]; float dxb[GX];
#endif
    float g3[GL][NO]; float d3[NO];
};
constexpr int NW = (int)(sizeof(Weights) / sizeof(float));

struct Params {
    float top_speed = 0.156f;   // m/s, wheel speed that out0 -> 1 maps to (and the encoder input scale)
    float v_top = 0.0f;         // simulator experiments only: forward top speed (0 = top_speed)
    float wheel_max = 0.0f;     // simulator experiments only: wheel ceiling of the rescale (0 = top_speed)
    float v_min = 0.0f;         // simulator experiments only (JOB 10): speed = v_min + (top - v_min) * sigmoid (0 = as before)
    float track_w = 0.1242f;    // m, for v/w -> wheels and for odometry
    float omega_max = 2.5f;     // rad/s at tanh(out1) = 1 (default: turning in place at top speed)
    float sx[S] = {0.10076f, 0.105f, 0.09864f, 0.06f, 0.06f};   // sensor positions (m, robot frame)
    float sy[S] = {-0.01024f, 0.0f, 0.00812f, -0.07f, 0.07f};    // BONUS side sensors on the body edges
    float sa[S] = {-0.785398f, 0.0f, 0.785398f, -1.570796f, 1.570796f};  // sensor directions (rad, CCW)
    float map_range_m = 1.0f;   // readings at or beyond this are "no wall" points
    float norm_m = 0.5f;        // point coordinates are divided by this
    float step_m = 0.01f;       // store a point set every step_m driven ...
    float step_rad = 0.05f;     // ... or step_rad turned
};

// Points of the map in the current robot frame, ready for the network.
struct Inputs {
    int n = 0;                  // points in use (3 at the first tick, NP once the memory is full)
    float p[NP][FI];
    float wheels[2];
    float extra[XI > 0 ? XI : 1];  // NNMAP_XI experiments: [0] side balance, [1] both side walls seen
};

struct Memory {
    float ox = 0, oy = 0, oth = 0;          // odometry pose
    float snap_x = 0, snap_y = 0, snap_th = 0;
    int stored = 0, head = 0;               // ring of K-1 stored sets; head = next slot to write
    float px[K - 1][S], py[K - 1][S];       // odometry frame
    unsigned char valid[K - 1][S];
    float cx[S], cy[S];                     // this tick's points (odometry frame)
    unsigned char cvalid[S];

    void Reset() { ox = oy = oth = 0; snap_x = snap_y = snap_th = 0; stored = 0; head = 0; }

    // Once per control tick, whatever drives: encoders (m/s, motion of the last tick), filtered ToF readings (m).
    void Observe(const Params& P, const float dists[S], float enc_l, float enc_r, float dt) {
        float v = 0.5f * (enc_l + enc_r), w = (enc_r - enc_l) / P.track_w;
        float thm = oth + 0.5f * w * dt;
        ox += v * cosf(thm) * dt; oy += v * sinf(thm) * dt; oth += w * dt;
        if (oth > 3.14159265f) oth -= 6.28318531f;
        if (oth < -3.14159265f) oth += 6.28318531f;
        float c = cosf(oth), s = sinf(oth);
        for (int i = 0; i < S; ++i) {
            float d = dists[i];
            unsigned char ok = d < P.map_range_m ? 1 : 0;
            if (!ok) d = P.map_range_m;
            float lx = P.sx[i] + d * cosf(P.sa[i]), ly = P.sy[i] + d * sinf(P.sa[i]);
            cx[i] = ox + c * lx - s * ly; cy[i] = oy + s * lx + c * ly; cvalid[i] = ok;
        }
        float dth = oth - snap_th;
        if (dth > 3.14159265f) dth -= 6.28318531f;
        if (dth < -3.14159265f) dth += 6.28318531f;
        if (stored == 0 || hypotf(ox - snap_x, oy - snap_y) >= P.step_m || fabsf(dth) >= P.step_rad) {
            for (int i = 0; i < S; ++i) { px[head][i] = cx[i]; py[head][i] = cy[i]; valid[head][i] = cvalid[i]; }
            head = (head + 1) % (K - 1);
            if (stored < K - 1) ++stored;
            snap_x = ox; snap_y = oy; snap_th = oth;
        }
    }

    // The map in the current robot frame. Age: 0 = this tick, 1 = oldest possible stored set.
    void Build(const Params& P, float enc_l, float enc_r, Inputs& in) const {
        float c = cosf(oth), s = sinf(oth), inv = 1.0f / P.norm_m;
        int n = 0;
        auto put = [&](float wx, float wy, float age, unsigned char ok) {
            float dx = wx - ox, dy = wy - oy;
            in.p[n][0] = (c * dx + s * dy) * inv;
            in.p[n][1] = (-s * dx + c * dy) * inv;
            in.p[n][2] = age;
            in.p[n][3] = ok ? 1.0f : 0.0f;
            ++n;
        };
        for (int i = 0; i < S; ++i) put(cx[i], cy[i], 0.0f, cvalid[i]);
        for (int k = 0; k < stored; ++k) {  // newest first
            int slot = (head - 1 - k + 2 * (K - 1)) % (K - 1);
            float age = (float)(k + 1) / (float)(K - 1);
            for (int i = 0; i < S; ++i) put(px[slot][i], py[slot][i], age, valid[slot][i]);
        }
        in.n = n;
        in.wheels[0] = enc_l / P.top_speed;
        in.wheels[1] = enc_r / P.top_speed;
#if NNMAP_XI > 0
        // Side balance from THIS tick's right (0) and left (2) hits, robot frame, /norm_m: their lateral positions
        // are about -d_right and +d_left, so the mean is the offset from the middle (> 0: robot right of the middle).
        bool both = cvalid[0] && cvalid[2];
        in.extra[0] = both ? 0.5f * (in.p[0][1] + in.p[2][1]) : 0.0f;
        if (XI > 1) in.extra[1] = both ? 1.0f : 0.0f;
        for (int i = 2; i < XI; ++i) in.extra[i] = 0.0f;
#endif
    }
};

// Network: raw outputs (out0 -> speed through sigmoid, out1 -> turn through tanh).
inline void Forward(const Weights& W, const Inputs& in, float out[NO]) {
    float mx[HP], mean[HP];
    for (int j = 0; j < HP; ++j) { mx[j] = -2.0f; mean[j] = 0.0f; }
    for (int p = 0; p < in.n; ++p) {
        float h1[H1];
        for (int j = 0; j < H1; ++j) {
            float z = W.c1[j];
            for (int i = 0; i < FI; ++i) z += in.p[p][i] * W.a1[i][j];
            h1[j] = tanhf(z);
        }
#if NNMAP_H3 > 0
        float h2[H2];
        for (int j = 0; j < H2; ++j) {
            float z = W.c2[j];
            for (int i = 0; i < H1; ++i) z += h1[i] * W.a2[i][j];
            h2[j] = tanhf(z);
        }
        for (int j = 0; j < H3; ++j) {
            float z = W.c3p[j];
            for (int i = 0; i < H2; ++i) z += h2[i] * W.a3p[i][j];
            float h = tanhf(z);
            if (h > mx[j]) mx[j] = h;
            mean[j] += h;
        }
#else
        for (int j = 0; j < H2; ++j) {
            float z = W.c2[j];
            for (int i = 0; i < H1; ++i) z += h1[i] * W.a2[i][j];
            float h = tanhf(z);
            if (h > mx[j]) mx[j] = h;
            mean[j] += h;
        }
#endif
    }
    float x[HI];
    float invn = in.n > 0 ? 1.0f / (float)in.n : 0.0f;
    for (int j = 0; j < HP; ++j) { x[j] = in.n > 0 ? mx[j] : 0.0f; x[HP + j] = mean[j] * invn; }
    x[2 * HP] = in.wheels[0]; x[2 * HP + 1] = in.wheels[1];
    for (int i = 0; i < XI; ++i) x[2 * HP + 2 + i] = in.extra[i];
    float u1[G1], u2[G2];
    for (int j = 0; j < G1; ++j) { float z = W.d1[j]; for (int i = 0; i < HI; ++i) z += x[i] * W.g1[i][j]; u1[j] = tanhf(z); }
    for (int j = 0; j < G2; ++j) { float z = W.d2[j]; for (int i = 0; i < G1; ++i) z += u1[i] * W.g2[i][j]; u2[j] = tanhf(z); }
#if NNMAP_GX > 0
    float ux[GX];
    for (int j = 0; j < GX; ++j) { float z = W.dxb[j]; for (int i = 0; i < G2; ++i) z += u2[i] * W.gx[i][j]; ux[j] = tanhf(z); }
    const float* ul = ux;
#else
    const float* ul = u2;
#endif
    for (int k = 0; k < NO; ++k) { float z = W.d3[k]; for (int i = 0; i < GL; ++i) z += ul[i] * W.g3[i][k]; out[k] = z; }
}

// Raw outputs -> wheel targets (m/s), before steer smoothing / NoReverse.
// sat (optional): set when the rescale cut the requested turn (a wheel at the ceiling).
inline void Wheels(const Params& P, const float out[NO], float& v_l, float& v_r, bool* sat = 0) {
    const float vt = P.v_top > 0.0f ? P.v_top : P.top_speed;
    const float wm = P.wheel_max > 0.0f ? P.wheel_max : P.top_speed;
    float v = P.v_min > 0.0f ? P.v_min + (vt - P.v_min) / (1.0f + expf(-out[0])) : vt / (1.0f + expf(-out[0]));
    float w = P.omega_max * tanhf(out[1]);
    v_l = v - 0.5f * w * P.track_w;
    v_r = v + 0.5f * w * P.track_w;
    float m = fabsf(v_l) > fabsf(v_r) ? fabsf(v_l) : fabsf(v_r);
    if (m > wm) { float k = wm / m; v_l *= k; v_r *= k; }
    if (sat) *sat = fabsf(0.5f * w * P.track_w - 0.5f * (v_r - v_l)) > 0.002f;  // > 2 mm/s of the requested turn lost
}

}  // namespace nnmap
#endif  // NNMAP_H_INCLUDED
