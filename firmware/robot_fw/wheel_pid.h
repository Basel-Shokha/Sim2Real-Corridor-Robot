// wheel_pid.h - the per-wheel speed controller and its step-response objective.
//
// ONE implementation, included unchanged by
//   - the firmware (robot_fw.ino wheelTask and CAL STEP / CAL AUTOTUNE),
//   - the simulator (*/Robot.hpp, wheel_model pid) via #include "../firmware/robot_fw/wheel_pid.h",
//   - tools/wheelsim/tune_wheel_pid.cpp and tools/equiv/equiv_test.cpp.
// Portable C++: no Arduino headers, no heap.
//
// Units are Tom's: wheel speed in encoder ticks per 50 ms ("t50"), output in PWM counts (forward positive).
//   pwm = ff_static*sign(target) + ff_gain*target + Kp*e + Ki*sum(e*k50) + Kd*(e - e_prev)/k50
// with k50 = period / 50 ms, so the gains mean the same thing at any period. A |target| below 0.05 t50 gives
// zero PWM and clears the state (no chatter around a deadband). Anti-windup: the integral only accumulates
// while the output is not clamped.
#pragma once
#include <math.h>

namespace fw {

struct WheelPidGains {
    float kp = 0.4f, ki = 0.001f, kd = 0.05f;
    float ff_static = 35.0f, ff_gain = 2.0f;
    float pwm_limit = 120.0f;   // clamp, PWM counts
    float pwm_max = 255.0f;     // hardware maximum
};

struct WheelPid {
    float integ = 0.0f, prev_e = 0.0f;

    void Reset() { integ = 0.0f; prev_e = 0.0f; }

    // One PID period. target / meas in ticks per 50 ms, k50 = period_ms / 50. Returns the PWM (rounded).
    int Step(const WheelPidGains& g, bool enabled, float target, float meas, float k50) {
        if (!enabled || fabsf(target) < 0.05f) { Reset(); return 0; }
        float e = target - meas;
        float ff = (target > 0 ? g.ff_static : -g.ff_static) + g.ff_gain * target;
        float trial_i = integ + e * k50;
        float u = ff + g.kp * e + g.ki * trial_i + g.kd * (e - prev_e) / k50;
        float lim = g.pwm_limit < 0.0f ? 0.0f : (g.pwm_limit > g.pwm_max ? g.pwm_max : g.pwm_limit);
        if (u > lim) u = lim;
        else if (u < -lim) u = -lim;
        else integ = trial_i;  // anti-windup
        prev_e = e;
        return (int)lroundf(u);
    }
};

// Unit conversions shared by firmware and sim. m_per_tick = pi * diameter / ticks_per_rev * wheel_scale.
static inline float MetersPerTick(float diameter_m, float ticks_per_rev, float wheel_scale) {
    return 3.14159265359f * diameter_m / ticks_per_rev * wheel_scale;
}
static inline float MpsToT50(float v_mps, float m_per_tick) { return v_mps * 0.05f / m_per_tick; }
static inline float T50ToMps(float t50, float m_per_tick) { return t50 * m_per_tick / 0.05f; }

// Step-response metrics of one wheel: samples y[i] (t50) at times t[i] (s, t[0] = step instant), target tgt.
struct StepMetrics { float rise = -1, over = -1, tau = -1, ss = 0; };
static inline StepMetrics ComputeStepMetrics(const float* t, const float* y, int n, float tgt) {
    StepMetrics m;
    if (n < 6) return m;
    int third = n / 3;
    for (int i = n - third; i < n; ++i) m.ss += y[i];
    m.ss /= third;
    float peak = 0, t10 = -1, t90 = -1, t63 = -1;
    for (int i = 0; i < n; ++i) {
        float v = y[i] / tgt;
        if (v > peak) peak = v;
        if (t10 < 0 && v >= 0.1f) t10 = t[i];
        if (t63 < 0 && v >= 0.632f) t63 = t[i];
        if (t90 < 0 && v >= 0.9f) t90 = t[i];
    }
    m.rise = (t10 >= 0 && t90 >= 0) ? t90 - t10 : -1;
    m.tau = t63 >= 0 ? t63 - t[0] : -1;
    m.over = peak > 1.0f ? (peak - 1.0f) * 100.0f : 0.0f;
    return m;
}
// The auto-tune objective (firmware CAL AUTOTUNE and tools/wheelsim): rise time, plus a heavy penalty for
// overshoot above 2 % and for steady-state error. Lower is better; a step that never reaches 90 % costs 2 s.
static inline float StepCost(const StepMetrics& m, float tgt) {
    return (m.rise < 0 ? 2.0f : m.rise) + 0.05f * (m.over > 2.0f ? m.over - 2.0f : 0.0f) + 0.5f * fabsf(m.ss - tgt) / tgt;
}

}  // namespace fw
