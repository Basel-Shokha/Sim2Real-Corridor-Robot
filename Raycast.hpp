#pragma once
#include "Types.hpp"
#include "SimConfig.hpp"
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>

constexpr float PI_F = 3.14159265359f;
// ToF cone half-angle, horizontal, in radians.
//
// The VL53L1X datasheet (DocID031281 Rev 2 / DS11054) Table 1 and Table 9 publish the FoV as a
// DIAGONAL figure tied to the SPAD ROI: 16x16 -> 27 deg, 8x8 -> 20 deg, 4x4 -> 15 deg. The ULD
// driver leaves the ROI at the full 16x16 array unless VL53L1X_SetROI() is called, and no ROI
// programming exists anywhere in this repo or in weights.h, so 16x16 / 27 deg diagonal is the
// operating point assumed here. Re-derive TOF_CONE_HALF_ANGLE from the table if the firmware
// ever narrows the ROI -- a 4x4 ROI is barely half this cone.
//
// This simulation scans in a plane, so what matters is the HORIZONTAL FoV, not the diagonal.
// For a square ROI under a near-rectilinear lens mapping:
//     tan(fov_h / 2) = tan(fov_d / 2) / sqrt(2)
//     fov_h = 2 * atan(tan(13.5 deg) / sqrt(2)) = 19.27 deg  ->  half-angle 0.16816 rad
// (The cruder small-angle form fov_h = fov_d / sqrt(2) = 19.09 deg gives 0.16661 rad. The two
// differ by 1%, far inside the sensor's own tolerance; the exact form is used.)
//
// The previous value, 0.218 rad, corresponds to a 24.98 deg FULL horizontal cone -- it treated the
// published diagonal figure as if it were the horizontal one. The cone was ~30% too wide.
constexpr float TOF_CONE_HALF_ANGLE = 0.16816f;

inline float CastSingleRay(Vec2 origin, float angle, const std::vector<Wall>& walls, float tof_max_range) {
    float rdx = std::cos(angle);
    float rdy = std::sin(angle);
    float min_dist = tof_max_range;

    for (const auto& w : walls) {
        float v1x = origin.x - w.p1.x;
        float v1y = origin.y - w.p1.y;
        float v2x = w.p2.x - w.p1.x;
        float v2y = w.p2.y - w.p1.y;

        float cross = v2x * (-rdy) - v2y * (-rdx);
        if (std::abs(cross) < 1e-6f) continue;

        float t1 = (v2x * v1y - v2y * v1x) / cross;
        float t2 = (v1x * (-rdy) - v1y * (-rdx)) / cross;

        if (t1 >= 0.0f && t2 >= 0.0f && t2 <= 1.0f) {
            if (t1 < min_dist) min_dist = t1;
        }
    }
    return min_dist;
}

inline float SampleToFSensorAtMount(Vec2 robot_pos, float robot_theta, const SensorMount& mount, const std::vector<Wall>& walls, float noise_std, float noise_pct_of_range, float dropout_rate, float tof_max_range, std::mt19937& rng) {
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    if (dist(rng) < dropout_rate) return tof_max_range;

    float world_x = robot_pos.x + std::cos(robot_theta) * mount.x_m - std::sin(robot_theta) * mount.y_m;
    float world_y = robot_pos.y + std::sin(robot_theta) * mount.x_m + std::cos(robot_theta) * mount.y_m;
    float world_angle = robot_theta + (mount.angle_deg * PI_F / 180.0f);

    float r1 = CastSingleRay({world_x, world_y}, world_angle - TOF_CONE_HALF_ANGLE, walls, tof_max_range);
    float r2 = CastSingleRay({world_x, world_y}, world_angle, walls, tof_max_range);
    float r3 = CastSingleRay({world_x, world_y}, world_angle + TOF_CONE_HALF_ANGLE, walls, tof_max_range);

    float closest_surface = std::min({r1, r2, r3});
    float noisy_reading = closest_surface;
    float sigma = std::max(noise_std, closest_surface * noise_pct_of_range);
    if (sigma > 0.0f) {
        std::normal_distribution<float> noise(0.0f, sigma);
        noisy_reading += noise(rng);
    }

    return std::clamp(noisy_reading, 0.03f, tof_max_range);
}