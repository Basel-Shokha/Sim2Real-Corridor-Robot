// straightrun.cpp - straight-corridor benchmark (docs/results/straight/): one CSV line PER RUN with the
// centring / wobble / speed / settle metrics. Episode setup, seeds, noise scaling, spawn and crash causes are copied
// from tools/tune/evalrun.cpp (the main benchmark), so a run here is the same run evalrun would make.
// Built per controller folder and run inside a work directory (tools/straight/straight_bench.py).
//
//   straightrun --tracks a,b,c --trials N --mults 0,1,2 --model FILE --seed0 S [--dump TRACK,MULT,TRIAL]
//
// Output:  P,<track>,<mult>,<trial>,<crash 0/1>,<finish 0/1>,<cause>,<time s>,<nav ticks>,<sum |lat| mm>,<sum lat^2>,
//            <sum he^2 (deg^2)>,<progress m>,<settle s or -1>,<sum |he| (deg)>   (v2: last column, mean |heading error|)
//   lat = signed distance of the axle from the nominal centre line (track 'center' lines), he = heading minus the
//   corridor direction; both over every NAVIGATING tick of the run (start transient included).
//   progress = distance along the centre line from the start pose to the last pose.
//   settle = first time from which |lat| stays <= 10 mm for 1.0 s without a break (-1: never in this run).
//   --dump: also  X,<t>,<x>,<y>,<lat mm>,<heading rad>  for every tick of that one run, and  Y,<x1>,<y1>,<x2>,<y2>  for
//           every wall of that run AS PERTURBED (the 1x / 2x wall jitter): the trajectory plot.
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
    std::string set, model, mults_s = "1", dump;
    int trials = 10; long seed0 = 0;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--tracks" && i + 1 < argc) set = argv[++i];
        else if (a == "--trials" && i + 1 < argc) trials = std::atoi(argv[++i]);
        else if (a == "--mults" && i + 1 < argc) mults_s = argv[++i];
        else if (a == "--model" && i + 1 < argc) model = argv[++i];
        else if (a == "--seed0" && i + 1 < argc) seed0 = std::atol(argv[++i]);
        else if (a == "--dump" && i + 1 < argc) dump = argv[++i];
    }
    SimConfig base = LoadConfig("sim_config.txt");
    std::vector<std::string> names = SplitTrackList(set);
    std::vector<LoadedTrack> tracks = LoadTrackSet(names);
    std::vector<float> mults;
    for (auto& m : SplitTrackList(mults_s)) mults.push_back(std::stof(m));
    std::string d_track; float d_mult = -1; int d_trial = -1;
    if (!dump.empty()) {
        size_t a = dump.find(','), b = dump.rfind(',');
        d_track = dump.substr(0, a); d_mult = std::stof(dump.substr(a + 1, b - a - 1)); d_trial = std::atoi(dump.substr(b + 1).c_str());
    }
    BrainT brain(base);
    if (!model.empty() && !brain.Load(model)) { std::fprintf(stderr, "cannot load %s\n", model.c_str()); return 2; }

    struct Job { int t, m, trial; };
    struct Res { bool crash = false, finish = false; float time = 0; const char* cause = ""; long n = 0;
                 double sabs = 0, s2 = 0, h2 = 0, prog = 0, settle = -1, habs = 0; std::string traj; };
    std::vector<Job> jobs;
    for (int ti = 0; ti < (int)tracks.size(); ++ti)
        for (int mi = 0; mi < (int)mults.size(); ++mi)
            for (int k = 0; k < trials; ++k) jobs.push_back({ti, mi, k});
    std::vector<Res> res(jobs.size());

#pragma omp parallel for schedule(dynamic, 1)
    for (int j = 0; j < (int)jobs.size(); ++j) {
        const Job& jb = jobs[j];
        const LoadedTrack& t = tracks[jb.t];
        SimConfig cfg = Scaled(base, mults[jb.m]);
        const long tk = seed0 * 100003L + jb.trial;
        std::mt19937 rng((unsigned)(2000 + tk));
        auto active = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
        Robot bot;
        bot.brain = brain;
        Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading);
        float sh = t.spawn_heading;
        if (jb.trial > 0 || seed0 > 0) { std::mt19937 srng((unsigned)(777 + tk * 31 + jb.t)); RandomSpawn(t, cfg, active, srng, sp, sh); }
        bot.Reset(sp, sh, cfg.tof_max_range_m);
        bot.SampleHardwareBias(cfg, rng);
        const bool dumping = !dump.empty() && t.name == d_track && std::abs(mults[jb.m] - d_mult) < 1e-4f && jb.trial == d_trial;
        const Wall* fin = t.finish.has_finish ? &t.finish.segment : nullptr;
        Res& r = res[j];
        const float s_start = t.guide.At(bot.pos, bot.theta).s;
        float s_last = s_start;
        int steps = cfg.MaxSteps(), s = 0;
        double in_since = -1;  // start of the current run of ticks within 10 mm
        char buf[160];
        if (dumping) for (const Wall& w : active) { std::snprintf(buf, sizeof buf, "Y,%.4f,%.4f,%.4f,%.4f\n", w.p1.x, w.p1.y, w.p2.x, w.p2.y); r.traj += buf; }
        for (; s < steps; ++s) {
            bot.Step(active, cfg, rng, fin);
            const double tnow = (s + 1) * SIMULATION_DT;
            StraightGuide::Query q = t.guide.At(bot.pos, bot.theta);
            if (q.ok) s_last = q.s;
            if (q.ok && bot.state == RobotState::NAVIGATING) {
                double lat = 1000.0 * std::min(std::abs(q.center_err), q.half_width), he = q.heading_err * 180.0 / PI_F;
                r.n++; r.sabs += lat; r.s2 += lat * lat; r.h2 += he * he; r.habs += std::abs(he);
                if (lat <= 10.0) { if (in_since < 0) in_since = tnow; if (r.settle < 0 && tnow - in_since >= 1.0 - 1e-6) r.settle = in_since; }
                else in_since = -1;
            } else in_since = -1;
            if (dumping) { std::snprintf(buf, sizeof buf, "X,%.3f,%.4f,%.4f,%.2f,%.4f\n", tnow, bot.pos.x, bot.pos.y, q.ok ? 1000.0 * q.center_err : 0.0, bot.theta); r.traj += buf; }
            if (!bot.alive || bot.finished) break;
        }
        r.prog = s_last - s_start;
        r.time = (s + 1) * SIMULATION_DT;
        if (!bot.alive) { r.crash = true; r.cause = Cause(bot, cfg, t, active, r.time); }
        else if (bot.finished) r.finish = true;
    }
    for (size_t j = 0; j < jobs.size(); ++j) {
        const Res& r = res[j];
        std::printf("P,%s,%g,%d,%d,%d,%s,%.3f,%ld,%.6g,%.6g,%.6g,%.4f,%.3f,%.6g\n", tracks[jobs[j].t].name.c_str(), mults[jobs[j].m],
                    jobs[j].trial, (int)r.crash, (int)r.finish, r.crash ? r.cause : "-", r.time, r.n, r.sabs, r.s2, r.h2, r.prog, r.settle, r.habs);
        if (!r.traj.empty()) std::fputs(r.traj.c_str(), stdout);
    }
    return 0;
}
