#pragma once
#include "Types.hpp"
#include "Raycast.hpp"
#include "Brain.hpp"
#include <vector>
#include <algorithm>
#include <cmath>

constexpr float SIMULATION_DT = 0.05f;

enum class RobotState {
    NAVIGATING,
    SCAN_TURN_LEFT,
    SCAN_TURN_RIGHT,
    SCAN_ALIGN_BEST
};

struct Robot {
    Vec2 pos{0.0f, 0.0f};
    float theta{0.0f};
    float v_l{0.0f};
    float v_r{0.0f};
    float prev_v_l{0.0f};
    float prev_v_r{0.0f};
    float dists[3]{MAX_TOF_RANGE, MAX_TOF_RANGE, MAX_TOF_RANGE};
    bool alive{true};
    float fitness{0.0f};

    // Tunable dead-end recovery parameter
    float emergency_stop_threshold{0.12f}; // Trigger scanning when dc < 12cm
    bool performed_scan{false};
    float scan_trigger_dist{0.0f};

    // State machine variables
    RobotState state{RobotState::NAVIGATING};
    float target_angle{0.0f};
    float start_heading{0.0f};
    float left_recorded_dist{0.0f};
    float right_recorded_dist{0.0f};

    NeuralBrain brain;

    void Reset(Vec2 start_pos, float start_heading_rad = 0.0f) {
        pos = start_pos;
        theta = start_heading_rad;
        v_l = 0.0f;
        v_r = 0.0f;
        prev_v_l = 0.0f;
        prev_v_r = 0.0f;
        alive = true;
        fitness = 0.0f;
        state = RobotState::NAVIGATING;
        performed_scan = false;
        scan_trigger_dist = 0.0f;
        for (float& d : dists) d = MAX_TOF_RANGE;
    }

    void Step(const std::vector<Wall>& track, std::mt19937& rng) {
        if (!alive) return;

        float phi = brain.hw.side_angle_deg * (PI_F / 180.0f);
        float sensor_angles[3] = {-phi, 0.0f, phi};

        for (int i = 0; i < 3; ++i) {
            dists[i] = SampleToFSensor(pos, theta + sensor_angles[i], track, rng);
        }

        // Hard collision cutoff (chassis radius ~65mm)
        if (std::min({dists[0], dists[1], dists[2]}) < 0.065f) {
            alive = false;
            return;
        }

        prev_v_l = v_l;
        prev_v_r = v_r;

        // ==========================================
        // HIERARCHICAL RECOVERY STATE MACHINE
        // ==========================================
        const float SCAN_ROTATION_SPEED = 0.20f; // Controlled rotation (m/s)

        switch (state) {
            case RobotState::NAVIGATING: {
                // Check trigger condition: front wall is dangerously close
                if (dists[1] < emergency_stop_threshold) {
                    state = RobotState::SCAN_TURN_LEFT;
                    start_heading = theta;
                    target_angle = start_heading + (PI_F * 0.5f); // +90 deg
                    performed_scan = true;
                    scan_trigger_dist = dists[1];
                    v_l = -SCAN_ROTATION_SPEED;
                    v_r =  SCAN_ROTATION_SPEED;
                    break;
                }

                // Normal neural network forward inference
                float in[5] = {
                    dists[0] / MAX_TOF_RANGE,
                    dists[1] / MAX_TOF_RANGE,
                    dists[2] / MAX_TOF_RANGE,
                    (v_l / brain.hw.max_linear_speed + 1.0f) * 0.5f,
                    (v_r / brain.hw.max_linear_speed + 1.0f) * 0.5f
                };

                float out[2];
                brain.Forward(in, out);
                v_l = out[0] * brain.hw.max_linear_speed;
                v_r = out[1] * brain.hw.max_linear_speed;
                break;
            }

            case RobotState::SCAN_TURN_LEFT: {
                // Pivot Left until 90 degrees reached
                v_l = -SCAN_ROTATION_SPEED;
                v_r =  SCAN_ROTATION_SPEED;
                if (theta >= target_angle) {
                    left_recorded_dist = dists[1]; // Record forward corridor depth on left
                    state = RobotState::SCAN_TURN_RIGHT;
                    target_angle = start_heading - (PI_F * 0.5f); // -90 deg from origin
                }
                break;
            }

            case RobotState::SCAN_TURN_RIGHT: {
                // Pivot Right across to -90 degrees
                v_l =  SCAN_ROTATION_SPEED;
                v_r = -SCAN_ROTATION_SPEED;
                if (theta <= target_angle) {
                    right_recorded_dist = dists[1]; // Record forward corridor depth on right
                    state = RobotState::SCAN_ALIGN_BEST;
                    // Pick the direction with more open space
                    target_angle = (left_recorded_dist > right_recorded_dist) 
                                   ? (start_heading + PI_F * 0.5f) 
                                   : (start_heading - PI_F * 0.5f);
                }
                break;
            }

            case RobotState::SCAN_ALIGN_BEST: {
                // Slew to the best identified heading
                float diff = target_angle - theta;
                if (std::abs(diff) < 0.08f) {
                    state = RobotState::NAVIGATING; // Hand back to NN
                    v_l = 0.15f;
                    v_r = 0.15f;
                } else {
                    float dir = (diff > 0.0f) ? 1.0f : -1.0f;
                    v_l = -dir * SCAN_ROTATION_SPEED;
                    v_r =  dir * SCAN_ROTATION_SPEED;
                }
                break;
            }
        }

        // Differential kinematic integration
        float v = (v_l + v_r) * 0.5f;
        float omega = (v_r - v_l) / brain.hw.track_width;

        pos.x += v * std::cos(theta) * SIMULATION_DT;
        pos.y += v * std::sin(theta) * SIMULATION_DT;
        theta += omega * SIMULATION_DT;
    }
};