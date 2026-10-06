#pragma once
#include "Types.hpp"
#include "SimConfig.hpp"
#include <vector>
#include <algorithm>
#include <random>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

struct HardwareParams {
    float track_width = 0.120f;
    float wheel_radius = 0.032f;
    float max_linear_speed = 0.45f;
    float left_angle_deg = -45.0f;
    float center_angle_deg = 0.0f;
    float right_angle_deg = 45.0f;
    float collision_radius = 0.065f;
};

struct NeuralBrain {
    HardwareParams hw;

    float w1[5][8];
    float b1[8];
    float w2[8][2];
    float b2[2];

    NeuralBrain() {
        InitDefaultWeights(1337);
    }

    NeuralBrain(const SimConfig& cfg, unsigned int seed = 1337) {
        hw.track_width = cfg.track_width_m;
        hw.wheel_radius = cfg.wheel_radius_m;
        hw.max_linear_speed = cfg.max_linear_speed_mps;
        hw.left_angle_deg = cfg.sensors[0].angle_deg;
        hw.center_angle_deg = cfg.sensors[1].angle_deg;
        hw.right_angle_deg = cfg.sensors[2].angle_deg;
        hw.collision_radius = cfg.chassis_collision_radius_m;
        InitDefaultWeights(seed);
    }

    void InitDefaultWeights(unsigned int seed) {
        std::mt19937 rng(seed);
        std::normal_distribution<float> dist(0.0f, 0.5f);

        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 8; ++j)
                w1[i][j] = dist(rng);

        for (int j = 0; j < 8; ++j) b1[j] = 0.0f;

        for (int i = 0; i < 8; ++i)
            for (int j = 0; j < 2; ++j)
                w2[i][j] = dist(rng);

        for (int j = 0; j < 2; ++j) b2[j] = 0.0f;
    }

    void Forward(const float in[5], float out[2]) const {
        float h[8];
        for (int j = 0; j < 8; ++j) {
            float sum = b1[j];
            for (int i = 0; i < 5; ++i) {
                sum += in[i] * w1[i][j];
            }
            h[j] = std::tanh(sum);
        }

        for (int k = 0; k < 2; ++k) {
            float sum = b2[k];
            for (int j = 0; j < 8; ++j) {
                sum += h[j] * w2[j][k];
            }
            out[k] = std::tanh(sum);
        }
    }

    static constexpr float DEFAULT_MUTATION_SIGMA = 0.08f;

    void Mutate(std::mt19937& rng) { Mutate(rng, DEFAULT_MUTATION_SIGMA); }

    // sigma: std of the per-weight Gaussian step. The trainer's --adapt-sigma evolves it; every
    // other caller uses the historical 0.08.
    void Mutate(std::mt19937& rng, float sigma) {
        std::normal_distribution<float> weight_noise(0.0f, sigma);
        std::uniform_real_distribution<float> chance(0.0f, 1.0f);

        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 8; ++j) {
                if (chance(rng) < 0.20f) w1[i][j] = std::clamp(w1[i][j] + weight_noise(rng), -8.0f, 8.0f);
            }
        }
        for (int j = 0; j < 8; ++j) {
            if (chance(rng) < 0.20f) b1[j] = std::clamp(b1[j] + weight_noise(rng), -8.0f, 8.0f);
        }
        for (int i = 0; i < 8; ++i) {
            for (int j = 0; j < 2; ++j) {
                if (chance(rng) < 0.20f) w2[i][j] = std::clamp(w2[i][j] + weight_noise(rng), -8.0f, 8.0f);
            }
        }
        for (int j = 0; j < 2; ++j) {
            if (chance(rng) < 0.20f) b2[j] = std::clamp(b2[j] + weight_noise(rng), -8.0f, 8.0f);
        }
    }

    // Weighted mean of several brains' weights (weights need not be normalised). Hardware params
    // come from the first brain. Used by the trainer's --recombine.
    static NeuralBrain WeightedMean(const std::vector<const NeuralBrain*>& brains, const std::vector<float>& weights) {
        NeuralBrain out = *brains[0];
        float total = 0.0f;
        for (float w : weights) total += w;
        auto mix = [&](auto member) {
            float acc = 0.0f;
            for (size_t k = 0; k < brains.size(); ++k) acc += weights[k] * member(*brains[k]);
            return acc / total;
        };
        for (int i = 0; i < 5; ++i) for (int j = 0; j < 8; ++j) out.w1[i][j] = mix([&](const NeuralBrain& b) { return b.w1[i][j]; });
        for (int j = 0; j < 8; ++j) out.b1[j] = mix([&](const NeuralBrain& b) { return b.b1[j]; });
        for (int i = 0; i < 8; ++i) for (int j = 0; j < 2; ++j) out.w2[i][j] = mix([&](const NeuralBrain& b) { return b.w2[i][j]; });
        for (int j = 0; j < 2; ++j) out.b2[j] = mix([&](const NeuralBrain& b) { return b.b2[j]; });
        return out;
    }

    // True when the two networks have exactly the same weights.
    bool SameWeights(const NeuralBrain& o) const {
        return std::equal(&w1[0][0], &w1[0][0] + 40, &o.w1[0][0]) && std::equal(b1, b1 + 8, o.b1)
            && std::equal(&w2[0][0], &w2[0][0] + 16, &o.w2[0][0]) && std::equal(b2, b2 + 2, o.b2);
    }

    bool Save(const std::string& filename) const {
        std::ofstream f(filename);
        if (!f.is_open()) return false;
        // Topology line first, so a file for a differently shaped net is rejected rather than
        // read as garbage. Older files without it are still accepted (see Load).
        f << "topology 5 8 2\n";
        f << hw.right_angle_deg << " " << hw.track_width << "\n";
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 8; ++j) f << w1[i][j] << " ";
            f << "\n";
        }
        for (int j = 0; j < 8; ++j) f << b1[j] << " ";
        f << "\n";
        for (int i = 0; i < 8; ++i) {
            for (int j = 0; j < 2; ++j) f << w2[i][j] << " ";
            f << "\n";
        }
        for (int j = 0; j < 2; ++j) f << b2[j] << " ";
        f << "\n";
        return true;
    }

    bool Load(const std::string& filename) {
        std::ifstream f(filename);
        if (!f.is_open()) return false;
        // Optional "topology <in> <hidden> <out>" header. Files written before it existed start
        // straight at the hardware line, so read the first token as text and decide.
        std::string first;
        if (!(f >> first)) {
            std::cerr << "Load: " << filename << " is empty.\n";
            return false;
        }
        if (first == "topology") {
            int n_in = 0, n_hid = 0, n_out = 0;
            if (!(f >> n_in >> n_hid >> n_out)) {
                std::cerr << "Load: " << filename << " has a malformed topology line.\n";
                return false;
            }
            if (n_in != 5 || n_hid != 8 || n_out != 2) {
                std::cerr << "Load: " << filename << " is a " << n_in << "-" << n_hid << "-" << n_out
                          << " network; this build expects 5-8-2.\n";
                return false;
            }
            float ignored_angle = 0.0f;
            f >> ignored_angle;  // hardware line follows the topology line
        }
        // Either way the next value is the track width (the token already consumed was the
        // ignored mount angle when there was no topology line).
        f >> hw.track_width;

        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 8; ++j)
                f >> w1[i][j];
        for (int j = 0; j < 8; ++j) f >> b1[j];
        for (int i = 0; i < 8; ++i)
            for (int j = 0; j < 2; ++j)
                f >> w2[i][j];
        for (int j = 0; j < 2; ++j) f >> b2[j];

        if (f.fail()) {
            std::cerr << "Load: " << filename << " ran out of values or contained non-numeric data; "
                      << "it is probably not a 5-8-2 model.\n";
            return false;
        }

        // A 5-8-2 file ends here. Trailing numbers mean a differently shaped network whose leading
        // values merely happened to fit, which would otherwise load as silent garbage.
        float extra = 0.0f;
        if (f >> extra) {
            std::cerr << "Load: " << filename << " has more values than a 5-8-2 model; refusing it.\n";
            return false;
        }
        return true;
    }
};