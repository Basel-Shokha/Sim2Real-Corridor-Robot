#!/usr/bin/env python3
"""BONUS/gen_big_tracks.py - long test tracks with every kind of turn and every width (BONUS experiment only).

    python BONUS/gen_big_tracks.py [N]     # writes tracks/bonus_big_<k>.track (+ _rev), default N = 3

Each track: ~14 random segments. Widths from the robot's width + 5 cm (0.19 m) to 0.40 m, changed along straights.
Turns of 30 / 45 / 60 / 90 / 120 / 150 / 180 deg (U-turns), left AND right, each at the tightest radius the body can
drive at that width (+1 cm margin; gen_narrow_tracks.rc_min, never below 0.22 m). Every track is checked:
the body must sweep through everywhere (gen_narrow_tracks.write_track refuses otherwise) and no wall may cross another
(a self-intersecting layout is rejected and re-drawn). Never used for training: test only.
"""
import math
import os
import random
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import gen_narrow_tracks as g  # noqa: E402
import gen_reversed_tracks as gr  # noqa: E402

WMIN, WMAX = 0.19, 0.40
TURNS = (30, 45, 60, 90, 120, 150, 180)


def segs_cross(a, b, c, d):
    def o(p, q, r):
        return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
    return o(a, b, c) * o(a, b, d) < -1e-12 and o(c, d, a) * o(c, d, b) < -1e-12


def self_crossing(path):
    walls = []
    for ln in open(path):
        t = ln.split()
        if t and t[0] == "wall":
            x1, y1, x2, y2 = map(float, t[1:5])
            walls.append(((x1, y1), (x2, y2)))
    for i in range(len(walls)):
        for j in range(i + 1, len(walls)):
            if segs_cross(*walls[i], *walls[j]):
                return True
    return False


def build(k):
    for attempt in range(200):
        rng = random.Random(1000 * k + attempt)
        W = rng.uniform(WMIN, WMAX)
        p = g.Path(W).straight(0.6)
        turns = TURNS + tuple(rng.sample(TURNS, 3))  # every angle at least once
        order = list(turns)
        rng.shuffle(order)
        side = rng.choice((1, -1))
        for ang in order:
            W2 = rng.uniform(WMIN, WMAX)
            p = p.straight(rng.uniform(0.45, 0.8), to_width=W2)
            W = W2
            R = max(0.22, g.rc_min(W, 0.010))
            p = p.arc(side * ang, R, margin=0.010)
            side = -side if ang >= 90 or rng.random() < 0.6 else side  # alternate mostly: a meander, no spiral
        p = p.straight(0.7)
        nm = f"bonus_big_{k}"
        try:
            g.write_track(nm, p, False, {}, rng, False)
        except BaseException:
            continue
        f = os.path.join(ROOT, "tracks", nm + ".track")
        if self_crossing(f):
            os.remove(f)
            continue
        return nm
    return None


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 3
    made = []
    for k in range(1, n + 1):
        nm = build(k)
        if not nm:
            print(f"bonus_big_{k}: no valid layout found")
            continue
        made.append(nm)
        r, why = gr.reverse(nm)
        if r:
            made.append(r)
        else:
            print(f"{nm}: no reverse ({why})")
    print("tracks:", ", ".join(made))
    return made


if __name__ == "__main__":
    main()
