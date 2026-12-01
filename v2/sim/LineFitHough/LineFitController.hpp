#pragma once
#include "Types.hpp"
#include "SimConfig.hpp"
#include "BlindStart.hpp"
#include <algorithm>
#include <deque>
#include <random>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

// LineFit: estimate the two walls as straight lines, then steer on the estimate.
//
// 1. ODOMETRY. The wheel encoders tell how far each wheel moved, so the robot keeps its own pose
//    estimate (x, y, heading) in an "odometry frame" that starts at (0, 0, 0) where it was placed.
//    It drifts over time (slip, mismatched wheels), but the recent past is accurate enough.
// 2. POINTS. Every ToF reading is a point on some wall: robot pose + reading * (sensor direction).
//    The last `window` readings are kept as a point cloud in that same frame.
// 3. LINES. The cloud is split into the points left and right of the robot's estimated track axis,
//    and a straight line is fitted to each side (least squares, like an Excel trendline, but in the
//    "direction + point" form, because y = mx + b breaks for a wall that runs straight up: m = infinity).
// 4. STEERING. Two separate errors come out of the lines:
//      heading error = robot heading - wall direction          ("am I parallel?")
//      centre error  = (distance to left line - distance to right line) / 2   ("am I centred?")
//    The robot aims at heading = wall direction + k_center * centre error, and turns toward that aim
//    with strength k_heading.
//
// ONE WALL. If the robot starts facing a wall, every sensor sees that same wall, so there is only one
// line. That is still enough: corridor walls are parallel, so that wall's direction IS the track
// direction. Of its two directions, the one closer to the current heading is "forward" (spawns are
// within +-80 deg of forward, so the closer one is always right). The robot turns to it; once it is
// roughly parallel, the side sensors see both walls and centring starts.
//
// At the very start there are no points yet, so the robot first turns in place toward the more open
// side, sweeping the sensors across the walls, until a line can be fitted.
//
// Training chooses k_heading, k_center and window (how many recent readings the fit uses: more =
// smoother but slower to notice a change), with the same genetic algorithm and reward as the NN and PID.

struct HardwareParams {
    float track_width = 0.120f;
    float wheel_radius = 0.032f;
    float max_linear_speed = 0.45f;
    float left_angle_deg = -45.0f;
    float center_angle_deg = 0.0f;
    float right_angle_deg = 45.0f;
    float collision_radius = 0.065f;
};

struct Line2 {
    bool ok = false;
    float cx = 0.0f, cy = 0.0f;  // a point on the line (the centroid of its points)
    float dx = 1.0f, dy = 0.0f;  // unit direction
    float spread = 0.0f;         // length covered by the points (std along the line * ~3.5)
    float rms = 0.0f;            // rms distance of the points from the line
    int n = 0;

    // Signed distance of p from the line, positive on the left of (dx, dy).
    float SignedDist(float px, float py) const { return dx * (py - cy) - dy * (px - cx); }
};

struct LineFitBrain {
    HardwareParams hw;

    // --- Trained parameters (saved in the model file) ------------------------------------------------
    float k_heading = 0.30f;  // turn (m/s of wheel-speed difference) per radian of heading error
    float k_center = 3.0f;    // aim offset (radians) per metre of centre error, before clipping
    float window_s = 1.0f;    // seconds of wall points kept for the fit (2 side sensors -> 2 points per tick).
                              // Old model files store "window" in points at 50 ms: window_s = window * 0.05 / 2.
    float window_m = 0.0f;    // > 0: keep the points seen over the last window_m METRES driven instead
                              // (tasks.txt A1: the same stretch of wall at any speed); window_s is then unused.

    // --- Fixed shaping, from linefit_params.txt (not trained, not saved) -----------------------------
    float base_speed_frac = 1.0f;
    // Constant cruise speed (SimConfig cs_*; on with cs_mode 1 or "const_speed 1" in the model file): base =
    // cs_v_min + cs_frac * (top - cs_v_min) for the whole run, also in the PID fallback: no cos^2 slow-down, no speed
    // law, no surprise brake, no front brake. Off by default: the old models drive exactly as before.
    bool const_speed = false;
    float cs_frac = 0.75f, cs_vmin = 0.013f, cs_base = 0.0f;
    float CsBase(float top_v) const { return cs_base > 0.0f ? cs_base : cs_vmin + cs_frac * (top_v - cs_vmin); }
    float max_point_range_m = 1.0f;     // readings farther than this are not used as wall points
    float max_aim_offset_rad = 0.35f;   // centring never asks for more than this angle off the axis
    float min_fit_spread_m = 0.12f;     // a line needs points covering at least this length
    float outlier_m = 0.03f;            // points this far from a first fit are dropped before the refit
    float acquire_turn_speed = 0.12f;   // wheel speed (m/s) while turning in place to find the walls
    float max_parallel_deg = 20.0f;     // two fitted lines further apart than this are not both walls
    float max_fit_rms_m = 0.02f;        // a line whose points scatter more than this is rejected
    // ToF cone correction. The sensor reports the NEAREST return inside its cone (half angle cone_half_rad), not the
    // distance along its axis. Against a wall at an angle the nearest return comes from the ray closest to the wall
    // normal, so placing the point on the axis puts it in the wrong spot, and by an amount that depends on the
    // robot's heading: the fitted line tilted with the heading (3-4 deg, correlation ~0.6). With the wall direction
    // known (the axis), the point is placed along the direction the return came from. 0 = off (axis placement).
    float cone_half_rad = 0.0f;
    // Experiments (exp_top_speed_mps / exp_wheel_max_mps, 0 = off): forward top speed and wheel ceiling; sat = this
    // tick's requested turn could not be applied in full (a wheel at the ceiling).
    float top_speed = 0.0f, wheel_max = 0.0f;
    bool sat = false;
    const bool* fc_new_ptr = nullptr;  // JOB 11 (Robot sets it in fixed-clock mode): which readings are new this tick
    bool cone_from_start = true;        // lf_cone_from_start: correct the first points too (0 = old behaviour)
    // --- Hough line finding (this folder only; Dr. David Dovrat's suggestion) --------------------------------
    // The wall lines come from a Hough transform instead of "split by side + least squares": every point votes, for
    // each candidate wall direction, for its perpendicular distance from the robot; the direction where the best
    // LEFT wall plus the best RIGHT wall collect the most votes wins (a corridor = two parallel walls). Points of a
    // gap's back wall, a bump or a stray reading vote elsewhere and lose. The winners' inliers (+-hough_band_m) are
    // then fitted by least squares exactly as before. Model-file keys hough_* override these.
    float hough_theta_step_deg = 2.0f;  // direction resolution
    float hough_rho_step_m = 0.01f;     // distance resolution
    float hough_band_m = 0.02f;         // a wall's votes are counted within +-this (wall jitter + ToF noise)
    float hough_search_deg = 30.0f;     // once the axis is known: search only this far either side of it
    float hough_rho_max_m = 1.0f;       // walls farther than this from the robot are ignored
    float brake_frac = 0.35f;           // forward speed multiplier while the brake reflex is on
    float brake_margin_m = 0.04f;       // a reading this much shorter than the fitted wall predicts = surprise
    float front_slow_m = 0.0f, front_stop_m = 0.08f;  // front brake, as LineFit/LineFitController.hpp (off at 0)
    int center_idx = 1;                 // the sensor with the mount angle closest to straight ahead

    // --- Fit quality + PID fallback (tasks.txt A2; linefit_params.txt lf_fallback*) ----------------------
    // Quality of a line = coverage (spread / (2 * min_fit_spread_m), max 1) x straightness (1 - rms / max_fit_rms_m);
    // the fit quality is the better of the two walls (one good wall gives the direction). Below fb_q_low the
    // robot steers with the PID law (exactly firmware PidCtrl / PidBrain) until the quality is back above
    // fb_q_high; with no line at all (start) it uses the PID instead of turning in place to search.
    bool fallback_enabled = false;
    float fb_q_low = 0.3f, fb_q_high = 0.5f;
    float fb_kp = 0.91534f, fb_ki = 0.0187652f, fb_kd = 0.0001f, fb_base = 1.0f;
    float fb_clip = 0.30f, fb_ilim = 0.50f, fb_alpha = 0.30f, fb_slow = 0.50f;
    int fb_left_idx = 2, fb_right_idx = 0;
    float fb_integral = 0.0f, fb_prev_err = 0.0f, fb_d = 0.0f;
    bool fb_has_prev = false, in_fallback = false;
    float quality = 0.0f;
    // Start rule (BlindStart.hpp): gap-aware PID + slow start while there is no axis yet. Model keys blind_start,
    // bs_width_m, bs_margin_m, bs_speed_frac; min_fit_spread_m in the model file overrides lf_min_fit_spread_m.
    BlindStart bs;
    bool spread_in_model = false;

    SensorMount mounts[3];

    // --- Runtime state (odometry frame) --------------------------------------------------------------
    float ox = 0.0f, oy = 0.0f, oth = 0.0f;  // odometry pose
    float last_v_l = 0.0f, last_v_r = 0.0f;  // encoder reading of the last tick (what was driven)
    struct Pt { float x, y; int seq; float s; };  // s = odometry distance driven when the point was seen
    // Diagnostics (simulator only, not in the firmware port): the points each line was fitted from this tick,
    // in the odometry frame. record.cpp draws them; tools/linefit_tilt measures them.
    std::vector<Pt> used_l, used_r;
    std::vector<Pt> side_l, side_r;  // all window points of each side this tick (replay only)
    // Diagnostics (tools/linefit_tilt, simulator only): true-pose placement; axis_iters is accepted but unused here.
    int axis_iters = 2;
    bool diag_truth = false;
    float diag_tx = 0.0f, diag_ty = 0.0f, diag_tth = 0.0f;
    float path_s = 0.0f;                     // odometry distance driven (|v| integrated)
    int next_seq = 0;
    std::deque<Pt> cloud;
    bool axis_known = false;
    float axis = 0.0f;                       // track direction in the odometry frame
    float corridor_half = 0.0f;              // last two-wall estimate of the half width
    Line2 left_line, right_line;             // last fits (for the visualizer)
    int walls_seen = 0;
    float acquire_dir = 1.0f;
    bool acquire_dir_set = false;
    // Where the odometry frame sits in the world (set by Robot::Reset), used only for drawing.
    float world_x0 = 0.0f, world_y0 = 0.0f, world_th0 = 0.0f;

    static constexpr float K_MIN = 1e-3f;

    LineFitBrain() { InitRandom(1337); }

    LineFitBrain(const SimConfig& cfg, unsigned int seed = 1337) {
        hw.track_width = cfg.track_width_m;
        hw.wheel_radius = cfg.wheel_radius_m;
        hw.max_linear_speed = cfg.max_linear_speed_mps;
        top_speed = cfg.exp_top_speed_mps; wheel_max = cfg.exp_wheel_max_mps;
        hw.left_angle_deg = cfg.sensors[0].angle_deg;
        hw.center_angle_deg = cfg.sensors[1].angle_deg;
        hw.right_angle_deg = cfg.sensors[2].angle_deg;
        hw.collision_radius = cfg.chassis_collision_radius_m;
        for (int i = 0; i < 3; ++i) mounts[i] = cfg.sensors[i];
        for (int i = 0; i < 3; ++i) {
            if (std::abs(cfg.sensors[i].angle_deg) < std::abs(cfg.sensors[center_idx].angle_deg)) center_idx = i;
        }
        max_fit_rms_m = cfg.lf_max_fit_rms_m;
        cone_half_rad = cfg.lf_cone_correct ? cfg.tof_cone_half_angle_rad : 0.0f;
        cone_from_start = cfg.lf_cone_from_start != 0;
        base_speed_frac = cfg.lf_base_speed_frac;
        max_point_range_m = cfg.lf_max_point_range_m;
        max_aim_offset_rad = cfg.lf_max_aim_offset_deg * (PI_F / 180.0f);
        min_fit_spread_m = cfg.lf_min_fit_spread_m;
        outlier_m = cfg.lf_outlier_m;
        acquire_turn_speed = cfg.lf_acquire_turn_speed_mps;
        max_parallel_deg = cfg.lf_max_parallel_deg;
        fallback_enabled = cfg.lf_fallback != 0;
        fb_q_low = cfg.lf_fb_q_low; fb_q_high = cfg.lf_fb_q_high;
        fb_kp = cfg.lf_fb_kp; fb_ki = cfg.lf_fb_ki; fb_kd = cfg.lf_fb_kd; fb_base = cfg.lf_fb_base_frac;
        const_speed = cfg.cs_mode != 0; cs_frac = cfg.cs_speed_frac; cs_vmin = cfg.cs_v_min_mps; cs_base = cfg.cs_base_mps;
        fb_left_idx = 0; fb_right_idx = 0;  // as PidBrain: largest mount angle looks left
        for (int i = 1; i < 3; ++i) {
            if (cfg.sensors[i].angle_deg > cfg.sensors[fb_left_idx].angle_deg) fb_left_idx = i;
            if (cfg.sensors[i].angle_deg < cfg.sensors[fb_right_idx].angle_deg) fb_right_idx = i;
        }
        BsTargets();
        InitRandom(seed);
    }

    void InitRandom(unsigned int seed) {
        std::mt19937 rng(seed);
        auto log_uniform = [&](float lo, float hi) {
            std::uniform_real_distribution<float> u(std::log(lo), std::log(hi));
            return std::exp(u(rng));
        };
        k_heading = log_uniform(0.05f, 2.0f);
        k_center = log_uniform(0.3f, 20.0f);
        std::uniform_real_distribution<float> w(0.375f, 2.25f);  // = 15..90 points at 50 ms
        window_s = w(rng);
    }

    void ResetState() {
        bs.ResetJump();  // v2 jump rule state
        ox = oy = oth = 0.0f;
        last_v_l = last_v_r = 0.0f;
        cloud.clear();
        next_seq = 0;
        path_s = 0.0f;
        fb_integral = fb_prev_err = fb_d = 0.0f; fb_has_prev = false; in_fallback = false; quality = 0.0f;
        axis_known = false;
        axis = 0.0f;
        corridor_half = 0.0f;
        left_line = right_line = Line2{};
        used_l.clear(); used_r.clear(); side_l.clear(); side_r.clear();
        walls_seen = 0;
        acquire_dir_set = false;
    }

    static float Wrap(float a) {
        while (a > PI_F) a -= 2.0f * PI_F;
        while (a <= -PI_F) a += 2.0f * PI_F;
        return a;
    }

    // Total least squares: the line through the centroid along the direction of greatest spread.
    static Line2 Fit(const std::vector<Pt>& pts) {
        Line2 L;
        L.n = (int)pts.size();
        if (L.n < 4) return L;
        float mx = 0.0f, my = 0.0f;
        for (const auto& p : pts) { mx += p.x; my += p.y; }
        mx /= L.n; my /= L.n;
        float sxx = 0.0f, syy = 0.0f, sxy = 0.0f;
        for (const auto& p : pts) {
            float x = p.x - mx, y = p.y - my;
            sxx += x * x; syy += y * y; sxy += x * y;
        }
        sxx /= L.n; syy /= L.n; sxy /= L.n;
        float a = 0.5f * std::atan2(2.0f * sxy, sxx - syy);
        float tr = 0.5f * (sxx + syy), det = std::sqrt(0.25f * (sxx - syy) * (sxx - syy) + sxy * sxy);
        L.cx = mx; L.cy = my;
        L.dx = std::cos(a); L.dy = std::sin(a);
        L.spread = 3.5f * std::sqrt(std::max(0.0f, tr + det));
        L.rms = std::sqrt(std::max(0.0f, tr - det));
        L.ok = true;
        return L;
    }

    // Fit, drop the points far from the first fit (a bump, a gap, a slanted piece), fit again.
    // used (optional): the points the final fit was computed from (for the replay / diagnostics only).
    Line2 RobustFit(const std::vector<Pt>& pts, std::vector<Pt>* used = nullptr) const {
        Line2 L = Fit(pts);
        if (used) *used = pts;
        if (!L.ok) return L;
        std::vector<Pt> kept;
        for (const auto& p : pts) {
            if (std::abs(L.SignedDist(p.x, p.y)) <= outlier_m + 2.0f * L.rms) kept.push_back(p);
        }
        if ((int)kept.size() >= 4 && kept.size() < pts.size()) { L = Fit(kept); if (used) *used = kept; }
        // A wall is straight: points scattered more than max_fit_rms_m around the line are not one wall.
        L.ok = L.ok && L.n >= 6 && L.spread >= min_fit_spread_m && L.rms <= max_fit_rms_m;
        return L;
    }

    // The corridor can step sideways or change width. Then the newest points of that side sit off the
    // fitted line, all on the same side of it, while the fit still averages the old wall. When the
    // CHANGE_POINTS newest points of a side agree on that, the wall has moved: forget that side's
    // older points so the fit follows the new wall instead of lagging behind it.
    // CHANGE_POINTS newest points of one side (one per tick per side) = 0.15 s at the original 50 ms.
    float dt_ = 0.05f;  // the last Observe() dt
    int ChangePoints() const { return std::max(3, (int)std::lround(3.0f * 0.05f / dt_)); }
    void DropMovedWall(const Line2& fit, bool left_side) {
        const int CHANGE_POINTS = ChangePoints();
        if (fit.n < 4) return;
        float nx = -std::sin(axis), ny = std::cos(axis);
        std::vector<const Pt*> side;
        for (const auto& p : cloud) {
            bool is_left = (p.x - ox) * nx + (p.y - oy) * ny > 0.0f;
            if (is_left == left_side) side.push_back(&p);
        }
        if ((int)side.size() < CHANGE_POINTS + 4) return;
        std::sort(side.begin(), side.end(), [](const Pt* a, const Pt* b) { return a->seq > b->seq; });
        int sign = 0;
        for (int k = 0; k < CHANGE_POINTS; ++k) {
            float r = fit.SignedDist(side[k]->x, side[k]->y);
            if (std::abs(r) < 1.5f * outlier_m) return;
            int sg = r > 0.0f ? 1 : -1;
            if (sign != 0 && sg != sign) return;
            sign = sg;
        }
        int keep_from = side[CHANGE_POINTS - 1]->seq;
        cloud.erase(std::remove_if(cloud.begin(), cloud.end(), [&](const Pt& p) {
            bool is_left = (p.x - ox) * nx + (p.y - oy) * ny > 0.0f;
            return is_left == left_side && p.seq < keep_from;
        }), cloud.end());
    }

    // Choose between direction a and a + pi: whichever is closer to `toward`.
    static float AlignTo(float a, float toward) {
        return std::abs(Wrap(a - toward)) <= 0.5f * PI_F ? Wrap(a) : Wrap(a + PI_F);
    }

    // Direction (odometry frame) along which a side reading is placed: the sensor axis, or, once the wall direction
    // is known, the direction inside the cone that is closest to the wall normal (where the nearest return is).
    float PointDirection(float sensor_axis, bool left_side) const {
        if (cone_half_rad <= 0.0f || (!axis_known && !cone_from_start)) return sensor_axis;
        // Before any line exists the robot's own heading is the axis guess (as in UpdateLines). Placing those first
        // points along the sensor axis instead (old) mixed two placements ~13 mm apart in one window, and the line
        // tilted by up to 4-5 deg for a whole window after the first fit (docs/results/linefit_tilt).
        float ax = axis_known ? axis : oth;
        float normal = ax + (left_side ? 0.5f * PI_F : -0.5f * PI_F);  // from the robot toward that wall
        float diff = Wrap(normal - sensor_axis);
        if (std::abs(diff) <= cone_half_rad) return normal;
        return sensor_axis + (diff > 0.0f ? cone_half_rad : -cone_half_rad);
    }

    // Every tick, in every robot state: integrate the encoders and add this tick's wall points.
    // enc_l/enc_r: what the wheel encoders report for the motion just finished (m/s).
    void Observe(const float dists[3], float enc_l, float enc_r, float dt) {
        dt_ = dt;
        float v = 0.5f * (enc_l + enc_r);
        float w = (enc_r - enc_l) / hw.track_width;
        ox += v * std::cos(oth) * dt;
        oy += v * std::sin(oth) * dt;
        oth = Wrap(oth + w * dt);
        path_s += std::abs(v) * dt;
        if (diag_truth) { ox = diag_tx; oy = diag_ty; oth = diag_tth; }

        for (int i = 0; i < 3; ++i) {
            // Side sensors only. The centre sensor looks down the corridor, so its points land on
            // whatever is ahead and would be mixed into the side-wall fits. It keeps its job as the
            // emergency-stop sensor in Robot.hpp.
            if (i == center_idx) continue;
            if (dists[i] > max_point_range_m) continue;  // too far: an opening, a dropout, or noise
            if (fc_new_ptr && !fc_new_ptr[i]) continue;  // JOB 11 fixed clock: a held (old) reading is no new point
            const SensorMount& m = mounts[i];
            float sx = ox + std::cos(oth) * m.x_m - std::sin(oth) * m.y_m;
            float sy = oy + std::sin(oth) * m.x_m + std::cos(oth) * m.y_m;
            float a = PointDirection(oth + m.angle_deg * (PI_F / 180.0f), m.angle_deg > 0.0f);
            cloud.push_back({sx + std::cos(a) * dists[i], sy + std::sin(a) * dists[i], next_seq++, path_s});
        }
        if (window_m > 0.0f) {
            // Points from the last window_m metres driven (at most 400: turning in place adds points without
            // driving, so a count cap is still needed).
            while (!cloud.empty() && path_s - cloud.front().s > window_m) cloud.pop_front();
            while (cloud.size() > 400) cloud.pop_front();
        } else {
            size_t cap = (size_t)std::clamp((int)std::lround(window_s * 2.0f / dt), 8, 400);
            while (cloud.size() > cap) cloud.pop_front();
        }

        UpdateLines();
    }

    // Hough: best pair of parallel walls (one each side). Returns false if no direction has any votes.
    bool HoughWalls(const std::vector<Pt>& pts, float guess, bool full, Line2& A, Line2& B) {
        const float dth = hough_theta_step_deg * (PI_F / 180.0f);
        int nth = full ? (int)std::lround(PI_F / dth) : 2 * (int)std::lround(hough_search_deg / hough_theta_step_deg) + 1;
        float th0 = full ? 0.0f : guess - (float)(nth / 2) * dth;
        const int half = (int)std::lround(hough_rho_max_m / hough_rho_step_m), nr = 2 * half + 1;
        const int bw = std::max(1, (int)std::lround(hough_band_m / hough_rho_step_m));
        std::vector<int> acc(nr + 1), pre(nr + 1);
        int best = 0; float bth = 0, brl = 0, brr = 0; bool hasl = false, hasr = false;
        for (int t = 0; t < nth; ++t) {
            float th = th0 + t * dth, nx = -std::sin(th), ny = std::cos(th);
            std::fill(acc.begin(), acc.end(), 0);
            for (const auto& p : pts) {
                int b = (int)std::lround(((p.x - ox) * nx + (p.y - oy) * ny) / hough_rho_step_m) + half;
                if (b >= 0 && b < nr) ++acc[b];
            }
            pre[0] = 0;
            for (int b = 0; b < nr; ++b) pre[b + 1] = pre[b] + acc[b];
            auto win = [&](int b) { return pre[std::min(nr, b + bw + 1)] - pre[std::max(0, b - bw)]; };
            int vl = 0, vr = 0, il = -1, ir = -1;
            for (int b = half + 1; b < nr; ++b) { int v = win(b); if (v > vl) { vl = v; il = b; } }  // left of direction th
            for (int b = 0; b < half; ++b) { int v = win(b); if (v > vr) { vr = v; ir = b; } }        // right
            if (vl + vr > best) {
                best = vl + vr; bth = th; hasl = il >= 0; hasr = ir >= 0;
                brl = (il - half) * hough_rho_step_m; brr = (ir - half) * hough_rho_step_m;
            }
        }
        if (best == 0) return false;
        float nx = -std::sin(bth), ny = std::cos(bth);
        std::vector<Pt> lp, rp;
        for (const auto& p : pts) {
            float r = (p.x - ox) * nx + (p.y - oy) * ny;
            if (hasl && std::abs(r - brl) <= hough_band_m) lp.push_back(p);
            else if (hasr && std::abs(r - brr) <= hough_band_m) rp.push_back(p);
        }
        A = RobustFit(lp, &used_l);
        B = RobustFit(rp, &used_r);
        side_l = lp; side_r = rp;
        return A.ok || B.ok;
    }

    void UpdateLines() {
        UpdateLinesHough();
    }

    void UpdateLinesHough() {
        std::vector<Pt> pts(cloud.begin(), cloud.end());
        if (pts.size() < 8) return;
        float guess = axis_known ? axis : oth;
        Line2 A, B;
        if (!HoughWalls(pts, guess, !axis_known, A, B)) return;
        float new_axis;
        if (A.ok && B.ok) {
            float aa = AlignTo(std::atan2(A.dy, A.dx), guess), ab = AlignTo(std::atan2(B.dy, B.dx), guess);
            if (std::abs(Wrap(aa - ab)) * (180.0f / PI_F) <= max_parallel_deg) {
                float wa = A.spread, wb = B.spread;
                new_axis = std::atan2(wa * std::sin(aa) + wb * std::sin(ab), wa * std::cos(aa) + wb * std::cos(ab));
            } else {
                new_axis = A.spread >= B.spread ? aa : ab;
                (A.spread >= B.spread ? B : A).ok = false;
            }
        } else {
            const Line2& one = A.ok ? A : B;
            new_axis = AlignTo(std::atan2(one.dy, one.dx), guess);
        }
        axis = AlignTo(new_axis, axis_known ? axis : oth);
        axis_known = true;
        // Left / right relative to the final axis (the Hough direction may have pointed backwards).
        float nx = -std::sin(axis), ny = std::cos(axis);
        Line2 Lf, Rf;
        for (Line2* L : {&A, &B}) {
            if (!L->ok) continue;
            ((L->cx - ox) * nx + (L->cy - oy) * ny > 0.0f ? Lf : Rf) = *L;
        }
        DropMovedWall(Lf, true);
        DropMovedWall(Rf, false);
        left_line = Lf;
        right_line = Rf;
        walls_seen = (Lf.ok ? 1 : 0) + (Rf.ok ? 1 : 0);
    }

    // The original LineFit line finding (split by side + least squares), kept for comparison.
    void UpdateLinesLsq() {
        std::vector<Pt> pts(cloud.begin(), cloud.end());
        if (pts.size() < 8) return;

        // Start from the last axis, or from the robot's own heading before any axis is known.
        float guess = axis_known ? axis : oth;
        Line2 Lf, Rf;
        for (int iter = 0; iter < 2; ++iter) {
            float nx = -std::sin(guess), ny = std::cos(guess);  // left normal of the axis
            std::vector<Pt> lp, rp;
            for (const auto& p : pts) {
                ((p.x - ox) * nx + (p.y - oy) * ny > 0.0f ? lp : rp).push_back(p);
            }
            Lf = RobustFit(lp, &used_l);
            Rf = RobustFit(rp, &used_r);
            side_l = lp; side_r = rp;

            float new_axis;
            if (Lf.ok && Rf.ok && std::abs(Lf.SignedDist(Rf.cx, Rf.cy)) < 0.05f
                && std::abs(Lf.dx * Rf.dx + Lf.dy * Rf.dy) > 0.94f) {
                // Both sides landed on the SAME wall (the robot faces it, and the split was wrong):
                // one wall, fitted from all its points.
                std::vector<Pt> all = lp;
                all.insert(all.end(), rp.begin(), rp.end());
                Lf = RobustFit(all, &used_l);
                Rf = Line2{};
                used_r.clear();
                side_l = all; side_r.clear();
            }
            if (Lf.ok && Rf.ok) {
                float al = AlignTo(std::atan2(Lf.dy, Lf.dx), guess);
                float ar = AlignTo(std::atan2(Rf.dy, Rf.dx), guess);
                if (std::abs(Wrap(al - ar)) * (180.0f / PI_F) <= max_parallel_deg) {
                    // Two parallel walls: average the directions, weighted by how much wall each saw.
                    float wl = Lf.spread, wr = Rf.spread;
                    new_axis = std::atan2(wl * std::sin(al) + wr * std::sin(ar), wl * std::cos(al) + wr * std::cos(ar));
                } else {
                    // Not parallel: one of them is not a side wall (often both pieces of the same wall
                    // in front of the robot, split by a wrong guess). Trust the longer one.
                    new_axis = Lf.spread >= Rf.spread ? al : ar;
                    (Lf.spread >= Rf.spread ? Rf : Lf).ok = false;
                }
            } else if (Lf.ok || Rf.ok) {
                const Line2& one = Lf.ok ? Lf : Rf;
                new_axis = AlignTo(std::atan2(one.dy, one.dx), guess);
            } else {
                return;  // nothing usable yet
            }
            // Forward is the direction closer to where we were going (the robot's heading at first).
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
        float cover = std::clamp(L.spread / (2.0f * min_fit_spread_m), 0.0f, 1.0f);
        float straight = std::clamp(1.0f - L.rms / max_fit_rms_m, 0.0f, 1.0f);
        return cover * straight;
    }
    void BsTargets() {
        bs.SetTargets(mounts[fb_left_idx].y_m, mounts[fb_left_idx].angle_deg, mounts[fb_right_idx].y_m, mounts[fb_right_idx].angle_deg);
    }
    // The PID law of PidController.hpp / firmware PidCtrl::Control, on the fallback gains. blind = no axis yet: with
    // the start rule on, the gap-aware error and the slow start speed (BlindStart.hpp).
    void FallbackPid(const float d[3], float dt, float& v_l, float& v_r, bool blind = false) {
        const float max_v = wheel_max > 0.0f ? wheel_max : hw.max_linear_speed;
        const float top_v = top_speed > 0.0f ? top_speed : max_v;
        if (blind && bs.on) {
            float e = 0.0f;
            const float base = cs_vmin + bs.speed_frac * (top_v - cs_vmin);
            if (bs.Error(d[fb_left_idx], d[fb_right_idx], e) == 3) {  // both sides far: straight on, PID state frozen
                v_l = v_r = std::clamp(base, -max_v, max_v);
                sat = false;
                return;
            }
            float err = std::clamp(e, -fb_clip, fb_clip);
            fb_integral = std::clamp(fb_integral + err * dt, -fb_ilim, fb_ilim);
            float raw_d = fb_has_prev ? (err - fb_prev_err) / dt : 0.0f;
            float a = 1.0f - std::pow(1.0f - std::clamp(fb_alpha, 0.0f, 1.0f), dt / 0.05f);
            fb_d = a * raw_d + (1.0f - a) * fb_d;
            fb_prev_err = err;
            fb_has_prev = true;
            float turn_req = fb_kp * err + fb_ki * fb_integral + fb_kd * fb_d;
            float turn = std::clamp(turn_req, -max_v, max_v);
            v_l = std::clamp(base - turn, -max_v, max_v);
            v_r = std::clamp(base + turn, -max_v, max_v);
            sat = std::abs(turn_req - 0.5f * (v_r - v_l)) > 0.002f;
            return;
        }
        float err = std::clamp(d[fb_left_idx] - d[fb_right_idx], -fb_clip, fb_clip);
        fb_integral = std::clamp(fb_integral + err * dt, -fb_ilim, fb_ilim);
        float raw_d = fb_has_prev ? (err - fb_prev_err) / dt : 0.0f;
        float a = 1.0f - std::pow(1.0f - std::clamp(fb_alpha, 0.0f, 1.0f), dt / 0.05f);
        fb_d = a * raw_d + (1.0f - a) * fb_d;
        fb_prev_err = err;
        fb_has_prev = true;
        float turn_req = fb_kp * err + fb_ki * fb_integral + fb_kd * fb_d;
        float turn = std::clamp(turn_req, -max_v, max_v);
        float sf = std::clamp(fb_slow, 0.0f, 1.0f);
        float base = fb_base * top_v * (1.0f - sf * std::abs(turn) / max_v);
        if (const_speed) base = CsBase(top_v);
        v_l = std::clamp(base - turn, -max_v, max_v);
        v_r = std::clamp(base + turn, -max_v, max_v);
        sat = std::abs(turn_req - 0.5f * (v_r - v_l)) > 0.002f;  // > 2 mm/s of the requested turn lost to the clamps
    }

    // NAVIGATING only: choose the wheel speeds.
    void Control(const float dists[3], float& v_l, float& v_r) {
        const float max_v = wheel_max > 0.0f ? wheel_max : hw.max_linear_speed;
        const float top_v = top_speed > 0.0f ? top_speed : max_v;

        quality = std::max(LineQuality(left_line), LineQuality(right_line));
        if (fallback_enabled) {
            bool want = !axis_known || (in_fallback ? quality < fb_q_high : quality < fb_q_low);
            if (want && !in_fallback) { fb_integral = fb_prev_err = fb_d = 0.0f; fb_has_prev = false; }
            in_fallback = want;
            if (in_fallback) { FallbackPid(dists, dt_, v_l, v_r, !axis_known); return; }
        }

        if (!axis_known) {
            // Nothing fitted yet: steer with the fallback PID law on the side readings. (It used to turn in place
            // to sweep for walls: impossible in a 20-25 cm corridor and removed, Nov 2026.)
            FallbackPid(dists, dt_, v_l, v_r, true);
            return;
        }

        // Centre error: + means more room on the left, so aim a little to the left.
        // The lines give the corridor DIRECTION (slow, smooth); the centring uses the CURRENT side
        // readings, each turned into "how far is that wall sideways" using that direction:
        //   sideways distance = reading * sin(sensor angle relative to the corridor)
        // so it reacts at once when the corridor steps or narrows, but a rotated robot no longer
        // looks off-centre (the mixing of heading and position the plain PID suffers from).
        float centre_err = 0.0f;
        float rel = Wrap(oth - axis);  // heading relative to the corridor
        if (std::abs(rel) < 0.6f) {
            float lat[3];
            bool valid[3];
            for (int i = 0; i < 3; ++i) {
                float a = rel + mounts[i].angle_deg * (PI_F / 180.0f);
                lat[i] = dists[i] * std::sin(a);  // + = wall on the left
                valid[i] = i != center_idx && dists[i] < max_point_range_m && std::abs(std::sin(a)) > 0.3f;
            }
            float left = -1.0f, right = -1.0f;
            for (int i = 0; i < 3; ++i) {
                if (!valid[i]) continue;
                if (lat[i] > 0.0f) left = left < 0.0f ? lat[i] : std::min(left, lat[i]);
                else right = right < 0.0f ? -lat[i] : std::min(right, -lat[i]);
            }
            if (left > 0.0f && right > 0.0f) {
                centre_err = 0.5f * (left - right);
                // Exponential average, 20 % per 50 ms (time constant ~0.22 s) at any control period.
                float a = 1.0f - std::pow(0.8f, dt_ / 0.05f);
                corridor_half = corridor_half <= 0.0f ? 0.5f * (left + right)
                                                      : (1.0f - a) * corridor_half + a * 0.5f * (left + right);
            } else if (left > 0.0f && corridor_half > 0.0f) {
                centre_err = left - corridor_half;    // only the left wall in range: hold the half width
            } else if (right > 0.0f && corridor_half > 0.0f) {
                centre_err = corridor_half - right;
            }
        }

        float aim = axis + std::clamp(k_center * centre_err, -max_aim_offset_rad, max_aim_offset_rad);
        float heading_err = Wrap(aim - oth);
        float turn = std::clamp(k_heading * heading_err, -max_v, max_v);

        // Drive forward only as much as we are pointing along the track: at 80 deg off, nearly turn in place.
        float along = std::max(0.0f, std::cos(Wrap(oth - axis)));
        float base = base_speed_frac * top_v * along * along;

        // Brake reflex: a side sensor reading clearly shorter than its fitted wall predicts means the
        // wall juts in ahead (the corridor steps sideways or narrows). Slow down, so the fit has time
        // to follow the new wall and the robot has time to move over.
        if (SurpriseAhead(dists)) base *= brake_frac;
        if (front_slow_m > front_stop_m)
            base *= std::clamp((dists[center_idx] - front_stop_m) / (front_slow_m - front_stop_m), 0.0f, 1.0f);
        if (const_speed) base = CsBase(top_v);  // constant cruise: replaces cos^2, speed law and both brakes
        v_l = std::clamp(base - turn, -max_v, max_v);
        v_r = std::clamp(base + turn, -max_v, max_v);
        sat = std::abs(k_heading * heading_err - 0.5f * (v_r - v_l)) > 0.002f;  // > 2 mm/s of the requested turn lost
    }

    // Distance along a sensor's ray to a fitted line, or -1 if the ray does not hit it.
    float PredictedReading(int i, const Line2& L) const {
        const SensorMount& m = mounts[i];
        float sx = ox + std::cos(oth) * m.x_m - std::sin(oth) * m.y_m;
        float sy = oy + std::sin(oth) * m.x_m + std::cos(oth) * m.y_m;
        float a = oth + m.angle_deg * (PI_F / 180.0f);
        float rx = std::cos(a), ry = std::sin(a);
        // Solve s + t*r on the line: SignedDist(s + t r) = 0.
        float denom = L.dx * ry - L.dy * rx;
        if (std::abs(denom) < 1e-4f) return -1.0f;
        float t = -L.SignedDist(sx, sy) / denom;
        return t > 0.0f ? t : -1.0f;
    }

    bool SurpriseAhead(const float dists[3]) const {
        for (int i = 0; i < 3; ++i) {
            if (i == center_idx) continue;
            for (const Line2* L : {&left_line, &right_line}) {
                if (!L->ok) continue;
                float pred = PredictedReading(i, *L);
                if (pred > 0.0f && pred < max_point_range_m && dists[i] < pred - brake_margin_m) return true;
            }
        }
        return false;
    }

    void Mutate(std::mt19937& rng) {
        std::normal_distribution<float> step(0.0f, 0.25f);
        std::uniform_real_distribution<float> chance(0.0f, 1.0f);
        std::uniform_int_distribution<int> pick(0, 4);
        int forced = pick(rng);
        if (forced == 0 || chance(rng) < 0.5f) k_heading = std::clamp(k_heading * std::exp(step(rng)), K_MIN, 20.0f);
        if (forced == 1 || chance(rng) < 0.5f) k_center = std::clamp(k_center * std::exp(step(rng)), K_MIN, 100.0f);
        if (forced == 2 || chance(rng) < 0.5f) {
            if (window_m > 0.0f) window_m = std::clamp(window_m * std::exp(step(rng)), 0.05f, 3.0f);
            else window_s = std::clamp(window_s * std::exp(step(rng)), 0.2f, 10.0f);
        }
        // Hough settings are trained too (this folder only)
        if (forced == 3 || chance(rng) < 0.3f) hough_band_m = std::clamp(hough_band_m * std::exp(step(rng)), 0.005f, 0.05f);
        if (forced == 4 || chance(rng) < 0.3f) hough_search_deg = std::clamp(hough_search_deg * std::exp(step(rng)), 8.0f, 90.0f);
    }

    bool Save(const std::string& filename) const {
        std::ofstream f(filename);
        if (!f.is_open()) return false;
        f << "controller linefit\n";
        f << "k_heading " << k_heading << "\n";
        f << "k_center " << k_center << "\n";
        if (window_m > 0.0f) f << "window_m " << window_m << "\n";
        else f << "window_s " << window_s << "\n";
        if (const_speed) f << "const_speed 1\n";
        if (bs.on) f << "blind_start 1\nbs_width_m " << bs.width_m << "\nbs_margin_m " << bs.margin_m << "\nbs_speed_frac " << bs.speed_frac << "\n";
        if (bs.jump_m > 0.0f) f << "bs_jump_m " << bs.jump_m << "\nbs_nowall_m " << bs.nowall_m << "\n";  // v2
        if (spread_in_model) f << "min_fit_spread_m " << min_fit_spread_m << "\n";
        f << "track_width " << hw.track_width << "\n";
        if (front_slow_m > 0.0f) f << "front_slow_m " << front_slow_m << "\nfront_stop_m " << front_stop_m << "\n";
        if (brake_margin_m != 0.04f) f << "brake_margin_m " << brake_margin_m << "\n";
        f << "hough_band_m " << hough_band_m << "\n";
        f << "hough_search_deg " << hough_search_deg << "\n";
        return true;
    }

    bool Load(const std::string& filename) {
        std::ifstream f(filename);
        if (!f.is_open()) return false;
        std::string key, kind;
        if (!(f >> key) || key != "controller" || !(f >> kind) || kind != "linefit") {
            std::cerr << "Load: " << filename << " is not a LineFit model.\n";
            return false;
        }
        bool a = false, b = false, c = false;
        float v = 0.0f;
        while (f >> key >> v) {
            if (key == "k_heading") { k_heading = v; a = true; }
            else if (key == "k_center") { k_center = v; b = true; }
            else if (key == "window_s") { window_s = v; c = true; }
            else if (key == "window_m") { window_m = v; c = true; }
            else if (key == "window") { window_s = v * 0.05f / 2.0f; c = true; }  // legacy: points at 50 ms
            else if (key == "hough_theta_step_deg") hough_theta_step_deg = v;
            else if (key == "hough_rho_step_m") hough_rho_step_m = v;
            else if (key == "hough_band_m") hough_band_m = v;
            else if (key == "hough_search_deg") hough_search_deg = v;
            else if (key == "track_width") hw.track_width = v;
            else if (key == "front_slow_m") front_slow_m = v;
            else if (key == "front_stop_m") front_stop_m = v;
            else if (key == "brake_margin_m") brake_margin_m = v;
            else if (key == "const_speed") const_speed = const_speed || v != 0.0f;
            else if (key == "blind_start") bs.on = v != 0.0f;
            else if (key == "bs_width_m") bs.width_m = v;
            else if (key == "bs_margin_m") bs.margin_m = v;
            else if (key == "bs_speed_frac") bs.speed_frac = v;
            else if (key == "bs_jump_m") bs.jump_m = v;      // v2 jump rule
            else if (key == "bs_nowall_m") bs.nowall_m = v;
            else if (key == "min_fit_spread_m") { min_fit_spread_m = v; spread_in_model = true; }
        }
        BsTargets();
        if (!a || !b || !c) {
            std::cerr << "Load: " << filename << " is missing k_heading, k_center or window.\n";
            return false;
        }
        return true;
    }

    // Odometry-frame point -> world point (for drawing only).
    Vec2 ToWorld(float x, float y) const {
        float c = std::cos(world_th0), s = std::sin(world_th0);
        return {world_x0 + c * x - s * y, world_y0 + s * x + c * y};
    }
};
