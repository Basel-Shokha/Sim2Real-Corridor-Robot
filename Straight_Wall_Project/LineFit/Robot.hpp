#pragma once
#include "Types.hpp"
#include "Raycast.hpp"
#include "LineFitController.hpp"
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
    float dists[3]{4.0f, 4.0f, 4.0f};
    bool alive{true};
    float fitness{0.0f};

    float emergency_stop_threshold{0.12f};
    bool performed_scan{false};
    float scan_trigger_dist{0.0f};
    bool finished{false};

    RobotState state{RobotState::NAVIGATING};
    float target_angle{0.0f};
    float start_heading{0.0f};
    // Rotation accumulated since the scan started, signed, unbounded. Absolute heading cannot be
    // compared against a target on hardware, where the IMU wraps at +/-pi; this cannot wrap.
    float scan_rotation_accum{0.0f};
    float left_recorded_dist{0.0f};
    float right_recorded_dist{0.0f};

    float last_valid_dists[3]{4.0f, 4.0f, 4.0f};
    int glitch_hold_count[3]{0, 0, 0};
    float last_raw_center_dist{4.0f};
    float last_eff_v_l{0.0f};
    float last_eff_v_r{0.0f};

    // Per-run systematic error: fixed for a whole episode, so the robot must cope with a machine
    // that is consistently wrong rather than noisily wrong. All neutral until SampleHardwareBias.
    float sensor_angle_bias_deg[3]{0.0f, 0.0f, 0.0f};
    float wheel_scale_l{1.0f};
    float wheel_scale_r{1.0f};

    LineFitBrain brain;

    void Reset(Vec2 start_pos, float start_heading_rad = 0.0f, float tof_max_range = 4.0f) {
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
        finished = false;
        last_raw_center_dist = tof_max_range;
        last_eff_v_l = 0.0f;
        last_eff_v_r = 0.0f;
        for (float& d : dists) d = tof_max_range;
        for (float& d : last_valid_dists) d = tof_max_range;
        for (int& c : glitch_hold_count) c = 0;
        scan_rotation_accum = 0.0f;
        for (float& b : sensor_angle_bias_deg) b = 0.0f;
        wheel_scale_l = 1.0f;
        wheel_scale_r = 1.0f;
        brain.ResetState();
        brain.world_x0 = start_pos.x;
        brain.world_y0 = start_pos.y;
        brain.world_th0 = start_heading_rad;
    }

    // Draw this run's systematic error. Call after Reset, with the episode's rng, so each episode
    // gets a different "build" of the robot. With all three std values at 0 this is a no-op.
    void SampleHardwareBias(const SimConfig& cfg, std::mt19937& rng) {
        if (cfg.sensor_angle_bias_std_deg > 0.0f) {
            std::normal_distribution<float> d(0.0f, cfg.sensor_angle_bias_std_deg);
            for (int i = 0; i < 3; ++i) sensor_angle_bias_deg[i] = d(rng);
        }
        if (cfg.wheel_scale_bias_std > 0.0f) {
            std::normal_distribution<float> d(0.0f, cfg.wheel_scale_bias_std);
            wheel_scale_l = std::clamp(1.0f + d(rng), 0.5f, 1.5f);
            wheel_scale_r = std::clamp(1.0f + d(rng), 0.5f, 1.5f);
        }
        if (cfg.max_speed_bias_std > 0.0f) {
            // A weaker pack scales both wheels together, so it folds into the same factors.
            std::normal_distribution<float> d(0.0f, cfg.max_speed_bias_std);
            float pack = std::clamp(1.0f + d(rng), 0.5f, 1.2f);
            wheel_scale_l *= pack;
            wheel_scale_r *= pack;
        }
    }

    // Segment-segment intersection using the same parametric cross-product form as CastSingleRay.
    static bool SegmentsIntersect(Vec2 a1, Vec2 a2, Vec2 b1, Vec2 b2) {
        float rx = a2.x - a1.x, ry = a2.y - a1.y;
        float sx = b2.x - b1.x, sy = b2.y - b1.y;
        float cross = rx * sy - ry * sx;
        if (std::abs(cross) < 1e-9f) return false;
        float qx = b1.x - a1.x, qy = b1.y - a1.y;
        float t = (qx * sy - qy * sx) / cross;
        float u = (qx * ry - qy * rx) / cross;
        return t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f;
    }

    // Rectangular chassis footprint, aligned with the visualizer's DrawRectanglePro origin
    // {0.4 * length, 0.5 * width}: local x spans [-0.4L (rear), +0.6L (front)], y spans [-W/2, W/2].
    void ChassisCorners(const SimConfig& cfg, Vec2 corners[4]) const {
        float rear = -0.4f * cfg.chassis_length_m;
        float front = 0.6f * cfg.chassis_length_m;
        float half_w = 0.5f * cfg.chassis_width_m;
        const float local[4][2] = {{front, -half_w}, {front, half_w}, {rear, half_w}, {rear, -half_w}};

        float c = std::cos(theta), s = std::sin(theta);
        for (int i = 0; i < 4; ++i) {
            float dx = local[i][0], dy = local[i][1];
            corners[i] = {pos.x + c * dx - s * dy, pos.y + s * dx + c * dy};
        }
    }

    // True if any chassis edge intersects the segment (shared by wall collision and finish detection).
    static bool ChassisTouchesSegment(const Vec2 corners[4], const Wall& seg) {
        for (int i = 0; i < 4; ++i) {
            if (SegmentsIntersect(corners[i], corners[(i + 1) % 4], seg.p1, seg.p2)) return true;
        }
        return false;
    }

    // The two drive wheels, aligned with the visualizer: centred wheel_offset_from_center_m behind the
    // robot origin and +-track_width_m/2 to the sides, wheel_length_m long and wheel_width_m wide.
    // On the real robot the wheels stick out past the chassis (12 cm between wheel centres vs an 8 cm
    // chassis), so they are usually the first thing to touch a wall.
    void WheelCorners(const SimConfig& cfg, int side, Vec2 corners[4]) const {
        float cx = -cfg.wheel_offset_from_center_m;
        float cy = (side == 0 ? 0.5f : -0.5f) * cfg.track_width_m;
        float hl = 0.5f * cfg.wheel_length_m, hw = 0.5f * cfg.wheel_width_m;
        const float local[4][2] = {{cx + hl, cy - hw}, {cx + hl, cy + hw}, {cx - hl, cy + hw}, {cx - hl, cy - hw}};
        float c = std::cos(theta), s = std::sin(theta);
        for (int i = 0; i < 4; ++i) {
            float dx = local[i][0], dy = local[i][1];
            corners[i] = {pos.x + c * dx - s * dy, pos.y + s * dx + c * dy};
        }
    }

    // Distance from the robot origin to the farthest point of the footprint (chassis or wheels):
    // the radius it sweeps when turning in place.
    static float TurnInPlaceRadius(const SimConfig& cfg) {
        float r = std::max(std::hypot(0.6f * cfg.chassis_length_m, 0.5f * cfg.chassis_width_m),
                           std::hypot(0.4f * cfg.chassis_length_m, 0.5f * cfg.chassis_width_m));
        float wx = cfg.wheel_offset_from_center_m + 0.5f * cfg.wheel_length_m;
        float wy = 0.5f * cfg.track_width_m + 0.5f * cfg.wheel_width_m;
        return std::max(r, std::hypot(wx, wy));
    }

    // Collision: the chassis OR either wheel touching any wall.
    bool ChassisHitsWall(const std::vector<Wall>& track, const SimConfig& cfg) const {
        Vec2 parts[3][4];
        ChassisCorners(cfg, parts[0]);
        WheelCorners(cfg, 0, parts[1]);
        WheelCorners(cfg, 1, parts[2]);
        for (const auto& w : track) {
            for (const auto& corners : parts) {
                if (ChassisTouchesSegment(corners, w)) return true;
            }
        }
        return false;
    }

    // finish: optional finish segment; when the chassis crosses it, finished is set (alive stays true).
    void Step(const std::vector<Wall>& track, const SimConfig& cfg, std::mt19937& rng, const Wall* finish = nullptr) {
        if (!alive) return;

        for (int i = 0; i < 3; ++i) {
            SensorMount mount = cfg.sensors[i];
            mount.angle_deg += sensor_angle_bias_deg[i];  // this build's mounting error
            float raw_dist = SampleToFSensorAtMount(pos, theta, mount, track, cfg, rng);
            if (i == 1) {
                last_raw_center_dist = raw_dist;
            }

            // Asymmetric glitch rejection, with a bounded hold. A single dropout reading reads far,
            // so we reject it -- but a real opening (corridor end, side branch) also reads far, and
            // holding it forever would hide exactly the openings the scan logic needs. After
            // tof_glitch_max_hold_steps consecutive high readings we accept that the world changed.
            if (raw_dist > last_valid_dists[i] && (raw_dist - last_valid_dists[i]) > cfg.tof_glitch_threshold_m
                && glitch_hold_count[i] < cfg.tof_glitch_max_hold_steps) {
                dists[i] = last_valid_dists[i];
                ++glitch_hold_count[i];
            } else {
                dists[i] = raw_dist;
                last_valid_dists[i] = raw_dist;
                glitch_hold_count[i] = 0;
            }
        }

        if (ChassisHitsWall(track, cfg)) {
            alive = false;
            return;
        }

        prev_v_l = v_l;
        prev_v_r = v_r;

        const float SCAN_ROTATION_SPEED = 0.20f;

        // Every tick, whatever the state: the wheel encoders report last tick's motion (the command
        // plus encoder noise; like the NN's encoder inputs, they cannot see slip or a weak wheel), and
        // LineFit turns it into odometry and adds this tick's ToF readings to its wall point cloud.
        {
            float sigma_l = cfg.encoder_noise_base + cfg.encoder_noise_speed_coeff * std::abs(prev_v_l);
            float sigma_r = cfg.encoder_noise_base + cfg.encoder_noise_speed_coeff * std::abs(prev_v_r);
            float enc_l = prev_v_l, enc_r = prev_v_r;
            if (sigma_l > 0.0f) { std::normal_distribution<float> n(0.0f, sigma_l); enc_l += n(rng); }
            if (sigma_r > 0.0f) { std::normal_distribution<float> n(0.0f, sigma_r); enc_r += n(rng); }
            brain.Observe(dists, enc_l, enc_r, SIMULATION_DT);
        }

        switch (state) {
            case RobotState::NAVIGATING: {
                if (dists[1] < emergency_stop_threshold) {
                    state = RobotState::SCAN_TURN_LEFT;
                    start_heading = theta;
                    scan_rotation_accum = 0.0f;
                    target_angle = PI_F * 0.5f;
                    performed_scan = true;
                    scan_trigger_dist = dists[1];
                    v_l = -SCAN_ROTATION_SPEED;
                    v_r =  SCAN_ROTATION_SPEED;
                    break;
                }

                // LineFit in control: steer on the fitted wall lines.
                brain.Control(dists, v_l, v_r);
                break;
            }

            case RobotState::SCAN_TURN_LEFT: {
                v_l = -SCAN_ROTATION_SPEED;
                v_r =  SCAN_ROTATION_SPEED;
                if (scan_rotation_accum >= target_angle) {
                    left_recorded_dist = dists[1];
                    state = RobotState::SCAN_TURN_RIGHT;
                    target_angle = -(PI_F * 0.5f);
                }
                break;
            }

            case RobotState::SCAN_TURN_RIGHT: {
                v_l =  SCAN_ROTATION_SPEED;
                v_r = -SCAN_ROTATION_SPEED;
                if (scan_rotation_accum <= target_angle) {
                    right_recorded_dist = dists[1];
                    state = RobotState::SCAN_ALIGN_BEST;
                    target_angle = (left_recorded_dist > right_recorded_dist)
                                   ? (PI_F * 0.5f)
                                   : -(PI_F * 0.5f);
                }
                break;
            }

            case RobotState::SCAN_ALIGN_BEST: {
                float diff = target_angle - scan_rotation_accum;
                if (std::abs(diff) < 0.08f) {
                    state = RobotState::NAVIGATING;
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

        // Differential kinematic integration with slip
        float accel_l = std::abs(v_l - prev_v_l) / SIMULATION_DT;
        float accel_r = std::abs(v_r - prev_v_r) / SIMULATION_DT;
        float slip_factor_l = 1.0f - std::min(0.15f, cfg.wheel_slip_coefficient * accel_l);
        float slip_factor_r = 1.0f - std::min(0.15f, cfg.wheel_slip_coefficient * accel_r);

        // The wheels do not deliver what was commanded: mismatched wheels/motors and a sagging
        // pack scale each side. The encoder inputs above still report the commanded value, which is
        // the point -- the robot cannot see this error, it can only be robust to it.
        float v_eff_l = v_l * slip_factor_l * wheel_scale_l;
        float v_eff_r = v_r * slip_factor_r * wheel_scale_r;
        last_eff_v_l = v_eff_l;
        last_eff_v_r = v_eff_r;

        float v = (v_eff_l + v_eff_r) * 0.5f;
        float omega = (v_eff_r - v_eff_l) / brain.hw.track_width;

        pos.x += v * std::cos(theta) * SIMULATION_DT;
        pos.y += v * std::sin(theta) * SIMULATION_DT;
        theta += omega * SIMULATION_DT;
        if (state != RobotState::NAVIGATING) scan_rotation_accum += omega * SIMULATION_DT;
        // Keep theta in (-pi, pi] like a real IMU, so sim and firmware agree on what a heading is.
        while (theta > PI_F) theta -= 2.0f * PI_F;
        while (theta <= -PI_F) theta += 2.0f * PI_F;

        if (finish && !finished) {
            Vec2 corners[4];
            ChassisCorners(cfg, corners);
            if (ChassisTouchesSegment(corners, *finish)) finished = true;
        }
    }
};