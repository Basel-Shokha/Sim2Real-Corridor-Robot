#!/usr/bin/env python3
"""gen_snake_tracks.py - v2 snake tracks: alternating 90-degree bends with short straights, 20-40 cm wide.

    python v2/scripts/gen_snake_tracks.py            # writes v2/tracks/snake_*.track + the track lists in v2/sim/*/sim_config.txt
    python v2/scripts/gen_snake_tracks.py --check    # only prints the geometry checks

Shape: a lead-in straight (spawn on it, crooked start as gen_narrow_tracks.make_spawn), then the bend pattern
right, left, left, right (a square wave: down, along, up, along), repeated 1, 2 or 3 times, each bend 90 degrees with a
short straight (0.15-0.40 m) between bends, then a finish straight.

Widths 20, 25, 30, 35, 40 cm (robot 14 cm wide). Bend radius (centreline) scaled to the width:
    R = max(design_radius(W), 0.9 W + 0.05)
design_radius = gen_narrow_tracks.design_radius (the body sweep formula with a 20 mm margin, >= 0.22 m), so
20 cm -> 0.42 m, 25 cm -> 0.275 m, 30 cm -> 0.32 m, 35 cm -> 0.365 m, 40 cm -> 0.41 m: the inner wall radius stays
>= 0.15 m and every track passes gen_narrow_tracks.sweep_check (body tangent to the centreline, best lateral offset at
every station; a track whose clearance is <= 0 is rejected).

Wall errors: small only. Slanted boards (+-12 mm over 0.3-0.6 m) and bumps (8-20 mm over 6-15 cm) on every track;
gaps 5-8 cm on a few tracks only (gen_narrow_tracks.build, v2 copy).

Sets:
  training  snake_w<W>_r<1|2|3>      15 tracks (5 widths x 3 lengths), pattern R L L R
  held-out  snake_ho_w<W>_a / _b     10 tracks, other seeds, other straights, pattern starts with the mirror L R R L
            for _b; never trained on.
v2 track lists (v2/sim/*/sim_config.txt): train_tracks = the 72 real-width tracks of v1 (common.RW, copied unchanged)
+ the 15 snake training tracks; heldout_tracks stays as in v1 (tight_broken1, tight_broken1_rev).
"""
import argparse
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gen_narrow_tracks as g  # noqa: E402

ROOT = g.ROOT  # v2/
WIDTHS = (0.20, 0.25, 0.30, 0.35, 0.40)
FOLDERS = ("NN", "PID", "LineFit", "LineFitHough", "NNMap")


def radius(W):
    return max(g.design_radius(W), 0.9 * W + 0.05)


def snake(W, reps, rng, mirror=False):
    R = radius(W)
    p = g.Path(W).straight(0.7)
    pattern = (-90, 90, 90, -90)  # right, left, left, right
    if mirror:
        pattern = tuple(-d for d in pattern)
    for _ in range(reps):
        for k, d in enumerate(pattern):
            p.arc(d, R)
            if not (_ == reps - 1 and k == len(pattern) - 1):
                p.straight(round(rng.uniform(0.15, 0.40), 2))
    p.straight(0.6)
    return p


def track_defs():
    """name -> (W, reps, mirror, errors, set, seed)."""
    D = {}
    for wi, W in enumerate(WIDTHS):
        w = int(round(W * 100))
        for reps in (1, 2, 3):
            errs = {"slant": 1 + reps, "bump": 1 + reps}
            if reps == 2 and w in (25, 35):  # gaps on a few tracks only
                errs["gap"] = 2
            D[f"snake_w{w}_r{reps}"] = (W, reps, False, errs, "train", 3100 + 10 * wi + reps)
        D[f"snake_ho_w{w}_a"] = (W, 2, False, {"slant": 2, "bump": 2, **({"gap": 1} if w == 30 else {})}, "heldout",
                                 7300 + 10 * wi)
        D[f"snake_ho_w{w}_b"] = (W, 2, True, {"slant": 3, "bump": 2, **({"gap": 1} if w == 20 else {})}, "heldout",
                                 7900 + 10 * wi)
    return D


def set_track_lists(snake_train):
    sys.path.insert(0, os.path.join(HERE, "exp"))
    import common as C
    rw = list(C.RW)  # the 72 real-width tracks of v1, taken from the copied lists BEFORE they are changed
    for d in FOLDERS:
        p = os.path.join(ROOT, "sim", d, "sim_config.txt")
        out = []
        for ln in open(p, encoding="utf-8-sig").read().splitlines():
            t = ln.split()
            if t and t[0] == "train_tracks":
                ln = "train_tracks " + ", ".join(rw + snake_train)
            out.append(ln)
        open(p, "w", encoding="utf-8").write("\n".join(out) + "\n")
    return rw


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    for W in WIDTHS:
        print(f"width {W:.2f} m: bend radius {radius(W):.3f} m (design min {g.design_radius(W):.3f}, physical {g.rc_min(W, 0):.3f})")
    train, held = [], []
    for name, (W, reps, mirror, errs, which, seed) in track_defs().items():
        rng = random.Random(seed)
        g.write_track(name, snake(W, reps, rng, mirror), False, errs, rng, a.check)
        (train if which == "train" else held).append(name)
    if not a.check:
        rw = set_track_lists(train)
        print(f"train: {len(rw)} v1 tracks + {len(train)} snake: {', '.join(train)}\nheld-out snake ({len(held)}): {', '.join(held)}")


if __name__ == "__main__":
    main()
