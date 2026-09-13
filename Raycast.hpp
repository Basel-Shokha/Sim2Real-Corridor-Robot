#pragma once
#include "Types.hpp"
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>

/**
 * @file Raycast.hpp
 * @brief Simulates physical single-point ToF distance sensors (e.g., VL53L0X / VL53L1X).
 *
 * SIM-TO-REAL ACCURACY MODEL:
 * 1. Physical ToF sensors do NOT emit an infinitely thin laser line; they project a conical
 *    Field-of-View (FoV) of approximately 25 degrees.
 * 2. An internal SPAD array registers photon timestamps and detects the closest reflecting
 *    object within that cone. We model this by sampling 3 sub-rays across the cone and
 *    taking the minimum distance.
 * 3. Thermal Johnson noise and photon shot noise aggregate into Gaussian zero-mean jitter
 *    (sigma ~ 6-8 mm), injected into every simulated sample.
 */

constexpr float PI_F = 3.14159265359f;
constexpr float MAX_TOF_RANGE = 2.0f;           // Physical reliable limit indoors (2 meters)
constexpr float TOF_CONE_HALF_ANGLE = 0.218f;   // 12.5 degrees in radians (~25 deg total cone)

// Fast 2D Ray vs. Line-Segment Intersection using parametric cross products
inline float CastSingleRay(Vec2 origin, float angle, const std::vector<Wall>& walls) {
    float rdx = std::cos(angle);
    float rdy = std::sin(angle);
    float min_dist = MAX_TOF_RANGE;

    for (const auto& w : walls) {
        float v1x = origin.x - w.p1.x;
        float v1y = origin.y - w.p1.y;
        float v2x = w.p2.x - w.p1.x;
        float v2y = w.p2.y - w.p1.y;

        float cross = v2x * (-rdy) - v2y * (-rdx);
        if (std::abs(cross) < 1e-6f) continue; // Parallel, no intersection

        float t1 = (v2x * v1y - v2y * v1x) / cross; // Distance along ray
        float t2 = (v1x * (-rdy) - v1y * (-rdx)) / cross; // Normalized segment position [0, 1]

        if (t1 >= 0.0f && t2 >= 0.0f && t2 <= 1.0f) {
            if (t1 < min_dist) min_dist = t1;
        }
    }
    return min_dist;
}

// Samples the ToF optical cone and injects zero-mean Gaussian measurement noise
inline float SampleToFSensor(Vec2 origin, float nominal_angle, const std::vector<Wall>& walls, std::mt19937& rng) {
    // Sub-sample 3 rays across the 25-degree optical cone
    float r1 = CastSingleRay(origin, nominal_angle - TOF_CONE_HALF_ANGLE, walls);
    float r2 = CastSingleRay(origin, nominal_angle, walls);
    float r3 = CastSingleRay(origin, nominal_angle + TOF_CONE_HALF_ANGLE, walls);

    float closest_surface = std::min({r1, r2, r3});

    // Inject physical Gaussian sensor noise (mean = 0.0 mm, std_dev = 6.0 mm)
    std::normal_distribution<float> noise(0.0f, 0.006f);
    float noisy_reading = closest_surface + noise(rng);

    return std::clamp(noisy_reading, 0.03f, MAX_TOF_RANGE); // Clamp between 3 cm and 2.0 m
}