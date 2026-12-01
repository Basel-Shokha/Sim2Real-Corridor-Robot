// clearance.cpp - per track: clearance of the real outline at the spawn and over a full spin in place there, and
// the narrowest free width (guide). Build in a sim folder: g++ -std=c++17 -O2 -I. ../tools/tune/clearance.cpp
// Clearance of the real outline at each spawn, and over a full spin in place at the spawn (unperturbed walls),
// plus the narrowest section of each track (free width along the axis, from the guide).
#include "Robot.hpp"
#include "Track.hpp"
#include <cstdio>
static float SegSeg(Vec2 a, Vec2 b, Vec2 c, Vec2 d) {
    if (Robot::SegmentsIntersect(a, b, c, d)) return 0;
    auto pd = [](Vec2 p, Vec2 a, Vec2 b) { float vx=b.x-a.x, vy=b.y-a.y, L=vx*vx+vy*vy; float t=L>0?std::clamp(((p.x-a.x)*vx+(p.y-a.y)*vy)/L,0.f,1.f):0; return std::hypot(a.x+t*vx-p.x,a.y+t*vy-p.y); };
    return std::min({pd(a,c,d), pd(b,c,d), pd(c,a,b), pd(d,a,b)});
}
static float Clear(const Robot& r, const SimConfig& cfg, const std::vector<Wall>& walls) {
    Vec2 p[3][4]; r.ChassisCorners(cfg, p[0]); r.WheelCorners(cfg, 0, p[1]); r.WheelCorners(cfg, 1, p[2]);
    float m = 1e9;
    for (auto& w : walls) for (auto& c : p) for (int i = 0; i < 4; ++i) m = std::min(m, SegSeg(c[i], c[(i+1)%4], w.p1, w.p2));
    return m;
}
int main(int argc, char** argv) {
    SimConfig cfg = LoadConfig("sim_config.txt");
    std::vector<std::string> names = cfg.train_tracks;
    names.insert(names.end(), cfg.heldout_tracks.begin(), cfg.heldout_tracks.end());
    for (int i = 1; i < argc; ++i) names.push_back(argv[i]);
    std::printf("%-26s %8s %8s %10s %9s\n", "track", "spawn_cm", "spin_cm", "heading", "min_w_cm");
    for (auto& t : LoadTrackSet(names)) {
        Robot b; b.Reset(Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading), t.spawn_heading, 4);
        float c0 = Clear(b, cfg, t.walls), cs = 1e9;
        for (int a = 0; a < 360; a += 2) { b.theta = t.spawn_heading + a * PI_F / 180; cs = std::min(cs, Clear(b, cfg, t.walls)); }
        float wmin = 1e9; Vec2 u{std::cos(t.guide.axis_angle), std::sin(t.guide.axis_angle)};
        for (float s = 0.3f; s < 30; s += 0.05f) {
            StraightGuide::Query q = t.guide.At({t.spawn.x + u.x * s, t.spawn.y + u.y * s}, t.guide.axis_angle);
            if (q.ok && q.half_width > 0.05f) wmin = std::min(wmin, 2 * q.half_width);
        }
        std::printf("%-26s %8.1f %8.1f %10.0f %9.1f\n", t.name.c_str(), c0 * 100, cs * 100,
                    StraightGuide::WrapPi(t.spawn_heading - t.guide.axis_angle) * 57.3f, wmin * 100);
    }
}
