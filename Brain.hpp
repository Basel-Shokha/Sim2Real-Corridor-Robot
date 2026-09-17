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

// ---------------------------------------------------------------------------------------------
// Input layout, selected at compile time. One binary = one variant; models of different variants
// are mutually unloadable because the topology line in the model file carries NN_NUM_INPUTS.
//
//   0  BASELINE : 3 ToF + 2 wheel commands                                  (5 inputs)
//   1  V1       : BASELINE + 3 EMA-smoothed closing speeds, one per ToF     (8 inputs)
//   2  V2       : BASELINE + the previous tick's 3 ToF distances            (8 inputs)
//
// Robot.hpp fills the vector and export_weights.cpp emits it; all three read these constants, so
// the input count exists in exactly one place.
// ---------------------------------------------------------------------------------------------
#ifndef NN_VARIANT
#define NN_VARIANT 0
#endif

#if NN_VARIANT == 0
constexpr int NN_NUM_INPUTS = 5;
constexpr const char* NN_VARIANT_NAME = "BASELINE";
#elif NN_VARIANT == 1
constexpr int NN_NUM_INPUTS = 8;
constexpr const char* NN_VARIANT_NAME = "V1_CLOSING_SPEED";
#elif NN_VARIANT == 2
constexpr int NN_NUM_INPUTS = 8;
constexpr const char* NN_VARIANT_NAME = "V2_RAW_HISTORY";
#else
#error "NN_VARIANT must be 0 (baseline), 1 (closing speed) or 2 (raw history)"
#endif

constexpr int NN_NUM_HIDDEN  = 8;
constexpr int NN_NUM_OUTPUTS = 2;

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

    float w1[NN_NUM_INPUTS][NN_NUM_HIDDEN];
    float b1[NN_NUM_HIDDEN];
    float w2[NN_NUM_HIDDEN][NN_NUM_OUTPUTS];
    float b2[NN_NUM_OUTPUTS];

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

        for (int i = 0; i < NN_NUM_INPUTS; ++i)
            for (int j = 0; j < NN_NUM_HIDDEN; ++j)
                w1[i][j] = dist(rng);

        for (int j = 0; j < NN_NUM_HIDDEN; ++j) b1[j] = 0.0f;

        for (int i = 0; i < NN_NUM_HIDDEN; ++i)
            for (int j = 0; j < NN_NUM_OUTPUTS; ++j)
                w2[i][j] = dist(rng);

        for (int j = 0; j < NN_NUM_OUTPUTS; ++j) b2[j] = 0.0f;
    }

    void Forward(const float in[NN_NUM_INPUTS], float out[NN_NUM_OUTPUTS]) const {
        float h[NN_NUM_HIDDEN];
        for (int j = 0; j < NN_NUM_HIDDEN; ++j) {
            float sum = b1[j];
            for (int i = 0; i < NN_NUM_INPUTS; ++i) {
                sum += in[i] * w1[i][j];
            }
            h[j] = std::tanh(sum);
        }

        for (int k = 0; k < NN_NUM_OUTPUTS; ++k) {
            float sum = b2[k];
            for (int j = 0; j < NN_NUM_HIDDEN; ++j) {
                sum += h[j] * w2[j][k];
            }
            out[k] = std::tanh(sum);
        }
    }

    void Mutate(std::mt19937& rng) {
        std::normal_distribution<float> weight_noise(0.0f, 0.08f);
        std::uniform_real_distribution<float> chance(0.0f, 1.0f);

        for (int i = 0; i < NN_NUM_INPUTS; ++i) {
            for (int j = 0; j < NN_NUM_HIDDEN; ++j) {
                if (chance(rng) < 0.20f) w1[i][j] = std::clamp(w1[i][j] + weight_noise(rng), -8.0f, 8.0f);
            }
        }
        for (int j = 0; j < NN_NUM_HIDDEN; ++j) {
            if (chance(rng) < 0.20f) b1[j] = std::clamp(b1[j] + weight_noise(rng), -8.0f, 8.0f);
        }
        for (int i = 0; i < NN_NUM_HIDDEN; ++i) {
            for (int j = 0; j < NN_NUM_OUTPUTS; ++j) {
                if (chance(rng) < 0.20f) w2[i][j] = std::clamp(w2[i][j] + weight_noise(rng), -8.0f, 8.0f);
            }
        }
        for (int j = 0; j < NN_NUM_OUTPUTS; ++j) {
            if (chance(rng) < 0.20f) b2[j] = std::clamp(b2[j] + weight_noise(rng), -8.0f, 8.0f);
        }
    }

    bool Save(const std::string& filename) const {
        std::ofstream f(filename);
        if (!f.is_open()) return false;
        // Topology line first, so a file for a differently shaped net is rejected rather than
        // read as garbage. Older files without it are still accepted (see Load).
        f << "topology " << NN_NUM_INPUTS << " " << NN_NUM_HIDDEN << " " << NN_NUM_OUTPUTS
          << "  # variant " << NN_VARIANT_NAME << "\n";
        f << hw.right_angle_deg << " " << hw.track_width << "\n";
        for (int i = 0; i < NN_NUM_INPUTS; ++i) {
            for (int j = 0; j < NN_NUM_HIDDEN; ++j) f << w1[i][j] << " ";
            f << "\n";
        }
        for (int j = 0; j < NN_NUM_HIDDEN; ++j) f << b1[j] << " ";
        f << "\n";
        for (int i = 0; i < NN_NUM_HIDDEN; ++i) {
            for (int j = 0; j < NN_NUM_OUTPUTS; ++j) f << w2[i][j] << " ";
            f << "\n";
        }
        for (int j = 0; j < NN_NUM_OUTPUTS; ++j) f << b2[j] << " ";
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
            if (n_in != NN_NUM_INPUTS || n_hid != NN_NUM_HIDDEN || n_out != NN_NUM_OUTPUTS) {
                std::cerr << "Load: " << filename << " is a " << n_in << "-" << n_hid << "-" << n_out
                          << " network; this build (" << NN_VARIANT_NAME << ") expects "
                          << NN_NUM_INPUTS << "-" << NN_NUM_HIDDEN << "-" << NN_NUM_OUTPUTS << ".\n";
                return false;
            }
            std::string rest;  // the trailing "# variant NAME" comment, if present
            std::getline(f, rest);
            float ignored_angle = 0.0f;
            f >> ignored_angle;  // hardware line follows the topology line
        }
        // Either way the next value is the track width (the token already consumed was the
        // ignored mount angle when there was no topology line).
        f >> hw.track_width;

        for (int i = 0; i < NN_NUM_INPUTS; ++i)
            for (int j = 0; j < NN_NUM_HIDDEN; ++j)
                f >> w1[i][j];
        for (int j = 0; j < NN_NUM_HIDDEN; ++j) f >> b1[j];
        for (int i = 0; i < NN_NUM_HIDDEN; ++i)
            for (int j = 0; j < NN_NUM_OUTPUTS; ++j)
                f >> w2[i][j];
        for (int j = 0; j < NN_NUM_OUTPUTS; ++j) f >> b2[j];

        if (f.fail()) {
            std::cerr << "Load: " << filename << " ran out of values or contained non-numeric data; "
                      << "it does not match this build's " << NN_NUM_INPUTS << "-" << NN_NUM_HIDDEN
                      << "-" << NN_NUM_OUTPUTS << " topology.\n";
            return false;
        }

        // A matching file ends here. Trailing numbers mean a differently shaped network whose
        // leading values merely happened to fit, which would otherwise load as silent garbage.
        float extra = 0.0f;
        if (f >> extra) {
            std::cerr << "Load: " << filename << " has more values than this build's topology; refusing it.\n";
            return false;
        }
        return true;
    }
};