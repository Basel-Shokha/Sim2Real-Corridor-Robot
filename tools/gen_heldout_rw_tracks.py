#!/usr/bin/env python3
"""gen_heldout_rw_tracks.py - held-out tracks at the REAL width (18-20 cm), never trained on (Nov 2026, JOB 9).

    python tools/gen_heldout_rw_tracks.py     # writes tracks/hr_*.track (+ _rev); NOT added to any training list

The committed held-out pair (tight_broken1, _rev) is 48.5 cm wide, so it says nothing about the real track. These are
new random draws of the same kinds of track as the training set (same generator, other seeds and other layouts), so an
over-fitted network shows up as better-on-training-tracks-only:

  hr_err_D / hr_err_E   3.2 m straight, 20 cm, slants + objects + missing boards (new draws)
  hr_bend_l2            straight, 90-degree LEFT bend at 0.26 m radius (training: 0.22 m), straight, errors
  hr_s2                 S of a right then a left bend (training w20_s: left then right), errors and gaps
  hr_long               5 m straight, 20 cm, many small errors
  hr_narrow             3 m straight, 19 cm, slants + gaps
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_narrow_tracks as g  # noqa: E402
import gen_reversed_tracks as gr  # noqa: E402


def tracks():
    P = lambda w=0.20: g.Path(w)  # noqa: E731
    return [
        ("hr_err_D", lambda: P().straight(3.2), {"slant": 3, "bump": 3, "gap": 3}),
        ("hr_err_E", lambda: P().straight(3.2), {"slant": 4, "bump": 2, "gap": 4}),
        ("hr_bend_l2", lambda: P().straight(0.9).arc(90, 0.26, margin=0.010).straight(1.3), {"slant": 2, "bump": 1, "gap": 1}),
        ("hr_s2", lambda: P().straight(0.8).arc(-90, 0.27, margin=0.010).straight(0.6).arc(90, 0.27, margin=0.010).straight(0.9),
         {"slant": 2, "bump": 1, "gap": 2}),
        ("hr_long", lambda: P().straight(5.0), {"slant": 5, "bump": 4, "gap": 3}),
        ("hr_narrow", lambda: P(0.19).straight(3.0), {"slant": 3, "gap": 2}),
    ]


def main():
    g.W_MIN = 0.18
    for k, (nm, mk, err) in enumerate(tracks()):
        for seed in range(91000 + 100 * k, 91000 + 100 * k + 60):
            try:
                g.write_track(nm, mk(), False, err, random.Random(seed), False)
                rn, msg = gr.reverse(nm)
                print(f"{nm}: seed {seed}; reversed: {msg}")
                break
            except SystemExit as e:
                print(f"  {nm} seed {seed}: {e} - next seed")
        else:
            print(f"  SKIPPED {nm}")


if __name__ == "__main__":
    main()
