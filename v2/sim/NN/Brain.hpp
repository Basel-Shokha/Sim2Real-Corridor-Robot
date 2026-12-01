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
    // ToF distance that maps to input 1.0. A property of the trained model: files written before it existed
    // were trained with the 4 m long-mode range, so Load defaults to 4.0 when the file does not say.
    float input_range_m = 4.0f;
};

struct NeuralBrain {
    HardwareParams hw;

    // JOB 10 variants (simulator experiments; defaults = the original 5-8-2 network, wheel outputs):
    //   in_mode  0: 3 ToF + 2 encoders (5) | 1: 3 ToF only (3) | 2: + the previous tick's 3 ToF (8) | 3: + the previous
    //            wheel command (7)
    //   out_mode 0: two wheel speeds = tanh x top | 1: speed = v_min + (top - v_min) x sigmoid, turn rate = omega_max x tanh
    //            (as NN-map); v_min is trained by the GA (>= 0.03 m/s)
    static constexpr int NI_MAX = 8;
    int in_mode = 0, out_mode = 0, n_in = 5;
    float v_min = 0.05f;
    static int InputsFor(int mode) { return mode == 1 ? 3 : mode == 2 ? 8 : mode == 3 ? 7 : 5; }
    void SetModes(int im, int om) { in_mode = im; out_mode = om; n_in = InputsFor(im); }

    float w1[NI_MAX][8];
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
        hw.input_range_m = cfg.tof_max_range_m;  // a new model normalises by the configured sensor range
        InitDefaultWeights(seed);
    }

    void InitDefaultWeights(unsigned int seed) {
        std::mt19937 rng(seed);
        std::normal_distribution<float> dist(0.0f, 0.5f);

        for (int i = 0; i < NI_MAX; ++i)
            for (int j = 0; j < 8; ++j)
                w1[i][j] = 0.0f;
        for (int i = 0; i < n_in; ++i)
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
            for (int i = 0; i < n_in; ++i) {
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

        for (int i = 0; i < n_in; ++i) {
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
        if (out_mode == 1 && chance(rng) < 0.20f) {  // only variant models draw this (default draws unchanged)
            std::normal_distribution<float> vn(0.0f, 0.005f);
            v_min = std::clamp(v_min + vn(rng), 0.03f, 0.12f);
        }
    }

    // Variant inputs (in_mode != 0): d = filtered ToF, pd = the previous tick's, enc / prev command in m/s.
    void BuildInputs(const float d[3], const float pd[3], float el, float er, float pl, float pr, float* in) const {
        const float R = hw.input_range_m, V = hw.max_linear_speed;
        int k = 0;
        for (int i = 0; i < 3; ++i) in[k++] = d[i] / R;
        if (in_mode == 1) return;
        in[k++] = (el / V + 1.0f) * 0.5f; in[k++] = (er / V + 1.0f) * 0.5f;
        if (in_mode == 2) for (int i = 0; i < 3; ++i) in[k++] = pd[i] / R;
        if (in_mode == 3) { in[k++] = (pl / V + 1.0f) * 0.5f; in[k++] = (pr / V + 1.0f) * 0.5f; }
    }
    // out_mode 1: (speed, turn) -> wheels, scaled down together if a wheel exceeds wmax (keeps the curve, as NN-map).
    void SpeedTurnWheels(const float out[2], float top, float wmax, float& vl, float& vr, bool& sat) const {
        float v = v_min + (top - v_min) * 0.5f * (out[0] + 1.0f);  // = sigmoid of 2 x the pre-activation
        float w = 2.0f * hw.max_linear_speed / hw.track_width * out[1];
        vl = v - 0.5f * w * hw.track_width;
        vr = v + 0.5f * w * hw.track_width;
        float m = std::max(std::abs(vl), std::abs(vr));
        sat = m > wmax;
        if (sat) { vl *= wmax / m; vr *= wmax / m; }
    }

    bool Save(const std::string& filename) const {
        std::ofstream f(filename);
        if (!f.is_open()) return false;
        // Topology line first, so a file for a differently shaped net is rejected rather than
        // read as garbage. Older files without it are still accepted (see Load).
        f << "topology " << n_in << " 8 2\n";
        f << hw.right_angle_deg << " " << hw.track_width << "\n";
        for (int i = 0; i < n_in; ++i) {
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
        f << "input_range " << hw.input_range_m << "\n";  // optional trailer (older files lack it)
        if (in_mode || out_mode) f << "modes " << in_mode << " " << out_mode << "\nv_min " << v_min << "\n";  // JOB 10 variants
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
            if ((n_in != 5 && n_in != 3 && n_in != 7 && n_in != 8) || n_hid != 8 || n_out != 2) {
                std::cerr << "Load: " << filename << " is a " << n_in << "-" << n_hid << "-" << n_out
                          << " network; this build expects 5-8-2.\n";
                return false;
            }
            this->n_in = n_in;  // 3 / 7 / 8: a JOB 10 variant (its "modes" trailer says which)
            float ignored_angle = 0.0f;
            f >> ignored_angle;  // hardware line follows the topology line
        }
        // Either way the next value is the track width (the token already consumed was the
        // ignored mount angle when there was no topology line).
        f >> hw.track_width;

        for (int i = 0; i < n_in; ++i)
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

        // A 5-8-2 file ends here, optionally followed by "input_range <m>". Trailing numbers mean a
        // differently shaped network whose leading values merely happened to fit: refuse those.
        hw.input_range_m = 4.0f;  // legacy files: trained with the 4 m long-mode range
        std::string tail;
        while (f >> tail) {
            if (tail == "input_range" && (f >> hw.input_range_m)) continue;
            if (tail == "v_min" && (f >> v_min)) continue;
            if (tail == "modes" && (f >> in_mode >> out_mode)) { n_in = InputsFor(in_mode); continue; }
            std::cerr << "Load: " << filename << " has more values than a 5-8-2 model; refusing it.\n";
            return false;
        }
        return true;
    }
};