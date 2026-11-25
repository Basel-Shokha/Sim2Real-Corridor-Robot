# Straight corridors only: all methods compared (Nov 2026)

The supervisor's original task: drive down a **straight corridor**. Every controller runs **as currently trained**
(nothing retrained): PID, LineFit, LineFit-Hough, NN 5-8-2, NN-LineFit, NN-map, NN-map wide.

## Setup

**Tracks** (`tools/gen_straight_tracks.py`, fixed seeds, files in `tracks/straight/`). Straight corridors, 7.0 m long,
widths **18, 20** (our real track), **25, 30, 40 cm** (wider corridors students may build). For each width:

* `s<W>_perfect`: two perfect straight walls;
* `s<W>_err`: the existing wall-error model (`gen_narrow_tracks.build`, the same as the `w20_*` training tracks):
  6 crooked boards (slant, ±1.2 cm), 6 objects on the wall (bump, 0.8-2 cm in over 6-15 cm), 6 missing wall pieces
  (gap / opening, 5-12 cm), plus 2 width steps (±1-2 cm over 5 cm and back after 40-80 cm, `Path.straight(to_width=)`,
  the size of the A3 steps). The free width may drop at most 2 cm below nominal (as in `gen_w20_tracks`), never below 17 cm.
  The first 0.9 m is kept free of errors (as in the generator);
* each also **reversed** (`gen_reversed_tracks.reverse`, as for the training set): 20 tracks.

**Starts.** Trial 0 of seed 0 uses the track file's start; every other run a random start (`Spawn.hpp`, the same draw
for every method): heading between 1/3 and 1 x the largest that fits the width (capped at 30 deg, the repo's rule:
steeper starts aim at a wall and would need a turn in place), lateral offset anywhere it fits, at least 10 mm from
every wall (the track generator's rule). The main benchmark keeps 20 mm and uses half the lateral room; with that,
every 18 cm start would be straight and centred, so here the limit is "what fits". Largest starts that result:

| width | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| largest start heading | 6.6 deg | 14.2 deg | 29.9 deg | 30 deg (cap) | 30 deg (cap) |
| largest start offset from centre | ~9 mm | ~17 mm | ~39 mm | ~64 mm | ~114 mm |

**Runs.** Same budget as the main benchmark (`tools/exp/common.py`): **3 evaluation seeds x 10 runs per track**, noise
**0x / 1x / 2x** on every track (1x = the measured robot noise, `error_params.txt`; it also jitters the walls by
std 10 mm per 30 cm knot at 1x). Every cell of every table = 2 tracks (forward + reversed) x 30 = **60 runs**.
± = standard deviation of the crash % between the 3 seeds. Run limit 240 s.

**Tick.** Main results: **25 ms control period** (`control_period_s 0.025` in every folder's `sim_config.txt`, the
`firmware/robot_fw` timing, the same as the main benchmark). Repeated at the **68 ms** clocks of
`firmware/robot_fw_run25_nnmap` (`tools/nnmap_run25.py` overrides: 68 ms tick, steer step 0.03, ToF age spread 44 ms);
there NN-map uses its 68 ms model (`NNMap/best_nnmap_model_run25.txt`), every other method its normal model
(no 68 ms model exists for them).

**Metrics** (`tools/straight/straight_report.py`):

1. crash %: runs that touched a wall / all runs;
2. centring: mean |distance of the axle from the nominal centre line| and its RMS, mm, over every driving tick of the
   **non-crashed runs only** (start included). It is measured against the nominal line; at 1x / 2x the jittered walls
   themselves are up to ~1 / ~2 cm off it;
3. heading wobble: RMS of (heading - corridor direction), deg, same ticks;
4. mean forward speed: distance along the corridor / run time, m/s, non-crashed runs;
5. time to settle: median over non-crashed runs of the first time from which |distance from centre| <= 10 mm holds for
   1 s (a run that never settles counts as infinitely long; "never" = more than half never settled).

Reproduce: `python tools/gen_straight_tracks.py`, `python tools/straight/straight_bench.py run --tick 25` (and `--tick 68`),
`... traj --tick 25`, `python tools/straight/straight_report.py` (~20 min per tick on 4 cores). Raw per-run results:
`runs_25ms.csv`, `runs_68ms.csv`.

## Main table: crash %, walls with errors, 1x noise, 25 ms tick

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 86.7 ± 2.4 | 38.3 ± 8.5 | 1.7 ± 2.4 | **0.0** ± 0.0 | **0.0** ± 0.0 |
| LineFit | 88.3 ± 2.4 | **21.7** ± 8.5 | 1.7 ± 2.4 | 18.3 ± 2.4 | 3.3 ± 2.4 |
| LineFit-Hough | 88.3 ± 2.4 | **21.7** ± 11.8 | **0.0** ± 0.0 | 1.7 ± 2.4 | 5.0 ± 4.1 |
| NN 5-8-2 | 90.0 ± 4.1 | 26.7 ± 4.7 | **0.0** ± 0.0 | **0.0** ± 0.0 | **0.0** ± 0.0 |
| NN-LineFit | 86.7 ± 4.7 | 65.0 ± 10.8 | 65.0 ± 10.8 | 36.7 ± 2.4 | 66.7 ± 4.7 |
| NN-map | **76.7** ± 8.5 | 31.7 ± 4.7 | 3.3 ± 4.7 | 3.3 ± 2.4 | 3.3 ± 4.7 |
| NN-map wide | 83.3 ± 2.4 | 26.7 ± 6.2 | 8.3 ± 8.5 | 26.7 ± 8.5 | 38.3 ± 4.7 |

Crash %, **perfect walls**, 1x noise, 25 ms:

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 1.7 | 0.0 | 0.0 | 0.0 | 0.0 |
| LineFit | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| LineFit-Hough | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| NN 5-8-2 | 1.7 | 0.0 | 0.0 | 0.0 | 0.0 |
| NN-LineFit | 23.3 | 50.0 | 53.3 | 21.7 | 16.7 |
| NN-map | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 |
| NN-map wide | 0.0 | 0.0 | 15.0 | 18.3 | 6.7 |

Same main table at the **68 ms** tick (walls with errors, 1x):

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 81.7 ± 2.4 | 30.0 ± 10.8 | 8.3 ± 2.4 | 1.7 ± 2.4 | 1.7 ± 2.4 |
| LineFit | 86.7 ± 2.4 | 26.7 ± 6.2 | 0.0 ± 0.0 | 5.0 ± 7.1 | 3.3 ± 2.4 |
| LineFit-Hough | 85.0 ± 7.1 | 28.3 ± 9.4 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| NN 5-8-2 | 93.3 ± 2.4 | 25.0 ± 4.1 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | 81.7 ± 6.2 | 65.0 ± 14.7 | 71.7 ± 4.7 | 35.0 ± 4.1 | 25.0 ± 7.1 |
| NN-map (68 ms model) | 81.7 ± 2.4 | 35.0 ± 12.2 | 0.0 ± 0.0 | 0.0 ± 0.0 | 21.7 ± 10.3 |
| NN-map wide | 85.0 ± 0.0 | 30.0 ± 10.8 | 13.3 ± 8.5 | 31.7 ± 8.5 | 23.3 ± 6.2 |

**Full tables for every metric** (method x walls x noise rows, width columns):
[`tables_25ms.md`](tables_25ms.md) (main) and [`tables_68ms.md`](tables_68ms.md).

### Centring, heading wobble, speed, settle: 1x noise, 25 ms (non-crashed runs)

Mean |distance from centre|, mm:

| method | walls | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|
| PID | perfect | 4.9 | 5.0 | 5.3 | 5.6 | 6.6 |
| LineFit | perfect | 5.0 | 5.0 | 5.2 | 5.6 | 6.8 |
| LineFit-Hough | perfect | 5.3 | 5.3 | 5.4 | 5.8 | 7.8 |
| NN 5-8-2 | perfect | 5.3 | 5.7 | 6.5 | 9.3 | 17.1 |
| NN-LineFit | perfect | 5.3 | 5.7 | 13.2 | 36.9 | 74.3 |
| NN-map | perfect | 4.8 | 4.8 | 4.7 | 5.2 | 17.6 |
| NN-map wide | perfect | 4.7 | 4.9 | 5.4 | 17.9 | 77.5 |
| PID | errors | 4.5 | 4.8 | 5.0 | 6.0 | 7.4 |
| LineFit | errors | 4.5 | 5.1 | 5.4 | 6.3 | 7.9 |
| LineFit-Hough | errors | 4.8 | 5.2 | 5.3 | 6.1 | 7.9 |
| NN 5-8-2 | errors | 4.5 | 5.5 | 7.0 | 9.5 | 15.2 |
| NN-LineFit | errors | 4.5 | 5.0 | 8.3 | 34.6 | 82.5 |
| NN-map | errors | 4.3 | 4.7 | 4.6 | 5.7 | 14.4 |
| NN-map wide | errors | 4.5 | 4.8 | 5.4 | 17.6 | 77.2 |

Without noise (0x) the differences are clearer, e.g. perfect walls 18 / 20 / 25 / 30 / 40 cm: NN-map 0.6 / 0.7 / 0.9 /
1.1 / 12.0 mm, PID 1.5 / 1.7 / 2.1 / 2.5 / 3.7, LineFit 1.5 / 1.6 / 2.1 / 2.6 / 3.7, LineFit-Hough 2.3 / 2.3 / 2.9 / 3.4 / 4.8,
NN 5-8-2 1.7 / 1.6 / 3.7 / 7.0 / 13.9 mm (`tables_25ms.md`, 2a).

Heading wobble (RMS heading error), deg:

| method | walls | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|---|
| PID | perfect | 0.7 | 1.2 | 2.2 | 2.4 | 2.7 |
| LineFit | perfect | 0.5 | 0.9 | 1.6 | 1.9 | 2.4 |
| LineFit-Hough | perfect | 0.5 | 1.0 | 1.6 | 1.9 | 2.2 |
| NN 5-8-2 | perfect | 0.6 | 1.0 | 2.1 | 2.5 | 3.1 |
| NN-LineFit | perfect | 0.7 | 1.5 | 2.8 | 3.8 | 4.1 |
| NN-map | perfect | 0.6 | 1.0 | 1.9 | 2.5 | 3.5 |
| NN-map wide | perfect | 0.6 | 1.0 | 2.9 | 4.3 | 5.3 |
| PID | errors | 1.4 | 2.0 | 2.7 | 3.1 | 3.4 |
| LineFit | errors | 1.5 | 2.1 | 2.5 | 2.9 | 5.9 |
| LineFit-Hough | errors | 1.5 | 1.9 | 2.2 | 2.4 | 3.4 |
| NN 5-8-2 | errors | 1.5 | 2.0 | 2.7 | 2.9 | 3.6 |
| NN-LineFit | errors | 1.5 | 1.9 | 2.9 | 4.4 | 5.6 |
| NN-map | errors | 1.4 | 1.8 | 2.4 | 3.0 | 4.4 |
| NN-map wide | errors | 1.4 | 1.8 | 3.0 | 4.9 | 6.5 |

(The wobble includes turning out of the crooked start, so it grows with the start heading, i.e. with the width.)

Mean forward speed, m/s: 0.139-0.151 for every method, width and wall type at 1x (PID the slowest, 0.139-0.143;
LineFit-Hough and NN 5-8-2 the fastest, 0.146-0.151). At the 68 ms tick: 0.087-0.103 m/s.

Time to settle within 1 cm, s, median (in brackets: % of non-crashed runs that settled at all), walls with errors:

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 0.0 (100 %) | 0.1 (100 %) | 0.7 (100 %) | 1.8 (100 %) | 2.9 (100 %) |
| LineFit | 0.0 (100 %) | 0.1 (100 %) | 1.4 (100 %) | 1.4 (100 %) | 2.9 (100 %) |
| LineFit-Hough | 0.0 (100 %) | 0.2 (100 %) | 1.3 (100 %) | 1.8 (100 %) | 3.5 (100 %) |
| NN 5-8-2 | 0.0 (100 %) | 0.2 (100 %) | 0.6 (100 %) | 1.7 (100 %) | 3.3 (100 %) |
| NN-LineFit | 0.0 (100 %) | 0.3 (100 %) | 1.1 (100 %) | 17.5 (68 %) | 34.8 (55 %) |
| NN-map | 0.0 (100 %) | 0.2 (100 %) | 0.7 (100 %) | 1.3 (100 %) | 4.8 (100 %) |
| NN-map wide | 0.0 (100 %) | 0.2 (100 %) | 1.8 (100 %) | 5.8 (95 %) | never (3 %) |

At 18 and 20 cm the start offset that fits is at most ~9 / ~17 mm, so most starts are already within 1 cm: the settle
time says little at those widths.

## Plots

* `crash_vs_width.png`: crash % vs width per method, perfect walls and walls with errors, 1x, 25 ms.
* `centring_vs_width.png`: mean |distance from centre| vs width per method, same cells, non-crashed runs.
* `trajectories_20cm_errors.png`: one run per method on the 20 cm track with errors, 1x, the same crooked start
  (seed 0, run 2: 2 of 7 methods crash, about the average for this cell); the walls as jittered in that run, the body
  drawn where it touched.

![crash vs width](crash_vs_width.png)
![centring vs width](centring_vs_width.png)
![trajectories](trajectories_20cm_errors.png)

## What we see (25 ms unless stated)

* **Perfect walls.** PID, LineFit, LineFit-Hough, NN 5-8-2 and NN-map crash in 0-1.7 % of runs at every width and every
  noise level up to 1x. NN-LineFit crashes in 17-53 % (1x) and NN-map wide in 7-18 % at 25-40 cm; 96 of NN-LineFit's 99
  and all 24 of NN-map wide's crashes at 1x are classified "spawn" (within 4 s and 0.4 m of the start).
* **18 cm with wall errors** is crashed in 77-90 % of runs by every method at 1x and in 100 % at 2x; in 41 of the 60
  runs at 1x all seven methods crashed. Without noise the same tracks give 0-5 % (PID, LineFit, NN 5-8-2, NN-map),
  12 % NN-LineFit, 33 % LineFit-Hough, 50 % NN-map wide. Most 18 cm crashes are at the end of a missing wall piece
  (gap_edge, 19-35 per method) or a crooked board (slant, 9-14).
* **20 cm with wall errors, 1x:** LineFit and LineFit-Hough 21.7 %, NN 5-8-2 and NN-map wide 26.7 %, NN-map 31.7 %,
  PID 38.3 %, NN-LineFit 65.0 %. The seed spread is 5-12 points, so only PID and NN-LineFit stand apart from the rest.
  At 2x every method crashes in 80-97 % of runs at 20 cm.
* **25-40 cm with wall errors, 1x:** PID and NN 5-8-2 0-1.7 %, LineFit-Hough 0-5 %, NN-map 3.3 %. LineFit crashes in
  18.3 % at 30 cm (all 11 crashes at the start, "spawn"). NN-map wide 8-38 % and NN-LineFit 37-67 % at every wide width.
* **Most centred:** at 18-25 cm all methods are within 4.3-5.7 mm at 1x, except NN 5-8-2 at 25 cm (6.5-7.0) and NN-LineFit at 25 cm (8.3-13.2). Without noise NN-map
  is the most centred (0.6-1.1 mm at 18-30 cm, perfect walls), LineFit-Hough the least of the classic methods
  (2.3-3.4 mm). At 40 cm the classic methods stay at 6.6-7.9 mm (1x); NN 5-8-2 and NN-map are at 14-18 mm, NN-map wide
  and NN-LineFit at 74-83 mm.
* **Wobble:** LineFit and LineFit-Hough have the lowest RMS heading error on perfect walls (0.5-2.4 deg); NN-map wide the
  highest at 25-40 cm (2.9-6.5 deg). LineFit on the 40 cm track with errors: 5.9 deg (other classic methods 3.4-3.6).
* **Settling (25-40 cm):** PID, LineFit, LineFit-Hough, NN 5-8-2 and NN-map settle within 1 cm in every non-crashed run,
  median 0.6-4.8 s. NN-LineFit does not settle in 32-45 % of runs at 30-40 cm; NN-map wide settles in 3 % at 40 cm.
* **Speed:** 0.139-0.151 m/s for every method (25 ms); on the error tracks every method is at most 0.006 m/s slower than on
  perfect walls.
* **68 ms tick** (walls with errors, 1x), compared with 25 ms: PID 25 cm 8.3 vs 1.7 %; LineFit 30 cm 5.0 vs 18.3 %;
  NN-LineFit 40 cm 25.0 vs 66.7 %; NN-map wide 40 cm 23.3 vs 38.3 %; NN-map (68 ms model) 40 cm 21.7 vs 3.3 %, and
  31 mm off centre on average (25 ms: 14 mm). Every other cell differs by at most 8.3 points, within the seed spread of that
  cell. LineFit on the 40 cm track with errors at 0x: in 13 of 30 runs it turned back near the start
  and drove until the 240 s limit (no crash, no finish). Speeds are 0.087-0.103 m/s.
