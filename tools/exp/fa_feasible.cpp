// fa_feasible.cpp - is a wall-jittered section track still PASSABLE? (docs/results/failure_analysis)
//
// For every evaluation trial (seed S, trial k: rng 2000 + S*100003 + k, the first draw = PerturbTrack, exactly as
// tools/tune/evalrun does) this rebuilds the jittered walls and checks every centreline station (every 1 cm) for a
// body pose that touches no wall: axle offset -40..40 mm from the nominal centreline (2 mm steps), heading -12..12 deg
// from the tangent (1 deg steps), chassis + wheels as in evalrun. If some station has no free pose the instance is
// IMPASSABLE for any controller (a necessary condition, not sufficient: the poses must also join up). Prints
// F,<track>,<seed>,<trial>,<passable 0/1>,<s of the tightest station m>
// Build in PID/: g++ -std=c++17 -O2 -fopenmp -I. ../tools/exp/fa_feasible.cpp -o fa_feasible
#include "Robot.hpp"
#include "Track.hpp"
#include <cstdio>
#include <omp.h>

static bool Hits(const Robot& b, const SimConfig& cfg, const std::vector<Wall>& walls) {
    Vec2 parts[3][4];
    b.ChassisCorners(cfg, parts[0]); b.WheelCorners(cfg, 0, parts[1]); b.WheelCorners(cfg, 1, parts[2]);
    for (const auto& w : walls)
        for (auto& c : parts) if (Robot::ChassisTouchesSegment(c, w)) return true;
    return false;
}

int main(int argc, char** argv) {
    if (argc < 4) { std::fprintf(stderr, "fa_feasible TRACKS SEEDS TRIALS [mult]\n"); return 2; }
    SimConfig cfg = LoadConfig("sim_config.txt");
    float M = argc > 4 ? std::atof(argv[4]) : 1.0f;
    std::vector<std::string> names = SplitTrackList(argv[1]);
    int seeds = std::atoi(argv[2]), trials = std::atoi(argv[3]);
    for (auto& name : names) {
        LoadedTrack t = LoadNamedTrack(name);
        const auto& P = t.guide.cpts;
        // stations every 1 cm along the centreline, from the spawn to the finish (skip the first/last 0.3 m)
        std::vector<std::pair<Vec2, float>> st;
        std::vector<float> ss;
        float s = 0;
        for (size_t i = 0; i + 1 < P.size(); ++i) {
            Vec2 d = P[i + 1] - P[i];
            float L = std::hypot(d.x, d.y), th = std::atan2(d.y, d.x);
            for (float u = 0; u < L; u += 0.01f) {
                st.push_back({P[i] + d * (u / L), th}); ss.push_back(s + u);
            }
            s += L;
        }
        std::vector<int> res(seeds * trials);
        std::vector<float> where(seeds * trials, -1);
#pragma omp parallel for schedule(dynamic, 1)
        for (int j = 0; j < seeds * trials; ++j) {
            long tk = (long)(j / trials) * 100003L + (j % trials);
            std::mt19937 rng((unsigned)(2000 + tk));
            auto walls = PerturbTrack(t.walls, cfg.wall_noise_std_m * M, rng);
            int ok = 1;
            for (size_t i = 0; i < st.size() && ok; ++i) {
                if (ss[i] < 0.3f || ss[i] > s - 0.3f) continue;
                bool any = false;
                Vec2 n{-std::sin(st[i].second), std::cos(st[i].second)};
                for (int dh = 0; dh <= 24 && !any; ++dh) {
                    float h = st[i].second + ((dh % 2 ? 1 : -1) * (dh / 2 + dh % 2)) * PI_F / 180.0f;  // 0, +1, -1, +2, ...
                    for (int o = -20; o <= 20 && !any; ++o) {
                        Robot b; b.pos = st[i].first + n * (0.002f * o); b.theta = h;
                        any = !Hits(b, cfg, walls);
                    }
                }
                if (!any) { ok = 0; where[j] = ss[i]; }
            }
            res[j] = ok;
        }
        for (int j = 0; j < seeds * trials; ++j)
            std::printf("F,%s,%d,%d,%d,%.2f\n", name.c_str(), j / trials, j % trials, res[j], where[j]);
        std::fflush(stdout);
    }
    return 0;
}
