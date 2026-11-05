// tilt.cpp - how far LineFit's fitted wall lines are tilted from the true walls (LineFit folder build).
//
// Each tick, every fitted line (odometry frame) is rotated into the world frame with the robot's TRUE current
// heading (offset = true heading - odometry heading), so odometry drift accumulated before the window does not
// count; only what bends the line inside the window does (fit lag, heading error inside the window, reading
// age, sensor geometry). It is compared with the true track direction (StraightGuide tangent).
//   tilt --track NAME --trials N [--model FILE]
// Prints: mean signed tilt, mean |tilt|, correlation(tilt, true heading error), correlation(left, right tilt);
// then the point diagnostics (case a vs b):
//   rms_own  = rms distance of LineFit's own fit points to their own line (a fitting / side-split bug shows here),
//   own-dot  = distance between each own point (mapped onto the true pose like the lines) and the replay's sensor
//              dot of the same reading (true pose at the reading, real biased sensor angle, along the sensor axis),
//   own-wall / dot-wall = distance of the own point / of the dot to the nearest REAL wall (0 = on the wall).
#include <map>
#include "Robot.hpp"
#include "Track.hpp"
#include "Spawn.hpp"
#include <cstdio>
#include <string>
#include <vector>

static float SegDist(Vec2 p, const Wall& w) {
    float vx = w.p2.x - w.p1.x, vy = w.p2.y - w.p1.y, L2 = vx * vx + vy * vy;
    float t = L2 > 0 ? std::clamp(((p.x - w.p1.x) * vx + (p.y - w.p1.y) * vy) / L2, 0.0f, 1.0f) : 0.0f;
    return std::hypot(w.p1.x + t * vx - p.x, w.p1.y + t * vy - p.y);
}
static float WallDist(Vec2 p, const std::vector<Wall>& walls) {
    float d = 1e9f;
    for (const auto& w : walls) d = std::min(d, SegDist(p, w));
    return d;
}

static double Corr(const std::vector<double>& a, const std::vector<double>& b) {
    size_t n = std::min(a.size(), b.size());
    if (n < 3) return 0;
    double ma = 0, mb = 0;
    for (size_t i = 0; i < n; ++i) { ma += a[i]; mb += b[i]; }
    ma /= n; mb /= n;
    double sab = 0, saa = 0, sbb = 0;
    for (size_t i = 0; i < n; ++i) { sab += (a[i] - ma) * (b[i] - mb); saa += (a[i] - ma) * (a[i] - ma); sbb += (b[i] - mb) * (b[i] - mb); }
    return sab / std::sqrt(saa * sbb + 1e-30);
}

int main(int argc, char** argv) {
    std::string track = "straight_mixed_widths", model = "best_linefit_model.txt";
    int trials = 20, first = 0;
    for (int i = 1; i + 1 < argc; i += 2) {
        std::string k = argv[i];
        if (k == "--track") track = argv[i + 1]; else if (k == "--trials") trials = atoi(argv[i + 1]);
        else if (k == "--model") model = argv[i + 1];
        else if (k == "--first") first = atoi(argv[i + 1]);
    }
    SimConfig cfg = LoadConfig("sim_config.txt");
    LoadedTrack t = LoadNamedTrack(track);
    LineFitBrain proto(cfg);
    if (!proto.Load(model)) { std::fprintf(stderr, "cannot load %s\n", model.c_str()); return 2; }
    std::vector<double> tilt_all, tl, tr, he_l, he_r, tilt_pair_l, tilt_pair_r;
    double rms_sum = 0, own_dot = 0, own_wall = 0, dot_wall = 0; long n_rms = 0, n_pt = 0;
    for (int k = first; k < first + trials; ++k) {
        std::mt19937 rng(2000 + k);
        auto active = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
        Robot bot; bot.brain = proto;
        Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading); float sh = t.spawn_heading;
        if (k > 0) { std::mt19937 s(777 + k * 31); RandomSpawn(t, cfg, active, s, sp, sh); }
        bot.Reset(sp, sh, cfg.tof_max_range_m); bot.SampleHardwareBias(cfg, rng);
        const Wall* fin = t.finish.has_finish ? &t.finish.segment : nullptr;
        std::map<int, Vec2> dot_of;  // point seq -> the replay dot of the same reading
        for (int s = 0; s < cfg.MaxSteps(); ++s) {
            Vec2 p0 = bot.pos; float th0 = bot.theta;  // the pose the readings of this Step belong to
            int seq0 = bot.brain.next_seq;
            bot.Step(active, cfg, rng, fin);
            {   // the points Observe added this tick, in its sensor order (0 right, 2 left; centre skipped)
                int seq = seq0;
                for (int i = 0; i < 3 && seq < bot.brain.next_seq; ++i) {
                    if (i == 1 || bot.dists[i] > bot.brain.max_point_range_m) continue;
                    const SensorMount& m = cfg.sensors[i];
                    float sx = p0.x + std::cos(th0) * m.x_m - std::sin(th0) * m.y_m;
                    float sy = p0.y + std::sin(th0) * m.x_m + std::cos(th0) * m.y_m;
                    float a = th0 + (m.angle_deg + bot.sensor_angle_bias_deg[i]) * (PI_F / 180.0f);
                    dot_of[seq++] = {sx + std::cos(a) * bot.dists[i], sy + std::sin(a) * bot.dists[i]};
                }
            }
            if (!bot.alive || bot.finished) break;
            const auto& b = bot.brain;
            if (!b.axis_known || s * SIMULATION_DT < 3.0f) continue;  // skip the start-up
            StraightGuide::Query q = t.guide.At(bot.pos, bot.theta);
            if (!q.ok) continue;
            float off = bot.theta - b.oth;  // odometry frame -> world, at the current heading
            // Own points mapped exactly like record.cpp maps the lines: odometry -> robot frame -> true pose.
            {
                float c = std::cos(-b.oth), sn = std::sin(-b.oth), C = std::cos(bot.theta), S = std::sin(bot.theta);
                for (const auto* pts : {&b.used_l, &b.used_r})
                    for (const auto& p : *pts) {
                        float wx = p.x - b.ox, wy = p.y - b.oy, lx = c * wx - sn * wy, ly = sn * wx + c * wy;
                        Vec2 w{bot.pos.x + C * lx - S * ly, bot.pos.y + S * lx + C * ly};
                        auto it = dot_of.find(p.seq);
                        if (it == dot_of.end()) continue;
                        own_dot += std::hypot(w.x - it->second.x, w.y - it->second.y);
                        own_wall += WallDist(w, active);
                        dot_wall += WallDist(it->second, active);
                        ++n_pt;
                    }
                for (const auto* L : {&b.left_line, &b.right_line}) if (L->ok) { rms_sum += L->rms; ++n_rms; }
            }
            double tilts[2]; bool ok[2] = {b.left_line.ok, b.right_line.ok};
            const Line2* L[2] = {&b.left_line, &b.right_line};
            for (int j = 0; j < 2; ++j) {
                if (!ok[j]) continue;
                float a = std::atan2(L[j]->dy, L[j]->dx) + off - q.tangent;
                a = StraightGuide::WrapPi(a);
                if (a > PI_F / 2) a -= PI_F; if (a < -PI_F / 2) a += PI_F;  // a line has no direction
                tilts[j] = a * 180.0 / PI_F;
                tilt_all.push_back(tilts[j]);
                (j == 0 ? tl : tr).push_back(tilts[j]);
                (j == 0 ? he_l : he_r).push_back(q.heading_err * 180.0 / PI_F);
            }
            if (ok[0] && ok[1]) { tilt_pair_l.push_back(tilts[0]); tilt_pair_r.push_back(tilts[1]); }
        }
    }
    double m = 0, ma = 0;
    for (double x : tilt_all) { m += x; ma += std::abs(x); }
    m /= std::max<size_t>(1, tilt_all.size()); ma /= std::max<size_t>(1, tilt_all.size());
    std::vector<double> all_he = he_l; all_he.insert(all_he.end(), he_r.begin(), he_r.end());
    std::vector<double> all_t = tl; all_t.insert(all_t.end(), tr.begin(), tr.end());
    std::printf("TILT %s: %zu line-ticks, mean %+.2f deg, mean |tilt| %.2f deg, corr(tilt, heading err) %+.2f, corr(left, right) %+.2f\n",
                track.c_str(), tilt_all.size(), m, ma, Corr(all_t, all_he), Corr(tilt_pair_l, tilt_pair_r));
    std::printf("POINTS: rms_own %.1f mm | own-dot %.1f mm | own-wall %.1f mm | dot-wall %.1f mm (%ld points)\n",
                1000 * rms_sum / std::max(1L, n_rms), 1000 * own_dot / std::max(1L, n_pt), 1000 * own_wall / std::max(1L, n_pt),
                1000 * dot_wall / std::max(1L, n_pt), n_pt);
    return 0;
}
