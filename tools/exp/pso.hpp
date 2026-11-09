#pragma once
// pso.hpp - particle swarm optimisation as an alternative to the GA in PID/train.cpp and LineFit/train.cpp (JOB 5).
//
// Same population (64), same initial population (the start model + 63 mutated copies, exactly as the GA starts),
// same per-generation evaluation (EvaluateOnTracks, curriculum weights, gen-dependent wall jitter) and the same
// checkpoint rule; only the update differs: each particle moves with
//   v = w v + c1 r1 (pbest - x) + c2 r2 (gbest - x),   x = clamp(x + v)
// in a normalised parameter space (log of every gain, so a gain of 0.01 and of 10 move alike), velocity clamped to
// 20 % of each range. w 0.72, c1 = c2 = 1.49 (Clerc & Kennedy constriction values). pbest/gbest keep the fitness they
// were measured with (the classic algorithm; the GA instead re-tests its champion every generation).
#include <algorithm>
#include <cmath>
#include <random>
#include <type_traits>
#include <vector>

namespace pso {

template <class B, class = void> struct IsPid : std::false_type {};
template <class B> struct IsPid<B, std::void_t<decltype(std::declval<B>().kp)>> : std::true_type {};

template <class B, class = void> struct HasHPid : std::false_type {};
template <class B> struct HasHPid<B, std::void_t<decltype(std::declval<B>().heading_pid)>> : std::true_type {};
template <class B> bool HPid(const B& b) { if constexpr (HasHPid<B>::value) return b.heading_pid; else { (void)b; return false; } }
template <class B> bool Ransac(const B& b) { if constexpr (HasHPid<B>::value) return b.fit_method == 2; else { (void)b; return false; } }

struct Dim { float lo, hi; };  // bounds in the normalised (log) space

template <class B> std::vector<Dim> Dims(const B& b) {
    if constexpr (IsPid<B>::value) {
        std::vector<Dim> d = {{std::log(1e-3f), std::log(20.0f)}, {std::log(1e-4f), std::log(20.0f)}, {std::log(1e-4f), std::log(20.0f)}};
        if (b.train_base_speed) d.push_back({0.2f, 1.0f});
        return d;
    } else {
        std::vector<Dim> d = {{std::log(1e-3f), std::log(20.0f)}, {std::log(1e-3f), std::log(100.0f)},
                              b.window_m > 0.0f ? Dim{std::log(0.05f), std::log(3.0f)} : Dim{std::log(0.2f), std::log(10.0f)}};
        if (HPid(b)) { d.push_back({std::log(1e-3f), std::log(20.0f)}); d.push_back({std::log(1e-4f), std::log(5.0f)}); }
        if (Ransac(b)) d.push_back({std::log(0.002f), std::log(0.05f)});
        return d;
    }
}

template <class B> std::vector<float> Get(const B& b) {
    auto L = [](float v, float floor) { return std::log(std::max(v, floor)); };
    if constexpr (IsPid<B>::value) {
        std::vector<float> x = {L(b.kp, 1e-3f), L(b.ki, 1e-4f), L(b.kd, 1e-4f)};
        if (b.train_base_speed) x.push_back(b.base_speed_frac);
        return x;
    } else {
        std::vector<float> x = {L(b.k_heading, 1e-3f), L(b.k_center, 1e-3f), L(b.window_m > 0.0f ? b.window_m : b.window_s, 0.05f)};
        if constexpr (HasHPid<B>::value) {
            if (b.heading_pid) { x.push_back(L(b.ki_heading, 1e-3f)); x.push_back(L(b.kd_heading, 1e-4f)); }
            if (b.fit_method == 2) x.push_back(L(b.ransac_thr_m, 0.002f));
        }
        return x;
    }
}

template <class B> void Set(B& b, const std::vector<float>& x) {
    if constexpr (IsPid<B>::value) {
        b.kp = std::exp(x[0]); b.ki = std::exp(x[1]); b.kd = std::exp(x[2]);
        if (b.train_base_speed) b.base_speed_frac = x[3];
    } else {
        b.k_heading = std::exp(x[0]); b.k_center = std::exp(x[1]);
        (b.window_m > 0.0f ? b.window_m : b.window_s) = std::exp(x[2]);
        if constexpr (HasHPid<B>::value) {
            size_t k = 3;
            if (b.heading_pid) { b.ki_heading = std::exp(x[k++]); b.kd_heading = std::exp(x[k++]); }
            if (b.fit_method == 2) b.ransac_thr_m = std::exp(x[k++]);
        }
    }
}

struct State {
    std::vector<Dim> dims;
    std::vector<std::vector<float>> x, v, pbest;
    std::vector<float> pbest_f;
    std::vector<float> gbest;
    float gbest_f = -1e30f;
    float w = 0.72f, c1 = 1.49f, c2 = 1.49f;

    template <class Cand> void Init(const std::vector<Cand>& pop) {
        dims = Dims(pop[0].brain);
        for (const auto& c : pop) {
            x.push_back(Get(c.brain));
            for (size_t d = 0; d < dims.size(); ++d) x.back()[d] = std::clamp(x.back()[d], dims[d].lo, dims[d].hi);
            v.push_back(std::vector<float>(dims.size(), 0.0f));
        }
        pbest = x; pbest_f.assign(x.size(), -1e30f); gbest = x[0];
    }
    // fitness[i] = the fitness just measured at x[i] (pop in PARTICLE order, before the GA's sort).
    template <class Cand> void Observe(const std::vector<Cand>& pop) {
        for (size_t i = 0; i < x.size(); ++i) {
            if (pop[i].fitness > pbest_f[i]) { pbest_f[i] = pop[i].fitness; pbest[i] = x[i]; }
            if (pop[i].fitness > gbest_f) { gbest_f = pop[i].fitness; gbest = x[i]; }
        }
    }
    // Move every particle and write the new positions into pop (particle order).
    template <class Cand> void Step(std::vector<Cand>& pop, std::mt19937& rng) {
        std::uniform_real_distribution<float> u(0.0f, 1.0f);
        for (size_t i = 0; i < x.size(); ++i) {
            for (size_t d = 0; d < dims.size(); ++d) {
                float span = dims[d].hi - dims[d].lo, vmax = 0.2f * span;
                float vi = w * v[i][d] + c1 * u(rng) * (pbest[i][d] - x[i][d]) + c2 * u(rng) * (gbest[d] - x[i][d]);
                v[i][d] = std::clamp(vi, -vmax, vmax);
                x[i][d] = std::clamp(x[i][d] + v[i][d], dims[d].lo, dims[d].hi);
            }
            Set(pop[i].brain, x[i]);
        }
    }
};

}  // namespace pso
