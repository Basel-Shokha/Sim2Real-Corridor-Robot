# A3: width changes - which step handling works?

**What.** LineFit has three ways to cope with a wall that jumps: (1) outlier refit (points > 3 cm + 2 rms from a first
fit are dropped, then refit), (2) "drop moved wall" (when the newest points of a side all sit off its line, that side's
older points are forgotten), (3) the A2 fallback to PID on a poor fit. Compared: all on / each off / both off /
+ fallback / a tighter 1.5 cm outlier threshold.

**Tracks.** The real-width training set has no abrupt width step (the old `straight_mixed_*` were 25-35 cm and are
gone); its width changes are objects on the wall (bumps narrowing to 18 cm), missing boards and crooked boards
(`w20_err_A/B/C`, `w20_bumps`, `w20_gaps_A/B`, both directions = 12 tracks). So 4 new 3.2 m tracks with ABRUPT 1-2 cm
steps were generated for this test only (`tools/gen_step_tracks.py`, not in any training list, both directions = 8):
`a3_narrow` (20 -> 18 -> 20 cm), `a3_one_side` (left wall 2 cm in), `a3_jog` (corridor jogs 1.5 cm sideways and
back), `a3_mixed` (four 1-2 cm steps, 17.5-20 cm).

**How.** `python tools/exp/job1_linefit.py steps`. Current model + tilt fix; 0x/1x/2x; 3 seeds x 30 runs per track.

## Numbers (`width_changes.csv`; causes `causes_steps.csv`, `causes_w20.csv`)

| variant | abrupt steps 0x / 1x / 2x | w20 objects 0x / 1x / 2x |
|---|---|---|
| current (outlier refit + drop moved wall) | 0.0 / 8.1 / 36.8 % | 9.4 / 17.7 / 54.9 % |
| no drop-moved-wall | 0.0 / 8.1 / 36.8 % | 9.4 / 17.7 / 54.5 % |
| no outlier refit | 0.0 / 8.1 / 36.8 % | 9.4 / 18.0 / 54.4 % |
| neither | 0.0 / 8.1 / 36.8 % | 9.4 / 18.0 / 54.4 % |
| current + PID fallback 0.3/0.5 | 0.0 / 8.1 / 36.8 % | **8.3 / 16.9** / 55.7 % |
| tighter outlier (1.5 cm) | 0.0 / 8.1 / 36.8 % | 10.6 / 20.6 / 56.9 % |

(720 runs per cell on the step tracks, 1 080 on the w20 tracks; 95 % CI about ± 2-3 points.)

Causes on the abrupt steps: 0x none; 1x 37 at the start + 21 at a step; 2x 80 start + 159 at a step + 24 straight wall.
On the w20 tracks at 0x all 102 crashes are at the start (crooked spawn in a 20 cm corridor).

**Conclusion.** The step handling makes NO difference on abrupt 1-2 cm steps: identical crash counts with every
mechanism on or off. Reason: LineFit takes only the corridor DIRECTION from the lines; the centring uses the CURRENT
side readings, so a step is seen at once, and a 1-2 cm jog barely changes the direction of a 0.35 m fit. The
crashes at steps (2x) are noise putting the robot near the side when the step arrives. On the w20 object tracks,
outlier refit / drop-moved-wall are also within noise; a tighter outlier threshold hurts (+3 points at 1x: real
wall points are thrown away), and the PID fallback is ~1 point better at 0x/1x (within the interval). Keep the
current handling; the width-change problem the old report showed was the 25-35 cm tracks with 13 cm jogs, which
the real 18-20 cm track does not have.
