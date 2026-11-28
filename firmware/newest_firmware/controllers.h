// controllers.h - the robot's decision logic, ported 1:1 from the simulator.
//
// Portable C++ (no Arduino headers, no heap after construction): it is compiled into the firmware AND
// into tools/equiv/equiv_test.cpp, which feeds it the same inputs as the simulator and checks that the
// outputs are identical. If you change the math here, change the sim too (or the test fails).
//
// Sim sources this mirrors:
//   NnCtrl      <- NN/Brain.hpp        NeuralBrain::Forward + the input normalisation in NN/Robot.hpp
//   PidCtrl     <- PID/PidController.hpp  PidBrain::Control / ResetState
//   LineFitCtrl <- LineFit/LineFitController.hpp  LineFitBrain (Observe, UpdateLines, Control, ...)
//   RobotLogic  <- */Robot.hpp Robot::Step decision part (glitch filter, emergency manoeuvre from emergency.h)
//
// Conventions (same as the sim): sensor index 0 = RIGHT (-45 deg), 1 = FRONT, 2 = LEFT (+45 deg);
// distances in metres; wheel speeds in m/s, forward positive; v_l = left wheel.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "emergency.h"
#include "steer_smooth.h"
#include "nnmap.h"
#include "nnlf.h"

#define FW_HAS_NNLF 1  // NnLfCtrl, Mode::NNLINEFIT, LineFitCtrl::fit_method (tools/equiv/equiv_test.cpp)

namespace fw {

static const float PI_F = 3.14159265359f;

template <typename T> static inline T clampv(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }
template <typename T> static inline T maxv(T a, T b) { return a > b ? a : b; }
template <typename T> static inline T minv(T a, T b) { return a < b ? a : b; }

struct Mount { float x_m, y_m, angle_deg; };

// ===================================================================================== NN (5-8-2)
struct NnCtrl {
    float w1[5][8], b1[8], w2[8][2], b2[2];
    float max_speed = 0.45f;     // brain.hw.max_linear_speed (the speed the model was trained for)
    float input_range = 4.0f;    // brain.hw.input_range_m: distance that maps to input 1.0 (model property)

    void Forward(const float in[5], float out[2]) const {
        float h[8];
        for (int j = 0; j < 8; ++j) {
            float sum = b1[j];
            for (int i = 0; i < 5; ++i) sum += in[i] * w1[i][j];
            h[j] = tanhf(sum);
        }
        for (int k = 0; k < 2; ++k) {
            float sum = b2[k];
            for (int j = 0; j < 8; ++j) sum += h[j] * w2[j][k];
            out[k] = tanhf(sum);
        }
    }
    // in[] exactly as NN/Robot.hpp builds it.
    void Control(const float d[3], float enc_l, float enc_r, float& v_l, float& v_r, float in_out[5]) const {
        float in[5] = {d[0] / input_range, d[1] / input_range, d[2] / input_range,
                       (enc_l / max_speed + 1.0f) * 0.5f, (enc_r / max_speed + 1.0f) * 0.5f};
        float out[2];
        Forward(in, out);
        v_l = out[0] * max_speed;
        v_r = out[1] * max_speed;
        if (in_out) memcpy(in_out, in, sizeof in);
    }
    // Loads the 66 numbers in file order (w1 row-major 5x8, b1, w2 8x2, b2).
    void SetFlat(const float* p) {
        for (int i = 0; i < 5; ++i) for (int j = 0; j < 8; ++j) w1[i][j] = *p++;
        for (int j = 0; j < 8; ++j) b1[j] = *p++;
        for (int i = 0; i < 8; ++i) for (int j = 0; j < 2; ++j) w2[i][j] = *p++;
        for (int j = 0; j < 2; ++j) b2[j] = *p++;
    }
    void GetFlat(float* p) const {
        for (int i = 0; i < 5; ++i) for (int j = 0; j < 8; ++j) *p++ = w1[i][j];
        for (int j = 0; j < 8; ++j) *p++ = b1[j];
        for (int i = 0; i < 8; ++i) for (int j = 0; j < 2; ++j) *p++ = w2[i][j];
        for (int j = 0; j < 2; ++j) *p++ = b2[j];
    }
};

// ===================================================================================== PID
// = LineFit/BlindStart.hpp (the start rule, Nov 28 2026): gap-aware PID error; slow start until LineFit's first fit.
struct BlindStart {
    bool on = false;
    float width_m = 0.20f;     // expected corridor width (training tracks: 18-20 cm)
    float margin_m = 0.10f;    // a side reading >= width_m + margin_m is "far" (a gap or no wall)
    float speed_frac = 0.25f;  // slow start
    // Reading each side sensor gives with the robot parallel to a wall at width_m / 2 from the axle midline.
    float target_l = 0.13f, target_r = 0.13f;

    // ml, mr: (y_m, angle_deg) of the left (+angle) and right (-angle) side sensors.
    void SetTargets(float yl, float al_deg, float yr, float ar_deg) {
        const float d2r = 3.14159265f / 180.0f;
        float h = 0.5f * width_m;
        float sl = fabsf(sinf(al_deg * d2r)), sr = fabsf(sinf(ar_deg * d2r));
        target_l = sl > 0.1f ? (h - yl) / sl : h;
        target_r = sr > 0.1f ? (h + yr) / sr : h;
    }
    // Returns 0 both seen, 1 only left seen, 2 only right seen, 3 both far. err = the PID error to use (modes 0-2).
    int Error(float dl, float dr, float& err) const {
        const float far = width_m + margin_m;
        const bool l = dl < far, r = dr < far;
        if (l && r) { err = dl - dr; return 0; }
        if (l) { err = dl - (target_r + (target_l - dl)); return 1; }
        if (r) { err = (target_l + (target_r - dr)) - dr; return 2; }
        err = 0.0f;
        return 3;
    }
};

#define FW_HAS_BLIND_START 1
struct PidCtrl {
    float max_speed = 0.45f;
    float kp = 1.0f, ki = 0.0f, kd = 0.1f, base_speed_frac = 0.65f;
    float error_clip_m = 0.30f, integral_limit = 0.50f, d_filter_alpha = 0.30f, slowdown_frac = 0.50f;
    // Constant cruise speed (= PID/PidController.hpp const_speed): base = v_min + speed_frac * (max_v - v_min), the
    // same every tick, v_l = base - turn, v_r = base + turn. Live parameters speed_mode / speed_frac / v_min.
    bool const_speed = false;
    float speed_frac = 0.75f, v_min = 0.013f;
    int left_idx = 2, right_idx = 0;
    float integral = 0.0f, prev_err = 0.0f, d_filtered = 0.0f;
    bool has_prev = false;
    float last_err = 0.0f, last_turn = 0.0f;  // telemetry only
    // Gap-aware error (BlindStart): MODE PID option pid_gap (= PidController.hpp gap_aware). In LineFit's fb_pid it is
    // the start rule (= LineFitController.hpp FallbackPid blind): used only while blind, at the slow start speed (gap_slow).
    BlindStart gap;
    bool gap_slow = false;
    float g_yl = 0.0f, g_al = 45.0f, g_yr = 0.0f, g_ar = -45.0f;

    void SetMounts(const Mount m[3]) {
        left_idx = 0; right_idx = 0;
        for (int i = 1; i < 3; ++i) {
            if (m[i].angle_deg > m[left_idx].angle_deg) left_idx = i;
            if (m[i].angle_deg < m[right_idx].angle_deg) right_idx = i;
        }
        g_yl = m[left_idx].y_m; g_al = m[left_idx].angle_deg; g_yr = m[right_idx].y_m; g_ar = m[right_idx].angle_deg;
        GapTargets();
    }
    void GapTargets() { gap.SetTargets(g_yl, g_al, g_yr, g_ar); }  // after changing gap.width_m
    void ResetState() { integral = 0.0f; prev_err = 0.0f; d_filtered = 0.0f; has_prev = false; }

    // blind = no corridor axis (always for MODE PID); the gap rule applies only when gap.on and blind.
    void Control(const float d[3], float dt, float& v_l, float& v_r, bool blind = true) {
        const float max_v = max_speed;
        float e_raw = d[left_idx] - d[right_idx];
        const bool use_gap = gap.on && blind;
        if (use_gap && gap.Error(d[left_idx], d[right_idx], e_raw) == 3) {  // no wall either side: straight on, state frozen
            float b = base_speed_frac * max_v;
            if (const_speed) b = v_min + speed_frac * (max_v - v_min);
            if (gap_slow) b = v_min + gap.speed_frac * (max_v - v_min);
            v_l = v_r = clampv(b, -max_v, max_v);
            last_err = 0.0f; last_turn = 0.0f;
            return;
        }
        float err = clampv(e_raw, -error_clip_m, error_clip_m);
        integral = clampv(integral + err * dt, -integral_limit, integral_limit);
        float raw_d = has_prev ? (err - prev_err) / dt : 0.0f;
        // alpha is defined per 50 ms; same filter time constant at any dt (PidController.hpp).
        float a = 1.0f - powf(1.0f - clampv(d_filter_alpha, 0.0f, 1.0f), dt / 0.05f);
        d_filtered = a * raw_d + (1.0f - a) * d_filtered;
        prev_err = err;
        has_prev = true;
        float turn = kp * err + ki * integral + kd * d_filtered;
        turn = clampv(turn, -max_v, max_v);
        float sf = clampv(slowdown_frac, 0.0f, 1.0f);
        float base = base_speed_frac * max_v * (1.0f - sf * fabsf(turn) / max_v);
        if (const_speed) base = v_min + speed_frac * (max_v - v_min);
        if (use_gap && gap_slow) base = v_min + gap.speed_frac * (max_v - v_min);  // LineFit slow start
        v_l = clampv(base - turn, -max_v, max_v);
        v_r = clampv(base + turn, -max_v, max_v);
        last_err = err; last_turn = turn;
    }
};

// ===================================================================================== LineFit
struct Line2 {
    bool ok = false;
    float cx = 0.0f, cy = 0.0f, dx = 1.0f, dy = 0.0f, spread = 0.0f, rms = 0.0f;
    int n = 0;
    float SignedDist(float px, float py) const { return dx * (py - cy) - dy * (px - cx); }
};

struct LineFitCtrl {
    static const int CAP = 400;  // max window (the sim clamps the window to [8, 400])
    struct Pt { float x, y; int seq; float s; };  // s = odometry distance driven when the point was seen

    // Trained (best_linefit_model.txt)
    float k_heading = 0.30f, k_center = 3.0f, window_s = 1.0f;  // window in seconds of wall points
    float window_m = 0.0f;  // > 0: window in METRES driven instead (LineFitController.hpp)
    // Fit-quality fallback to the PID law (tasks.txt A2), same as LineFitController.hpp
    bool fallback_enabled = false;
    float fb_q_low = 0.3f, fb_q_high = 0.5f;
    PidCtrl fb_pid;          // the fallback steering law (its gains are set by the owner)
    bool in_fallback = false;
    float quality = 0.0f;
    float path_s = 0.0f;
    // Shaping (linefit_params.txt); the ones the sim hard-codes are listed too, so they are tunable here.
    float max_speed = 0.45f, track_width = 0.12f;
    float base_speed_frac = 1.0f, max_point_range_m = 1.0f, max_aim_offset_rad = 0.35f;
    float min_fit_spread_m = 0.12f, outlier_m = 0.03f, acquire_turn_speed = 0.12f, max_parallel_deg = 20.0f;
    float max_fit_rms_m = 0.02f, brake_frac = 0.35f, brake_margin_m = 0.04f;
    float front_slow_m = 0.0f, front_stop_m = 0.08f;  // front brake (= LineFit/LineFitController.hpp), off at 0
    bool const_speed = false;  // constant cruise (= LineFitController.hpp const_speed); fb_pid carries its own copy
    float speed_frac = 0.75f, v_min = 0.013f;
    bool cone_from_start = true;  // tilt fix (= LineFitController.hpp lf_cone_from_start 1, as firmware/robot_fw)
    // Hough wall finding (= LineFitHough/LineFitController.hpp HoughWalls / UpdateLinesHough; Dr. David Dovrat's
    // suggestion): every point votes for a wall direction + distance, the best pair (one wall each side) wins and its
    // inliers (+-hough_band_m) are fitted as before. MODE LFH turns it on; MODE LF uses the least-squares split.
    bool use_hough = false;
    float hough_band_m = 0.02f, hough_search_deg = 30.0f;
    static constexpr float HOUGH_TH_STEP_DEG = 2.0f, HOUGH_RHO_STEP_M = 0.01f, HOUGH_RHO_MAX_M = 1.0f;
    static const int HOUGH_HALF = 100, HOUGH_NR = 2 * HOUGH_HALF + 1;  // = lround(RHO_MAX / RHO_STEP)
    // RANSAC line fit (= LineFit/LineFitController.hpp fit_method 2 / RansacFit; MODE LF-RANSAC): ransac_lines random
    // 2-point lines, the one with the most points within ransac_thr_m wins, TLS refit on its inliers.
    int fit_method = 0;  // 0 = TLS + outlier refit, 2 = RANSAC
    float ransac_thr_m = 0.01f;
    int ransac_lines = 50;
    float cone_half_rad = 0.0f;  // ToF cone correction (= LineFitController.hpp PointDirection); 0 = off
    int center_idx = 1;
    Mount mounts[3];
    float left_angle_deg = -45.0f, right_angle_deg = 45.0f;  // hw.left/right_angle_deg = sensors[0]/[2]

    // State
    float ox = 0, oy = 0, oth = 0;
    Pt cloud[CAP]; int cloud_n = 0;
    int next_seq = 0;
    bool axis_known = false;
    float axis = 0, corridor_half = 0;
    Line2 left_line, right_line;
    int walls_seen = 0;
    float acquire_dir = 1.0f; bool acquire_dir_set = false;
    float last_centre_err = 0.0f; bool last_brake = false;  // telemetry only
    float dt_ = 0.05f;  // dt of the last Observe()

    // Scratch buffers, on the HEAP (allocated once at boot, never freed): 16 KB that does not fit in the ESP32's
    // static DRAM once WiFi + BLE are linked in. Same size and use as the old fixed arrays.
    Pt* s_pts = new Pt[CAP]; Pt* s_lp = new Pt[CAP]; Pt* s_rp = new Pt[CAP]; Pt* s_all = new Pt[CAP]; Pt* s_kept = new Pt[CAP];

    void SetMounts(const Mount m[3]) {
        for (int i = 0; i < 3; ++i) mounts[i] = m[i];
        left_angle_deg = m[0].angle_deg; right_angle_deg = m[2].angle_deg;
        center_idx = 1;
        for (int i = 0; i < 3; ++i)
            if (fabsf(m[i].angle_deg) < fabsf(m[center_idx].angle_deg)) center_idx = i;
    }
    void ResetState() {
        ox = oy = oth = 0; cloud_n = 0; next_seq = 0; axis_known = false; axis = 0; corridor_half = 0;
        left_line = right_line = Line2(); walls_seen = 0; acquire_dir_set = false;
        path_s = 0; fb_pid.ResetState(); in_fallback = false; quality = 0;
    }
    static float Wrap(float a) {
        while (a > PI_F) a -= 2.0f * PI_F;
        while (a <= -PI_F) a += 2.0f * PI_F;
        return a;
    }
    static Line2 Fit(const Pt* pts, int n) {
        Line2 L; L.n = n;
        if (n < 4) return L;
        float mx = 0, my = 0;
        for (int i = 0; i < n; ++i) { mx += pts[i].x; my += pts[i].y; }
        mx /= n; my /= n;
        float sxx = 0, syy = 0, sxy = 0;
        for (int i = 0; i < n; ++i) { float x = pts[i].x - mx, y = pts[i].y - my; sxx += x * x; syy += y * y; sxy += x * y; }
        sxx /= n; syy /= n; sxy /= n;
        float a = 0.5f * atan2f(2.0f * sxy, sxx - syy);
        float tr = 0.5f * (sxx + syy), det = sqrtf(0.25f * (sxx - syy) * (sxx - syy) + sxy * sxy);
        L.cx = mx; L.cy = my; L.dx = cosf(a); L.dy = sinf(a);
        L.spread = 3.5f * sqrtf(maxv(0.0f, tr + det));
        L.rms = sqrtf(maxv(0.0f, tr - det));
        L.ok = true;
        return L;
    }
    // Deterministic pseudo-random pairs (LCG seeded by the newest point), exactly as the sim's RansacFit.
    Line2 RansacFit(const Pt* pts, int n) {
        Line2 L;
        if (n < 4) { L.n = n; return L; }
        unsigned st = 2654435761u * (unsigned)(pts[n - 1].seq + 1) + (unsigned)n;
        int best_in = -1; float best_res = 1e30f, bdx = 1, bdy = 0, bx = 0, by = 0;
        for (int k = 0; k < ransac_lines; ++k) {
            st = st * 1664525u + 1013904223u; int i = (int)((st >> 8) % (unsigned)n);
            st = st * 1664525u + 1013904223u; int j = (int)((st >> 8) % (unsigned)n);
            if (i == j) continue;
            float dx = pts[j].x - pts[i].x, dy = pts[j].y - pts[i].y, len = sqrtf(dx * dx + dy * dy);
            if (len < 0.02f) continue;
            dx /= len; dy /= len;
            int in = 0; float res = 0.0f;
            for (int q = 0; q < n; ++q) {
                float r = fabsf(dx * (pts[q].y - pts[i].y) - dy * (pts[q].x - pts[i].x));
                if (r <= ransac_thr_m) { ++in; res += r; }
            }
            if (in > best_in || (in == best_in && res < best_res)) { best_in = in; best_res = res; bdx = dx; bdy = dy; bx = pts[i].x; by = pts[i].y; }
        }
        if (best_in < 4) return Fit(pts, n);
        int k = 0;
        for (int q = 0; q < n; ++q)
            if (fabsf(bdx * (pts[q].y - by) - bdy * (pts[q].x - bx)) <= ransac_thr_m) s_kept[k++] = pts[q];
        return Fit(s_kept, k);
    }
    Line2 RobustFit(const Pt* pts, int n) {
        if (fit_method == 2) {
            Line2 L = RansacFit(pts, n);
            L.ok = L.ok && L.n >= 6 && L.spread >= min_fit_spread_m && L.rms <= max_fit_rms_m;
            return L;
        }
        Line2 L = Fit(pts, n);
        if (!L.ok) return L;
        int k = 0;
        for (int i = 0; i < n; ++i)
            if (fabsf(L.SignedDist(pts[i].x, pts[i].y)) <= outlier_m + 2.0f * L.rms) s_kept[k++] = pts[i];
        if (k >= 4 && k < n) L = Fit(s_kept, k);
        L.ok = L.ok && L.n >= 6 && L.spread >= min_fit_spread_m && L.rms <= max_fit_rms_m;
        return L;
    }
    bool IsLeft(const Pt& p, float nx, float ny) const { return (p.x - ox) * nx + (p.y - oy) * ny > 0.0f; }

    int ChangePoints() const { int n = (int)lroundf(3.0f * 0.05f / dt_); return n > 3 ? n : 3; }
    void DropMovedWall(const Line2& fit, bool left_side) {
        const int CHANGE_POINTS = ChangePoints();
        if (fit.n < 4) return;
        float nx = -sinf(axis), ny = cosf(axis);
        int side_n = 0;
        for (int i = 0; i < cloud_n; ++i) if (IsLeft(cloud[i], nx, ny) == left_side) ++side_n;
        if (side_n < CHANGE_POINTS + 4) return;
        // The cloud is in increasing seq order, so the newest side points are found from the back
        // (the sim sorts by seq descending; seqs are unique, so this is the same set in the same order).
        int sign = 0, found = 0, keep_from = 0;
        for (int i = cloud_n - 1; i >= 0 && found < CHANGE_POINTS; --i) {
            if (IsLeft(cloud[i], nx, ny) != left_side) continue;
            float r = fit.SignedDist(cloud[i].x, cloud[i].y);
            if (fabsf(r) < 1.5f * outlier_m) return;
            int sg = r > 0.0f ? 1 : -1;
            if (sign != 0 && sg != sign) return;
            sign = sg;
            keep_from = cloud[i].seq;
            ++found;
        }
        int w = 0;
        for (int i = 0; i < cloud_n; ++i) {
            bool drop = IsLeft(cloud[i], nx, ny) == left_side && cloud[i].seq < keep_from;
            if (!drop) cloud[w++] = cloud[i];
        }
        cloud_n = w;
    }
    static float AlignTo(float a, float toward) {
        return fabsf(Wrap(a - toward)) <= 0.5f * PI_F ? Wrap(a) : Wrap(a + PI_F);
    }

    float PointDirection(float sensor_axis, bool left_side) const {
        if (cone_half_rad <= 0.0f || (!axis_known && !cone_from_start)) return sensor_axis;
        float ax = axis_known ? axis : oth;  // before the first line: the heading (tilt fix, = LineFitController.hpp)
        float normal = ax + (left_side ? 0.5f * PI_F : -0.5f * PI_F);
        float diff = Wrap(normal - sensor_axis);
        if (fabsf(diff) <= cone_half_rad) return normal;
        return sensor_axis + (diff > 0.0f ? cone_half_rad : -cone_half_rad);
    }
    void Observe(const float d[3], float enc_l, float enc_r, float dt) {
        dt_ = dt;
        float v = 0.5f * (enc_l + enc_r);
        float w = (enc_r - enc_l) / track_width;
        ox += v * cosf(oth) * dt;
        oy += v * sinf(oth) * dt;
        oth = Wrap(oth + w * dt);
        path_s += fabsf(v) * dt;
        for (int i = 0; i < 3; ++i) {
            if (i == center_idx) continue;
            if (d[i] > max_point_range_m) continue;
            const Mount& m = mounts[i];
            float sx = ox + cosf(oth) * m.x_m - sinf(oth) * m.y_m;
            float sy = oy + sinf(oth) * m.x_m + cosf(oth) * m.y_m;
            float a = PointDirection(oth + m.angle_deg * (PI_F / 180.0f), m.angle_deg > 0.0f);
            if (cloud_n == CAP) { memmove(cloud, cloud + 1, sizeof(Pt) * (CAP - 1)); --cloud_n; }
            cloud[cloud_n++] = {sx + cosf(a) * d[i], sy + sinf(a) * d[i], next_seq++, path_s};
        }
        int drop = 0;
        if (window_m > 0.0f) {  // the last window_m metres driven (cloud is in time order)
            while (drop < cloud_n && path_s - cloud[drop].s > window_m) ++drop;
        } else {
            int cap = clampv((int)lroundf(window_s * 2.0f / dt), 8, 400);
            if (cloud_n > cap) drop = cloud_n - cap;
        }
        if (drop > 0) {
            memmove(cloud, cloud + drop, sizeof(Pt) * (cloud_n - drop));
            cloud_n -= drop;
        }
        UpdateLines();
    }

    bool HoughWalls(int n, float guess, bool full, Line2& A, Line2& B) {
        const float dth = HOUGH_TH_STEP_DEG * (PI_F / 180.0f);
        int nth = full ? (int)lroundf(PI_F / dth) : 2 * (int)lroundf(hough_search_deg / HOUGH_TH_STEP_DEG) + 1;
        float th0 = full ? 0.0f : guess - (float)(nth / 2) * dth;
        const int half = HOUGH_HALF, nr = HOUGH_NR;
        const int bw = maxv(1, (int)lroundf(hough_band_m / HOUGH_RHO_STEP_M));
        int acc[HOUGH_NR + 1], pre[HOUGH_NR + 1];
        int best = 0; float bth = 0, brl = 0, brr = 0; bool hasl = false, hasr = false;
        for (int t = 0; t < nth; ++t) {
            float th = th0 + t * dth, nx = -sinf(th), ny = cosf(th);
            for (int b = 0; b <= nr; ++b) acc[b] = 0;
            for (int i = 0; i < n; ++i) {
                int b = (int)lroundf(((s_pts[i].x - ox) * nx + (s_pts[i].y - oy) * ny) / HOUGH_RHO_STEP_M) + half;
                if (b >= 0 && b < nr) ++acc[b];
            }
            pre[0] = 0;
            for (int b = 0; b < nr; ++b) pre[b + 1] = pre[b] + acc[b];
            int vl = 0, vr = 0, il = -1, ir = -1;
            for (int b = half + 1; b < nr; ++b) { int v = pre[minv(nr, b + bw + 1)] - pre[maxv(0, b - bw)]; if (v > vl) { vl = v; il = b; } }
            for (int b = 0; b < half; ++b) { int v = pre[minv(nr, b + bw + 1)] - pre[maxv(0, b - bw)]; if (v > vr) { vr = v; ir = b; } }
            if (vl + vr > best) {
                best = vl + vr; bth = th; hasl = il >= 0; hasr = ir >= 0;
                brl = (il - half) * HOUGH_RHO_STEP_M; brr = (ir - half) * HOUGH_RHO_STEP_M;
            }
        }
        if (best == 0) return false;
        float nx = -sinf(bth), ny = cosf(bth);
        int nl = 0, nrp = 0;
        for (int i = 0; i < n; ++i) {
            float r = (s_pts[i].x - ox) * nx + (s_pts[i].y - oy) * ny;
            if (hasl && fabsf(r - brl) <= hough_band_m) s_lp[nl++] = s_pts[i];
            else if (hasr && fabsf(r - brr) <= hough_band_m) s_rp[nrp++] = s_pts[i];
        }
        A = RobustFit(s_lp, nl);
        B = RobustFit(s_rp, nrp);
        return A.ok || B.ok;
    }
    void UpdateLinesHough() {
        int n = cloud_n;
        if (n < 8) return;
        memcpy(s_pts, cloud, sizeof(Pt) * n);
        float guess = axis_known ? axis : oth;
        Line2 A, B;
        if (!HoughWalls(n, guess, !axis_known, A, B)) return;
        float new_axis;
        if (A.ok && B.ok) {
            float aa = AlignTo(atan2f(A.dy, A.dx), guess), ab = AlignTo(atan2f(B.dy, B.dx), guess);
            if (fabsf(Wrap(aa - ab)) * (180.0f / PI_F) <= max_parallel_deg) {
                float wa = A.spread, wb = B.spread;
                new_axis = atan2f(wa * sinf(aa) + wb * sinf(ab), wa * cosf(aa) + wb * cosf(ab));
            } else {
                new_axis = A.spread >= B.spread ? aa : ab;
                (A.spread >= B.spread ? B : A).ok = false;
            }
        } else {
            const Line2& one = A.ok ? A : B;
            new_axis = AlignTo(atan2f(one.dy, one.dx), guess);
        }
        axis = AlignTo(new_axis, axis_known ? axis : oth);
        axis_known = true;
        float nx = -sinf(axis), ny = cosf(axis);  // left / right relative to the final axis
        Line2 Lf, Rf;
        if (A.ok) { if ((A.cx - ox) * nx + (A.cy - oy) * ny > 0.0f) Lf = A; else Rf = A; }
        if (B.ok) { if ((B.cx - ox) * nx + (B.cy - oy) * ny > 0.0f) Lf = B; else Rf = B; }
        DropMovedWall(Lf, true);
        DropMovedWall(Rf, false);
        left_line = Lf;
        right_line = Rf;
        walls_seen = (Lf.ok ? 1 : 0) + (Rf.ok ? 1 : 0);
    }
    void UpdateLines() {
        if (use_hough) { UpdateLinesHough(); return; }
        int n = cloud_n;
        if (n < 8) return;
        memcpy(s_pts, cloud, sizeof(Pt) * n);
        float guess = axis_known ? axis : oth;
        Line2 Lf, Rf;
        for (int iter = 0; iter < 2; ++iter) {
            float nx = -sinf(guess), ny = cosf(guess);
            int nl = 0, nr = 0;
            for (int i = 0; i < n; ++i) {
                if ((s_pts[i].x - ox) * nx + (s_pts[i].y - oy) * ny > 0.0f) s_lp[nl++] = s_pts[i];
                else s_rp[nr++] = s_pts[i];
            }
            Lf = RobustFit(s_lp, nl);
            Rf = RobustFit(s_rp, nr);
            float new_axis;
            if (Lf.ok && Rf.ok && fabsf(Lf.SignedDist(Rf.cx, Rf.cy)) < 0.05f
                && fabsf(Lf.dx * Rf.dx + Lf.dy * Rf.dy) > 0.94f) {
                memcpy(s_all, s_lp, sizeof(Pt) * nl);
                memcpy(s_all + nl, s_rp, sizeof(Pt) * nr);
                Lf = RobustFit(s_all, nl + nr);
                Rf = Line2();
            }
            if (Lf.ok && Rf.ok) {
                float al = AlignTo(atan2f(Lf.dy, Lf.dx), guess);
                float ar = AlignTo(atan2f(Rf.dy, Rf.dx), guess);
                if (fabsf(Wrap(al - ar)) * (180.0f / PI_F) <= max_parallel_deg) {
                    float wl = Lf.spread, wr = Rf.spread;
                    new_axis = atan2f(wl * sinf(al) + wr * sinf(ar), wl * cosf(al) + wr * cosf(ar));
                } else {
                    new_axis = Lf.spread >= Rf.spread ? al : ar;
                    (Lf.spread >= Rf.spread ? Rf : Lf).ok = false;
                }
            } else if (Lf.ok || Rf.ok) {
                const Line2& one = Lf.ok ? Lf : Rf;
                new_axis = AlignTo(atan2f(one.dy, one.dx), guess);
            } else {
                return;
            }
            guess = AlignTo(new_axis, axis_known ? axis : oth);
        }
        axis = guess;
        axis_known = true;
        DropMovedWall(Lf, true);
        DropMovedWall(Rf, false);
        left_line = Lf;
        right_line = Rf;
        walls_seen = (Lf.ok ? 1 : 0) + (Rf.ok ? 1 : 0);
    }

    float LineQuality(const Line2& L) const {
        if (!L.ok) return 0.0f;
        float cover = clampv(L.spread / (2.0f * min_fit_spread_m), 0.0f, 1.0f);
        float straight = clampv(1.0f - L.rms / max_fit_rms_m, 0.0f, 1.0f);
        return cover * straight;
    }
    void Control(const float d[3], float& v_l, float& v_r) {
        const float max_v = max_speed;
        quality = maxv(LineQuality(left_line), LineQuality(right_line));
        if (fallback_enabled) {
            bool want = !axis_known || (in_fallback ? quality < fb_q_high : quality < fb_q_low);
            if (want && !in_fallback) fb_pid.ResetState();
            in_fallback = want;
            if (in_fallback) { fb_pid.Control(d, dt_, v_l, v_r, !axis_known); return; }
        }
        if (!axis_known) {  // no lines yet: the PID law (no turn-in-place search; = LineFitController.hpp)
            fb_pid.Control(d, dt_, v_l, v_r, true);  // start rule when fb_pid.gap.on
            return;
        }
        float centre_err = 0.0f;
        float rel = Wrap(oth - axis);
        if (fabsf(rel) < 0.6f) {
            float lat[3]; bool valid[3];
            for (int i = 0; i < 3; ++i) {
                float a = rel + mounts[i].angle_deg * (PI_F / 180.0f);
                lat[i] = d[i] * sinf(a);
                valid[i] = i != center_idx && d[i] < max_point_range_m && fabsf(sinf(a)) > 0.3f;
            }
            float left = -1.0f, right = -1.0f;
            for (int i = 0; i < 3; ++i) {
                if (!valid[i]) continue;
                if (lat[i] > 0.0f) left = left < 0.0f ? lat[i] : minv(left, lat[i]);
                else right = right < 0.0f ? -lat[i] : minv(right, -lat[i]);
            }
            if (left > 0.0f && right > 0.0f) {
                centre_err = 0.5f * (left - right);
                float a = 1.0f - powf(0.8f, dt_ / 0.05f);  // 20 % per 50 ms at any period
                corridor_half = corridor_half <= 0.0f ? 0.5f * (left + right) : (1.0f - a) * corridor_half + a * 0.5f * (left + right);
            } else if (left > 0.0f && corridor_half > 0.0f) {
                centre_err = left - corridor_half;
            } else if (right > 0.0f && corridor_half > 0.0f) {
                centre_err = corridor_half - right;
            }
        }
        float aim = axis + clampv(k_center * centre_err, -max_aim_offset_rad, max_aim_offset_rad);
        float heading_err = Wrap(aim - oth);
        float turn = clampv(k_heading * heading_err, -max_v, max_v);
        float along = maxv(0.0f, cosf(Wrap(oth - axis)));
        float base = base_speed_frac * max_v * along * along;
        last_brake = SurpriseAhead(d);
        if (last_brake) base *= brake_frac;
        if (front_slow_m > front_stop_m) base *= clampv((d[center_idx] - front_stop_m) / (front_slow_m - front_stop_m), 0.0f, 1.0f);
        if (const_speed) base = v_min + speed_frac * (max_v - v_min);  // constant cruise: no cos^2, no brakes
        v_l = clampv(base - turn, -max_v, max_v);
        v_r = clampv(base + turn, -max_v, max_v);
        last_centre_err = centre_err;
    }
    float PredictedReading(int i, const Line2& L) const {
        const Mount& m = mounts[i];
        float sx = ox + cosf(oth) * m.x_m - sinf(oth) * m.y_m;
        float sy = oy + sinf(oth) * m.x_m + cosf(oth) * m.y_m;
        float a = oth + m.angle_deg * (PI_F / 180.0f);
        float rx = cosf(a), ry = sinf(a);
        float denom = L.dx * ry - L.dy * rx;
        if (fabsf(denom) < 1e-4f) return -1.0f;
        float t = -L.SignedDist(sx, sy) / denom;
        return t > 0.0f ? t : -1.0f;
    }
    bool SurpriseAhead(const float d[3]) const {
        for (int i = 0; i < 3; ++i) {
            if (i == center_idx) continue;
            const Line2* lines[2] = {&left_line, &right_line};
            for (int k = 0; k < 2; ++k) {
                const Line2* L = lines[k];
                if (!L->ok) continue;
                float pred = PredictedReading(i, *L);
                if (pred > 0.0f && pred < max_point_range_m && d[i] < pred - brake_margin_m) return true;
            }
        }
        return false;
    }
};

// ===================================================================================== NN-map
// docs/design_nn_map.md. Everything is in nnmap.h (the same file the simulator includes); this only holds the state.
struct MapCtrl {
    nnmap::Params P;
    nnmap::Weights W;
    nnmap::Memory mem;
    nnmap::Inputs in;
    float out[2] = {0, 0};  // raw network outputs of the last tick (log: speed = sigmoid(out0), turn = tanh(out1))
    void ResetState() { mem.Reset(); out[0] = out[1] = 0; }
    void Observe(const float d[3], float enc_l, float enc_r, float dt) { mem.Observe(P, d, enc_l, enc_r, dt); }
    void Control(float enc_l, float enc_r, float& v_l, float& v_r) {
        mem.Build(P, enc_l, enc_r, in);
        nnmap::Forward(W, in, out);
        nnmap::Wheels(P, out, v_l, v_r);
    }
    void SetFlat(const float* p) { memcpy(&W, p, sizeof W); }
};

// ===================================================================================== NN-LineFit
// NNMap/LfNet.hpp (-DNNLF): LineFit (odometry, wall points, line fits; its steering law unused) + a 10-16-16-2 network
// on LineFit's outputs, output mapping as NN-map. The LineFit instance is the firmware's own (shared with MODE LF:
// only one mode runs at a time), configured with the NN-LineFit model's window.
struct NnLfCtrl {
    LineFitCtrl* lf = nullptr;
    nnmap::Params P;       // output mapping (top speed, omega_max, track), as NN-map
    lfnet::Weights W;
    lfnet::Inputs in;
    float last_d[3] = {0, 0, 0}, last_enc_l = 0, last_enc_r = 0;
    float out[2] = {0, 0};
    void ResetState() { if (lf) lf->ResetState(); last_enc_l = last_enc_r = 0; out[0] = out[1] = 0; last_d[0] = last_d[1] = last_d[2] = 0; }
    void Observe(const float d[3], float enc_l, float enc_r, float dt) {
        lf->Observe(d, enc_l, enc_r, dt);
        last_enc_l = enc_l; last_enc_r = enc_r;
        for (int i = 0; i < 3; ++i) last_d[i] = d[i];
    }
    void Control(float& v_l, float& v_r) {
        // Start rule (= LfNet.hpp blind_start): LineFit's gap-aware PID at the slow start speed until the axis exists.
        if (lf->fb_pid.gap.on && !lf->axis_known) { lf->fb_pid.Control(last_d, lf->dt_, v_l, v_r, true); return; }
        lfnet::BuildInputs(*lf, last_d, last_enc_l, last_enc_r, P.top_speed, in);
        lfnet::Forward(W, in, out);
        nnmap::Wheels(P, out, v_l, v_r);
    }
    void SetFlat(const float* p) { memcpy(&W, p, sizeof W); }
};

// ===================================================================================== Robot logic
// NNLINEFIT = 9 (7 / 8 are the run-log codes of LF-Hough / LF-RANSAC, which run as LINEFIT).
enum class Mode : uint8_t { IDLE = 0, NN = 1, PID = 2, LINEFIT = 3, MANUAL = 4, CALIB = 5, NNMAP = 6, NNLINEFIT = 9 };
enum class RState : uint8_t { NAVIGATING = 0, EMERG_STOP = 1, EMERG_REVERSE = 2 };  // = sim RobotState

struct LogicParams {
    float dt = 0.05f;                    // SIMULATION_DT
    float tof_max_range = 4.0f;          // readings are clamped to [min, max] like the sim
    float tof_min_range = 0.04f;
    float glitch_threshold_m = 0.3f;     // error_params.txt tof_glitch_threshold_m
    float glitch_max_hold_s = 0.15f;     // error_params.txt tof_glitch_max_hold_s (held for at most this long)
    emerg::Params emerg;                 // emergency manoeuvre (emergency.h, shared with the sim)
    smooth::Params steer;                // output smoothing (steer_smooth.h, shared with the sim)
};

// One control tick = Robot::Step without the physics. Inputs: raw ToF (m) and the encoder speeds of the
// motion just finished (m/s). Output: wheel speed commands (m/s).
struct RobotLogic {
    LogicParams p;
    Mode mode = Mode::IDLE;
    NnCtrl* nn = nullptr;
    PidCtrl* pid = nullptr;
    LineFitCtrl* lf = nullptr;
    MapCtrl* nnm = nullptr;
    NnLfCtrl* nnlf = nullptr;

    float dists[3] = {4, 4, 4}, last_valid[3] = {4, 4, 4};
    int hold[3] = {0, 0, 0};
    float v_l = 0, v_r = 0;
    RState state = RState::NAVIGATING;
    emerg::Logic emergency;
    smooth::Filter steer;
    bool performed_scan = false;  // an emergency manoeuvre happened in this run
    float nn_in[5] = {0, 0, 0, 0, 0};
    // The controller's own output this tick (m/s), before the output smoothing and NoReverse (= v_l / v_r otherwise).
    float raw_l = 0, raw_r = 0;
    // Manual mode target (m/s)
    float manual_l = 0, manual_r = 0;

    void Reset() {
        for (int i = 0; i < 3; ++i) { dists[i] = p.tof_max_range; last_valid[i] = p.tof_max_range; hold[i] = 0; }
        v_l = v_r = 0; state = RState::NAVIGATING; performed_scan = false;
        emergency.Reset();
        steer.Reset();
        if (pid) pid->ResetState();
        if (lf) lf->ResetState();
        if (nnm) nnm->ResetState();
        if (nnlf && mode == Mode::NNLINEFIT) nnlf->ResetState();
    }

    // dt: time since the previous Step (s). The sim passes its fixed step; the robot the measured period.
    void Step(const float raw_in[3], float enc_l, float enc_r, float dt) {
        p.dt = dt;
        const int hold_steps = (int)lroundf(p.glitch_max_hold_s / dt);  // = SimConfig::GlitchHoldSteps()
        for (int i = 0; i < 3; ++i) {
            float raw = clampv(raw_in[i], p.tof_min_range, p.tof_max_range);
            if (raw > last_valid[i] && (raw - last_valid[i]) > p.glitch_threshold_m && hold[i] < hold_steps) {
                dists[i] = last_valid[i];
                ++hold[i];
            } else {
                dists[i] = raw; last_valid[i] = raw; hold[i] = 0;
            }
        }
        if (mode == Mode::MANUAL) { v_l = raw_l = manual_l; v_r = raw_r = manual_r; return; }
        if (mode != Mode::NN && mode != Mode::PID && mode != Mode::LINEFIT && mode != Mode::NNMAP && mode != Mode::NNLINEFIT) { v_l = v_r = raw_l = raw_r = 0; return; }

        if (mode == Mode::LINEFIT && lf) lf->Observe(dists, enc_l, enc_r, p.dt);
        if (mode == Mode::NNMAP && nnm) nnm->Observe(dists, enc_l, enc_r, p.dt);  // = NNMap/Robot.hpp, every tick
        if (mode == Mode::NNLINEFIT && nnlf) nnlf->Observe(dists, enc_l, enc_r, p.dt);  // = NNMap/Robot.hpp (-DNNLF)

        // Emergency manoeuvre (emergency.h; same code as */Robot.hpp). OFF by default (emerg_on 0): it reversed.
        emergency.p = p.emerg;
        bool ended = false;
        if (emergency.Step(dists, enc_l, enc_r, p.dt, v_l, v_r, ended)) {
            performed_scan = true;
            state = emergency.state == emerg::STOP ? RState::EMERG_STOP : RState::EMERG_REVERSE;
            raw_l = v_l; raw_r = v_r;
            return;
        }
        state = RState::NAVIGATING;
        if (ended) steer.Reset();
        if (ended && mode == Mode::PID && pid) pid->ResetState();
        if (mode == Mode::NN && nn) nn->Control(dists, enc_l, enc_r, v_l, v_r, nn_in);
        else if (mode == Mode::PID && pid) pid->Control(dists, p.dt, v_l, v_r);
        else if (mode == Mode::LINEFIT && lf) lf->Control(dists, v_l, v_r);
        else if (mode == Mode::NNMAP && nnm) nnm->Control(enc_l, enc_r, v_l, v_r);
        else if (mode == Mode::NNLINEFIT && nnlf) nnlf->Control(v_l, v_r);
        raw_l = v_l; raw_r = v_r;
        steer.p = p.steer;
        steer.Apply(v_l, v_r, p.dt);
        emerg::NoReverse(v_l, v_r);  // never drive backwards (emergency.h, same as */Robot.hpp)
    }
};

}  // namespace fw
