// nnlf.h - NN-LineFit (MODE NN-LineFit): a small network whose inputs are LineFit's OUTPUTS, ported 1:1 from
// NNMap/LfNet.hpp (the simulator's -DNNLF build). Plain C++ (no Arduino, no heap): compiled into the firmware AND
// into tools/equiv/equiv_test.cpp (CTRL_NNLF), which checks it tick by tick against the simulator.
// BuildInputs is a template over the LineFit object, so the same code takes fw::LineFitCtrl or the sim's
// LineFitBrain (same member names). Namespace lfnet (the sim's LfNet.hpp has its own nnlf namespace; the equivalence
// test links both and compares them).
//   inputs (NI = 10): axis known, heading error / 0.5 rad, centre error / 5 cm, left / right wall distance / 20 cm,
//   front reading / 1 m, fit quality, walls seen / 2, left / right encoder speed / top speed.
//   network 10 -> 16 -> 16 -> 2 (tanh, tanh, linear), outputs mapped by nnmap::Wheels (as NN-map).
#ifndef NNLF_H_INCLUDED
#define NNLF_H_INCLUDED
#include <math.h>

namespace lfnet {
constexpr int NI = 10, H1 = 16, H2 = 16, NO = 2;
struct Weights { float a1[NI][H1]; float c1[H1]; float a2[H1][H2]; float c2[H2]; float a3[H2][NO]; float c3[NO]; };
constexpr int NW = (int)(sizeof(Weights) / sizeof(float));  // 482
struct Inputs { float x[NI]; };

inline void Forward(const Weights& W, const Inputs& in, float out[NO]) {
    float h1[H1], h2[H2];
    for (int j = 0; j < H1; ++j) { float z = W.c1[j]; for (int i = 0; i < NI; ++i) z += in.x[i] * W.a1[i][j]; h1[j] = tanhf(z); }
    for (int j = 0; j < H2; ++j) { float z = W.c2[j]; for (int i = 0; i < H1; ++i) z += h1[i] * W.a2[i][j]; h2[j] = tanhf(z); }
    for (int k = 0; k < NO; ++k) { float z = W.c3[k]; for (int i = 0; i < H2; ++i) z += h2[i] * W.a3[i][k]; out[k] = z; }
}

inline float Min(float a, float b) { return a < b ? a : b; }
inline float Max(float a, float b) { return a > b ? a : b; }
inline float Clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// = LfNet.hpp MapBrain::BuildInputs. d: this tick's (glitch-filtered) readings; enc: this tick's encoder speeds.
template <class LF>
inline void BuildInputs(const LF& lf, const float d[3], float enc_l, float enc_r, float top_speed, Inputs& in) {
    const float kPi = 3.14159265359f;  // not "PI": Arduino.h defines PI as a macro
    float rel = lf.axis_known ? LF::Wrap(lf.oth - lf.axis) : 0.0f;
    float left = -1.0f, right = -1.0f;
    if (lf.axis_known && fabsf(rel) < 0.6f) {
        for (int i = 0; i < 3; ++i) {
            if (i == lf.center_idx || d[i] >= lf.max_point_range_m) continue;
            float a = rel + lf.mounts[i].angle_deg * (kPi / 180.0f);
            if (fabsf(sinf(a)) <= 0.3f) continue;
            float lat = d[i] * sinf(a);
            if (lat > 0.0f) left = left < 0.0f ? lat : Min(left, lat);
            else right = right < 0.0f ? -lat : Min(right, -lat);
        }
    }
    float ce = 0.0f;
    if (left > 0.0f && right > 0.0f) ce = 0.5f * (left - right);
    else if (left > 0.0f && lf.corridor_half > 0.0f) ce = left - lf.corridor_half;
    else if (right > 0.0f && lf.corridor_half > 0.0f) ce = lf.corridor_half - right;
    float q = Max(lf.LineQuality(lf.left_line), lf.LineQuality(lf.right_line));
    float x[NI] = {lf.axis_known ? 1.0f : 0.0f, rel / 0.5f, Clamp(ce / 0.05f, -3.0f, 3.0f),
                   left > 0.0f ? Min(left, 0.5f) / 0.2f : 2.5f, right > 0.0f ? Min(right, 0.5f) / 0.2f : 2.5f,
                   Min(d[lf.center_idx], 1.3f), q, 0.5f * (float)lf.walls_seen,
                   enc_l / top_speed, enc_r / top_speed};
    for (int i = 0; i < NI; ++i) in.x[i] = x[i];
}
}  // namespace lfnet
#endif  // NNLF_H_INCLUDED
