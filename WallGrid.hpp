#pragma once
#include "Types.hpp"
#include <vector>
#include <cmath>
#include <algorithm>
#include <limits>

// Uniform-grid index over a FIXED set of walls, so a ray or the chassis only tests the walls near
// it instead of every wall on the track. It is a pure acceleration structure: every query returns
// bit-for-bit what the brute-force loop over all walls returns. Three things guarantee that:
//
//   - each wall is tested with the same per-wall arithmetic (RayWallT / Robot::SegmentsIntersect);
//   - ties between walls at the same distance go to the lower wall index, which is what the
//     original index-ordered loop with a strict '<' produced;
//   - walls are registered in every cell their bounding box touches, padded by PAD, and a ray only
//     stops early once its best hit is PAD closer than the boundary of the region already
//     searched, so float rounding at cell edges can never hide a wall.
//
// Build one per perturbed wall set (walls are fixed for a whole episode) and keep the vector alive
// while the grid is in use: the grid stores a pointer to it. Brute() wraps a wall set without
// building anything and makes every query fall back to the full loop.
struct WallGrid {
    static constexpr float PAD = 1e-3f;          // m; far above float rounding at track scale
    static constexpr float DEFAULT_CELL = 0.25f; // m; about one corridor width
    static constexpr int MAX_CELLS = 1 << 20;    // cap memory on huge tracks by growing the cell

    const std::vector<Wall>* walls = nullptr;
    bool brute = true;
    float min_x = 0.0f, min_y = 0.0f, max_x = 0.0f, max_y = 0.0f;
    float cell = DEFAULT_CELL, inv_cell = 1.0f / DEFAULT_CELL;
    int nx = 0, ny = 0;
    std::vector<int> cell_start;  // CSR layout: walls of cell c are cell_walls[cell_start[c] .. cell_start[c+1])
    std::vector<int> cell_walls;

    static WallGrid Brute(const std::vector<Wall>& w) {
        WallGrid g;
        g.walls = &w;
        g.brute = true;
        return g;
    }

    WallGrid() = default;

    explicit WallGrid(const std::vector<Wall>& w, float cell_size = DEFAULT_CELL) : walls(&w) {
        if (w.empty()) { brute = true; return; }
        min_x = min_y = std::numeric_limits<float>::max();
        max_x = max_y = std::numeric_limits<float>::lowest();
        for (const auto& s : w) {
            min_x = std::min({min_x, s.p1.x, s.p2.x});
            min_y = std::min({min_y, s.p1.y, s.p2.y});
            max_x = std::max({max_x, s.p1.x, s.p2.x});
            max_y = std::max({max_y, s.p1.y, s.p2.y});
        }
        if (!std::isfinite(min_x) || !std::isfinite(min_y) || !std::isfinite(max_x) || !std::isfinite(max_y)) {
            brute = true;
            return;
        }
        min_x -= 2.0f * PAD; min_y -= 2.0f * PAD;
        max_x += 2.0f * PAD; max_y += 2.0f * PAD;

        cell = cell_size;
        for (;;) {
            nx = (int)std::ceil((max_x - min_x) / cell) + 1;
            ny = (int)std::ceil((max_y - min_y) / cell) + 1;
            if ((long long)nx * (long long)ny <= MAX_CELLS) break;
            cell *= 2.0f;
        }
        inv_cell = 1.0f / cell;

        const int n_cells = nx * ny;
        cell_start.assign(n_cells + 1, 0);
        // Two passes (count, then fill) so the whole index is two flat arrays.
        for (int pass = 0; pass < 2; ++pass) {
            std::vector<int> fill;
            if (pass == 1) {
                for (int c = 0; c < n_cells; ++c) cell_start[c + 1] += cell_start[c];
                cell_walls.resize(cell_start[n_cells]);
                fill.assign(cell_start.begin(), cell_start.end() - 1);
            }
            for (int i = 0; i < (int)w.size(); ++i) {
                int x0, y0, x1, y1;
                CellRange(std::min(w[i].p1.x, w[i].p2.x) - PAD, std::min(w[i].p1.y, w[i].p2.y) - PAD,
                          std::max(w[i].p1.x, w[i].p2.x) + PAD, std::max(w[i].p1.y, w[i].p2.y) + PAD,
                          x0, y0, x1, y1);
                for (int cy = y0; cy <= y1; ++cy) {
                    for (int cx = x0; cx <= x1; ++cx) {
                        int c = cy * nx + cx;
                        if (pass == 0) ++cell_start[c + 1];
                        else cell_walls[fill[c]++] = i;
                    }
                }
            }
        }
        brute = false;
    }

    int CellX(float x) const { return std::clamp((int)std::floor((x - min_x) * inv_cell), 0, nx - 1); }
    int CellY(float y) const { return std::clamp((int)std::floor((y - min_y) * inv_cell), 0, ny - 1); }

    void CellRange(float x0f, float y0f, float x1f, float y1f, int& x0, int& y0, int& x1, int& y1) const {
        x0 = CellX(x0f); y0 = CellY(y0f);
        x1 = CellX(x1f); y1 = CellY(y1f);
    }

    bool Contains(Vec2 p) const {
        return p.x >= min_x && p.x <= max_x && p.y >= min_y && p.y <= max_y;
    }

    // Visits every wall index that could intersect the axis-aligned box. Indices may repeat (a
    // wall sits in several cells) and come in no particular order; f returns true to stop early.
    // With a brute grid it visits every wall once, in index order.
    template <class F>
    bool AnyInBox(float x0f, float y0f, float x1f, float y1f, F&& f) const {
        if (brute) {
            for (int i = 0; i < (int)walls->size(); ++i) if (f(i)) return true;
            return false;
        }
        // Walls all lie inside the grid bounds, so a box entirely outside meets none.
        if (x1f < min_x || y1f < min_y || x0f > max_x || y0f > max_y) return false;
        int x0, y0, x1, y1;
        CellRange(x0f - PAD, y0f - PAD, x1f + PAD, y1f + PAD, x0, y0, x1, y1);
        for (int cy = y0; cy <= y1; ++cy) {
            for (int cx = x0; cx <= x1; ++cx) {
                int c = cy * nx + cx;
                for (int k = cell_start[c]; k < cell_start[c + 1]; ++k) {
                    if (f(cell_walls[k])) return true;
                }
            }
        }
        return false;
    }
};
