#pragma once
// Teacher for the imitation stage (DAgger, Ross et al. 2011): it sees what the robot never sees, the TRUE pose and
// the track's nominal centreline (StraightGuide), and steers by pure pursuit: aim at the centreline point
// lookahead_m ahead, curvature = 2 * lateral offset / distance^2. It slows down where the centreline bends within
// the next bend_window_m, so it turns as sharply as needed and drives at top speed everywhere else.
// The network never copies its inputs, only its decisions (speed, turn rate) at the states the network reaches.
#include "StraightGuide.hpp"
#include "Raycast.hpp"
#include <vector>
#include <algorithm>
#include <cmath>

struct TeacherParams {
    float ref_x_m = 0.08f;        // steer this point (m ahead of the axle) onto the path: the nose must not swing
                                  // into the outer wall of a corner (0 = classic pure pursuit of the axle)
    float lookahead_m = 0.04f;
    int true_centre = 1;          // aim at the middle between the ACTUAL (jittered) walls, not the drawn centreline
    float bend_window_m = 0.30f;
    float slow_per_rad = 0.45f;   // speed fraction lost per radian of bend ahead
    float slow_per_kappa = 0.03f; // speed fraction lost per 1/m of commanded curvature
    float min_frac = 0.35f;       // never slower than this fraction of the top speed
};

struct Teacher {
    TeacherParams tp;

    // Centreline point and tangent at arc length s (centreline tracks) or axial position s (straight tracks).
    static bool CenterAt(const StraightGuide& g, float s, float fallback_lat, Vec2& pt, float& tang) {
        if (g.poly) {
            size_t n = g.cpts.size();
            if (n < 2) return false;
            size_t i = 0;
            while (i + 2 < n && g.cs[i + 1] < s) ++i;
            Vec2 a = g.cpts[i], b = g.cpts[i + 1];
            float L = std::max(1e-6f, g.cs[i + 1] - g.cs[i]);
            float t = (s - g.cs[i]) / L;  // may run past the ends: extends the first / last segment
            if (i > 0 || s > 0.0f) t = std::max(t, 0.0f);
            pt = {a.x + t * (b.x - a.x), a.y + t * (b.y - a.y)};
            tang = std::atan2(b.y - a.y, b.x - a.x);
            return true;
        }
        if (!g.valid) return false;
        int bi = std::clamp((int)std::lround((s - g.s0) / StraightGuide::BIN_M), 0, (int)g.center_lat.size() - 1);
        float c = g.center_lat[bi];
        if (std::isnan(c)) c = fallback_lat;
        pt = {g.origin.x + g.u.x * s + g.n.x * c, g.origin.y + g.u.y * s + g.n.y * c};
        tang = g.axis_angle;
        return true;
    }

    // Wanted speed (m/s) and turn rate (rad/s), limited like the network's output (v in 0..top, |w| <= w_max).
    bool Act(const StraightGuide& g, const std::vector<Wall>& walls, Vec2 pos, float theta, float top, float w_max,
             float& v, float& w) const {
        float c = std::cos(theta), s = std::sin(theta);
        Vec2 P{pos.x + tp.ref_x_m * c, pos.y + tp.ref_x_m * s};
        StraightGuide::Query q = g.At(P, theta);
        if (!q.ok) { v = 0.5f * top; w = 0.0f; return false; }
        float lat = q.lateral - q.center_err;  // centre's lateral position here (straight tracks)
        Vec2 T; float tang0, tang1;
        if (!CenterAt(g, q.s + tp.lookahead_m, lat, T, tang0)) { v = 0.5f * top; w = 0.0f; return false; }
        if (tp.true_centre) {  // the real middle between the walls at the target, along the track normal
            const float R = 0.4f;
            Vec2 nl{-std::sin(tang0), std::cos(tang0)};
            float dl = CastSingleRay(T, tang0 + 0.5f * PI_F, walls, R), dr = CastSingleRay(T, tang0 - 0.5f * PI_F, walls, R);
            if (dl < R && dr < R && dl + dr - 2.0f * q.half_width < 0.03f && dl + dr - 2.0f * q.half_width > -0.05f) {  // not across a gap / alcove
                float sh = 0.5f * (dl - dr); T = {T.x + nl.x * sh, T.y + nl.y * sh}; }
        }
        float dx = T.x - P.x, dy = T.y - P.y;
        float lx = c * dx + s * dy, ly = -s * dx + c * dy;
        // Bend ahead: the largest tangent change between here and bend_window_m ahead.
        float bend = 0.0f;
        Vec2 tmp;
        if (g.poly) {
            for (float ds = 0.05f; ds <= tp.bend_window_m + 1e-6f; ds += 0.05f) {
                CenterAt(g, q.s + ds, lat, tmp, tang1);
                bend = std::max(bend, std::abs(StraightGuide::WrapPi(tang1 - q.tangent)));
            }
        }
        float kappa;
        if (tp.ref_x_m > 0.01f) {
            // The reference point moves with (v, ref_x * w) in the robot frame: make that point straight at T.
            float phi = std::clamp(std::atan2(ly, std::max(lx, 1e-3f)), -1.2f, 1.2f);
            kappa = std::tan(phi) / tp.ref_x_m;  // w = v * kappa
        } else {
            kappa = 2.0f * ly / std::max(1e-4f, lx * lx + ly * ly);
        }
        float frac = 1.0f - tp.slow_per_rad * bend - tp.slow_per_kappa * std::abs(kappa);
        v = top * std::clamp(frac, tp.min_frac, 1.0f);
        w = std::clamp(v * kappa, -w_max, w_max);
        return true;
    }
};
