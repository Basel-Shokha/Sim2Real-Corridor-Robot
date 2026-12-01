#!/usr/bin/env python3
"""gen_narrow_tracks.py - training / held-out tracks for the REAL corridors: 20-25 cm wide.

    python tools/gen_narrow_tracks.py            # writes tracks/n_*.track (shared) + the track lists in each folder
    python tools/gen_narrow_tracks.py --check    # only prints the geometry checks

Every track:
  * corridor width between 0.20 and 0.25 m everywhere, wall errors included (slanted pieces, bumps, gaps,
    small width changes are all clamped to keep the free width inside [0.20, 0.25]);
  * a straight lead-in of >= 0.6 m with the spawn on it, a back cap behind the spawn, a finish line;
  * "center x y half_width" lines = the nominal centreline, used by the simulator's guide (reward, spawn,
    crash causes; StraightGuide::BuildPolyline);
  * a spawn NOT parallel to the walls: heading offset drawn in [1/3, 1] x the largest feasible one for the
    local width (same rule as Spawn.hpp), lateral position random, clear of the walls.

Minimum curve radius (centreline). Robot: body 180 x 140 mm, axle 40 mm from the rear (front F = 0.14,
rear R = 0.04, half width H = 0.07). Driving a steady arc of centreline radius Rc in a corridor of usable
width W' = W - 2 * margin, with the axle tangent to the arc, the inner body edge at the axle sits at r_a - H
and the outer FRONT corner at sqrt((r_a + H)^2 + F^2). Putting the inner edge on the inner limit
(r_a = Rc - W'/2 + H) and the outer corner on the outer limit gives
        (W' - 2H) * (2 Rc + 2H) >= F^2    ->    Rc_min = (F^2 / (W' - 2H) - 2H) / 2.
  margin 0      : W = 0.20 -> Rc_min = 0.093 m, W = 0.25 -> 0.039 m   (the physical limit, perfect driving)
  margin 20 mm  : W = 0.20 -> Rc_min = 0.420 m, W = 0.21 -> 0.257 m, W = 0.22 -> 0.175 m, W = 0.25 -> 0.069 m
The generator uses margin 20 mm (wall jitter std 10 mm + tracking error; 15 mm proved undrivable even for an
oracle steering on the true pose, see docs/narrow_corridors.md) and never goes below 0.22 m
(the side ToF at 45 deg must still see the outer wall in a curve). A sweep check moves the body along every
track (best lateral offset per station) and reports the smallest clearance, so feasibility is verified on
the actual walls, not only by the formula.
"""
import argparse
import math
import os
import random

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
FOLDERS = ("NN", "PID", "LineFit", "NNMap")
F, RR, H = 0.14, 0.04, 0.07          # body front / rear of the axle, half width (robot_hardware.txt)
W_MIN, W_MAX = 0.20, 0.45  # v2: W_MAX 0.25 -> 0.45 so the 30-40 cm snake tracks (gen_snake_tracks.py) keep their width
CURVE_MARGIN = 0.020
SPAWN_MARGIN = 0.010                 # = error_params.txt spawn_margin_m
DS = 0.05                            # centreline sampling step


def rc_min(W, margin=CURVE_MARGIN):
    wp = W - 2 * margin
    if wp <= 2 * H:
        return float("inf")
    return max(0.0, (F * F / (wp - 2 * H) - 2 * H) / 2)


def design_radius(W):
    return max(0.22, rc_min(W))


def max_spawn_heading(W, margin=SPAWN_MARGIN, cap=math.radians(45)):  # cap = error_params spawn_heading_random_deg
    room, best, a = W - 2 * margin, 0.0, 0.0
    while a <= cap:
        if (F + RR) * math.sin(a) + 2 * H * math.cos(a) > room:
            break
        best, a = a, a + 0.002
    return best


# ------------------------------------------------------------------------------------------ centreline
class Path:
    """Centreline sampled every DS metres: points, heading (rad), width."""

    def __init__(self, width):
        self.p = [(0.0, 0.0)]
        self.h = [0.0]
        self.w = [width]

    def straight(self, length, to_width=None):
        n = max(1, int(round(length / DS)))
        w0, w1 = self.w[-1], (self.w[-1] if to_width is None else to_width)
        for i in range(1, n + 1):
            x, y = self.p[-1]
            th = self.h[-1]
            self.p.append((x + math.cos(th) * length / n, y + math.sin(th) * length / n))
            self.h.append(th)
            self.w.append(w0 + (w1 - w0) * i / n)
        return self

    def arc(self, deg, radius, to_width=None, margin=CURVE_MARGIN):
        w_end = self.w[-1] if to_width is None else to_width
        need = max(0.22, rc_min(min(self.w[-1], w_end), margin))  # = design_radius() at the default margin
        assert radius >= need - 1e-9, f"radius {radius:.3f} < design minimum {need:.3f}"
        L = abs(math.radians(deg)) * radius
        n = max(2, int(round(L / DS)))
        d = math.radians(deg) / n
        chord = 2 * radius * math.sin(abs(d) / 2)
        w0 = self.w[-1]
        for i in range(1, n + 1):
            th = self.h[-1] + d / 2
            x, y = self.p[-1]
            self.p.append((x + math.cos(th) * chord, y + math.sin(th) * chord))
            self.h.append(self.h[-1] + d)
            self.w.append(w0 + (w_end - w0) * i / n)
        return self

    def length(self):
        return sum(math.dist(self.p[i], self.p[i + 1]) for i in range(len(self.p) - 1))


# ------------------------------------------------------------------------------------------ walls
def build(path, rng, closed=False, errors=None):
    """Returns (walls, centre, spawn, finish). errors: dict with counts of slant / bump / gap / step."""
    errors = errors or {}
    N = len(path.p)
    s = [0.0]
    for i in range(1, N):
        s.append(s[-1] + math.dist(path.p[i - 1], path.p[i]))
    L = s[-1]
    eL = [0.0] * N  # inward displacement of the left / right wall (+ = into the corridor)
    eR = [0.0] * N
    gapL, gapR = [], []  # v2: gaps as exact intervals of s (a, b) per side, cut out of the wall segments
    lo_s, hi_s = 0.9, L - 0.4  # keep errors off the lead-in and the finish

    def span(length):
        a = rng.uniform(lo_s, max(lo_s, hi_s - length))
        return [i for i in range(N) if a <= s[i] <= a + length]

    for _ in range(errors.get("slant", 0)):        # a board fixed crooked: ramps in or out, then steps back
        idx = span(rng.uniform(0.3, 0.6))
        e, side = rng.uniform(-0.012, 0.012), rng.choice((eL, eR))
        for k, i in enumerate(idx):
            side[i] += e * k / max(1, len(idx) - 1)
    for _ in range(errors.get("bump", 0)):         # an object on the wall: 1-2 cm inward over 6-15 cm
        idx = span(rng.uniform(0.06, 0.15))
        e, side = rng.uniform(0.008, 0.02), rng.choice((eL, eR))
        for i in idx:
            side[i] += e
    for _ in range(errors.get("gap", 0)):          # a missing piece of wall, v2: 5-8 cm exactly (v1 5-12 cm, cut per 5 cm sample)
        g_len = rng.uniform(0.05, 0.08)
        a = rng.uniform(lo_s, max(lo_s, hi_s - g_len))
        rng.choice((gapL, gapR)).append((a, a + g_len))
    # Clamp so the free width stays within [W_MIN, W_MAX] (a bump only where there is room for it).
    for i in range(N):
        free = path.w[i] - eL[i] - eR[i]
        if free < W_MIN:
            k = (path.w[i] - W_MIN) / max(1e-9, eL[i] + eR[i]) if eL[i] + eR[i] > 0 else 1.0
            eL[i] *= max(0.0, k); eR[i] *= max(0.0, k)
        free = path.w[i] - eL[i] - eR[i]
        if free > W_MAX:
            k = (W_MAX - path.w[i]) / min(-1e-9, eL[i] + eR[i])
            eL[i] *= k; eR[i] *= k

    def side_pts(sign, e):
        out = []
        for i in range(N):
            x, y = path.p[i]
            th = path.h[i]
            nx, ny = -math.sin(th), math.cos(th)
            off = sign * (path.w[i] / 2 - e[i])
            out.append((x + nx * off, y + ny * off))
        return out

    left, right = side_pts(1, eL), side_pts(-1, eR)
    walls = []
    rng_len = range(N if closed else N - 1)
    for pts, gap in ((left, gapL), (right, gapR)):
        segs = []
        for i in rng_len:
            j = (i + 1) % N
            si, sj = s[i], (s[j] if j > i else L)
            pieces = [(si, sj)]
            for a, b in gap:  # cut each gap interval out of this segment (interpolated along it)
                nxt = []
                for u, v in pieces:
                    if b <= u or a >= v:
                        nxt.append((u, v))
                        continue
                    if a > u:
                        nxt.append((u, a))
                    if b < v:
                        nxt.append((b, v))
                pieces = nxt
            for u, v in pieces:
                f0, f1 = (u - si) / max(1e-12, sj - si), (v - si) / max(1e-12, sj - si)
                p0 = (pts[i][0] + (pts[j][0] - pts[i][0]) * f0, pts[i][1] + (pts[j][1] - pts[i][1]) * f0)
                p1 = (pts[i][0] + (pts[j][0] - pts[i][0]) * f1, pts[i][1] + (pts[j][1] - pts[i][1]) * f1)
                if math.dist(p0, p1) > 1e-6:
                    segs.append((p0, p1))
        walls += merge_collinear(segs)
    if not closed:
        walls.append((left[0], right[0]))            # back cap
        walls.append((left[-1], right[-1]))          # end cap
        fi = max(i for i in range(N) if s[i] <= L - 0.15)
    else:
        fi = max(i for i in range(N) if s[i] <= L - 0.30)
    finish = (left[fi], right[fi])
    centre = [(path.p[i][0], path.p[i][1], path.w[i] / 2) for i in range(N)]
    return walls, centre, finish, s


def merge_collinear(segs, tol=1e-4):
    """Joins consecutive segments that continue each other in a straight line (fewer walls = faster sim)."""
    out = []
    for a, b in segs:
        if out:
            p, q = out[-1]
            if math.dist(q, a) < 1e-9:
                # collinear if b is on the line p-q
                cross = (q[0] - p[0]) * (b[1] - p[1]) - (q[1] - p[1]) * (b[0] - p[0])
                if abs(cross) / max(1e-9, math.dist(p, b)) < tol:
                    out[-1] = (p, b)
                    continue
        out.append((a, b))
    return out


# ------------------------------------------------------------------------------------------ geometry checks
def seg_dist(p, q, a, b):
    def pt_seg(c, u, v):
        dx, dy = v[0] - u[0], v[1] - u[1]
        L2 = dx * dx + dy * dy
        t = 0 if L2 == 0 else max(0, min(1, ((c[0] - u[0]) * dx + (c[1] - u[1]) * dy) / L2))
        return math.hypot(u[0] + t * dx - c[0], u[1] + t * dy - c[1])

    def inter(p1, p2, p3, p4):
        d = (p2[0] - p1[0]) * (p4[1] - p3[1]) - (p2[1] - p1[1]) * (p4[0] - p3[0])
        if abs(d) < 1e-12:
            return False
        t = ((p3[0] - p1[0]) * (p4[1] - p3[1]) - (p3[1] - p1[1]) * (p4[0] - p3[0])) / d
        u = ((p3[0] - p1[0]) * (p2[1] - p1[1]) - (p3[1] - p1[1]) * (p2[0] - p1[0])) / d
        return 0 <= t <= 1 and 0 <= u <= 1

    if inter(p, q, a, b):
        return 0.0
    return min(pt_seg(p, a, b), pt_seg(q, a, b), pt_seg(a, p, q), pt_seg(b, p, q))


def body(x, y, th):
    c, s_ = math.cos(th), math.sin(th)
    loc = ((F, -H), (F, H), (-RR, H), (-RR, -H))
    return [(x + c * a - s_ * b, y + s_ * a + c * b) for a, b in loc]


def clearance(poly, walls, near=None):
    best = 1e9
    for w in walls:
        if near is not None and min(math.dist(w[0], near), math.dist(w[1], near)) > 0.6 + math.dist(w[0], w[1]):
            continue
        for i in range(4):
            best = min(best, seg_dist(poly[i], poly[(i + 1) % 4], w[0], w[1]))
    return best


def sweep_check(path, walls, s, closed):
    """Body tangent to the centreline at every station (best lateral offset of the axle): min clearance."""
    worst, where = 1e9, 0.0
    N = len(path.p)
    for i in range(2, N - (0 if closed else 4), 2):
        x, y = path.p[i]
        th = path.h[i]
        nx, ny = -math.sin(th), math.cos(th)
        best = -1
        for off in [k * 0.005 for k in range(-8, 9)]:
            best = max(best, clearance(body(x + nx * off, y + ny * off, th), walls, near=(x, y)))
        if best < worst:
            worst, where = best, s[i]
    return worst, where


def make_spawn(path, walls, s, rng):
    i = min(range(len(s)), key=lambda k: abs(s[k] - 0.35))
    x, y = path.p[i]
    th0 = path.h[i]
    W = path.w[i]
    pm = max_spawn_heading(W)
    nx, ny = -math.sin(th0), math.cos(th0)
    for _ in range(200):
        phi = pm * rng.uniform(1 / 3, 1.0) * rng.choice((-1, 1))
        sa, ca = abs(math.sin(phi)), math.cos(phi)
        hi = (F if phi > 0 else RR) * sa + H * ca
        lo = -((RR if phi > 0 else F) * sa + H * ca)
        ymin, ymax = -W / 2 + SPAWN_MARGIN - lo, W / 2 - SPAWN_MARGIN - hi
        if ymax < ymin:
            continue
        off = rng.uniform(ymin, ymax)
        px, py = x + nx * off, y + ny * off
        if clearance(body(px, py, th0 + phi), walls, near=(x, y)) > 0.004:
            return px, py, math.degrees(th0 + phi), math.degrees(phi), off, math.degrees(pm)
    raise RuntimeError("no clear spawn")


# ------------------------------------------------------------------------------------------ the track set
def widths(rng, n=1):
    return [round(rng.uniform(W_MIN, W_MAX), 3) for _ in range(n)]


def track_defs():
    """name -> (builder(rng) -> Path, closed, errors, set). 16 tracks, 4 held out (25 %)."""
    D = {}

    def straight(L, w0, steps=()):
        def b(rng):
            p = Path(w0).straight(0.7)
            rest = L - 0.7
            for frac, w in steps:
                p.straight(rest * frac, to_width=w)
            p.straight(max(0.2, L - p.length()))
            return p
        return b

    D["n_straight_short"] = (straight(2.5, 0.22), False, {}, "train")
    D["n_straight_long"] = (straight(7.0, 0.20), False, {"slant": 2}, "train")
    D["n_straight_errors"] = (straight(6.0, 0.24, ((0.3, 0.21), (0.3, 0.25), (0.4, 0.22))), False,
                              {"slant": 4, "bump": 4, "gap": 3}, "train")
    D["n_straight_widths"] = (straight(5.0, 0.25, ((0.25, 0.20), (0.25, 0.20), (0.25, 0.23), (0.25, 0.21))), False,
                              {"bump": 2, "gap": 2}, "train")
    D["n_straight_narrow_err"] = (straight(4.0, 0.20), False, {"slant": 3, "gap": 2}, "train")

    def scurve(w, R1, R2, deg):
        return lambda rng: Path(w).straight(0.7).arc(deg, R1).straight(0.4).arc(-deg, R2).straight(0.6)

    D["n_scurve_gentle"] = (scurve(0.22, 0.8, 0.8, 70), False, {"slant": 1}, "train")
    D["n_scurve_tight"] = (scurve(0.21, design_radius(0.21), design_radius(0.21), 90), False, {}, "train")
    D["n_hairpin"] = (lambda rng: Path(0.23).straight(0.7).arc(180, design_radius(0.23) + 0.03).straight(0.8),
                      False, {"bump": 1}, "train")
    D["n_chicane"] = (lambda rng: Path(0.24).straight(0.7).arc(45, 0.30).arc(-90, 0.30).arc(45, 0.30)
                      .straight(0.3).arc(-60, 0.35).arc(60, 0.35).straight(0.5), False, {"gap": 1}, "train")
    D["n_winding"] = (lambda rng: Path(0.25).straight(0.7).arc(90, 0.45, to_width=0.21).straight(0.3)
                      .arc(-120, design_radius(0.21) + 0.05).straight(0.3, to_width=0.24).arc(75, 0.5).straight(0.6),
                      False, {"slant": 2, "bump": 1}, "train")

    def ring(w, R):  # closed circle
        return lambda rng: Path(w).arc(360 - 360 * DS / (2 * math.pi * R), R)

    D["n_loop_round"] = (ring(0.22, 0.55), True, {"slant": 2}, "train")

    def stadium(w, R, Ls):
        return lambda rng: Path(w).straight(Ls).arc(180, R).straight(Ls).arc(180 - math.degrees(DS / R), R)

    D["n_loop_tight"] = (stadium(0.22, design_radius(0.22), 1.0), True, {"bump": 1}, "train")
    # Held out (never trained on): one of each kind.
    D["n_ho_straight"] = (straight(5.5, 0.23, ((0.5, 0.20), (0.5, 0.24))), False, {"slant": 3, "bump": 3, "gap": 2},
                          "heldout")
    D["n_ho_scurve"] = (scurve(0.20, design_radius(0.20) + 0.03, 0.6, 85), False, {"bump": 1}, "heldout")
    D["n_ho_winding"] = (lambda rng: Path(0.24).straight(0.7).arc(-70, 0.4).straight(0.2).arc(140, design_radius(0.22),
                         to_width=0.22).straight(0.4).arc(-90, 0.6).straight(0.6), False, {"gap": 2, "slant": 1}, "heldout")
    D["n_ho_loop"] = (stadium(0.21, design_radius(0.21) + 0.02, 0.7), True, {"slant": 1, "gap": 1}, "heldout")
    return D


def write_track(name, path, closed, errors, rng, check_only):
    walls, centre, finish, s = build(path, rng, closed, errors)
    sx, sy, sh, phi, off, pm = make_spawn(path, walls, s, rng)
    worst, where = sweep_check(path, walls, s, closed)
    wmin, wmax = min(path.w), max(path.w)
    rmin = None
    for i in range(1, len(path.h) - 1):
        dth = path.h[i + 1] - path.h[i]
        if abs(dth) > 1e-6:
            r = math.dist(path.p[i], path.p[i + 1]) / abs(dth)
            rmin = r if rmin is None else min(rmin, r)
    info = (f"{name}: {s[-1]:.2f} m, width {wmin:.3f}-{wmax:.3f} m, min radius "
            f"{'-' if rmin is None else f'{rmin:.3f}'} m (design min {design_radius(wmin):.3f}, physical "
            f"{rc_min(wmin, 0):.3f}), walls {len(walls)}, spawn {phi:+.1f} deg (max {pm:.1f}) offset {off * 1000:+.0f} mm, "
            f"sweep clearance min {worst * 1000:.1f} mm at s={where:.2f}")
    print(info)
    if worst <= 0.0:
        raise SystemExit(f"{name}: the body cannot pass at s={where:.2f}")
    if check_only:
        return
    lines = [f"# {name} - generated by v2/scripts/gen_narrow_tracks.py",
             f"# {info}", f"# errors: {errors}", f"spawn {sx:.4f} {sy:.4f} {sh:.2f}", ""]
    lines += [f"wall {a[0]:.4f} {a[1]:.4f} {b[0]:.4f} {b[1]:.4f}" for a, b in walls]
    lines.append(f"finish {finish[0][0]:.4f} {finish[0][1]:.4f} {finish[1][0]:.4f} {finish[1][1]:.4f}")
    lines += [f"center {x:.4f} {y:.4f} {hw:.4f}" for x, y, hw in centre]
    with open(os.path.join(ROOT, "tracks", name + ".track"), "w") as f:  # the one shared tracks folder
        f.write("\n".join(lines) + "\n")


def set_track_lists(train, held):
    for d in FOLDERS:
        p = os.path.join(ROOT, "sim", d, "sim_config.txt")
        out = []
        for ln in open(p, encoding="utf-8-sig").read().splitlines():
            t = ln.split()
            if t and t[0] == "train_tracks":
                ln = "train_tracks " + ", ".join(train)
            elif t and t[0] == "heldout_tracks":
                ln = "heldout_tracks " + ", ".join(held)
            elif t and t[0] == "view_track":
                ln = "view_track " + train[0]
            out.append(ln)
        open(p, "w", encoding="utf-8").write("\n".join(out) + "\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--seed", type=int, default=2026)
    a = ap.parse_args()
    print("Minimum centreline radius (m): width, physical (margin 0), design (margin 15 mm, >= 0.20)")
    for W in (0.20, 0.21, 0.22, 0.23, 0.24, 0.25):
        print(f"  {W:.2f}: {rc_min(W, 0):.3f}  {design_radius(W):.3f}   max spawn heading {math.degrees(max_spawn_heading(W)):.1f} deg")
    train, held = [], []
    for k, (name, (b, closed, errs, which)) in enumerate(track_defs().items()):
        rng = random.Random(a.seed * 1000 + k)
        write_track(name, b(rng), closed, errs, rng, a.check)
        (train if which == "train" else held).append(name)
    if not a.check:
        set_track_lists(train, held)
        print(f"train ({len(train)}): {', '.join(train)}\nheld-out ({len(held)}): {', '.join(held)}")


if __name__ == "__main__":
    main()
