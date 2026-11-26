# Constant cruise speed for PID / LineFit / LineFit-Hough / LineFit-RANSAC

The non-NN controllers drive at one **constant forward speed**:

    base = v_min + speed_frac × (v_max − v_min)

| Term | Value | Source |
|---|---|---|
| `speed_frac` | 0.75 | Set by hand, not trained |
| `v_min` | 0.013 m/s | CAL FF 2026-11-04: PWM 25 is the lowest step where both wheels moved in all 4 sweeps |
| `v_max` | 0.156 m/s | Measured |
| base | **0.120 m/s** | The formula above |

- **PID:** `v_l = base − turn`, `v_r = base + turn`, with no slow-down and no speed law.
- **LineFit, LineFit-Hough and LineFit-RANSAC:** the same base, with no cos² slow-down and no front brake. The emergency
  manoeuvre is unchanged.
- **The switch:** `cs_mode 1` in `error_params.txt` (fields `cs_*` in `SimConfig.hpp`), or `const_speed 1` in a model file.
  Default is off: `tools/equiv/run_equiv.sh` still gives 0 mismatches.
- **NNs:** untouched.
- **Old models and old results:** untouched. The new models are separate `*_constspeed.txt` files.

| Model | File |
|---|---|
| PID | `PID/best_pid_model_constspeed.txt` |
| LineFit | `LineFit/best_linefit_model_constspeed.txt` |
| LineFit-Hough | `LineFitHough/best_linefit_model_constspeed.txt` |
| LineFit-RANSAC | `LineFit/best_linefit_model_ransac_constspeed.txt` |

Copies of the models are in `models/`.

## Training (`tools/exp/constspeed_train.py`)

**The pipeline is the same as `tools/train.py`:**
- a grid search;
- the best 10 grid points re-scored with 30 runs;
- then the GA from the grid winner, in chunks of 20 generations for PID and 10 for LineFit.

**Selection:** every checkpoint is scored by crash % at 1x + crash % at 2x, plus the centring, smoothness and finish-time
terms of `tools/tune` `score()`. The best checkpoint is kept, or the grid winner if no checkpoint beats it.

**Differences from `train.py`:**
- the PID grid has no cruise-speed axis (384 points);
- RANSAC uses `fit_method 2`;
- the GA has a **new early stop**: it stops after 3 checkpoints in a row that do not beat the best selection score so far.
  For LineFit that is 30 generations, for PID 60. The old stop on GA fitness (patience 3) still applies.

**How the GA stopped for each controller:**

| Controller | How the GA stopped |
|---|---|
| PID | Old fitness rule, at gen 80 (the early stop did not exist yet). Best: gen 60. |
| LineFit | Old fitness rule, at gen 90 (the early stop did not exist yet). Best: the grid winner. |
| LineFit-Hough | **Stopped early, by hand, under the new rule:** gen 10, 20 and 30 all scored worse than the grid winner. Crash 1x + 2x: gen 0 = 40.5 %, gen 10 = 40.9 %, gen 20 = 44.5 %, gen 30 = 47.2 %. Kept: the grid winner. It has the same gains as the constant-speed LineFit. |
| LineFit-RANSAC | Old fitness rule, at gen 40 (gen 30 and 40 did not beat gen 20 on the score either). Best: gen 20. |

**About the 2x column during training:** 2x noise is run only on the few tracks that `max_noise_mult` in `sim_config.txt`
does not cap at 1x. So the training "2x" numbers, for example 8.3 % for the Hough grid winner, are lower than the "1x"
numbers. They are not comparable to them.

**Where it ran:** all training ran locally on 4 CPU threads. Kaggle (GitHub Actions) was blocked by a GitHub billing error.

**Training times:**

* PID: training wall time 29.9 min on 4 CPU threads (grid 5.8 min, 384 points; GA 80 generations, 4 checkpoints); winner: GA checkpoint gen 60: 1x 31.3 % 2x 5.8 % (train 1x 32.1, held-out 1x 0.0), centre 10.3 mm, finish 27.3 s
* LineFit: training wall time 68.6 min on 4 CPU threads (grid 6.9 min, 216 points; GA 90 generations, 9 checkpoints); winner: grid winner: 1x 32.6 % 2x 10.0 % (train 1x 33.4, held-out 1x 0.0), centre 8.3 mm, finish 27.1 s
* LineFitHough: training wall time ~174 min on 4 CPU threads (15:21-18:15 UTC; grid 216 points; GA 30 generations, 3 checkpoints, stopped by: early stop: 3 checkpoints in a row (30 generations) did not beat the grid winner (crash 1x+2x: gen 0 40.5, gen 10 40.9, gen 20 44.5, gen 30 47.2 %; the GA was stopped by hand at that point, the rule now in tools/tune/tune.py ga(score_patience)); winner: grid winner: 1x 32.2 % 2x 8.3 % (train 1x 33.0, held-out 1x 0.0), centre 7.4 mm, finish 27.1 s
* LineFitRANSAC: training wall time ~225 min on 4 CPU threads, shared with the benchmarks (grid 21:18-22:20 UTC, 216 points; GA 22:20-23:18 gens 0-20, killed with its job at the 2 h limit, resumed 23:19-01:03 from the saved gen 0/10/20 checkpoints, which re-score identically: tools/tune/tune.py ga(prior=)); two earlier attempts killed by worker restarts (~35 min) are not counted. GA 40 generations, 4 checkpoints, stopped by: GA fitness did not improve for 3 chunks (the score rule: gen 30 and gen 40 did not beat gen 20). Winner: GA checkpoint gen 20: 1x 35.2 % 2x 7.5 % (train 1x 36.0, held-out 1x 0.0), centre 8.2 mm, finish 27.5 s

Per-step tables are in `training/`: `*_grid.csv`, `*_grid_top.csv` and `*_ga.csv`.

## Main benchmark (`python tools/exp/constspeed_bench.py main`)

**Setup:**
- the same setup as `docs/results/SUMMARY_2026-11.md` (`tools/exp/common.py`): 72 real-width tracks;
- 3 seeds × 10 runs per track, at noise 0x, 1x and 2x;
- 25 ms control tick.

**Old numbers:** the old "as designed" models were re-evaluated here with the same seeds, so the columns can be compared
directly. Mean ± std over the 3 seeds.

| Controller | version | crash 0x | crash 1x | crash 2x | finish 1x (s) | speed 1x (m/s) | centre 1x (mm) |
|---|---|---|---|---|---|---|---|
| PID | as designed | 34.1 ± 1.1 | 34.0 ± 0.5 | 62.1 ± 1.2 | 20.3 | 0.141 | 10.4 |
| PID | constant speed | 35.3 ± 0.6 | 35.5 ± 1.1 | 63.9 ± 1.1 | 24.2 | 0.120 | 10.5 |
| LineFit | as designed | 33.1 ± 0.2 | 35.7 ± 0.6 | 64.0 ± 1.1 | 20.2 | 0.143 | 10.2 |
| LineFit | constant speed | 31.7 ± 0.4 | 36.0 ± 0.2 | 63.9 ± 2.6 | 23.8 | 0.121 | 8.5 |
| LineFit-Hough | as designed | 33.0 ± 0.5 | 36.0 ± 0.7 | 69.4 ± 2.9 | 20.0 | 0.145 | 7.7 |
| LineFit-Hough | constant speed | 32.8 ± 0.2 | 35.8 ± 0.8 | 69.2 ± 2.3 | 24.0 | 0.120 | 7.4 |
| LineFit-RANSAC | as designed | 32.8 ± 0.4 | 38.0 ± 0.9 | 66.5 ± 1.9 | 19.9 | 0.145 | 6.5 |
| LineFit-RANSAC | constant speed | 28.9 ± 1.1 | 40.2 ± 0.8 | 68.0 ± 2.2 | 24.2 | 0.121 | 8.5 |
| NN 5-8-2 | as is | 27.2 ± 1.0 | 38.0 ± 1.5 | 67.7 ± 1.4 | 19.8 | 0.147 | 9.4 |
| NN-LineFit | as is | 7.6 ± 0.8 | 25.1 ± 1.1 | 59.1 ± 2.6 | 18.5 | 0.145 | 5.1 |
| NN-map | as is | 2.8 ± 0.1 | 12.7 ± 1.3 | 51.4 ± 1.7 | 18.4 | 0.143 | 4.8 |
| NN-map wide | as is | 1.4 ± 0.0 | 11.2 ± 0.5 | 51.2 ± 1.8 | 18.3 | 0.144 | 4.7 |

![crash old vs new](main/crash_old_vs_new.png)

## Failure analysis (`python tools/exp/constspeed_bench.py fa`)

**Setup:**
- the same as `docs/results/failure_analysis`: 59 section tracks, 3 seeds × 20 runs, fixed start, 0x / 1x / 2x;
- runs that touched a wall at the start (t ≤ 0.06 s) are left out.

**Old numbers:**
- "old" PID, LineFit and LineFit-Hough = `docs/results/failure_analysis/per_track.csv`;
- "old" LineFit-RANSAC (as designed) was evaluated here, because the first analysis did not have it.

Crash % per section type. Raw data: `failure/per_track.csv` and `failure/crashes.csv`.

### 1x

| section type | PID old | PID const | LineFit old | LineFit const | LineFit-Hough old | LineFit-Hough const | LineFit-RANSAC old | LineFit-RANSAC const |
|---|---|---|---|---|---|---|---|---|
| bump | 4 | 2 | 2 | 2 | 2 | 2 | 2 | 4 |
| c90_l | 83 | 83 | 100 | 92 | 100 | 92 | 100 | 57 |
| c90_r | 67 | 70 | 100 | 82 | 100 | 97 | 100 | 63 |
| gap12 | 2 | 1 | 1 | 1 | 0 | 0 | 0 | 1 |
| gap5 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 1 |
| gap8 | 2 | 1 | 1 | 1 | 0 | 0 | 0 | 1 |
| jitter | 2 | 1 | 2 | 1 | 2 | 1 | 3 | 2 |
| sbend | 98 | 98 | 100 | 93 | 100 | 99 | 100 | 91 |
| start0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| start11 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| start4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| start8 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| startopen | 21 | 33 | 59 | 77 | 43 | 69 | 41 | 99 |
| step | 2 | 2 | 3 | 2 | 3 | 2 | 2 | 3 |
| t105 | 86 | 87 | 100 | 98 | 100 | 98 | 100 | 87 |
| t135 | 87 | 96 | 100 | 100 | 100 | 100 | 100 | 99 |
| t180 | 93 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |
| tilt | 2 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |

### 2x

| section type | PID old | PID const | LineFit old | LineFit const | LineFit-Hough old | LineFit-Hough const | LineFit-RANSAC old | LineFit-RANSAC const |
|---|---|---|---|---|---|---|---|---|
| bump | 16 | 16 | 14 | 13 | 20 | 18 | 12 | 12 |
| c90_l | 70 | 74 | 98 | 95 | 98 | 95 | 100 | 74 |
| c90_r | 68 | 70 | 100 | 91 | 100 | 95 | 100 | 79 |
| gap12 | 22 | 14 | 14 | 13 | 18 | 17 | 12 | 12 |
| gap5 | 12 | 13 | 12 | 10 | 18 | 16 | 10 | 9 |
| gap8 | 17 | 15 | 14 | 13 | 19 | 16 | 11 | 11 |
| jitter | 36 | 35 | 32 | 26 | 45 | 44 | 35 | 30 |
| sbend | 95 | 95 | 100 | 98 | 100 | 98 | 100 | 94 |
| start0 | 2 | 1 | 1 | 0 | 14 | 12 | 2 | 0 |
| start11 | 0 | 0 | 0 | 0 | 12 | 12 | 0 | 0 |
| start4 | 2 | 1 | 2 | 0 | 13 | 12 | 0 | 1 |
| start8 | 1 | 0 | 2 | 0 | 16 | 14 | 1 | 1 |
| startopen | 29 | 46 | 54 | 70 | 43 | 63 | 48 | 97 |
| step | 19 | 19 | 18 | 15 | 24 | 20 | 18 | 19 |
| t105 | 86 | 83 | 100 | 97 | 100 | 97 | 100 | 90 |
| t135 | 91 | 96 | 100 | 100 | 100 | 100 | 100 | 100 |
| t180 | 96 | 98 | 100 | 100 | 100 | 100 | 100 | 100 |
| tilt | 13 | 13 | 10 | 8 | 19 | 15 | 9 | 11 |

## What we see

**Main benchmark, 1x**
- Within about 2 points of the as-designed models for PID, LineFit and LineFit-Hough:
  - PID 34.0 → 35.5 %;
  - LineFit 35.7 → 36.0 %;
  - Hough 36.0 → 35.8 %.
- LineFit-RANSAC is worse: 38.0 → 40.2 %.

**Main benchmark, 0x**
- LineFit is lower: 33.1 → 31.7 %.
- RANSAC is lower: 32.8 → 28.9 %.
- PID is higher: 34.1 → 35.3 %.

**Main benchmark, 2x:** within about 2 points.

**Speed and finish time:** the constant-speed models drive at 0.120 m/s, against 0.141–0.145 m/s for the as-designed
ones, and finish about 4 s later (≈ 24 s vs ≈ 20 s).

**Failure analysis, 90° corners, S-bend and 105° turn:**
- every constant-speed LineFit variant crashes less than its as-designed version;
- the biggest drop is LineFit-RANSAC at 1x: 90° left corners 100 → 57 %, 90° right corners 100 → 63 %;
- PID changes little.

**Failure analysis, `startopen` sections:** every constant-speed model crashes more.
- PID 21 → 33 %;
- LineFit 59 → 77 %;
- Hough 43 → 69 %;
- RANSAC 41 → 99 % at 1x.

**The NNs:** no constant-speed version of them was trained here. NN-map and NN-map wide stay far below all 8 non-NN
models: 12.7 % and 11.2 % at 1x.
