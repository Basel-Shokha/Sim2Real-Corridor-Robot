"""Generate the five training tracks (freeform format) and verify each one.

Coordinates: metres, x right, y down (screen), heading 0 = +x, heading in degrees.
Each track is built from a centerline polyline with a width per vertex; left/right walls are
mitred offsets of the centerline, closed with a back cap behind the spawn and an end cap after
the finish, so there is exactly one path from spawn to finish.
"""
import math, random, sys
from collections import deque
import numpy as np

# Usage (from the repo root): python tools/gen_tracks.py [out_dir]   (default: tracks)
OUT_DIR = sys.argv[1] if len(sys.argv) > 1 else "tracks"

CHASSIS_HALF_W = 0.04          # 8 cm chassis
ROTATE_RADIUS = math.hypot(0.06, 0.04)  # farthest chassis corner from centre (front 0.6L, half width)
EMERGENCY_STOP = 0.12


# ----------------------------------------------------------------- centerline builders
class Path:
    def __init__(self, x, y, heading_deg, width):
        self.pts = [(x, y)]
        self.w = [width]
        self.h = heading_deg

    def straight(self, length, width=None, step=None):
        """Advance; if width is given it tapers linearly to that width over this run."""
        w0 = self.w[-1]
        w1 = w0 if width is None else width
        n = max(1, int(math.ceil(length / step))) if step else 1
        x, y = self.pts[-1]
        r = math.radians(self.h)
        for i in range(1, n + 1):
            f = i / n
            self.pts.append((x + math.cos(r) * length * f, y + math.sin(r) * length * f))
            self.w.append(w0 + (w1 - w0) * f)
        return self

    def turn(self, deg):
        """Sharp corner: change heading in place (next straight starts from the corner)."""
        self.h += deg
        return self

    def arc(self, deg, radius, step_deg=4.0):
        n = max(1, int(math.ceil(abs(deg) / step_deg)))
        d = deg / n
        chord = 2 * radius * math.sin(math.radians(abs(d)) / 2)
        for _ in range(n):
            self.h += d / 2
            x, y = self.pts[-1]
            r = math.radians(self.h)
            self.pts.append((x + math.cos(r) * chord, y + math.sin(r) * chord))
            self.w.append(self.w[-1])
            self.h += d / 2
        return self


def offset_walls(pts, widths, jitter=0.0, rng=None):
    """Mitred left/right offsets of the centerline; returns (left_pts, right_pts)."""
    left, right = [], []
    n = len(pts)
    for i in range(n):
        if i == 0:
            dx, dy = pts[1][0] - pts[0][0], pts[1][1] - pts[0][1]
            L = math.hypot(dx, dy); nx, ny = -dy / L, dx / L; scale = 1.0
        elif i == n - 1:
            dx, dy = pts[-1][0] - pts[-2][0], pts[-1][1] - pts[-2][1]
            L = math.hypot(dx, dy); nx, ny = -dy / L, dx / L; scale = 1.0
        else:
            ax, ay = pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]
            bx, by = pts[i + 1][0] - pts[i][0], pts[i + 1][1] - pts[i][1]
            la, lb = math.hypot(ax, ay), math.hypot(bx, by)
            n1 = (-ay / la, ax / la); n2 = (-by / lb, bx / lb)
            mx, my = n1[0] + n2[0], n1[1] + n2[1]
            lm = math.hypot(mx, my)
            nx, ny = mx / lm, my / lm
            scale = 1.0 / max(0.2, nx * n2[0] + ny * n2[1])  # miter length factor
        h = widths[i] / 2 * scale
        jl = (rng.gauss(0, jitter), rng.gauss(0, jitter)) if jitter else (0, 0)
        jr = (rng.gauss(0, jitter), rng.gauss(0, jitter)) if jitter else (0, 0)
        left.append((pts[i][0] + nx * h + jl[0], pts[i][1] + ny * h + jl[1]))
        right.append((pts[i][0] - nx * h + jr[0], pts[i][1] - ny * h + jr[1]))
    return left, right


def polyline_walls(p):
    return [(p[i][0], p[i][1], p[i + 1][0], p[i + 1][1]) for i in range(len(p) - 1)]


def build_track(path, spawn_s, finish_back, jitter=0.0, seed=0):
    """spawn_s: distance along centerline for the spawn; finish_back: finish sits this far before the end cap."""
    rng = random.Random(seed)
    pts, widths = path.pts, path.w
    left, right = offset_walls(pts, widths, jitter, rng)
    walls = polyline_walls(left) + polyline_walls(right)
    walls.append((left[0][0], left[0][1], right[0][0], right[0][1]))      # back cap
    walls.append((left[-1][0], left[-1][1], right[-1][0], right[-1][1]))  # end cap

    cum = [0.0]
    for i in range(1, len(pts)):
        cum.append(cum[-1] + math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]))
    total = cum[-1]

    def at(s):
        for i in range(1, len(pts)):
            if cum[i] >= s:
                f = (s - cum[i - 1]) / (cum[i] - cum[i - 1])
                x = pts[i - 1][0] + (pts[i][0] - pts[i - 1][0]) * f
                y = pts[i - 1][1] + (pts[i][1] - pts[i - 1][1]) * f
                hd = math.degrees(math.atan2(pts[i][1] - pts[i - 1][1], pts[i][0] - pts[i - 1][0]))
                w = widths[i - 1] + (widths[i] - widths[i - 1]) * f
                return x, y, hd, w
        return pts[-1][0], pts[-1][1], 0.0, widths[-1]

    sx, sy, sh, _ = at(spawn_s)
    fx, fy, fh, fw = at(total - finish_back)
    r = math.radians(fh)
    nx, ny = -math.sin(r), math.cos(r)
    half = fw / 2 + 0.02  # reach just past the jittered walls
    finish = (fx + nx * half, fy + ny * half, fx - nx * half, fy - ny * half)
    return dict(walls=walls, spawn=(sx, sy, sh), finish=finish, path_len=total - finish_back - spawn_s,
                centerline=pts, left=left, right=right)


# ----------------------------------------------------------------- verification
def seg_intersect(a, b, allow_shared=True):
    (x1, y1, x2, y2), (x3, y3, x4, y4) = a, b
    if allow_shared:
        for p in ((x1, y1), (x2, y2)):
            for q in ((x3, y3), (x4, y4)):
                if abs(p[0] - q[0]) < 1e-6 and abs(p[1] - q[1]) < 1e-6:
                    return False
    rx, ry, sx, sy = x2 - x1, y2 - y1, x4 - x3, y4 - y3
    cr = rx * sy - ry * sx
    if abs(cr) < 1e-12:
        return False
    qx, qy = x3 - x1, y3 - y1
    t = (qx * sy - qy * sx) / cr
    u = (qx * ry - qy * rx) / cr
    return 0 < t < 1 and 0 < u < 1


def wall_crossings(walls):
    bad = 0
    for i in range(len(walls)):
        for j in range(i + 1, len(walls)):
            if seg_intersect(walls[i], walls[j]):
                bad += 1
    return bad


def distance_field(walls, res=0.01, pad=0.3):
    xs = [w[0] for w in walls] + [w[2] for w in walls]
    ys = [w[1] for w in walls] + [w[3] for w in walls]
    x0, y0 = min(xs) - pad, min(ys) - pad
    nx = int((max(xs) + pad - x0) / res) + 1
    ny = int((max(ys) + pad - y0) / res) + 1
    gx = x0 + np.arange(nx) * res
    gy = y0 + np.arange(ny) * res
    X, Y = np.meshgrid(gx, gy)
    D = np.full(X.shape, np.inf)
    for (ax, ay, bx, by) in walls:
        vx, vy = bx - ax, by - ay
        l2 = vx * vx + vy * vy
        t = np.clip(((X - ax) * vx + (Y - ay) * vy) / l2, 0, 1) if l2 > 0 else 0
        d = np.hypot(X - (ax + t * vx), Y - (ay + t * vy))
        np.minimum(D, d, out=D)
    return D, x0, y0, res


def reachable(D, x0, y0, res, start, goal, clearance):
    free = D >= clearance
    si, sj = int(round((start[1] - y0) / res)), int(round((start[0] - x0) / res))
    gi, gj = int(round((goal[1] - y0) / res)), int(round((goal[0] - x0) / res))
    if not free[si, sj]:
        return False, False
    seen = np.zeros_like(free)
    seen[si, sj] = True
    q = deque([(si, sj)])
    H, W = free.shape
    leak = False
    while q:
        i, j = q.popleft()
        if i in (0, H - 1) or j in (0, W - 1):
            leak = True
        for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            a, b = i + di, j + dj
            if 0 <= a < H and 0 <= b < W and free[a, b] and not seen[a, b]:
                seen[a, b] = True
                q.append((a, b))
    return bool(seen[gi, gj]), leak


def bottleneck(D, x0, y0, res, start, goal):
    lo, hi = 0.0, 0.5
    for _ in range(12):
        mid = (lo + hi) / 2
        ok, _ = reachable(D, x0, y0, res, start, goal, mid)
        lo, hi = (mid, hi) if ok else (lo, mid)
    return lo


def ray(walls, x, y, heading_deg, max_r=4.0):
    r = math.radians(heading_deg)
    dx, dy = math.cos(r), math.sin(r)
    best = max_r
    for (ax, ay, bx, by) in walls:
        sx, sy = bx - ax, by - ay
        cr = dx * sy - dy * sx
        if abs(cr) < 1e-12:
            continue
        qx, qy = ax - x, ay - y
        t = (qx * sy - qy * sx) / cr
        u = (qx * dy - qy * dx) / cr
        if t >= 0 and 0 <= u <= 1:
            best = min(best, t)
    return best


def write_track(name, tr, note):
    path = f"{OUT_DIR}/{name}.track"
    with open(path, "w", newline="\n") as f:
        f.write(f"# {note}\n")
        sx, sy, sh = tr["spawn"]
        f.write(f"spawn {sx:.3f} {sy:.3f} {sh:.1f}\n\n")
        for w in tr["walls"]:
            f.write("wall {:.3f} {:.3f} {:.3f} {:.3f}\n".format(*w))
        f.write("\nfinish {:.3f} {:.3f} {:.3f} {:.3f}\n".format(*tr["finish"]))
    return path


def verify(name, tr):
    walls = tr["walls"]
    crossings = wall_crossings(walls)
    D, x0, y0, res = distance_field(walls)
    fx = (tr["finish"][0] + tr["finish"][2]) / 2
    fy = (tr["finish"][1] + tr["finish"][3]) / 2
    start = tr["spawn"][:2]
    ok_drive, leak = reachable(D, x0, y0, res, start, (fx, fy), CHASSIS_HALF_W + 0.01)
    ok_rot, _ = reachable(D, x0, y0, res, start, (fx, fy), ROTATE_RADIUS)
    neck = bottleneck(D, x0, y0, res, start, (fx, fy))
    print(f"{name}: walls={len(walls)} path~{tr['path_len']:.2f} m  wall crossings={crossings}  enclosed={not leak}")
    print(f"    spawn->finish connected at clearance {CHASSIS_HALF_W + 0.01:.3f} m (drive): {ok_drive}; "
          f"at {ROTATE_RADIUS:.3f} m (rotate in place anywhere): {ok_rot}; bottleneck clearance {neck:.3f} m "
          f"(= min corridor width {2 * neck:.3f} m)")
    return crossings == 0 and not leak and ok_drive


def point_seg_dist(px, py, w):
    ax, ay, bx, by = w
    vx, vy = bx - ax, by - ay
    l2 = vx * vx + vy * vy
    t = 0.0 if l2 == 0 else max(0.0, min(1.0, ((px - ax) * vx + (py - ay) * vy) / l2))
    return math.hypot(px - (ax + t * vx), py - (ay + t * vy))


def report_progressive(tr):
    """Width profile per section and pivot clearance (exact wall distance) along the whole route."""
    pts, walls = tr["centerline"], tr["walls"]
    sx, sy, _ = tr["spawn"]
    fx = (tr["finish"][0] + tr["finish"][2]) / 2
    fy = (tr["finish"][1] + tr["finish"][3]) / 2
    samples = []  # (s, x, y, heading)
    cum = 0.0
    for i in range(1, len(pts)):
        ax, ay = pts[i - 1]; bx, by = pts[i]
        L = math.hypot(bx - ax, by - ay); hd = math.degrees(math.atan2(by - ay, bx - ax))
        n = max(1, int(L / 0.02))
        for k in range(n):
            f = k / n
            samples.append((cum + L * f, ax + (bx - ax) * f, ay + (by - ay) * f, hd))
        cum += L
    s_spawn = 0.25
    s_finish = cum - 0.30
    route = [smp for smp in samples if s_spawn <= smp[0] <= s_finish]
    print("    width profile (perpendicular, exact) and pivot clearance (centre-to-nearest-wall) along the route:")
    for label, a, b, nominal in PROG_SECTIONS:
        sec = [smp for smp in route if a <= smp[0] <= b]
        if not sec:
            continue
        widths = [ray(walls, x, y, h + 90) + ray(walls, x, y, h - 90) for _, x, y, h in sec]
        clear = [min(point_seg_dist(x, y, w) for w in walls) for _, x, y, _ in sec]
        worst = min(clear)
        print(f"      {label:18s} s {a:5.2f}-{b:5.2f} m ({b - a:4.2f} m): width {min(widths):.3f}-{max(widths):.3f} m, "
              f"min centre clearance {worst:.3f} m -> pivot fits with up to {worst - ROTATE_RADIUS:+.3f} m off-centre")
    worst_all = min(min(point_seg_dist(x, y, w) for w in walls) for _, x, y, _ in route)
    print(f"      whole route spawn->finish: min centre clearance {worst_all:.3f} m "
          f"({'>=' if worst_all >= ROTATE_RADIUS else '<'} pivot radius {ROTATE_RADIUS:.3f} m)")
    return worst_all >= ROTATE_RADIUS


tracks = {}

# 1. corridor_long: straight, 0.30 m wide
p = Path(-0.25, 0.0, 0.0, 0.30).straight(7.0, step=1.0)
tracks["corridor_long"] = (build_track(p, spawn_s=0.25, finish_back=0.30),
                           "corridor_long: straight corridor, 0.30 m wide, 7 m long")

# 2. corridor_widening: straight-ish, width 0.25 -> 0.60, irregular wall segments
p = Path(-0.25, 0.0, 0.0, 0.25)
seg, total = 0.35, 7.5
n = int(total / seg)
for i in range(n):
    s_mid = (i + 1) * seg
    p.h = 3.0 * math.sin(2 * math.pi * s_mid / 3.0)       # gentle heading wobble (+-3 deg)
    p.straight(seg, width=0.25 + 0.35 * (i + 1) / n)
tracks["corridor_widening"] = (build_track(p, spawn_s=0.25, finish_back=0.30, jitter=0.012, seed=7),
                               "corridor_widening: width grows 0.25 -> 0.60 m, irregular non-parallel walls")

# 3. tight_uniform: 0.16 m throughout, smooth curves
p = (Path(-0.20, 0.0, 0.0, 0.16).straight(1.0, step=0.25)
     .arc(90, 0.6).straight(0.6, step=0.2)
     .arc(-90, 0.6).arc(-60, 0.7).straight(0.5, step=0.25)
     .arc(60, 0.7).arc(90, 0.6).straight(0.4, step=0.2)
     .arc(-45, 0.8).arc(45, 0.8).straight(1.0, step=0.25))
tracks["tight_uniform"] = (build_track(p, spawn_s=0.20, finish_back=0.30),
                           "tight_uniform: uniform 0.16 m corridor with smooth curves (radius 0.6-0.8 m)")

# 3b. tight_progressive: one corridor narrowing 0.32 -> 0.28 -> 0.24 -> 0.20 m in ~2 m sections,
#     0.3 m tapers between sections, gentle curves (radius 0.6-0.8 m) in sections 2, 3 and 4.
#     Section boundaries are recorded as centerline distances for the width-profile report.
PROG_SECTIONS = []  # (label, s_start, s_end, nominal_width)
def _s(path):
    return sum(math.hypot(path.pts[i][0] - path.pts[i - 1][0], path.pts[i][1] - path.pts[i - 1][1])
               for i in range(1, len(path.pts)))
p = Path(-0.25, 0.0, 0.0, 0.32)
a = _s(p); p.straight(2.25, step=0.25); PROG_SECTIONS.append(("section 1 (0.32)", a + 0.25, _s(p), 0.32))
a = _s(p); p.straight(0.3, width=0.28, step=0.1); PROG_SECTIONS.append(("taper 1->2", a, _s(p), None))
a = _s(p); p.straight(0.4, step=0.2).arc(60, 0.7).arc(-60, 0.7).straight(0.14); PROG_SECTIONS.append(("section 2 (0.28)", a, _s(p), 0.28))
a = _s(p); p.straight(0.3, width=0.24, step=0.1); PROG_SECTIONS.append(("taper 2->3", a, _s(p), None))
a = _s(p); p.straight(0.6, step=0.2).arc(-45, 0.8).arc(45, 0.8).straight(0.14); PROG_SECTIONS.append(("section 3 (0.24)", a, _s(p), 0.24))
a = _s(p); p.straight(0.3, width=0.20, step=0.1); PROG_SECTIONS.append(("taper 3->4", a, _s(p), None))
a = _s(p); p.straight(0.3, step=0.15).arc(60, 0.6).arc(-60, 0.6).straight(0.74, step=0.25); PROG_SECTIONS.append(("section 4 (0.20)", a, _s(p), 0.20))
tracks["tight_progressive"] = (build_track(p, spawn_s=0.25, finish_back=0.30),
                               "tight_progressive: one corridor narrowing 0.32 -> 0.28 -> 0.24 -> 0.20 m, 0.3 m tapers, curves r 0.6-0.8 m")

# 4. mixed_turns: sharp corners joining wide (0.50) and tight (0.20) sections
p = (Path(-0.30, 0.0, 0.0, 0.50).straight(1.6, step=0.4)
     .turn(90).straight(0.6).straight(0.3, width=0.20).straight(0.8, step=0.4)
     .turn(-90).straight(1.0, step=0.5).straight(0.3, width=0.50).straight(0.8, step=0.4)
     .turn(-120).straight(0.8).straight(0.3, width=0.20).straight(0.4)
     .turn(90).straight(0.6, step=0.3).straight(0.3, width=0.50).straight(1.0, step=0.5))
tracks["mixed_turns"] = (build_track(p, spawn_s=0.30, finish_back=0.30),
                         "mixed_turns: sharp 90/120 deg corners, sections alternate 0.50 m wide and 0.20 m tight")

# 5. maze_deadends: 0.30 m corridors, 90-degree dead-end corners (scan recovery) + 45-degree zigzags
MAZE_W = 0.30
p = Path(-0.25, 0.0, 0.0, MAZE_W)
dead_end_vertices = []
def dead_end(turn_deg):
    dead_end_vertices.append((len(p.pts) - 1, p.h, turn_deg))
    p.turn(turn_deg)
p.straight(1.25, step=0.4); dead_end(-90)
p.straight(1.0, step=0.5); dead_end(90)
p.straight(0.6, step=0.3)
p.turn(45).straight(0.6).turn(-90).straight(0.6).turn(90).straight(0.6).turn(-45)   # zigzag
p.straight(0.7, step=0.35); dead_end(90)
p.straight(1.2, step=0.4); dead_end(-90)
p.straight(0.6, step=0.3)
p.turn(-45).straight(0.6).turn(90).straight(0.6).turn(-45)                            # zigzag
p.straight(0.9, step=0.3)
tracks["maze_deadends"] = (build_track(p, spawn_s=0.25, finish_back=0.30),
                           "maze_deadends: 0.30 m corridors, four 90 deg dead-end corners (scan recovery), two zigzags")

all_ok = True
for name, (tr, note) in tracks.items():
    all_ok &= verify(name, tr)
    if name == "maze_deadends":
        walls = tr["walls"]
        pts = tr["centerline"]
        for k, (vi, h_in, turn) in enumerate(dead_end_vertices, 1):
            vx, vy = pts[vi]
            r = math.radians(h_in)
            # robot centre where the centre ToF (mounted at the centre) reads EMERGENCY_STOP straight ahead
            ahead_at_vertex = ray(walls, vx, vy, h_in)
            back = EMERGENCY_STOP - ahead_at_vertex
            cx, cy = vx - math.cos(r) * back, vy - math.sin(r) * back
            fwd = ray(walls, cx, cy, h_in)
            side_open = ray(walls, cx, cy, h_in + turn)
            side_closed = ray(walls, cx, cy, h_in - turn)
            print(f"    dead end {k}: ahead of corner {ahead_at_vertex:.3f} m -> scan triggers with centre "
                  f"{abs(back):.3f} m {'past' if back < 0 else 'before'} the corner; at trigger: ahead {fwd:.3f} m, "
                  f"opening side {side_open:.2f} m, closed side {side_closed:.3f} m")
    # True perpendicular width along the centerline (grid-free), skipping 0.25 m around sharp corners/caps
    pts = tr["centerline"]; walls = tr["walls"]; widths = []
    cum = 0.0; total = sum(math.hypot(pts[i][0]-pts[i-1][0], pts[i][1]-pts[i-1][1]) for i in range(1, len(pts)))
    for i in range(1, len(pts)):
        ax, ay = pts[i-1]; bx, by = pts[i]; L = math.hypot(bx-ax, by-ay); hd = math.degrees(math.atan2(by-ay, bx-ax))
        for k in range(1, 4):
            f = k / 4; x, y = ax + (bx-ax)*f, ay + (by-ay)*f; s_here = cum + L*f
            if s_here < 0.3 or s_here > total - 0.3: continue
            near_corner = any(abs(hd - math.degrees(math.atan2(pts[j+1][1]-pts[j][1], pts[j+1][0]-pts[j][0]))) % 360 > 20
                              and math.hypot(x-pts[j][0], y-pts[j][1]) < 0.35 for j in range(max(0,i-4), min(len(pts)-1, i+3)))
            if near_corner: continue
            widths.append(ray(walls, x, y, hd + 90) + ray(walls, x, y, hd - 90))
        cum += L
    print(f"    perpendicular corridor width along centerline: min {min(widths):.3f} m, max {max(widths):.3f} m")
    if name == "tight_progressive":
        report_progressive(tr)
    write_track(name, tr, note)
print("ALL OK" if all_ok else "PROBLEMS FOUND")
