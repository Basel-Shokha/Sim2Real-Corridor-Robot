# Design experiments at the current robot values (track 118 mm, 36 ms) — Nov 28 2026

Same experiments and short budgets as `docs/results/at36`, rerun at `tools/exp/startrule.py SETUP` (36 ms tick, track 118 mm,
enc 8340.4 ticks/rev, wheel_ff 2.7 / 15, cs_v_min 0.0115). Scripts: `tools/exp/at118.py`, `tools/exp/typical118.py`.
Crash % (main tracks unless noted).

## LineFit window (`linefit_window/window_sweep.csv`)

| window (m) | 0x | 1x | 2x |
|---|---|---|---|
| 0.1 | 65.2 | 81.6 | 94.8 |
| 0.2 | 34.8 | 43.3 | 69.0 |
| **0.3** | 34.1 | **38.2** | 64.8 |
| 0.5 | 34.3 | 39.7 | 69.8 |
| 0.8 | 33.6 | 46.7 | 75.4 |

Best stays 0.3 m (as at 36 ms / 124.9 mm).

## NN 5-8-2 versions (`steer_speed/`)

| version | 0x | 1x | 2x |
|---|---|---|---|
| base | 27.9 | 40.8 | 66.8 |
| b1 | 30.2 | 41.8 | 69.4 |
| tof | 31.3 | **37.4** | 62.4 |
| prevtof | 22.7 | 38.8 | 67.5 |

## NN-map history / NN-LineFit vs NN-map, same budget (`nnmap_models/`)

| model | train 0x / 1x / 2x | held-out 0x / 1x / 2x |
|---|---|---|
| NN-map base | 2.7 / 12.1 / 49.7 | 0.0 / 14.4 / 62.3 |
| NN-map K25 | 1.8 / 11.9 / 51.7 | 0.0 / 14.5 / 66.3 |
| NN-map D30 | 1.9 / 11.4 / 50.1 | 0.0 / 13.7 / 65.6 |
| NN-map D40 | 2.3 / 12.0 / 51.5 | 0.2 / 16.8 / 66.1 |
| NN-LineFit (same budget) | 11.1 / 24.5 / 60.7 | 18.0 / 33.3 / 75.3 |

NN-map stays far ahead of NN-LineFit at the same budget; the history variants are within noise of base.

## Teacher on w20_s (`teacher_w20s/teacher.json`)

0x: 0 / 20 crashes, 1x: 8 / 20. No trained controller passes w20_s at 0x (60 / 60 crashes each); at 1x only NN-map
sometimes does (46 / 60 crashes). Every other controller: 59–60 / 60.

## NN-map, all 82 tracks, no noise (`nnmap_full0x/README.md`)

83 crashes / 4 920 runs: w20_s 60 (one curve), w20_bend_r_rev 15 (bad starts), w20_s_rev 5, tight_broken1 2,
n_straight_short2 1.

## Typical crash per controller, final models (`typical_crashes.md`, `replays/`)

Worst section type at 1x and its worst track. The crash nearest the median crash place, recorded twice with the same seed:
normal, and "faster x1.5" (battery_v 8.05 → 12.075 V, exp_wheel_max_mps 0.234, --top-speed 0.234). All 7 normal recordings
reproduce the benchmark crash to the tick.

| controller | worst type (1x) | track | normal | x1.5 |
|---|---|---|---|---|
| PID (gap rule) | S-bend 90 % | sec_sbend_l | crash 4.61 s | crash 3.49 s |
| LineFit | 90° corner R 100 % | sec_c90_r | crash 6.77 s | crash 5.62 s |
| LineFit-Hough | 180° turn 100 % | sec_t180_l | crash 6.30 s | crash 4.54 s |
| LineFit-RANSAC | 90° corner R 100 % | sec_c90_r | crash 6.44 s | crash 5.33 s |
| NN-LineFit | 180° turn 100 % | sec_t180_l | crash 7.88 s | crash 7.38 s |
| NN 5-8-2 | start beside an open side 97.7 % | sec_startopen_l_0 | crash 2.56 s (spawn) | crash 2.12 s |
| NN-map | 180° turn 25.8 % | sec_t180_r | crash 7.78 s | crash 4.50 s |
