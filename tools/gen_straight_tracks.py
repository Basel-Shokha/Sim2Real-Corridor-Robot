#!/usr/bin/env python3
"""gen_straight_tracks.py - STRAIGHT corridors only, 7 m, five widths, for the straight-corridor benchmark
(docs/results/straight/). NOT added to any training list.

    python tools/gen_straight_tracks.py      # writes tracks/straight/s<W>_{perfect,err}.track + _rev

Widths 18 / 20 cm (the real track) and 25 / 30 / 40 cm (wider corridors students may build). Per width:
  s<W>_perfect   two perfect straight walls, 7.0 m
  s<W>_err       the same corridor with the existing wall-error model (gen_narrow_tracks.build): crooked boards
                 (slant, +-1.2 cm), objects on the wall (bump, 0.8-2 cm in over 6-15 cm), missing wall pieces / openings
                 (gap, 5-12 cm) - 6 of each - plus 2 width steps (the corridor widens or narrows by 1-2 cm over 5 cm and
                 back, gen_narrow_tracks.Path.straight(to_width=), the size of the A3 steps). The free width may drop
                 at most 2 cm below nominal (as gen_w20_tracks: 20 -> 18 cm), never below 17 cm.
Every track is also written reversed (gen_reversed_tracks.reverse). Seeds are fixed (9000 + 100 x width index + 10 x
kind + retry), so re-running gives the same files. Each draw is checked: the body must pass everywhere
(gen_narrow_tracks.sweep_check); a blocked draw is redrawn with the next seed.
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_narrow_tracks as g  # noqa: E402
import gen_reversed_tracks as gr  # noqa: E402

WIDTHS = (0.18, 0.20, 0.25, 0.30, 0.40)
L = 7.0
ERRORS = {"slant": 6, "bump": 6, "gap": 6}
SUB = "straight"


def path(W, rng, steps):
    p = g.Path(W).straight(0.9)  # errors stay off the 0.9 m lead-in (build: lo_s = 0.9)
    if steps:
        lo = max(0.17, W - 0.02)
        at = sorted(rng.uniform(1.2, L - 1.4) for _ in range(2))
        if at[1] - at[0] < 1.0:
            at[1] = min(L - 1.0, at[0] + 1.0)
        for a in at:
            d = rng.choice((-1, 1)) * rng.uniform(0.01, 0.02)
            w2 = min(max(W + d, lo), W + 0.02)
            p.straight(a - p.length())
            p.straight(0.05, to_width=w2)          # step in / out over 5 cm
            p.straight(rng.uniform(0.4, 0.8))      # 40-80 cm at the other width
            p.straight(0.05, to_width=W)           # and back
    p.straight(L - p.length())
    return p


def main():
    os.makedirs(os.path.join(g.ROOT, "tracks", SUB), exist_ok=True)
    out = []
    for wi, W in enumerate(WIDTHS):
        g.W_MIN, g.W_MAX = max(0.17, W - 0.02), W + 0.03
        cm = int(round(W * 100))
        for ki, (kind, err) in enumerate((("perfect", {}), ("err", ERRORS))):
            name = f"{SUB}/s{cm}_{kind}"
            for k in range(60):
                rng = random.Random(9000 + 100 * wi + 10 * ki + k)
                try:
                    g.write_track(name, path(W, rng, bool(err)), False, err, rng, False)
                    break
                except (SystemExit, RuntimeError) as e:
                    print(f"  {name} retry {k}: {e}")
            else:
                raise SystemExit(f"{name}: no drivable draw")
            rn, msg = gr.reverse(name)
            print(f"  reversed: {msg}")
            if rn is None:
                raise SystemExit(f"{name}: reverse failed")
            out += [name, rn]
    print("tracks:", ",".join(out))


if __name__ == "__main__":
    main()
