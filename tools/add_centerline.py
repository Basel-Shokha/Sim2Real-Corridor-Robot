#!/usr/bin/env python3
"""add_centerline.py - add a nominal centreline ("center x y half_width" lines) to hand-built tracks.

    python tools/add_centerline.py                 # every track in tracks/ that has none
    python tools/add_centerline.py tight_broken    # one track (re-computes it)

The simulator uses the centreline for the reward (progress, parallel, CENTRED), the random start pose and the
centring score of model selection. Without it a curved track falls back to "one straight axis", which is wrong.

How: start at the spawn, facing the spawn direction rotated to the local wall direction. Every 5 cm cast rays
sideways (perpendicular to the current direction) to the left and right walls; the centre is their midpoint and the
half width half their distance. The direction follows the nearest wall segments (their mean direction), so it turns
with curves. A side with no wall (a gap) keeps the last known half width on that side. Stops at the finish line, a
cap, a closed loop or 200 m.
"""
import math
import os
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
STEP = 0.05


def load(path):
    walls, spawn, finish = [], None, None
    for ln in open(path):
        t = ln.split()
        if not t:
            continue
        if t[0] == "wall":
            walls.append(tuple(map(float, t[1:5])))
        elif t[0] == "spawn":
            spawn = tuple(map(float, t[1:4]))
        elif t[0] == "finish":
            finish = tuple(map(float, t[1:5]))
    return walls, spawn, finish


def ray(px, py, dx, dy, walls, maxd=0.6):
    best, seg = maxd, None
    for w in walls:
        x1, y1, x2, y2 = w
        ex, ey = x2 - x1, y2 - y1
        den = dx * ey - dy * ex
        if abs(den) < 1e-12:
            continue
        t = ((x1 - px) * ey - (y1 - py) * ex) / den
        u = ((x1 - px) * dy - (y1 - py) * dx) / den
        if 0 < t < best and 0 <= u <= 1:
            best, seg = t, w
    return best, seg


def seg_dir(w, hx, hy):
    dx, dy = w[2] - w[0], w[3] - w[1]
    L = math.hypot(dx, dy) or 1
    dx, dy = dx / L, dy / L
    return (dx, dy) if dx * hx + dy * hy >= 0 else (-dx, -dy)


def crosses(a, b, s):
    def o(p, q, r):
        return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
    p1, p2, p3, p4 = a, b, (s[0], s[1]), (s[2], s[3])
    return o(p1, p2, p3) * o(p1, p2, p4) < 0 and o(p3, p4, p1) * o(p3, p4, p2) < 0


def centreline(walls, spawn, finish):
    x, y = spawn[0], spawn[1]
    h = math.radians(spawn[2])
    hx, hy = math.cos(h), math.sin(h)
    # align the start direction with a nearby wall: the one whose direction is closest to the spawn heading (the
    # spawn may be rotated on purpose; the nearest wall may be the back cap)
    best = None
    for k in range(0, 360, 10):
        a = math.radians(k)
        d, w = ray(x, y, math.cos(a), math.sin(a), walls, 0.4)
        if w:
            dx, dy = seg_dir(w, hx, hy)
            al = dx * hx + dy * hy
            if best is None or al > best[0]:
                best = (al, (dx, dy))
    if best:
        hx, hy = best[1]
    hl = hr = None
    pts = []
    # back up to the start of the corridor (a cap, the end of the side walls, or 0.5 m), so the centreline covers
    # the spawn region; never past the last point that still has a wall on BOTH sides (open-ended tracks)
    for _ in range(10):
        nx, ny = x - hx * STEP, y - hy * STEP
        d, _ = ray(x, y, -hx, -hy, walls, STEP * 1.5)
        if d < STEP * 1.5:
            break
        _, wl = ray(nx, ny, -hy, hx, walls)
        _, wr = ray(nx, ny, hy, -hx, walls)
        if not (wl and wr):
            break
        x, y = nx, ny
    for i in range(4000):
        lx, ly = -hy, hx
        dl, wl = ray(x, y, lx, ly, walls)
        dr, wr = ray(x, y, -lx, -ly, walls)
        if wl: hl = dl
        if wr: hr = dr
        if hl is None or hr is None:
            hl = hl if hl is not None else (hr or 0.11)
            hr = hr if hr is not None else hl
        off = 0.5 * ((hl if wl else hl) - (hr if wr else hr))
        cx, cy = x + lx * off, y + ly * off
        hw = 0.5 * ((dl if wl else hl) + (dr if wr else hr))
        pts.append((cx, cy, hw))
        # direction from the wall segments beside us (mean), then step
        dirs = [seg_dir(w, hx, hy) for w in (wl, wr) if w]
        if dirs:
            mx, my = sum(d[0] for d in dirs), sum(d[1] for d in dirs)
            L = math.hypot(mx, my) or 1
            hx, hy = 0.5 * hx + 0.5 * mx / L, 0.5 * hy + 0.5 * my / L
            L = math.hypot(hx, hy); hx, hy = hx / L, hy / L
        nx, ny = cx + hx * STEP, cy + hy * STEP
        if finish and crosses((cx, cy), (nx, ny), finish):
            pts.append((nx, ny, hw))
            break
        dfront, _ = ray(cx, cy, hx, hy, walls, STEP * 1.2)
        if dfront < STEP * 1.2:  # end cap
            break
        if i > 40 and math.dist((nx, ny), pts[0][:2]) < STEP * 1.5:  # closed loop
            pts.append(pts[0])
            break
        x, y = nx, ny
    return pts


def process(name, force=False):
    path = os.path.join(ROOT, "tracks", name + ".track")
    lines = open(path).read().splitlines()
    if any(l.startswith("center ") for l in lines) and not force:
        print(f"{name}: has a centreline, skipped")
        return
    walls, spawn, finish = load(path)
    pts = centreline(walls, spawn, finish)
    L = sum(math.dist(pts[i][:2], pts[i + 1][:2]) for i in range(len(pts) - 1))
    lines = [l for l in lines if not l.startswith("center ") and not l.startswith("# centreline")]
    lines.append("# centreline (tools/add_centerline.py): reward, random start pose, centring score")
    lines += [f"center {x:.4f} {y:.4f} {h:.4f}" for x, y, h in pts]
    open(path, "w").write("\n".join(lines) + "\n")
    hws = [p[2] for p in pts]
    print(f"{name}: {len(pts)} points, {L:.2f} m, width {2 * min(hws) * 100:.1f}-{2 * max(hws) * 100:.1f} cm")


def main():
    names = sys.argv[1:] or [f[:-6] for f in sorted(os.listdir(os.path.join(ROOT, "tracks"))) if f.endswith(".track")]
    for n in names:
        process(n, force=bool(sys.argv[1:]))


if __name__ == "__main__":
    main()
