// evalrun.cpp - crash-rate evaluation with crash-cause breakdown (tuning, sweeps, per-track analysis).
//
// Same episode setup as benchmark.cpp (seeds 2000 + trial, the same noise-multiplier scaling), but parallel
// (OpenMP), with a choice of track set and a model file, and for every crash a cause read from the geometry of
// the wall that was hit. Built once per controller folder and run INSIDE a directory that holds the config files
// (sim_config.txt, error_params.txt, *_params.txt, tracks/); see tools/tune/tune.py.
//
//   evalrun --tracks train|heldout|all|a,b,c --trials N --mults 1,2 --model FILE [--breakdown]
//           [--nocap]     ignore max_noise_mult: every track at every multiplier (docs/results 2026-11: 2x everywhere)
//           [--crashlog]  also one line per crash: X,<track>,<mult>,<trial>,<time s>,<x>,<y>,<theta deg>,<cause>
//           [--seed0 S]   evaluation seed: trial k uses rng 2000 + S*100003 + k and spawn 777 + (S*100003 + k)*31 + track
//                         (S = 0, the default, is the historical set); use S = 0,1,2 for three independent seeds
//
// Output (stdout, CSV):  R,<track>,<mult>,<trials>,<crashes>,<finishes>,<mean_finish_s>,<mean |centre err| mm>,<mean |d turn/dt| m/s per s>,
//                          <mean |heading err| deg>   (v2: heading error against the track's centre line, navigating ticks)
//                        C,<track>,<mult>,<cause>,<count>            (with --breakdown)
//                        W,<track>,<mult>,<n>,<sum he>,<sum he^2>,<sum lat>,<sum lat^2>,<sum v>,<nav ticks>,<sat cmd>,<sat pwm>
//                          wobble / speed sums over navigating ticks after the first 3 s of FINISHED runs (he = heading error
//                          deg, lat = off-centre mm, v = ground speed m/s); sat counts over all navigating ticks of all runs
// Causes: spawn | emergency | curve | width_step | slant | shift_bump | gap_edge | straight_wall
#include <fstream>
#include "Robot.hpp"
#include "Track.hpp"
#include "Spawn.hpp"
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <omp.h>

#if defined(CTRL_NN)
using BrainT = NeuralBrain;
#elif defined(CTRL_PID)
using BrainT = PidBrain;
#elif defined(CTRL_LINEFIT)
using BrainT = LineFitBrain;
#elif defined(CTRL_NNMAP)
using BrainT = MapBrain;
#else
#error define CTRL_NN, CTRL_PID, CTRL_LINEFIT or CTRL_NNMAP
#endif

static SimConfig Scaled(SimConfig cfg, float M) {  // identical to benchmark.cpp
    cfg.tof_noise_std_m *= M; cfg.tof_noise_pct_of_range *= M; cfg.tof_dropout_rate *= M;
    cfg.wheel_slip_coefficient *= M; cfg.encoder_noise_base *= M; cfg.encoder_noise_speed_coeff *= M;
    cfg.wall_noise_std_m *= M; cfg.sensor_angle_bias_std_deg *= M; cfg.wheel_scale_bias_std *= M;
    cfg.max_speed_bias_std *= M;
    return cfg;
}

// Index of the first wall the footprint touches (walls are in the same order before and after PerturbTrack).
static int HitWall(const Robot& b, const SimConfig& cfg, const std::vector<Wall>& walls) {
    Vec2 parts[3][4];
    b.ChassisCorners(cfg, parts[0]); b.WheelCorners(cfg, 0, parts[1]); b.WheelCorners(cfg, 1, parts[2]);
    for (size_t i = 0; i < walls.size(); ++i)
        for (auto& c : parts) if (Robot::ChassisTouchesSegment(c, walls[i])) return (int)i;
    return -1;
}

static const char* Cause(const Robot& b, const SimConfig& cfg, const LoadedTrack& t, const std::vector<Wall>& active,
                         float time_s) {
    const StraightGuide& g = t.guide;
    Vec2 u{std::cos(g.axis_angle), std::sin(g.axis_angle)};
    float along = (b.pos.x - t.spawn.x) * u.x + (b.pos.y - t.spawn.y) * u.y;
    if (g.poly) along = g.At(b.pos, b.theta).s - g.At(t.spawn, t.spawn_heading).s;
    if (time_s < 4.0f && std::abs(along) < 0.4f) return "spawn";
    if (b.state != RobotState::NAVIGATING) return "emergency";
    int wi = HitWall(b, cfg, active);
    if (g.poly && wi >= 0) {
        // Centreline tracks: a crash where the centreline turns > 10 deg within +-0.2 m is a curve crash.
        StraightGuide::Query q = g.At(b.pos, b.theta);
        float best_a = 1e9f, best_b = 1e9f, ta = q.tangent, tb = q.tangent;
        for (size_t i = 0; i + 1 < g.cpts.size(); ++i) {
            float da = std::abs(g.cs[i] - (q.s - 0.2f)), db = std::abs(g.cs[i] - (q.s + 0.2f));
            float tang = std::atan2(g.cpts[i + 1].y - g.cpts[i].y, g.cpts[i + 1].x - g.cpts[i].x);
            if (da < best_a) { best_a = da; ta = tang; }
            if (db < best_b) { best_b = db; tb = tang; }
        }
        if (std::abs(StraightGuide::WrapPi(tb - ta)) > 10.0f * PI_F / 180.0f) return "curve";
        u = {std::cos(q.tangent), std::sin(q.tangent)};
    }
    if (wi < 0) return "straight_wall";
    const Wall& w = t.walls[wi];
    auto sin_to_axis = [&](const Wall& x) {
        float dx = x.p2.x - x.p1.x, dy = x.p2.y - x.p1.y, L = std::hypot(dx, dy);
        return L > 1e-6f ? std::abs((dx * u.y - dy * u.x) / L) : 0.0f;
    };
    // A step wall (across the track) at or within 0.25 m (along the axis) of the crash point.
    for (const Wall& x : t.walls) {
        if (sin_to_axis(x) < 0.7f) continue;
        Vec2 m{0.5f * (x.p1.x + x.p2.x), 0.5f * (x.p1.y + x.p2.y)};
        float s = (m.x - t.spawn.x) * u.x + (m.y - t.spawn.y) * u.y;
        if (std::abs(s - along) < 0.25f) return "width_step";
    }
    // Gap: the robot is at a free wall end (no other wall starts within 1 cm of it).
    Vec2 corners[4]; b.ChassisCorners(cfg, corners);
    for (Vec2 e : {w.p1, w.p2}) {
        bool near = false;
        for (Vec2 c : corners) near = near || std::hypot(c.x - e.x, c.y - e.y) < 0.05f;
        if (!near) continue;
        bool joined = false;
        for (size_t j = 0; j < t.walls.size() && !joined; ++j) {
            if ((int)j == wi) continue;
            for (Vec2 f : {t.walls[j].p1, t.walls[j].p2}) joined = joined || std::hypot(f.x - e.x, f.y - e.y) < 0.01f;
        }
        if (!joined) return "gap_edge";
    }
    if (sin_to_axis(w) > 0.02f) return "slant";  // more than ~1.1 deg off the axis
    Vec2 mid{0.5f * (w.p1.x + w.p2.x), 0.5f * (w.p1.y + w.p2.y)};
    StraightGuide::Query q = g.At(mid, g.axis_angle);
    if (q.ok && std::abs(std::abs(q.center_err) - q.half_width) > 0.01f) return "shift_bump";
    return "straight_wall";
}

int main(int argc, char** argv) {
    std::string set = "train", model, mults_s = "1,2";
    int trials = 20; bool breakdown = false; bool random_spawn = true, nocap = false, crashlog = false; long seed0 = 0;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--tracks" && i + 1 < argc) set = argv[++i];
        else if (a == "--trials" && i + 1 < argc) trials = std::atoi(argv[++i]);
        else if (a == "--mults" && i + 1 < argc) mults_s = argv[++i];
        else if (a == "--model" && i + 1 < argc) model = argv[++i];
        else if (a == "--breakdown") breakdown = true;
        else if (a == "--fixed-spawn") random_spawn = false;
        else if (a == "--nocap") nocap = true;
        else if (a == "--crashlog") crashlog = true;
        else if (a == "--seed0" && i + 1 < argc) seed0 = std::atol(argv[++i]);
    }
    SimConfig base = LoadConfig("sim_config.txt");
    std::vector<std::string> names;
    if (set == "train") names = base.train_tracks;
    else if (set == "heldout") names = base.heldout_tracks;
    else if (set == "all") { names = base.train_tracks; names.insert(names.end(), base.heldout_tracks.begin(), base.heldout_tracks.end()); }
    else names = SplitTrackList(set);
    std::vector<LoadedTrack> tracks = LoadTrackSet(names);
    std::vector<float> mults;
    for (auto& m : SplitTrackList(mults_s)) mults.push_back(std::stof(m));
    // Per-track noise cap (sim_config.txt "max_noise_mult name=1, other=1"): those tracks are not run at higher
    // multipliers (no R line for them), e.g. the very narrow tracks and the ones no controller survives at 2x.
    std::map<std::string, float> cap;
    {
        std::ifstream cf("sim_config.txt"); std::string ln;
        while (std::getline(cf, ln)) {
            if (ln.rfind("max_noise_mult", 0) != 0) continue;
            ln = ln.substr(14); ln = ln.substr(0, ln.find('#'));
            for (auto& item : SplitTrackList(ln)) {
                size_t e = item.find('=');
                if (e != std::string::npos) cap[item.substr(0, e)] = std::stof(item.substr(e + 1));
            }
        }
    }
    auto allowed = [&](int ti, int mi) { if (nocap) return true; auto it = cap.find(tracks[ti].name); return it == cap.end() || mults[mi] <= it->second + 1e-6f; };

    BrainT brain(base);
    if (!model.empty() && !brain.Load(model)) { std::fprintf(stderr, "cannot load %s\n", model.c_str()); return 2; }

    struct Job { int t, m, trial; };
    struct Res { bool crash = false, finish = false; float time = 0; const char* cause = ""; double centre_mm = 0, jerk = 0, head_deg = 0;
                 double w[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0}; float x = 0, y = 0, th = 0; };
    std::vector<Job> jobs;
    for (int ti = 0; ti < (int)tracks.size(); ++ti)
        for (int mi = 0; mi < (int)mults.size(); ++mi)
            if (allowed(ti, mi)) for (int k = 0; k < trials; ++k) jobs.push_back({ti, mi, k});
    std::vector<Res> res(jobs.size());

#pragma omp parallel for schedule(dynamic, 1)
    for (int j = 0; j < (int)jobs.size(); ++j) {
        const Job& jb = jobs[j];
        const LoadedTrack& t = tracks[jb.t];
        SimConfig cfg = Scaled(base, mults[jb.m]);
        const long tk = seed0 * 100003L + jb.trial;  // seed0 0: the historical seeds
        std::mt19937 rng((unsigned)(2000 + tk));
        auto active = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
        Robot bot;
        bot.brain = brain;
        // Trial 0: the track file's spawn. Others: a random pose (Spawn.hpp), the same draw for every model.
        Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading);
        float sh = t.spawn_heading;
        if ((jb.trial > 0 || seed0 > 0) && random_spawn) { std::mt19937 srng((unsigned)(777 + tk * 31 + jb.t)); RandomSpawn(t, cfg, active, srng, sp, sh); }
        bot.Reset(sp, sh, cfg.tof_max_range_m);
        bot.SampleHardwareBias(cfg, rng);
        const Wall* fin = t.finish.has_finish ? &t.finish.segment : nullptr;
        int steps = cfg.MaxSteps(), s = 0;
        double csum = 0, jsum = 0, hsum = 0; int n = 0; float prev_turn = 0;
        for (; s < steps; ++s) {
            bot.Step(active, cfg, rng, fin);
            if (!bot.alive || bot.finished) break;
            // Quality while navigating: distance from the corridor centre, and how fast the steering changes.
            StraightGuide::Query q = t.guide.At(bot.pos, bot.theta);
            float turn = 0.5f * (bot.v_r - bot.v_l);
            if (q.ok && bot.state == RobotState::NAVIGATING) { csum += std::min(std::abs(q.center_err), q.half_width);  // a guide glitch cannot explode it
                 jsum += std::abs(turn - prev_turn) / SIMULATION_DT; hsum += std::abs(q.heading_err) * 180.0 / PI_F; ++n;
                 if (s * SIMULATION_DT >= 3.0f) {
                     double he = q.heading_err * 180.0 / PI_F, lat = 1000.0 * std::min(std::abs(q.center_err), q.half_width) * (q.center_err < 0 ? -1 : 1);
                     double* W = res[j].w; W[0] += 1; W[1] += he; W[2] += he * he; W[3] += lat; W[4] += lat * lat;
                     W[5] += 0.5 * (bot.last_eff_v_l + bot.last_eff_v_r);
                 } }
            prev_turn = turn;
        }
        Res& r = res[j];
        r.w[6] = bot.n_nav; r.w[7] = bot.n_sat_cmd; r.w[8] = bot.n_sat_pwm;
        r.centre_mm = n ? 1000.0 * csum / n : 0; r.jerk = n ? jsum / n : 0; r.head_deg = n ? hsum / n : 0;
        r.time = (s + 1) * SIMULATION_DT;
        r.x = bot.pos.x; r.y = bot.pos.y; r.th = bot.theta * 180.0f / PI_F;
        if (!bot.alive) { r.crash = true; r.cause = Cause(bot, cfg, t, active, r.time); }
        else if (bot.finished) r.finish = true;
    }

    for (int ti = 0; ti < (int)tracks.size(); ++ti)
        for (int mi = 0; mi < (int)mults.size(); ++mi) {
            if (!allowed(ti, mi)) continue;
            int c = 0, f = 0; double tt = 0, cm = 0, jk = 0, hd = 0; std::map<std::string, int> causes;
            for (size_t j = 0; j < jobs.size(); ++j) {
                if (jobs[j].t != ti || jobs[j].m != mi) continue;
                if (res[j].crash) { ++c; causes[res[j].cause]++; }
                if (res[j].finish) { ++f; tt += res[j].time; }
                cm += res[j].centre_mm / trials; jk += res[j].jerk / trials; hd += res[j].head_deg / trials;
            }
            std::printf("R,%s,%g,%d,%d,%d,%.2f,%.2f,%.4f,%.3f\n", tracks[ti].name.c_str(), mults[mi], trials, c, f, f ? tt / f : 0.0, cm, jk, hd);
            double W[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
            for (size_t j = 0; j < jobs.size(); ++j)
                if (jobs[j].t == ti && jobs[j].m == mi)
                    for (int q = 0; q < 9; ++q) if (q >= 6 || res[j].finish) W[q] += res[j].w[q];  // wobble/speed: finished runs
            std::printf("W,%s,%g,%.0f,%.6g,%.6g,%.6g,%.6g,%.6g,%.0f,%.0f,%.0f\n", tracks[ti].name.c_str(), mults[mi], W[0], W[1], W[2], W[3],
                        W[4], W[5], W[6], W[7], W[8]);
            if (crashlog)
                for (size_t j = 0; j < jobs.size(); ++j)
                    if (jobs[j].t == ti && jobs[j].m == mi && res[j].crash)
                        std::printf("X,%s,%g,%d,%.3f,%.4f,%.4f,%.1f,%s\n", tracks[ti].name.c_str(), mults[mi], jobs[j].trial, res[j].time,
                                    res[j].x, res[j].y, res[j].th, res[j].cause);
            if (breakdown) for (auto& kv : causes) std::printf("C,%s,%g,%s,%d\n", tracks[ti].name.c_str(), mults[mi], kv.first.c_str(), kv.second);
        }
    return 0;
}
