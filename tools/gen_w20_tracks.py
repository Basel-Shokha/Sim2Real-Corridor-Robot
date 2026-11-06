#!/usr/bin/env python3
"""gen_w20_tracks.py - the real track: 20 cm wide WITH wall errors and gaps (Nicole, 6 Nov 2026).

    python tools/gen_w20_tracks.py      # writes tracks/w20_*.track, adds them to train_tracks in every folder
                                        # (then: python tools/gen_reversed_tracks.py for the *_rev versions)

Nominal width 20 cm. Wall errors (gen_narrow_tracks.build): crooked boards (slant, +-1.2 cm), objects on the wall
(bump, 0.8-2 cm inward over 6-15 cm), missing wall pieces (gap, 5-12 cm, narrower than the robot). The generator
normally clamps the free width to >= 20 cm, which would remove every inward error at 20 cm; here it may go down to
18 cm locally (a bump on a 20 cm track). Every track is checked: the body (14 cm wide, nose 14 cm ahead of the axle)
must pass everywhere with the best line; a random draw that blocks it is redrawn.

  w20_err_A/B/C     3.0 m straight, mixed errors (slant + bump + gap), three different draws
  w20_gaps_A/B      3.0 m straight, many missing wall pieces (6) + a few crooked boards
  w20_bumps         3.0 m straight, many objects on the walls
  w20_bend_l/_r     straight, 90-degree bend at the tightest radius the body passes (0.22 m), straight, with errors
  w20_s             S of two 90-degree bends with errors and gaps
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_narrow_tracks as g  # noqa: E402
import gen_tight_tracks as gt  # noqa: E402  (add_to_lists)

W = 0.20
R = 0.22


def tracks():
    P = lambda: g.Path(W)  # noqa: E731
    return [
        ("w20_err_A", lambda: P().straight(3.0), {"slant": 3, "bump": 3, "gap": 3}),
        ("w20_err_B", lambda: P().straight(3.0), {"slant": 3, "bump": 3, "gap": 3}),
        ("w20_err_C", lambda: P().straight(3.0), {"slant": 4, "bump": 4, "gap": 4}),
        ("w20_gaps_A", lambda: P().straight(3.0), {"gap": 6, "slant": 2}),
        ("w20_gaps_B", lambda: P().straight(3.0), {"gap": 6, "bump": 1}),
        ("w20_bumps", lambda: P().straight(3.0), {"bump": 6, "slant": 1}),
        ("w20_bend_l", lambda: P().straight(1.0).arc(90, R, margin=0.010).straight(1.2), {"slant": 2, "bump": 1, "gap": 2}),
        ("w20_bend_r", lambda: P().straight(1.0).arc(-90, R, margin=0.010).straight(1.2), {"slant": 2, "bump": 1, "gap": 2}),
        ("w20_s", lambda: P().straight(0.9).arc(90, R + 0.03, margin=0.010).straight(0.5)
         .arc(-90, R + 0.03, margin=0.010).straight(1.0), {"slant": 2, "bump": 2, "gap": 3}),
    ]


def main():
    g.W_MIN = 0.18  # errors may narrow the 20 cm corridor to 18 cm locally (see the docstring)
    names = []
    for k, (nm, mk, err) in enumerate(tracks()):
        for seed in range(7000 + 100 * k, 7000 + 100 * k + 60):
            try:
                g.write_track(nm, mk(), False, err, random.Random(seed), False)
                names.append(nm)
                break
            except SystemExit as e:
                print(f"  {nm} seed {seed}: {e} - next seed")
        else:
            print(f"  SKIPPED {nm}: no drivable draw in 60 seeds")
    gt.add_to_lists(names)
    print("added to train_tracks:", ", ".join(names))


if __name__ == "__main__":
    main()
