# Failure analysis per controller: which track SECTIONS crash which controller, and why

Simulator only. Committed models and firmware are not changed. Controllers: PID, LineFit (tilt fix included), LineFit-Hough,
old NN 5-8-2, NN-map (committed), NN-map wide (JOB 9 variant, `nnmap_models/wide.txt`).

## How it was measured

* **Section tracks** (`tools/gen_failure_tracks.py` writes `tracks/failure/sec_*.track`, 59 tracks). Each track holds one
  section and nothing else: a straight 20 cm lead-in of 0.8 m (start centred and straight at x = 0.35 m), the section, a
  straight exit, then a finish line. A crash on such a track is caused by that section, or by the start pose on the start
  tracks. All are 20 cm wide, the real corridor. Curves use a 0.22 m centre-line radius, the same as the `c90_*_20` training
  tracks (11 mm design clearance). Variants are pooled per section type: L/R, 105/135/180, gap 5/8/12 cm, step on one or
  both sides, tilt in/out, start poses.
* **Runs.** C++ `evalrun --fixed-spawn --nocap --crashlog` (`tools/exp/failure_analysis.py eval`): 3 seeds x 20 runs per
  track per noise level (0x / 1x / 2x). Each run draws new sensor, wheel, hardware-bias and wall-jitter noise. That gives
  **60 runs per track and 60-720 per section-type cell** (column "runs / cell"). A run that already touches the jittered
  walls by tick 2 (<= 0.06 s, before any controller acts) is a start-pose artefact. Those runs are dropped from both counts:
  285 of 21 240 runs at 1x, 2 778 at 2x, none at 0x. Raw data: `per_track.csv` (every run), `crashes.csv` (every crash with time,
  pose and cause), `crash_by_section.csv`.
* **Noise decomposition** (`... decomp`, 1x only, same seeds): the 1x noise without the wall jitter; the wall jitter alone;
  and a diagnostic with the ToF glitch hold cut from 2.0 s to 0.15 s.
* **Passable?** `tools/exp/fa_feasible.cpp` rebuilds the exact jittered walls of every 1x trial. It then searches every
  1 cm along the centre line for a body pose that touches no wall (axle -40..40 mm, heading +-12 deg). Only 4 of the 1 620
  jittered instances (27 non-start section tracks x 60) failed (t105_l 1, t135_l 2, t135_r 1, out of 60 each). The sections stay passable at 1x, so
  the crashes are controller failures (`feasible.csv`).
* **Existing logs**: the crash causes of the 9 Nov benchmark (`docs/results/narrow/bench_*.md`, 80 training tracks x 20
  runs) are summed below. They agree with the section runs.

## Results

### Crash % per section type: 1x noise (0x / 2x in brackets)

| section type | runs / cell (1x) | PID | LineFit | LineFit-Hough | NN 5-8-2 | NN-map | NN-map wide |
|---|---|---|---|---|---|---|---|
| 90-deg corner L | 60 | **83** (100 / 70) | **100** (100 / 98) | **100** (100 / 98) | **37** (0 / 63) | **23** (0 / 47) | **15** (0 / 41) |
| 90-deg corner R | 60 | **67** (90 / 68) | **100** (100 / 100) | **100** (100 / 100) | **37** (18 / 70) | **17** (0 / 36) | **10** (0 / 50) |
| S-bend (90/90) | 120 | **98** (100 / 95) | **100** (100 / 100) | **100** (100 / 100) | **75** (62 / 89) | **30** (0 / 67) | **40** (0 / 81) |
| 105-deg turn | 120 | **86** (98 / 86) | **100** (100 / 100) | **100** (100 / 100) | **57** (18 / 79) | **25** (0 / 53) | **20** (0 / 59) |
| 135-deg turn | 120 | **87** (98 / 91) | **100** (100 / 100) | **100** (100 / 100) | **74** (52 / 86) | **33** (0 / 68) | **36** (0 / 74) |
| 180-deg turn | 120 | **93** (100 / 96) | **100** (100 / 100) | **100** (100 / 100) | **92** (78 / 99) | **48** (0 / 82) | **52** (0 / 87) |
| wall gap 5 cm | 120 | **1** (0 / 12) | **0** (0 / 12) | **0** (0 / 18) | **1** (0 / 12) | **0** (0 / 8) | **0** (0 / 11) |
| wall gap 8 cm | 120 | **2** (0 / 17) | **1** (0 / 14) | **0** (0 / 19) | **1** (0 / 13) | **0** (0 / 7) | **0** (0 / 11) |
| wall gap 12 cm | 120 | **2** (0 / 22) | **1** (0 / 14) | **0** (0 / 18) | **1** (0 / 14) | **0** (0 / 11) | **0** (0 / 9) |
| width step 2 cm | 180 | **2** (0 / 19) | **3** (0 / 18) | **3** (0 / 24) | **4** (0 / 17) | **2** (0 / 20) | **2** (0 / 18) |
| bump 2 cm | 120 | **4** (0 / 16) | **2** (0 / 14) | **2** (0 / 20) | **4** (0 / 15) | **2** (0 / 14) | **2** (0 / 17) |
| tilted wall piece | 240 | **2** (0 / 13) | **1** (0 / 10) | **1** (0 / 19) | **2** (0 / 12) | **1** (0 / 11) | **1** (0 / 11) |
| crooked start 0-4 deg | 711 | **0** (0 / 2) | **0** (0 / 1) | **0** (0 / 14) | **0** (0 / 2) | **0** (0 / 0) | **0** (0 / 0) |
| crooked start 4-8 deg | 469 | **0** (0 / 2) | **0** (0 / 2) | **0** (0 / 13) | **0** (0 / 2) | **0** (0 / 0) | **0** (0 / 0) |
| crooked start 8-11 deg | 228 | **0** (0 / 1) | **0** (0 / 2) | **0** (0 / 16) | **0** (0 / 2) | **0** (0 / 1) | **0** (0 / 0) |
| crooked start 11-14 deg | 109 | **0** (0 / 0) | **0** (0 / 0) | **0** (0 / 12) | **0** (0 / 0) | **0** (0 / 0) | **0** (0 / 0) |
| start beside an open side | 355 | **21** (4 / 29) | **59** (74 / 54) | **43** (62 / 43) | **98** (100 / 90) | **1** (0 / 4) | **1** (0 / 6) |
| straight, 1 cm jitter | 120 | **2** (0 / 36) | **2** (0 / 32) | **2** (0 / 45) | **2** (0 / 38) | **2** (0 / 33) | **1** (0 / 26) |

### What in the 1x noise causes it (crash % at 1x)

full = all 1x noise; no wall = 1x without the wall jitter; wall only = only the wall jitter; hold 0.15 s = full 1x with the ToF glitch hold cut from 2.0 to 0.15 s (diagnostic; models not retrained).

| section type | PID | LineFit | LineFit-Hough | NN 5-8-2 | NN-map | NN-map wide |
|---|---|---|---|---|---|---|
| *(full / no wall / wall only / hold 0.15 s)* | | | | | | |
| 90-deg corner L | 83 / 88 / 88 / 100 | 100 / 100 / 100 / 100 | 100 / 100 / 100 / 100 | 37 / 18 / 42 / 100 | 23 / 0 / 10 / 33 | 15 / 0 / 20 / 28 |
| 90-deg corner R | 67 / 68 / 65 / 100 | 100 / 100 / 100 / 100 | 100 / 100 / 100 / 100 | 37 / 23 / 28 / 100 | 17 / 0 / 13 / 38 | 10 / 0 / 7 / 18 |
| S-bend (90/90) | 98 / 99 / 99 / 100 | 100 / 100 / 100 / 100 | 100 / 100 / 100 / 100 | 75 / 46 / 73 / 100 | 30 / 0 / 26 / 59 | 40 / 14 / 27 / 45 |
| 105-deg turn | 86 / 83 / 83 / 100 | 100 / 100 / 100 / 100 | 100 / 100 / 99 / 100 | 57 / 33 / 50 / 100 | 25 / 0 / 17 / 38 | 20 / 1 / 18 / 28 |
| 135-deg turn | 87 / 82 / 92 / 100 | 100 / 100 / 100 / 100 | 100 / 100 / 99 / 100 | 74 / 65 / 78 / 100 | 33 / 0 / 30 / 45 | 36 / 6 / 34 / 42 |
| 180-deg turn | 93 / 87 / 97 / 100 | 100 / 100 / 100 / 100 | 100 / 100 / 100 / 100 | 92 / 77 / 92 / 100 | 48 / 0 / 48 / 58 | 52 / 8 / 50 / 67 |
| wall gap 5 cm | 1 / 0 / 0 / 2 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 1 / 0 / 0 / 2 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 |
| wall gap 8 cm | 2 / 0 / 2 / 27 | 1 / 0 / 0 / 1 | 0 / 0 / 0 / 0 | 1 / 0 / 2 / 12 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 |
| wall gap 12 cm | 2 / 0 / 2 / 95 | 1 / 0 / 0 / 1 | 0 / 0 / 0 / 0 | 1 / 0 / 2 / 84 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 |
| width step 2 cm | 2 / 0 / 1 / 2 | 3 / 0 / 1 / 3 | 3 / 0 / 2 / 3 | 4 / 1 / 2 / 4 | 2 / 0 / 1 / 2 | 2 / 0 / 1 / 2 |
| bump 2 cm | 4 / 0 / 2 / 4 | 2 / 0 / 2 / 2 | 2 / 0 / 2 / 2 | 4 / 0 / 2 / 3 | 2 / 0 / 1 / 2 | 2 / 0 / 2 / 2 |
| tilted wall piece | 2 / 0 / 1 / 2 | 1 / 0 / 1 / 1 | 1 / 0 / 1 / 1 | 2 / 0 / 1 / 2 | 1 / 0 / 1 / 1 | 1 / 0 / 1 / 1 |
| crooked start 0-4 deg | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 |
| crooked start 4-8 deg | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 |
| crooked start 8-11 deg | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 |
| crooked start 11-14 deg | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 |
| start beside an open side | 21 / 11 / 21 / 21 | 59 / 67 / 62 / 59 | 43 / 54 / 37 / 43 | 98 / 100 / 99 / 98 | 1 / 0 / 0 / 1 | 1 / 0 / 0 / 1 |
| straight, 1 cm jitter | 2 / 0 / 2 / 2 | 2 / 0 / 1 / 2 | 2 / 0 / 1 / 2 | 2 / 0 / 2 / 2 | 2 / 0 / 1 / 2 | 1 / 0 / 2 / 1 |

### Existing benchmark logs (9 Nov, `docs/results/narrow/bench_*.md`): crashes at 1x by cause, 80 training tracks x 20 runs

| cause (evalrun) | ~ section type | PID | LineFit | LineFit-Hough | NN 5-8-2 | NN-map |
|---|---|---|---|---|---|---|
| curve | corners / turns / S-bends | 215 | 298 | 311 | 181 | 124 |
| spawn | start (mostly o_start_*: open side; 18 cm tracks) | 149 | 138 | 148 | 176 | 23 |
| width_step | width step / alcove opening edge | 84 | 86 | 57 | 128 | 6 |
| gap_edge | wall gap edge | 4 | 5 | 11 | 12 | 6 |
| slant | tilted piece | 11 | 9 | 7 | 4 | 6 |
| shift_bump | bump | 3 | 3 | 3 | 1 | 0 |
| straight_wall | straight wall | 4 | 13 | 14 | 31 | 15 |
| emergency | emergency manoeuvre | 0 | 0 | 0 | 0 | 0 |

**What the table says**

* **Curves are the problem for every controller.** At 1x, corners, S-bends and long turns score 67-98 % for PID,
  100 % for LineFit and LineFit-Hough, 37-92 % for NN 5-8-2. PID, LineFit and LineFit-Hough are just as bad without noise, so the steering law itself
  fails there. NN-map and NN-map wide are 0 % at 0x on every curve but 10-52 % at 1x. All of their 1x curve crashes need the
  wall jitter: without it they are 0 % (wide: 0-14 %), and with the jitter alone they are 7-50 %.
* **Start beside an open side** (`o_start_*` on the real track, runs 55/59) is the second failure for the classic
  controllers and the old NN: NN 98 %, LineFit 59 %, LineFit-Hough 43 %, PID 21 %. NN-map gets 1 %.
* **Crooked starts are not a problem** in a 20 cm corridor. At most 14 deg fits there, and every controller scores 0 % at
  0x and 1x. The "spawn" crashes in the old logs come from the open-side starts and the 18 cm tracks.
  LineFit-Hough is the exception at 2x (12-16 % vs 0-2 % for the others).
* **Gaps, steps, bumps, tilted pieces and 1 cm jitter** cost 0-4 % at 1x. All of those crashes vanish without the wall
  jitter (0-1 %), so here it is the 1 cm wall jitter, not the feature, that brings the wall within reach. At 2x they
  rise to 7-45 % for everyone. The glitch hold matters for gaps: with a 0.15 s hold, PID and NN crash 84-95 % on the
  12 cm gap.
* **The ToF glitch hold protects against corner crashes.** The inner-side reading stays frozen for 0.8-2 s in most
  classic-controller corner crashes, which looked like a cause. Cutting the hold to 0.15 s, though, makes every controller
  *worse* in corners: PID and NN go to 100 %, NN-map from 23-48 % to 33-58 %. Hypothesis tested and **rejected**: the frozen
  reading hides an inner reading that would pull the robot further inside.

## Worst-case track set (for the real floor)

`tracks/failure/worst_cases.txt` lists, per controller, its 4 worst section types plus the worst non-curve section. Print
layouts and build sheets with every wall piece in cm, arc centres and radii, start pose and finish line are in
`tracks/failure/BUILD.md` and `tracks/failure/print/*.svg`. Twelve distinct tracks cover all six controllers.

Every replay is the **typical** 1x crash of that cell: the crash closest to the median crash position of the cell.
It is re-recorded **exactly**: `record --perturb --seed 2000 + S*100003 + k` replays evalrun seed S, trial k
(30/30 reproduce the same crash tick). Open the HTML in a browser and use the panel to see walls, sensor rays and dots,
fitted lines (LineFit) and wheel commands. Signals quoted below: `replays.json` (`metrics` = at the crash, `digest` =
last 1.2 s). "Inner" = the wall on the inside of the turn. Heading error and offset are exact, measured against the local
corridor.

### PID

| track | crash % 1x (0x / 2x) | replay | why it crashes |
|---|---|---|---|
| sec_sbend_l | 98 (100 / 96) | [PID__sec_sbend_l](replays/PID__sec_sbend_l.html) | **Measured:** it starts turning left ~9 cm *before* the arc (heading +5 deg at x 0.71 m, the arc starts at 0.80). It is 17 mm toward the inner wall at +11.5 deg 0.5 s before contact, and touches the inner wall 4 cm into the arc at 3.9 s. As the outer wall comes into view, R falls 0.12 -> 0.10 m while the inner reading stays frozen at 0.145 m (glitch hold, 1.2 s), so L - R grows and the P law turns it in. **Hypothesis:** with only L - R and no look-ahead it cannot hold the outside line a 22 cm radius in 20 cm needs. The outer wheel at the 0.156 m/s cap (53 % of the last second) plays no part: the inner wheel already turns slower. |
| sec_t180_l | 97 (100 / 96) | [PID__sec_t180_l](replays/PID__sec_t180_l.html) | **Measured:** the same early turn-in. +12.8 deg and 11 mm inside 0.5 s before; contact on the inner wall at x 0.85 (5 cm into the arc), 3.85 s. Inner reading frozen 0.8 s. The turn length does not matter: all four PID worst-case curve crashes happen at the arc entry (median crash time 3.8-3.9 s on each). |
| sec_t135_l | 88 (98 / 96) | [PID__sec_t135_l](replays/PID__sec_t135_l.html) | **Measured:** as above. +14.5 deg, 15 mm inside 0.5 s before; inner wall at x 0.85; inner reading frozen 0.95 s. |
| sec_t105_l | 88 (100 / 89) | [PID__sec_t105_l](replays/PID__sec_t105_l.html) | **Measured:** as above. +16.5 deg, 17 mm inside 0.5 s before; inner wall at x 0.85; inner reading frozen 0.8 s. |
| sec_startopen_l_1 | 37 (23 / 42) | [PID__sec_startopen_l_1](replays/PID__sec_startopen_l_1.html) | **Measured:** with the left side open, L reads ~0.31 m against R ~0.31 m (the right wall seen at 45 deg). The robot drifts 6 cm to the left (y +58 mm) at up to +21 deg. When the left wall's free end comes into view (L 0.15 -> 0.08 m) it turns back (-12 deg), but its left front corner catches the free end of the left wall at x 0.75 (2.6 s). **Hypothesis:** the left-right balance has no wall to balance against on the open side, so it centres on the alcove instead of the corridor. |

### LineFit (tilt fixed)

| track | crash % 1x (0x / 2x) | replay | why it crashes |
|---|---|---|---|
| sec_c90_r | 100 (100 / 100) | [LineFit__sec_c90_r](replays/LineFit__sec_c90_r.html) | **Measured:** it hits the inner (right) wall 5 cm into the arc at 4.9 s, at 0.05 m/s with no wheel saturation, and the same happens at 0x (deterministic). 0.5 s before, it points 12 deg into the inner side and is 20 mm toward it. Its own fitted lines say it is only 2-8 deg off parallel. **Hypothesis:** the 0.3 m wall window still holds mostly straight-wall points, so the straight fitted line lags the bend. It steers as if the corridor were still straight while the real wall turns away underneath it (a straight line cannot describe the arc: SUMMARY "corners"). |
| sec_sbend_l | 100 (100 / 100) | [LineFit__sec_sbend_l](replays/LineFit__sec_sbend_l.html) | **Measured:** inner (left) wall 3 cm into the first arc, 4.35 s. 0.5 s before: +15 deg into the inner side, 12 mm inside. The fitted lines read -2 / -8 deg; the inner reading is frozen 0.8 s. **Hypothesis:** the same line lag. |
| sec_t105_l | 100 (100 / 100) | [LineFit__sec_t105_l](replays/LineFit__sec_t105_l.html) | **Measured:** inner wall 3 cm into the arc. +13 deg / 15 mm inside 0.5 s before; lines +2 / -8 deg; inner reading frozen 1.4 s; 0.08 m/s. **Hypothesis:** the line lag. |
| sec_t135_l | 100 (100 / 100) | [LineFit__sec_t135_l](replays/LineFit__sec_t135_l.html) | **Measured:** inner wall 4 cm into the arc. +15 deg / 15 mm inside 0.5 s before; lines -2 / -5 deg; inner reading frozen 1.6 s; 0.06 m/s. **Hypothesis:** the line lag. |
| sec_startopen_l_2 | 79 (100 / 68) | [LineFit__sec_startopen_l_2](replays/LineFit__sec_startopen_l_2.html) | **Measured:** no left line for the whole approach (left side open) and a right line only. It swings to +18 deg toward the open side, ends 6 cm left of the corridor centre, and its nose catches the free end of the left wall at x 0.75 (4.3 s). **Hypothesis:** with one line and an open side reading ~0.3 m, the controller has no left wall to centre against, so it centres on the alcove. |

### LineFit-Hough

| track | crash % 1x (0x / 2x) | replay | why it crashes |
|---|---|---|---|
| sec_c90_r | 100 (100 / 100) | [LineFit_Hough__sec_c90_r](replays/LineFit_Hough__sec_c90_r.html) | **Measured:** inner (right) wall 5 cm into the arc at 4.8 s, and 100 % at 0x as well. 0.5 s before it has no right (inner) line, a heading error of only -4 deg, and is 20 mm inside. In the last 0.5 s it spins hard to the right (right wheel -0.026 m/s, absolute heading -34 deg at contact) into the inner wall, while R reads 0.44 m (the inner ray passes the arc). **Hypothesis:** with the inner line lost it steers on the outer line, which pushes it inward. |
| sec_sbend_l | 100 (100 / 100) | [LineFit_Hough__sec_sbend_l](replays/LineFit_Hough__sec_sbend_l.html) | **Measured:** no inner (left) line 0.5 s before (the inner reading frozen 1.8 s gives no new points); inner wall at x 0.85, heading error +15 deg at contact. **Hypothesis:** the same as c90_r. |
| sec_t105_l | 100 (100 / 100) | [LineFit_Hough__sec_t105_l](replays/LineFit_Hough__sec_t105_l.html) | **Measured:** no inner line; inner reading frozen 1.95 s; +20 deg and 16 mm inside 0.5 s before; left wheel almost stopped (0.004 m/s) at contact. **Hypothesis:** the same as c90_r. |
| sec_t135_l | 100 (100 / 100) | [LineFit_Hough__sec_t135_l](replays/LineFit_Hough__sec_t135_l.html) | **Measured:** no inner line; heading error +10 deg 0.5 s before, then it turns in to +18 deg with the left wheel reversing (-0.014 m/s); inner wall at x 0.85. **Hypothesis:** the same as c90_r. |
| sec_startopen_l_0 | 57 (95 / 46) | [LineFit_Hough__sec_startopen_l_0](replays/LineFit_Hough__sec_startopen_l_0.html) | **Measured:** no left line; it drifts 5 cm toward the open side and its left front corner catches the free end of the left wall at x 0.75 (4.4 s). **Hypothesis:** the same as LineFit. |

### NN 5-8-2 (old)

| track | crash % 1x (0x / 2x) | replay | why it crashes |
|---|---|---|---|
| sec_startopen_l_1 | 100 (100 / 100) | [NN_5_8_2__sec_startopen_l_1](replays/NN_5_8_2__sec_startopen_l_1.html) | **Measured:** it drives *into* the open alcove: 0.5 s before contact it is 76 mm left of the corridor centre at +22 deg, and the front reads 0.04 m at 2.15 s, when it hits the alcove side of the left wall's free end. 100 % at 0x too. **Hypothesis:** a side reading of ~0.3 m reads to the net as "room on this side", so it turns toward it. The 5 inputs carry no memory that would tell an opening from a corridor. |
| sec_t180_l | 98 (100 / 98) | [NN_5_8_2__sec_t180_l](replays/NN_5_8_2__sec_t180_l.html) | **Measured:** unlike PID and LineFit it gets well into the arc (heading 54 deg, x 0.93). Then it touches the inner wall 29 mm inside, with the outer wheel at the 0.156 m/s cap 68 % of the last second and the inner sensor reading 0.31 m (its ray passes the inner arc). **Hypothesis:** the long inner reading makes it turn harder than the arc (the outer wheel is saturated, so the net slows the inner wheel), and it over-rotates into the inner wall. |
| sec_t135_l | 88 (100 / 91) | [NN_5_8_2__sec_t135_l](replays/NN_5_8_2__sec_t135_l.html) | **Measured:** as t180: heading 53 deg at contact, 26 mm inside, outer wheel at the cap 60 % of the last second, inner reading 0.32 m. **Hypothesis:** the same over-rotation. |
| sec_sbend_l | 82 (100 / 91) | [NN_5_8_2__sec_sbend_l](replays/NN_5_8_2__sec_sbend_l.html) | **Measured:** inner wall of the first arc at heading 53 deg, 24 mm inside, outer wheel at the cap 62 %. **Hypothesis:** the same over-rotation. |
| sec_t105_l | 75 (35 / 82) | [NN_5_8_2__sec_t105_l](replays/NN_5_8_2__sec_t105_l.html) | **Measured:** heading 44 deg at contact, 27 mm inside, outer wheel at the cap 60 %, inner reading 0.38 m. This is the only curve where 0x is clearly lower (35 %), so noise pushes a marginal turn over. **Hypothesis:** the same over-rotation. |

### NN-map (committed)

| track | crash % 1x (0x / 2x) | replay | why it crashes |
|---|---|---|---|
| sec_t180_r | 57 (0 / 86) | [NN_map__sec_t180_r](replays/NN_map__sec_t180_r.html) | **Measured:** 0 % at 0x and 0 % at 1x without the wall jitter; 48 % with the jitter alone. It fails late, ~77 deg into the turn at 7.9 s, while tracking the curve well (heading error only -5 deg) but 16-17 mm toward the inner wall for the last 0.5 s, slow (0.08 m/s), no saturation. At the contact point the jittered inner wall is *not* closer than nominal (+0.4 mm). **Hypothesis:** the jittered walls bend the curve the map has seen over its 20 cm history, so the net settles on a line a few mm too far inside. With 11 mm of design clearance that is enough. Not a sensing delay: 0x is 0 % with the same timing. |
| sec_t135_r | 38 (0 / 68) | [NN_map__sec_t135_r](replays/NN_map__sec_t135_r.html) | **Measured:** as t180_r: 70 deg into the turn, -5 deg heading error, 9-10 mm inside 0.5 s before. The jittered inner wall at contact was 7 mm *further away* than nominal. Jitter alone: 30 % on the 135-deg turns. **Hypothesis:** as t180_r, so not a local bulge. |
| sec_sbend_l | 32 (0 / 63) | [NN_map__sec_sbend_l](replays/NN_map__sec_sbend_l.html) | **Measured:** inner wall of the first arc at heading 44 deg (6.4 s), 18-22 mm inside. Here the jittered inner wall at contact stood 16 mm closer than nominal. **Hypothesis:** a local inward bulge the net does not steer around in time; the inner sensor reads 0.34 m (past the arc), so the bulge is seen only by the front-side rays. |
| sec_t105_l | 28 (0 / 51) | [NN_map__sec_t105_l](replays/NN_map__sec_t105_l.html) | **Measured:** inner wall at heading 50 deg, 16-18 mm inside; the jittered wall at contact stood 10 mm closer than nominal. **Hypothesis:** as sbend_l. |
| sec_startopen_l_2 | 5 (0 / 9) | [NN_map__sec_startopen_l_2](replays/NN_map__sec_startopen_l_2.html) | **Measured:** it crashes after 0.65 s and 6.6 cm of driving, still at the start heading (-7.3 deg, aimed at the right wall). The wheel commands differ by only 7 mm/s (0.143 / 0.150), so it hardly turns away. **Hypothesis:** the map history (20 readings, one per cm) is still nearly empty, so the net has too little wall shape to react on. Rare (3/58). |

### NN-map wide (32-32 per-point net)

| track | crash % 1x (0x / 2x) | replay | why it crashes |
|---|---|---|---|
| sec_t180_r | 60 (0 / 95) | [NN_map_wide__sec_t180_r](replays/NN_map_wide__sec_t180_r.html) | **Measured:** the same pattern as committed NN-map: 0 % at 0x, 8 % without the jitter, 50 % with the jitter alone. Contact 78 deg into the turn at 7.5 s, heading error -5 deg, 21 mm inside for the last 0.5 s, no saturation. **Hypothesis:** as NN-map t180_r. The wider per-point net does not make it more robust to wall jitter in long turns (60 vs 57 %). |
| sec_sbend_r | 47 (0 / 84) | [NN_map_wide__sec_sbend_r](replays/NN_map_wide__sec_sbend_r.html) | **Measured:** it gets through the first (right) arc and hits the inner (left) wall of the second arc at 8.0 s, heading 13-14 deg too far into it, 15 mm inside. The jittered wall at contact stood 13 mm closer than nominal; the inner reading frozen 0.65 s. **Hypothesis:** a local bulge in the second arc, after a heading change from right to left. |
| sec_t135_r | 45 (0 / 77) | [NN_map_wide__sec_t135_r](replays/NN_map_wide__sec_t135_r.html) | **Measured:** 60 deg into the turn, -10 deg heading error, 10-12 mm inside; the jittered wall at contact stood 6 mm closer. **Hypothesis:** as NN-map. |
| sec_t105_l | 23 (0 / 53) | [NN_map_wide__sec_t105_l](replays/NN_map_wide__sec_t105_l.html) | **Measured:** inner wall at heading 41 deg, 17-22 mm inside; the wall at contact stood 10 mm closer. **Hypothesis:** as NN-map. |
| sec_bump_l | 5 (0 / 22) | [NN_map_wide__sec_bump_l](replays/NN_map_wide__sec_bump_l.html) | **Measured:** perfectly centred (-0.7 mm, +0.5 deg) at full speed (outer wheel at the cap 62 % of the last second). Its left front corner touches the leading face of the 2 cm bump (jitter put the bump 6 mm further in than nominal), with almost no steering before contact (0.152 / 0.139 m/s). **Hypothesis:** the left 45 deg sensor reaches the bump face only ~3 cm (~0.2 s) before the nose does, too late at 0.15 m/s. Rare (3/60). |

## Conclusions

1. **Fix order for the real floor:** curves first, for everyone. Corners, S-bends and long turns are 67-100 % for PID, LineFit and
   LineFit-Hough even at 0x, 37-92 % for the old NN, and still 10-60 % for NN-map at 1x. Next comes the start beside an open
   side for NN 5-8-2, LineFit, LineFit-Hough and PID (21-98 %). Everything else is under 5 % at 1x.
2. **PID / LineFit / LineFit-Hough** fail at the *entry* of every curve (contact 3-5 cm into the arc on the inner wall,
   3.8-5.4 s). PID turns in ~9 cm early. The LineFit variants believe they are parallel (lines within 8 deg) while really
   13-15 deg into the inner side. **NN 5-8-2** gets ~45-55 deg into the turn and over-rotates into the inner wall with the
   outer wheel saturated. **NN-map** fails late in long turns, and only when the walls are jittered.
3. **NN-map's remaining curve crashes are a wall-shape robustness problem, not a sensing / timing one:** 0 % without
   wall jitter, 10-50 % with only the 1 cm wall jitter, and the jittered corners stay passable (static check). Training
   with more wall jitter on curves is the obvious next experiment (not done here).
4. The **ToF glitch hold** (0.12 m / 2.0 s, same in firmware) protects in corners and gaps. Do not shorten it.
5. **Crooked starts up to 14 deg** (all that 20 cm allows) never crash at 1x. The "spawn" crashes in the old benchmark
   come from starting beside an open side.

## Reproduce

```
python tools/gen_failure_tracks.py
python tools/exp/failure_analysis.py eval      # ~3.5 min on 4 cores
python tools/exp/failure_analysis.py decomp    # ~3.5 min
python tools/exp/failure_analysis.py replays   # typical crash per controller x worst track, exact re-run
python tools/exp/failure_analysis.py print     # tracks/failure/BUILD.md + print/*.svg
python tools/exp/failure_analysis.py report    # tables.md, tables.json, crash_by_section.csv
cd PID && g++ -std=c++17 -O2 -fopenmp -I. ../tools/exp/fa_feasible.cpp -o fa_feasible && ./fa_feasible <tracks> 3 20 1
```

Tool changes (simulator side only): `evalrun --crashlog` (one line per crash), `record --perturb` (same wall jitter and rng
stream as evalrun, so a replay reproduces an evaluation run exactly).
