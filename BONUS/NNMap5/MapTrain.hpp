#pragma once
// Gradient training of the NN-map network (imitation / DAgger stage), simulator only. The forward pass here is
// nnmap::Forward (firmware/shared_with_simulator/nnmap.h) with its intermediate values kept; GradCheck() in train.cpp compares
// the gradient with finite differences.
#include "MapBrain.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace maptrain {
#ifdef NNLF
// NN-LineFit (JOB 6): the same loss on the small MLP of LfNet.hpp.
using namespace nnlf;
struct Sample { Inputs in; float tv, tw; };
constexpr float TURN_WEIGHT = 2.0f;
inline float LossGrad(const Weights& W, const Sample& s, Weights* grad, float* pv = nullptr, float* pw = nullptr) {
    float h1[H1], h2[H2], o[NO];
    for (int j = 0; j < H1; ++j) { float z = W.c1[j]; for (int i = 0; i < NI; ++i) z += s.in.x[i] * W.a1[i][j]; h1[j] = tanhf(z); }
    for (int j = 0; j < H2; ++j) { float z = W.c2[j]; for (int i = 0; i < H1; ++i) z += h1[i] * W.a2[i][j]; h2[j] = tanhf(z); }
    for (int k = 0; k < NO; ++k) { float z = W.c3[k]; for (int i = 0; i < H2; ++i) z += h2[i] * W.a3[i][k]; o[k] = z; }
    float sv = 1.0f / (1.0f + expf(-o[0])), tw = tanhf(o[1]);
    if (pv) *pv = sv;
    if (pw) *pw = tw;
    float ev = sv - s.tv, ew = tw - s.tw;
    float loss = ev * ev + TURN_WEIGHT * ew * ew;
    if (!grad) return loss;
    Weights& G = *grad;
    float dout[NO] = {2.0f * ev * sv * (1.0f - sv), 2.0f * TURN_WEIGHT * ew * (1.0f - tw * tw)};
    float d2[H2], d1[H1];
    for (int i = 0; i < H2; ++i) {
        float a = 0.0f;
        for (int k = 0; k < NO; ++k) { G.a3[i][k] += h2[i] * dout[k]; a += W.a3[i][k] * dout[k]; }
        d2[i] = a * (1.0f - h2[i] * h2[i]);
    }
    for (int k = 0; k < NO; ++k) G.c3[k] += dout[k];
    for (int i = 0; i < H1; ++i) {
        float a = 0.0f;
        for (int j = 0; j < H2; ++j) { G.a2[i][j] += h1[i] * d2[j]; a += W.a2[i][j] * d2[j]; }
        d1[i] = a * (1.0f - h1[i] * h1[i]);
    }
    for (int j = 0; j < H2; ++j) G.c2[j] += d2[j];
    for (int i = 0; i < NI; ++i) for (int j = 0; j < H1; ++j) G.a1[i][j] += s.in.x[i] * d1[j];
    for (int j = 0; j < H1; ++j) G.c1[j] += d1[j];
    return loss;
}
#elif defined(NNSLOT)
// NN-slot: the same loss on SlotNet.hpp's network (forward + gradient live there).
using namespace nnslot;
struct Sample { Inputs in; float tv, tw; };
inline float LossGrad(const Weights& W, const Sample& s, Weights* grad, float* pv = nullptr, float* pw = nullptr) {
    return nnslot::LossGrad(W, s.in, s.tv, s.tw, grad, pv, pw);
}
#else
using namespace nnmap;

struct Sample {
    Inputs in;
    float tv, tw;  // teacher: speed / top speed (0..1), turn rate / omega_max (-1..1)
};

constexpr float TURN_WEIGHT = 2.0f;  // steering matters more than the exact speed

// Loss of one sample; adds d(loss)/d(weights) to grad when grad != nullptr. Also returns the predictions.
inline float LossGrad(const Weights& W, const Sample& s, Weights* grad, float* pv = nullptr, float* pw = nullptr) {
    const Inputs& in = s.in;
    static thread_local float h1[NP][H1], h2[NP][H2];
#if NNMAP_H3 > 0
    static thread_local float h3[NP][H3];
#endif
    float mx[HP], mean[HP];
    int arg[HP];
    for (int j = 0; j < HP; ++j) { mx[j] = -2.0f; mean[j] = 0.0f; arg[j] = 0; }
    for (int p = 0; p < in.n; ++p) {
        for (int j = 0; j < H1; ++j) {
            float z = W.c1[j];
            for (int i = 0; i < FI; ++i) z += in.p[p][i] * W.a1[i][j];
            h1[p][j] = tanhf(z);
        }
        for (int j = 0; j < H2; ++j) {
            float z = W.c2[j];
            for (int i = 0; i < H1; ++i) z += h1[p][i] * W.a2[i][j];
            float h = tanhf(z);
            h2[p][j] = h;
#if NNMAP_H3 == 0
            if (h > mx[j]) { mx[j] = h; arg[j] = p; }
            mean[j] += h;
#endif
        }
#if NNMAP_H3 > 0
        for (int j = 0; j < H3; ++j) {
            float z = W.c3p[j];
            for (int i = 0; i < H2; ++i) z += h2[p][i] * W.a3p[i][j];
            float h = tanhf(z);
            h3[p][j] = h;
            if (h > mx[j]) { mx[j] = h; arg[j] = p; }
            mean[j] += h;
        }
#endif
    }
    float x[HI];
    float invn = in.n > 0 ? 1.0f / (float)in.n : 0.0f;
    for (int j = 0; j < HP; ++j) { x[j] = in.n > 0 ? mx[j] : 0.0f; x[HP + j] = mean[j] * invn; }
    x[2 * HP] = in.wheels[0]; x[2 * HP + 1] = in.wheels[1];
    for (int i = 0; i < XI; ++i) x[2 * HP + 2 + i] = in.extra[i];
    float u1[G1], u2[G2], o[NO];
    for (int j = 0; j < G1; ++j) { float z = W.d1[j]; for (int i = 0; i < HI; ++i) z += x[i] * W.g1[i][j]; u1[j] = tanhf(z); }
    for (int j = 0; j < G2; ++j) { float z = W.d2[j]; for (int i = 0; i < G1; ++i) z += u1[i] * W.g2[i][j]; u2[j] = tanhf(z); }
#if NNMAP_GX > 0
    float ux[GX];
    for (int j = 0; j < GX; ++j) { float z = W.dxb[j]; for (int i = 0; i < G2; ++i) z += u2[i] * W.gx[i][j]; ux[j] = tanhf(z); }
    const float* ul = ux;
#else
    const float* ul = u2;
#endif
    for (int k = 0; k < NO; ++k) { float z = W.d3[k]; for (int i = 0; i < GL; ++i) z += ul[i] * W.g3[i][k]; o[k] = z; }
    float sv = 1.0f / (1.0f + expf(-o[0])), tw = tanhf(o[1]);
    if (pv) *pv = sv;
    if (pw) *pw = tw;
    float ev = sv - s.tv, ew = tw - s.tw;
    float loss = ev * ev + TURN_WEIGHT * ew * ew;
    if (!grad) return loss;

    Weights& G = *grad;
    float dout[NO] = {2.0f * ev * sv * (1.0f - sv), 2.0f * TURN_WEIGHT * ew * (1.0f - tw * tw)};
    float du2[G2], du1[G1], dx[HI];
#if NNMAP_GX > 0
    float dux[GX];
    for (int i = 0; i < GX; ++i) {
        float a = 0.0f;
        for (int k = 0; k < NO; ++k) { G.g3[i][k] += ux[i] * dout[k]; a += W.g3[i][k] * dout[k]; }
        dux[i] = a * (1.0f - ux[i] * ux[i]);
    }
    for (int i = 0; i < G2; ++i) {
        float a = 0.0f;
        for (int j = 0; j < GX; ++j) { G.gx[i][j] += u2[i] * dux[j]; a += W.gx[i][j] * dux[j]; }
        du2[i] = a * (1.0f - u2[i] * u2[i]);
    }
    for (int j = 0; j < GX; ++j) G.dxb[j] += dux[j];
#else
    for (int i = 0; i < G2; ++i) {
        float a = 0.0f;
        for (int k = 0; k < NO; ++k) { G.g3[i][k] += u2[i] * dout[k]; a += W.g3[i][k] * dout[k]; }
        du2[i] = a * (1.0f - u2[i] * u2[i]);
    }
#endif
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
        dx[i] = a;
    }
    for (int j = 0; j < G1; ++j) G.d1[j] += du1[j];
    if (in.n == 0) return loss;
    // Pooling: max sends its gradient to the arg-max point only, mean to every point.
    for (int p = 0; p < in.n; ++p) {
        float dz2[H2];
#if NNMAP_H3 > 0
        float dz3[H3];
        for (int j = 0; j < H3; ++j) {
            float g = dx[HP + j] * invn + (arg[j] == p ? dx[j] : 0.0f);
            dz3[j] = g * (1.0f - h3[p][j] * h3[p][j]);
        }
        for (int i = 0; i < H2; ++i) {
            float a = 0.0f;
            for (int j = 0; j < H3; ++j) { G.a3p[i][j] += h2[p][i] * dz3[j]; a += W.a3p[i][j] * dz3[j]; }
            dz2[i] = a * (1.0f - h2[p][i] * h2[p][i]);
        }
        for (int j = 0; j < H3; ++j) G.c3p[j] += dz3[j];
#else
        for (int j = 0; j < H2; ++j) {
            float g = dx[H2 + j] * invn + (arg[j] == p ? dx[j] : 0.0f);
            dz2[j] = g * (1.0f - h2[p][j] * h2[p][j]);
        }
#endif
        float dz1[H1];
        for (int i = 0; i < H1; ++i) {
            float a = 0.0f;
            for (int j = 0; j < H2; ++j) { G.a2[i][j] += h1[p][i] * dz2[j]; a += W.a2[i][j] * dz2[j]; }
            dz1[i] = a * (1.0f - h1[p][i] * h1[p][i]);
        }
        for (int j = 0; j < H2; ++j) G.c2[j] += dz2[j];
        for (int i = 0; i < FI; ++i)
            for (int j = 0; j < H1; ++j) G.a1[i][j] += in.p[p][i] * dz1[j];
        for (int j = 0; j < H1; ++j) G.c1[j] += dz1[j];
    }
    return loss;
}

#endif  // NNLF / NNSLOT

struct Adam {
    std::vector<float> m, v;
    int t = 0;
    float b1 = 0.9f, b2 = 0.999f, eps = 1e-8f;
    explicit Adam(int n = net::NW) : m(n, 0.0f), v(n, 0.0f) {}
    // w -= lr * adam(g); for ascent pass -g.
    void Step(float* w, const float* g, int n, float lr) {
        ++t;
        float c1 = 1.0f - std::pow(b1, (float)t), c2 = 1.0f - std::pow(b2, (float)t);
        for (int i = 0; i < n; ++i) {
            m[i] = b1 * m[i] + (1.0f - b1) * g[i];
            v[i] = b2 * v[i] + (1.0f - b2) * g[i] * g[i];
            w[i] -= lr * (m[i] / c1) / (std::sqrt(v[i] / c2) + eps);
        }
    }
};

}  // namespace maptrain
