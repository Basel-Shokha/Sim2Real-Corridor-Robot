// tilt.cpp - how far LineFit's fitted wall lines are tilted from the true walls (LineFit folder build).
//
// Each tick, every fitted line (odometry frame) is rotated into the world frame with the robot's TRUE current
// heading (offset = true heading - odometry heading), so odometry drift accumulated before the window does not
// count; only what bends the line inside the window does (fit lag, heading error inside the window, reading
// age, sensor geometry). It is compared with the true track direction (StraightGuide tangent).
//   tilt --track NAME --trials N [--model FILE]
// Prints: mean signed tilt, mean |tilt|, correlation(tilt, true heading error), correlation(left, right tilt).
#include "Robot.hpp"
#include "Track.hpp"
#include "Spawn.hpp"
#include <cstdio>
#include <string>
#include <vector>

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
    for (int k = first; k < first + trials; ++k) {
        std::mt19937 rng(2000 + k);
        auto active = PerturbTrack(t.walls, cfg.wall_noise_std_m, rng);
        Robot bot; bot.brain = proto;
        Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading); float sh = t.spawn_heading;
        if (k > 0) { std::mt19937 s(777 + k * 31); RandomSpawn(t, cfg, active, s, sp, sh); }
        bot.Reset(sp, sh, cfg.tof_max_range_m); bot.SampleHardwareBias(cfg, rng);
        const Wall* fin = t.finish.has_finish ? &t.finish.segment : nullptr;
        for (int s = 0; s < cfg.MaxSteps(); ++s) {
            bot.Step(active, cfg, rng, fin);
            if (!bot.alive || bot.finished) break;
            const auto& b = bot.brain;
            if (!b.axis_known || s * SIMULATION_DT < 3.0f) continue;  // skip the start-up
            StraightGuide::Query q = t.guide.At(bot.pos, bot.theta);
            if (!q.ok) continue;
            float off = bot.theta - b.oth;  // odometry frame -> world, at the current heading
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
    return 0;
}
