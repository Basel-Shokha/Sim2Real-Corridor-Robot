// hough_equiv.cpp - the firmware's Hough wall finder (robot_fw_run25_nnmap/controllers.h, MODE LFH) must find the same
// walls as the simulator's (LineFitHough/LineFitController.hpp HoughWalls) on the same points.
// Build + run from the repo root:
//   g++ -std=c++17 -O2 -ILineFitHough -Ifirmware/robot_fw_run25_nnmap -Itools/fwcheck/stubs tools/equiv/hough_equiv.cpp -o /tmp/hough_equiv && /tmp/hough_equiv
// Random corridors (two noisy walls, a gap with a back wall, stray points), random robot pose, full and windowed search.
#include "Raycast.hpp"  // PI_F
#include "LineFitController.hpp"
#include "controllers.h"
#include <cstdio>
#include <random>

int main() {
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> U(0.0f, 1.0f);
    std::normal_distribution<float> N(0.0f, 1.0f);
    LineFitBrain sim;
    static fw::LineFitCtrl fwl;  // static: ~40 KB of scratch buffers
    int cases = 0, bad = 0, both = 0;
    double worst = 0;
    for (int it = 0; it < 4000; ++it) {
        const float band = 0.005f + 0.03f * U(rng), search = 10.0f + 60.0f * U(rng);
        sim.hough_band_m = band; sim.hough_search_deg = search;
        fwl.hough_band_m = band; fwl.hough_search_deg = search;
        sim.outlier_m = fwl.outlier_m = 0.03f;
        sim.min_fit_spread_m = fwl.min_fit_spread_m = 0.12f;
        sim.max_fit_rms_m = fwl.max_fit_rms_m = 0.02f;
        const float ox = -0.5f + U(rng), oy = -0.5f + U(rng), ang = 6.2832f * U(rng), half = 0.08f + 0.06f * U(rng);
        sim.ox = fwl.ox = ox; sim.oy = fwl.oy = oy;
        std::vector<LineFitBrain::Pt> pts;
        const float c = std::cos(ang), s = std::sin(ang);
        int n = 20 + (int)(U(rng) * 300);
        for (int i = 0; i < n; ++i) {
            float along = -0.4f + 0.8f * U(rng), lat;
            float r = U(rng);
            if (r < 0.45f) lat = half;
            else if (r < 0.9f) lat = -half;
            else if (r < 0.95f) { lat = half + 0.15f; }  // back wall of a gap
            else { lat = -0.5f + U(rng); along = -0.5f + U(rng); }  // stray
            lat += 0.004f * N(rng);
            float x = ox + c * along - s * lat, y = oy + s * along + c * lat;
            pts.push_back({x, y, i, 0.0f});
            fwl.s_pts[i] = {x, y, i, 0.0f};
        }
        for (int full = 0; full < 2; ++full) {
            float guess = ang + 0.3f * N(rng);
            Line2 A, B; fw::Line2 FA, FB;
            bool rs = sim.HoughWalls(pts, guess, full, A, B);
            bool rf = fwl.HoughWalls(n, guess, full, FA, FB);
            ++cases; if (A.ok && B.ok) ++both;
            auto d = [](const Line2& a, const fw::Line2& b) {
                if (a.ok != b.ok) return 1e9;
                if (!a.ok) return 0.0;
                return (double)std::max({std::fabs(a.cx - b.cx), std::fabs(a.cy - b.cy), std::fabs(a.dx - b.dx), std::fabs(a.dy - b.dy)});
            };
            double e = (rs != rf) ? 1e9 : std::max(d(A, FA), d(B, FB));
            worst = std::max(worst, e < 1e8 ? e : 0.0);
            if (e > 1e-4) { if (bad < 5) std::printf("case %d full %d: sim %d/%d fw %d/%d diff %g\n", it, full, A.ok, B.ok, FA.ok, FB.ok, e); ++bad; }
        }
    }
    std::printf("%d cases (%d with both walls found), %d differ (largest float difference among matches %.2g) -> %s\n", cases, both, bad, worst, bad ? "DIFFERENT" : "IDENTICAL");
    return bad ? 1 : 0;
}
