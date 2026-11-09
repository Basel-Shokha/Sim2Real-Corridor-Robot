// tilt.cpp - how far LineFit's fitted wall lines are tilted from the true walls (LineFit folder build).
//
// Each tick, every fitted line (odometry frame) is rotated into the world frame with the robot's TRUE current
// heading (offset = true heading - odometry heading), so odometry drift accumulated before the window does not
// count; only what bends the line inside the window does (fit lag, heading error inside the window, reading
// age, sensor geometry). It is compared with the true track direction (StraightGuide tangent).
//   tilt --track NAME[,NAME...] --trials N [--model FILE]
//        [--mult M]      noise multiplier on error_params.txt (0 = all noise and wall jitter off; default 1)
//        [--rays N]      ToF rays per cone (1 = no cone: a single ray along the sensor axis)
//        [--cone 0|1]    LineFit's cone correction (lf_cone_correct)
//        [--truth 1]     place LineFit's points with the TRUE robot pose instead of its odometry
//        [--iters N]     axis split/fit iterations per tick (firmware: 2)
//        [--latency 0]   ToF reading age off (tof_latency_s = jitter = 0)
//        [--window-m W]  override the model's window (metres)
//        [--skip S]      ignore the first S seconds of each run (default 3: the start-up)
//        [--only a,b]    keep only these noise sources (tof, enc, slip, wall, angle, wheel) at --mult, the rest off
//        [--csv FILE]    one row per fitted line per tick: track,trial,t,side,tilt_deg,tilt_wall_deg,heading_err_deg,n_points
// tilt_deg = vs the corridor axis (StraightGuide); tilt_wall_deg = vs the real wall pieces under the fit's points.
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

static int NearestWall(Vec2 p, const std::vector<Wall>& walls) {
    float d = 1e9f; int k = -1;
    for (size_t i = 0; i < walls.size(); ++i) { float e = SegDist(p, walls[i]); if (e < d) { d = e; k = (int)i; } }
    return k;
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

static SimConfig Scaled(SimConfig cfg, float M) {  // identical to benchmark.cpp / evalrun.cpp
    cfg.tof_noise_std_m *= M; cfg.tof_noise_pct_of_range *= M; cfg.tof_dropout_rate *= M;
    cfg.wheel_slip_coefficient *= M; cfg.encoder_noise_base *= M; cfg.encoder_noise_speed_coeff *= M;
    cfg.wall_noise_std_m *= M; cfg.sensor_angle_bias_std_deg *= M; cfg.wheel_scale_bias_std *= M;
    cfg.max_speed_bias_std *= M;
    return cfg;
}

int main(int argc, char** argv) {
    std::string tracks_s = "long_track", model = "best_linefit_model.txt", csv, only;
    int trials = 20, first = 0, rays = -1, cone = -1, truth = 0, iters = 2, latency = 1;
    float mult = 1.0f, window_m = -1.0f, skip_s = 3.0f;
    for (int i = 1; i + 1 < argc; i += 2) {
        std::string k = argv[i], v = argv[i + 1];
        if (k == "--track") tracks_s = v; else if (k == "--trials") trials = atoi(v.c_str());
        else if (k == "--model") model = v; else if (k == "--first") first = atoi(v.c_str());
        else if (k == "--mult") mult = atof(v.c_str()); else if (k == "--rays") rays = atoi(v.c_str());
        else if (k == "--cone") cone = atoi(v.c_str()); else if (k == "--truth") truth = atoi(v.c_str());
        else if (k == "--iters") iters = atoi(v.c_str()); else if (k == "--latency") latency = atoi(v.c_str());
        else if (k == "--window-m") window_m = atof(v.c_str()); else if (k == "--csv") csv = v;
        else if (k == "--only") only = v;
        else if (k == "--skip") skip_s = atof(v.c_str());
    }
    SimConfig base = LoadConfig("sim_config.txt");
    if (rays > 0) base.tof_rays = rays;
    if (cone >= 0) base.lf_cone_correct = cone;
    if (!latency) { base.tof_latency_s = 0.0f; base.tof_latency_jitter_s = 0.0f; }
    SimConfig cfg = Scaled(base, mult);
    if (!only.empty()) {  // keep only these noise sources at `mult`, the rest off
        auto has = [&](const char* k) { return ("," + only + ",").find(std::string(",") + k + ",") != std::string::npos; };
        if (!has("tof")) { cfg.tof_noise_std_m = cfg.tof_noise_pct_of_range = cfg.tof_dropout_rate = 0; }
        if (!has("enc")) { cfg.encoder_noise_base = cfg.encoder_noise_speed_coeff = 0; }
        if (!has("slip")) cfg.wheel_slip_coefficient = 0;
        if (!has("wall")) cfg.wall_noise_std_m = 0;
        if (!has("angle")) cfg.sensor_angle_bias_std_deg = 0;
        if (!has("wheel")) { cfg.wheel_scale_bias_std = 0; cfg.max_speed_bias_std = 0; }
    }
    LineFitBrain proto(cfg);
    if (!proto.Load(model)) { std::fprintf(stderr, "cannot load %s\n", model.c_str()); return 2; }
    if (window_m > 0.0f) proto.window_m = window_m;
    proto.axis_iters = iters;
    proto.diag_truth = truth != 0;
    FILE* fcsv = csv.empty() ? nullptr : std::fopen(csv.c_str(), "w");
    if (fcsv) std::fprintf(fcsv, "track,trial,t,side,tilt_deg,tilt_wall_deg,heading_err_deg,n_points\n");
    std::vector<double> tiltw_all, tilt_all, tl, tr, he_l, he_r, tilt_pair_l, tilt_pair_r;
    double rms_sum = 0, own_dot = 0, own_wall = 0, dot_wall = 0; long n_rms = 0, n_pt = 0;
    for (const std::string& track : SplitTrackList(tracks_s)) {
    LoadedTrack t = LoadNamedTrack(track);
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
            bot.brain.diag_tx = bot.pos.x; bot.brain.diag_ty = bot.pos.y; bot.brain.diag_tth = bot.theta;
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
            if (!b.axis_known || s * SIMULATION_DT < skip_s) continue;  // skip the start-up
            StraightGuide::Query q = t.guide.At(bot.pos, bot.theta);
            if (!q.ok) continue;
            float off = bot.theta - b.oth;  // odometry frame -> world, at the current heading
            double wall_ang[2] = {0, 0};
            // Own points mapped exactly like record.cpp maps the lines: odometry -> robot frame -> true pose.
            {
                float c = std::cos(-b.oth), sn = std::sin(-b.oth), C = std::cos(bot.theta), S = std::sin(bot.theta);
                int side = 0;
                for (const auto* pts : {&b.used_l, &b.used_r}) {
                    double sc = 0, ss = 0;  // axial mean (angle doubled) of the real wall pieces under the points
                    for (const auto& p : *pts) {
                        float wx = p.x - b.ox, wy = p.y - b.oy, lx = c * wx - sn * wy, ly = sn * wx + c * wy;
                        Vec2 w{bot.pos.x + C * lx - S * ly, bot.pos.y + S * lx + C * ly};
                        int wi = NearestWall(w, active);
                        if (wi >= 0) {
                            double a = std::atan2(active[wi].p2.y - active[wi].p1.y, active[wi].p2.x - active[wi].p1.x);
                            sc += std::cos(2 * a); ss += std::sin(2 * a);
                        }
                        auto it = dot_of.find(p.seq);
                        if (it == dot_of.end()) continue;
                        own_dot += std::hypot(w.x - it->second.x, w.y - it->second.y);
                        own_wall += WallDist(w, active);
                        dot_wall += WallDist(it->second, active);
                        ++n_pt;
                    }
                    wall_ang[side++] = 0.5 * std::atan2(ss, sc);
                }
                for (const auto* L : {&b.left_line, &b.right_line}) if (L->ok) { rms_sum += L->rms; ++n_rms; }
            }
            double tilts[2], tiltw[2]; bool ok[2] = {b.left_line.ok, b.right_line.ok};
            const Line2* L[2] = {&b.left_line, &b.right_line};
            for (int j = 0; j < 2; ++j) {
                if (!ok[j]) continue;
                float a = std::atan2(L[j]->dy, L[j]->dx) + off - q.tangent;
                a = StraightGuide::WrapPi(a);
                if (a > PI_F / 2) a -= PI_F; if (a < -PI_F / 2) a += PI_F;  // a line has no direction
                tilts[j] = a * 180.0 / PI_F;
                float aw = StraightGuide::WrapPi(std::atan2(L[j]->dy, L[j]->dx) + off - (float)wall_ang[j]);
                if (aw > PI_F / 2) aw -= PI_F; if (aw < -PI_F / 2) aw += PI_F;
                tiltw[j] = aw * 180.0 / PI_F;
                tiltw_all.push_back(tiltw[j]);
                tilt_all.push_back(tilts[j]);
                if (fcsv) std::fprintf(fcsv, "%s,%d,%.3f,%s,%.4f,%.4f,%.4f,%zu\n", track.c_str(), k, s * SIMULATION_DT, j ? "R" : "L",
                                       tilts[j], tiltw[j], q.heading_err * 180.0 / PI_F, (j ? b.used_r : b.used_l).size());
                (j == 0 ? tl : tr).push_back(tilts[j]);
                (j == 0 ? he_l : he_r).push_back(q.heading_err * 180.0 / PI_F);
            }
            if (ok[0] && ok[1]) { tilt_pair_l.push_back(tilts[0]); tilt_pair_r.push_back(tilts[1]); }
        }
    }
    }
    if (fcsv) std::fclose(fcsv);
    double mw = 0, rmw = 0; for (double x : tiltw_all) { mw += std::abs(x); rmw += x * x; }
    mw /= std::max<size_t>(1, tiltw_all.size()); rmw = std::sqrt(rmw / std::max<size_t>(1, tiltw_all.size()));
    double rmsv = 0; for (double x : tilt_all) rmsv += x * x; rmsv = std::sqrt(rmsv / std::max<size_t>(1, tilt_all.size()));
    double m = 0, ma = 0;
    for (double x : tilt_all) { m += x; ma += std::abs(x); }
    m /= std::max<size_t>(1, tilt_all.size()); ma /= std::max<size_t>(1, tilt_all.size());
    std::vector<double> all_he = he_l; all_he.insert(all_he.end(), he_r.begin(), he_r.end());
    std::vector<double> all_t = tl; all_t.insert(all_t.end(), tr.begin(), tr.end());
    std::printf("TILT %s: %zu line-ticks, mean %+.3f deg, mean |tilt| %.3f deg, rms %.3f deg, corr(tilt, heading err) %+.2f, corr(left, right) %+.2f\n",
                tracks_s.c_str(), tilt_all.size(), m, ma, rmsv, Corr(all_t, all_he), Corr(tilt_pair_l, tilt_pair_r));
    std::printf("TILT_VS_LOCAL_WALL: mean |tilt| %.3f deg, rms %.3f deg\n", mw, rmw);
    std::printf("POINTS: rms_own %.1f mm | own-dot %.1f mm | own-wall %.1f mm | dot-wall %.1f mm (%ld points)\n",
                1000 * rms_sum / std::max(1L, n_rms), 1000 * own_dot / std::max(1L, n_pt), 1000 * own_wall / std::max(1L, n_pt),
                1000 * dot_wall / std::max(1L, n_pt), n_pt);
    return 0;
}
