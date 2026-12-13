#pragma once
// Teacher for the imitation stage (DAgger, Ross et al. 2011): it sees what the robot never sees, the TRUE pose and
// the track's nominal centreline (StraightGuide), and steers by pure pursuit: aim at the centreline point
// lookahead_m ahead, curvature = 2 * lateral offset / distance^2. It slows down where the centreline bends within
// the next bend_window_m, so it turns as sharply as needed and drives at top speed everywhere else.
// The network never copies its inputs, only its decisions (speed, turn rate) at the states the network reaches.
#include "StraightGuide.hpp"
#include "Raycast.hpp"
#include "../firmware/shared_with_simulator/steer_smooth.h"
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
    // ---- Planning teacher (Nov 15; plan = 1, else the pure pursuit above). Every tick it rolls out many short command
    // plans in a model of the robot (the real tick, wheel speed-change limit, top speed, body outline) against the
    // REAL walls, and takes the first command of the plan that gets furthest along the track without touching a wall
    // (a little clearance is worth a little progress). It slows down only when no faster plan survives.
    int plan = 0;
    float dt = 0.068f;            // control tick (s), = SIMULATION_DT
    int horizon = 22;             // ticks looked ahead (22 x 68 ms = 1.5 s)
    int split = 5;                // plan = turn rate A for `split` ticks, then turn rate B
    int n_w = 11;                 // turn-rate levels per segment, -w_max .. w_max
    float max_step = 0.03f;       // wheel speed change per tick (m/s), = steer_max_step
    float track_w = 0.1242f;      // wheel track (m)
    float front = 0.14f, rear = 0.04f, half_w = 0.07f;  // body outline around the axle midpoint (m)
    float clear_need = 0.003f;    // closer than this to a wall = a collision in the plan
    float clear_worth = 0.5f;     // m of progress one m of clearance is worth (up to clear_cap)
    float clear_cap = 0.02f;
    float wheel_cap = 0.0f;       // fastest a wheel really turns (m/s; motor limit), 0 = top speed (16 Nov)
    int use_filter = 0;           // 1 = plans go through the robot's output smoothing (16 Nov fix)
    float slow = 0.0f;            // 1 = also plan at 25 % and 10 % of top speed (16 Nov: can creep through tight spots)
    float tau = 0.0f;             // motor lag (s) in the plan's wheel model, 0 = wheels follow at once (16 Nov)
    float centre_worth = 0.0f;    // m of progress lost per m of mean |centre error| along the plan (0 = off)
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

    static float SegDist2(Vec2 a, Vec2 b, Vec2 c, Vec2 d) {  // squared distance between segments ab and cd
        auto cross = [](float ax, float ay, float bx, float by) { return ax * by - ay * bx; };
        float rx = b.x - a.x, ry = b.y - a.y, sx = d.x - c.x, sy = d.y - c.y;
        float den = cross(rx, ry, sx, sy);
        if (std::abs(den) > 1e-12f) {
            float t = cross(c.x - a.x, c.y - a.y, sx, sy) / den, u = cross(c.x - a.x, c.y - a.y, rx, ry) / den;
            if (t >= 0 && t <= 1 && u >= 0 && u <= 1) return 0.0f;  // they cross
        }
        auto pd = [](Vec2 p, Vec2 a, Vec2 b) {
            float ex = b.x - a.x, ey = b.y - a.y, L = ex * ex + ey * ey;
            float t = L > 0 ? std::clamp(((p.x - a.x) * ex + (p.y - a.y) * ey) / L, 0.0f, 1.0f) : 0.0f;
            float dx = p.x - (a.x + t * ex), dy = p.y - (a.y + t * ey);
            return dx * dx + dy * dy;
        };
        return std::min({pd(a, c, d), pd(b, c, d), pd(c, a, b), pd(d, a, b)});
    }
    // Clearance (m) between the body outline at (x, y, th) and the nearby walls.
    float Clearance(float x, float y, float th, const std::vector<const Wall*>& near) const {
        float c = std::cos(th), s = std::sin(th);
        auto P = [&](float fx, float fy) { return Vec2{x + c * fx - s * fy, y + s * fx + c * fy}; };
        Vec2 q[4] = {P(tp.front, tp.half_w), P(tp.front, -tp.half_w), P(-tp.rear, -tp.half_w), P(-tp.rear, tp.half_w)};
        float best = 1e9f;
        for (const Wall* wl : near)
            for (int e = 0; e < 4; ++e) best = std::min(best, SegDist2(q[e], q[(e + 1) & 3], wl->p1, wl->p2));
        return std::sqrt(best);
    }
    // filt (16 Nov): the robot's output smoothing as it is now; the plans run every command through a copy of it, like
    // the robot does (turn low-pass + accel limits + wheel step). Without it the teacher planned turns the robot could not make.
    // Rewind search (16 Nov, user: "when it crashes undo the last steps and try other stuff"): the caller may forbid
    // first moves (ban: ids si * n_w + ia) at this tick; the move taken is returned in choice.
    static inline thread_local const std::vector<int>* ban = nullptr;
    static inline thread_local int choice = -1;
    bool Plan(const StraightGuide& g, const std::vector<Wall>& walls, Vec2 pos, float theta, float top, float w_max,
              float vl0, float vr0, float& v, float& w, const smooth::Filter* filt = nullptr) const {
        std::vector<const Wall*> near;
        const float R = 0.35f + 0.16f * tp.dt * tp.horizon + tp.front;  // anything the body can reach in the horizon
        for (const Wall& wl : walls) {
            Vec2 a = wl.p1, b = wl.p2;
            float d2 = SegDist2(pos, pos, a, b);
            if (d2 < R * R) near.push_back(&wl);
        }
        StraightGuide::Query q0 = g.At(pos, theta);
        if (!q0.ok) return false;
        const float speeds[6] = {1.0f, 0.8f, 0.6f, 0.4f, 0.25f, 0.1f};
        const int nsp = tp.slow > 0.0f ? 6 : 4;
        float best = -1e30f; float bv = 0.0f, bw = 0.0f;
        const int SUB = 3;
        for (int si = 0; si < nsp; ++si) {
            const float sf = speeds[si];
            for (int ia = 0; ia < tp.n_w; ++ia) {
                const int id = si * tp.n_w + ia;
                if (ban && std::find(ban->begin(), ban->end(), id) != ban->end()) continue;
                float wa = w_max * (-1.0f + 2.0f * ia / (tp.n_w - 1));
                for (int ib = 0; ib < tp.n_w; ++ib) {
                    float wb = w_max * (-1.0f + 2.0f * ib / (tp.n_w - 1));
                    float x = pos.x, y = pos.y, th = theta, vl = vl0, vr = vr0, minc = 1e9f, cen = 0.0f;
                    float cl_ = vl0, cr_ = vr0;  // commanded wheel speeds (vl / vr = actual, lagging by tau)
                    smooth::Filter F; if (filt) F = *filt;
                    int crash_at = -1, ncen = 0;
                    for (int k = 0; k < tp.horizon; ++k) {
                        float vv = top * sf, ww = k < tp.split ? wa : wb;
                        // like nnmap::Wheels: a wheel over top speed scales BOTH down (keeps the curve), 16 Nov fix
                        float tl = vv - ww * tp.track_w * 0.5f, tr = vv + ww * tp.track_w * 0.5f;
                        const float mx = std::max(std::abs(tl), std::abs(tr));
                        if (mx > top) { tl *= top / mx; tr *= top / mx; }
                        if (filt) {
                            cl_ = tl; cr_ = tr; F.Apply(cl_, cr_, tp.dt);
                            const float m = 0.5f * (cl_ + cr_); if (m < 0.0f) { cl_ -= m; cr_ -= m; }  // emerg::NoReverse
                        } else {
                            cl_ += std::clamp(tl - cl_, -tp.max_step, tp.max_step);
                            cr_ += std::clamp(tr - cr_, -tp.max_step, tp.max_step);
                        }
                        float h = tp.dt / SUB;
                        const float a = tp.tau > 0.0f ? 1.0f - std::exp(-h / tp.tau) : 1.0f;
                        const float gl = tp.wheel_cap > 0.0f ? std::clamp(cl_, -tp.wheel_cap, tp.wheel_cap) : cl_;
                        const float gr = tp.wheel_cap > 0.0f ? std::clamp(cr_, -tp.wheel_cap, tp.wheel_cap) : cr_;
                        for (int u = 0; u < SUB; ++u) {
                            vl += a * (gl - vl); vr += a * (gr - vr);
                            float lv = 0.5f * (vl + vr), av = (vr - vl) / tp.track_w;
                            x += lv * std::cos(th) * h; y += lv * std::sin(th) * h; th += av * h;
                        }
                        float cl = Clearance(x, y, th, near);
                        minc = std::min(minc, cl);
                        if (cl < tp.clear_need) { crash_at = k; break; }
                        if (tp.centre_worth > 0.0f && (k % 4 == 3 || k == tp.horizon - 1)) {
                            StraightGuide::Query qc = g.At(Vec2{x, y}, th);
                            if (qc.ok) { cen += std::abs(qc.center_err); ++ncen; }
                        }
                    }
                    float sc;
                    if (crash_at >= 0) sc = -100.0f + 0.01f * crash_at;
                    else {
                        StraightGuide::Query q1 = g.At(Vec2{x, y}, th);
                        float prog = q1.ok ? q1.s - q0.s : 0.0f;
                        sc = prog + tp.clear_worth * std::min(minc, tp.clear_cap) - tp.centre_worth * (ncen ? cen / ncen : 0.0f);
                    }
                    if (sc > best) { best = sc; bv = top * sf; bw = wa; choice = id; }
                }
            }
        }
        v = bv; w = std::clamp(bw, -w_max, w_max);
        return true;
    }

    // Wanted speed (m/s) and turn rate (rad/s), limited like the network's output (v in 0..top, |w| <= w_max).
    // vl0 / vr0: the wheels' current speeds (the planning teacher starts its rollouts from them).
    bool Act(const StraightGuide& g, const std::vector<Wall>& walls, Vec2 pos, float theta, float top, float w_max,
             float& v, float& w, float vl0 = 0.0f, float vr0 = 0.0f, const smooth::Filter* filt = nullptr) const {
        if (tp.plan && Plan(g, walls, pos, theta, top, w_max, vl0, vr0, v, w, tp.use_filter ? filt : nullptr)) return true;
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
