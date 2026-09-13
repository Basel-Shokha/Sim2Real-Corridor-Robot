#pragma once
#include "Types.hpp"
#include "SimConfig.hpp"
#include <vector>
#include <random>
#include <cmath>
#include <fstream>
#include <iostream>

// =========================================================================
// SENSOR MOUNT ANGLE CONFIGURATION (TWEAK HERE)
// Examples: 90.0f (pure lateral), 45.0f (diagonal), 30.0f (forward-biased)
// =========================================================================
constexpr float SENSOR_SIDE_ANGLE_DEG = 45.0f; 

struct HardwareParams {
    float track_width = 0.120f;
    float wheel_radius = 0.032f;
    float max_linear_speed = 0.45f;
    float side_angle_deg = SENSOR_SIDE_ANGLE_DEG;
    float side_angle_min_deg = SENSOR_SIDE_ANGLE_DEG;
    float side_angle_max_deg = SENSOR_SIDE_ANGLE_DEG;
};

struct NeuralBrain {
    HardwareParams hw;

    // Architecture: 5 Inputs -> 8 Hidden -> 2 Outputs
    float w1[5][8];
    float b1[8];
    float w2[8][2];
    float b2[2];

    NeuralBrain() {
        hw.side_angle_deg = SENSOR_SIDE_ANGLE_DEG;
        InitDefaultWeights(1337);
    }

    NeuralBrain(const SimConfig& cfg, unsigned int seed = 1337) {
        hw.track_width = cfg.track_width_m;
        hw.wheel_radius = cfg.wheel_radius_m;
        hw.max_linear_speed = cfg.max_linear_speed_mps;
        hw.side_angle_deg = SENSOR_SIDE_ANGLE_DEG;
        hw.side_angle_min_deg = SENSOR_SIDE_ANGLE_DEG;
        hw.side_angle_max_deg = SENSOR_SIDE_ANGLE_DEG;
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

    void Mutate(std::mt19937& rng) {
        std::normal_distribution<float> weight_noise(0.0f, 0.08f);
        std::uniform_real_distribution<float> chance(0.0f, 1.0f);

        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 8; ++j) {
                if (chance(rng) < 0.20f) w1[i][j] += weight_noise(rng);
            }
        }
        for (int j = 0; j < 8; ++j) {
            if (chance(rng) < 0.20f) b1[j] += weight_noise(rng);
        }
        for (int i = 0; i < 8; ++i) {
            for (int j = 0; j < 2; ++j) {
                if (chance(rng) < 0.20f) w2[i][j] += weight_noise(rng);
            }
        }
        for (int j = 0; j < 2; ++j) {
            if (chance(rng) < 0.20f) b2[j] += weight_noise(rng);
        }

        hw.side_angle_deg = SENSOR_SIDE_ANGLE_DEG;
    }

    bool Save(const std::string& filename) const {
        std::ofstream f(filename);
        if (!f.is_open()) return false;
        f << hw.side_angle_deg << " " << hw.track_width << "\n";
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
        float ignored_file_angle = 0.0f;
        f >> ignored_file_angle >> hw.track_width;
        // Always enforce the top constant on load
        hw.side_angle_deg = SENSOR_SIDE_ANGLE_DEG; 
        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 8; ++j)
                f >> w1[i][j];
        for (int j = 0; j < 8; ++j) f >> b1[j];
        for (int i = 0; i < 8; ++i)
            for (int j = 0; j < 2; ++j)
                f >> w2[i][j];
        for (int j = 0; j < 2; ++j) f >> b2[j];
        return true;
    }
};