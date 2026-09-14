#pragma once
#include <cmath>

/**
 * @file Types.hpp
 * @brief Core mathematical and configuration structures.
 * 
 * PROJECT OBJECTIVE:
 * Design and optimize an autonomous navigation system for a 3-wheeled robot
 * (2 motorized wheels + 1 passive caster/omni wheel) using exactly 3 single-point
 * Time-of-Flight (ToF) distance sensors and wheel encoders.
 */

// Basic 2D Cartesian vector
struct Vec2 {
    float x{0.0f};
    float y{0.0f};

    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
};

// 2D line segment representing flat boundary obstacles/walls
struct Wall {
    Vec2 p1;
    Vec2 p2;
};

/**
 * @struct HardwareConfig
 * @brief Physical robot attributes subject to simulation optimization.
 *
 * - track_width: Physical distance between motorized wheel centerlines (Nominal: 120 mm).
 * - side_angle_deg: Mounting angle of the left and right ToF sensors relative to chassis heading.
 *                   Explored between 25° (forward-biased) and 90° (pure lateral wall-following)
 *                   to empirically resolve turn-anticipation vs. side-clearance trade-offs.
 */
struct HardwareConfig {
    float track_width{0.120f};      // 120 mm baseline (from spec)
    float side_angle_deg{45.0f};    // Evaluated range: 25.0° to 90.0°
    float wheel_radius{0.032f};     // 32 mm nominal wheel radius
    float max_linear_speed{0.45f};  // 0.45 m/s physical motor speed ceiling
};
