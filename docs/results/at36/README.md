# The design experiments again at the robot's real timing (36 ms tick)

**What.** Every experiment rerun with its ORIGINAL short "same budget" recipe, tracks, seeds and evaluation budget. Only
the timing changes, to the NN-map 36 ms setup (`tools/exp/nnmap_36ms.py` T36: ToF period and control tick 36 ms,
reading age 13-41 ms, smoothing 0.0159 per tick).

**How.** `python tools/exp/at36.py <the original command>`: it merges T36 into every work folder and writes into this
folder instead of over the 25 ms results.

**Where it ran.** Kaggle allows 5 CPU sessions at once:
- Kaggle: the RANSAC retraining, the NN-map history variants (base + K25 in one session, D30 + D40 in another), and the
  NN 5-8-2 versions "ToF only" and "+ previous ToF";
- locally: everything else.

± = std between the 3 evaluation seeds. The 25 ms numbers are the report's.

## 1. NN-map, straight corridors, mode B (crash %, 25 ms old model → 36 ms new main model)

| walls | noise | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| perfect | 0x | 0 ± 0 → **0 ± 0** | 0 ± 0 → **0 ± 0** | 0 ± 0 → **0 ± 0** | 0 ± 0 → **0 ± 0** |
| perfect | 1x | 0 ± 0 → **0 ± 0** | 0 ± 0 → **0 ± 0** | 0 ± 0 → **0 ± 0** | 0 ± 0 → **0 ± 0** |
| perfect | 2x | 2 ± 3 → **5 ± 5** | 0 ± 0 → **3 ± 3** | 0 ± 0 → **2 ± 3** | 0 ± 0 → **3 ± 6** |
| errors | 0x | 0 ± 0 → **0 ± 0** | 0 ± 0 → **0 ± 0** | 2 ± 3 → **2 ± 3** | 0 ± 0 → **22 ± 8** |
| errors | 1x | 32 ± 6 → **25 ± 9** | 3 ± 6 → **2 ± 3** | 3 ± 3 → **2 ± 3** | 3 ± 6 → **52 ± 16** |
| errors | 2x | 83 ± 8 → **87 ± 8** | 18 ± 23 → **13 ± 3** | 2 ± 3 → **15 ± 10** | 3 ± 6 → **63 ± 19** |

**Conclusion change at 40 cm with wall errors:** 3 → 52 % at 1x, and 0 → 22 % even at 0x.
- This is the new 36 ms model, not the tick: the previous model run at 36 ms gives 32 ± 8 / 3 ± 6 / 3 ± 3 / 2 ± 3 % at 1x
  (errors, 20 / 25 / 30 / 40 cm).
- So the retrained model lost the 40 cm robustness that the old one had by chance. Wide corridors are outside every
  controller's training set (18-20 cm).
- 20-30 cm are unchanged or better.

## 2. LineFit window length (1x crash %)

| window | 25 ms, 1x | 36 ms, 1x |
|---|---|---|
| 0.1 m | 85.0 ± 1.6 | **82.8 ± 2.5** |
| 0.2 m | 43.1 ± 0.2 | **43.9 ± 0.3** |
| 0.3 m | 38.2 ± 1.1 | **38.7 ± 0.5** |
| 0.5 m | 39.6 ± 0.3 | **41.1 ± 1.1** |
| 0.8 m | 43.6 ± 0.1 | **48.1 ± 0.5** |

**No change:** 0.3 m is still best.

## 3. NN 5-8-2 versions (1x crash %, training tracks; imitation of the PID + 3 DAgger rounds + GA 15 generations)

| version | 25 ms, 1x | 36 ms, 1x | speed 36 ms (m/s) |
|---|---|---|---|
| current: 3 ToF + 2 wheel speeds -> 2 wheel speeds | 42.4 ± 0.9 | **36.5 ± 0.8** | 0.123 |
| outputs (speed, turn) | 42.5 ± 0.9 | **43.6 ± 1.7** | 0.124 |
| 3 ToF only, no encoders | 38.9 ± 0.7 | **40.2 ± 1.5** | 0.125 |
| + previous ToF readings | 36.2 ± 0.5 | **40.7 ± 0.5** | 0.126 |

**Conclusion changes.**
- At 25 ms "+ previous ToF" was best (36.2 vs 42.4 %). At 36 ms the **current version is best** (36.5 %), and the
  previous readings no longer help (40.7 %).
- ToF-only is still no worse than with encoders, within about 2 points.
- (speed, turn) outputs are still no gain.
- The NN at 36 ms drives slower (0.123-0.126 vs 0.144-0.148 m/s).

## 4. NN-LineFit vs NN-map, same short budget

| design (same short budget) | training tracks 1x, 25 ms | **36 ms** | hidden hr_* 1x, 25 ms | **36 ms** |
|---|---|---|---|---|
| NN-map (`base`) | 13.9 ± 1.1 | **15.3 ± 1.2** | 16.9 ± 2.2 | **20.4 ± 3.0** |
| NN-LineFit | 25.1 ± 1.1 | **25.0 ± 0.6** | 32.7 ± 1.6 | **35.0 ± 2.7** |

**No change:** NN-LineFit is far behind NN-map on both sets.

## 5. NN-map history length (hidden-track crash %, 1x)

| history | hidden hr_* 1x, 25 ms | **36 ms** | training 1x, 36 ms |
|---|---|---|---|
| 20 readings (1 cm, ~20 cm) | 16.9 ± 2.2 | **20.4 ± 3.0** | 15.3 ± 1.2 |
| 25 readings (~25 cm) | 18.9 ± 2.0 | **20.4 ± 1.7** | 14.1 ± 0.1 |
| 20 readings over 30 cm | 21.2 ± 2.1 | **20.6 ± 0.9** | 15.0 ± 0.9 |
| 20 readings over 40 cm | 21.0 ± 0.5 | **21.8 ± 1.4** | 14.5 ± 0.8 |

**Conclusion change:** at 36 ms all four windows tie on the hidden tracks (20.4-21.8 %, inside the seed spread). The
20-reading window is no longer clearly best (at 25 ms it was 16.9 vs 18.9-21.2 %); keeping 20 is still fine.

## 6. The planning teacher alone at NN-map's crash spot on `w20_s`

`train --phase teacher` on `w20_s` only, t-ref 0.11, t-look 0.04, t-plan 1, t-centre 3, 20 runs. The evaluation draw
is fixed (seed 2000), so there is no seed spread.

| noise | 25 ms | **36 ms** |
|---|---|---|
| 0x | 100 % (20/20) | **100 % (20/20)** |
| 1x | 60 % (12/20) | **55 % (11/20)** |

The teacher itself cannot pass that bend reliably: 55-60 % at 1x, 100 % without noise. NN-map crashes there in every
0x run as well (60/60, `docs/results/nnmap_36ms/full0x`).

## 7. LineFit-RANSAC

Retrained at 36 ms with its own recipe (`tools/exp/constspeed_train.py`: grid of 216 points, best 10 re-scored,
GA), every evaluation at 36 ms: **209 min** on Kaggle (grid 58 min, GA 40 generations). The GA checkpoint of
generation 10 won. It is **better at 36 ms, so it replaces** `LineFit/best_linefit_model_ransac_constspeed.txt`.

| | main 0x | main 1x | main 2x | hidden hr_* 1x | section tracks 0x / 1x / 2x |
|---|---|---|---|---|---|
| 25 ms model at 25 ms (report) | 28.9 ± 1.1 | 40.2 ± 0.8 | 68.0 ± 2.2 | 35.0 ± 1.4 | 24.6 / 25.7 / 31.7 |
| 25 ms model at 36 ms | 30.6 ± 0.3 | 41.8 ± 0.3 | 69.8 ± 2.2 | 37.8 ± 0.8 | 27.1 / 27.1 / 34.5 |
| **36 ms retrained** | **26.6 ± 0.5** | **38.0 ± 1.1** | **67.9 ± 1.9** | **36.9 ± 1.7** | **23.6 / 25.2 / 30.9** |

The firmware does not run RANSAC (`newest_firmware` has PID / LineFit / LineFit-Hough), so its defaults are unchanged:
`gen_fw_constspeed.py` regenerates an identical file. The equivalence tests (all PASS) and the host compile check
(OK) were rerun. All classic controllers' tables: `docs/results/classic_36ms/tables.md`.

## Files

- `straight_nnmap/runs_B_*.csv`: item 1
- `linefit_window/window_sweep.csv`: item 2
- `steer_speed/nn_*.json`, `model_nn_*.txt`: item 3
- `nnmap_models/eval_*.json`, `*.txt`, `*.json`: items 4 and 5

**Training time:** NN-map variants 24-29 min each (Kaggle); NN-LineFit 0.8 min; NN 5-8-2 versions 4-13 min each (plus the shared PID-imitation data collection).
