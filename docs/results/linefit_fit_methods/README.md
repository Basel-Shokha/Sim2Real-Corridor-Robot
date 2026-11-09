# JOB 2: line-fitting method - least squares vs Hough vs RANSAC

**What.** The same LineFit (odometry, wall points, steering law, tilt fix), only the fitting step swapped:
* **TLS** - total least squares + one outlier refit (today's LineFit);
* **Hough** - every point votes for the lines through it, best pair of parallel walls wins, inliers refitted
  (`LineFitHough/`, band and search window trainable);
* **RANSAC** - new (`fit_method 2` in a LineFit model): ~50 random 2-point lines per side, the one with the most points
  within `ransac_thr_m` (trainable) wins, TLS refit on its inliers.

**How.** `python tools/exp/job245_train.py fit` on Kaggle (`str-exp-fit`). Same budget for each: grid k_heading {0.32,
0.56, 1, 1.8} x k_center {2, 3.5, 6, 10} x window {0.2, 0.3, 0.45 m} = 48 points (72 real-width tracks, 1x, 5 runs, selection
seed 7), then the GA (`train.cpp`, 15 generations = 280 800 episodes) from the grid winner; the better of the two (seed 7)
is kept. Report: 72 tracks, 0x/1x/2x, seeds 0/1/2 x 10 runs (2 160 runs per cell, CI ± 2 points). Tilt: `tools/linefit_tilt`
on 12 straight 18/19 cm tracks, start-up included, 5 runs each. Compute time: `tools/exp/fit_bench.cpp`, Observe + Control per
tick replayed from recorded runs, one thread on the Kaggle CPU (Xeon ~2.2 GHz); the ESP32 figure multiplies it by 30-50
(240 MHz single-issue FPU vs a desktop core) - an ESTIMATE, to be measured with the firmware's `compute_us`.

## Numbers (`fit_methods.csv`, models `model_<method>.txt`)

| method | 0x | 1x | 2x | rms tilt 0x / 1x (deg) | heading std / lateral std (1x) | host us/tick (median / p99) | ESP32 est. ms/tick |
|---|---|---|---|---|---|---|---|
| TLS (today) | 35.9 ± 0.4 | 39.5 ± 0.6 | **65.0 ± 2.0** | 0.89 / 1.84 | 4.7 deg / 11.8 mm | **8 / 15** | **0.3-0.4** |
| Hough | **32.4 ± 0.1** | **36.7 ± 1.4** | 70.1 ± 1.7 | 0.93 / 1.73 | **3.8 deg** / 11.2 mm | 93 / 141 | 3-5 |
| RANSAC | 32.7 ± 0.5 | 38.1 ± 1.1 | 66.0 ± 1.8 | 0.89 / 1.76 | 3.9 deg / **9.9 mm** | 48 / 81 | 1.5-2.5 |

The GA did not beat the grid winner for any method (selection on seed 7: TLS 35.6 vs 35.8, Hough 33.1 vs 36.4, RANSAC
34.7 vs 39.7 %), so all three are grid winners: TLS and Hough k_heading 1, k_center 3.5, window 0.3 m; RANSAC k_heading 1,
k_center 2, window 0.3 m, threshold 1 cm. (The committed LineFit model, trained longer on the older track set, does 33.8 /
37.8 / 65.2 % on the same evaluation.)

Tilt is the same for all three (the remaining tilt is the slanted 19 cm tiles and ToF noise, `../linefit_tilt`): the fit
method does not change it.

**Conclusion.** Hough and RANSAC are ~3 points better than least squares at 0x and 1-3 points better at 1x
(both choose the wall among the points instead of averaging over all of them; the crash causes were not recorded in this
run, so where exactly they gain is not measured), but **Hough is the worst at
2x** (70 % vs 65 %). RANSAC is the best compromise: better than TLS at 0x and
1x, equal at 2x, the smoothest centring (9.9 mm), and ~2 ms per tick on the ESP32 (estimate; Hough ~4 ms is close to the
budget). LineFit's main failure, the 90-degree corners (~450 of 2 160 runs at 1x for the committed model, `../speed_sweep`), is a
straight-line limit that no fitting method removes.
