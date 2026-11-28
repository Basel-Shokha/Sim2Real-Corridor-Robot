# NN-LineFit trained with the full budget (the final NN-map recipe)

**What.** NN-LineFit (`NNMap/LfNet.hpp`, `-DNNLF`) had only had the short, same-budget training of JOB 6
(`docs/results/nnlf`, 3.4 min). Here it gets the full budget of the final NN-map model: `tools/exp/nnlf_full.py`, run on
Kaggle (`str-nlf-train`, `str-nlf-old`).

**Recipe.** The same as `tools/exp/nnmap_36ms.py`, the 36 ms NN-map retrain of the same round:
- planning teacher: t-ref 0.11 (`docs/results/nnmap_36ms/teacher.json`), t-look 0.04, t-plan 1, t-centre 3;
- DAgger: 6 iterations × 8 episodes, cap 700 000, rec-every 1, seed 21, started from `docs/results/nnmap_models/nnlf.txt`;
- ES: `--crash-extra 3000 --eval-every 10 --eval-trials 4`, seed 22, 2 h;
- control tick 36 ms, the tick of the 36 ms NN-map retrain (now the main NN-map model);
- training set: the 72 real-width training tracks (`common.RW`, 18-20 cm), with the main benchmark's noise and random
  starts.

**Keep rule.** The old model, the DAgger model and the ES model were scored on the training tracks (1x, seed 7, 5 runs);
a new model is kept only if it is better than the old one.

**Training time (Kaggle, 4 CPUs).** DAgger 4 245 s, ES 7 200 s: 3.2 h.

## Result: no improvement, the model stays as it was

- **DAgger** never beat the starting model: the start crashed 80 of 288 runs, every iteration more (107-121 of 288).
  The trainer keeps only a better model, so `dagger.txt` is the old model.
- **ES** reached 68 of 288 on its own evaluation (vs 80 at the start).
- **On the selection runs** all three tied exactly (87 / 360 = 24.2 %). A second check on seed 8 gives ES 25.0 % vs old
  26.1 %, inside the noise. A scrambled model crashes 99 %, so the selection does load the model it scores.
- **So `select.json` chose `old`.** `docs/results/nnmap_models/nnlf.txt` is unchanged, and "new" = "old" below.

The full budget does not help NN-LineFit: its imitation model is already as good as this input design allows. That
agrees with the JOB 6 conclusion (LineFit's outputs reduce each wall to one straight line).

## Second run: LineFit's start-up fallback (`docs/results/nnlf_fb`, `NLF_VARIANT=nnlf_fb`)

**What.** As you asked: same recipe, same training set, same model format; only the start is changed (`-DNNLF_FB`).
- While LineFit has no axis yet, NN-LineFit drives with LineFit's own fallback PID law (`LineFitBrain::FallbackPid`,
  the same law LineFit uses at the start).
- The network takes over once the axis is known.
- Training skips the samples recorded while the PID drives.

**Training time.** Kaggle: DAgger 5 337 s, ES 7 200 s, 3.5 h.

**Selection.** Old weights with the fallback 29.2 %, DAgger 29.2 % (the same model again), ES 27.8 %. ES is kept, in
`docs/results/nnlf_fb/model.txt`. It is a separate variant and does not replace `nnlf.txt`.

## Benchmarks (crash %, ± = spread over the 3 seeds)

**Setup.**
- Main benchmark: 72 tracks, 3 seeds × 10 runs, 0x / 1x / 2x, as `docs/results/constspeed/main`.
- Hidden: the 12 held-out `hr_*` tracks, 3 seeds × 30 runs.
- "25 ms" is the report's setup; the "old, 25 ms" row reproduces the published numbers (7.6 / 25.1 / 59.1).

| model | main 0x | main 1x | main 2x | speed 1x (m/s) | hidden hr_* 0x | hidden 1x | hidden 2x |
|---|---|---|---|---|---|---|---|
| old (report setup, 25 ms) | 7.6 ± 0.8 | 25.1 ± 1.1 | 59.1 ± 2.6 | 0.145 | 8.2 ± 0.3 | 32.7 ± 1.6 | 77.2 ± 2.8 |
| old, 36 ms | 15.0 ± 0.8 | 25.1 ± 0.2 | 59.2 ± 3.0 | 0.124 | 5.8 ± 0.6 | 32.4 ± 1.9 | 78.3 ± 2.6 |
| normal recipe, full budget (36 ms) = old (not improved) | 15.0 ± 0.8 | 25.1 ± 0.2 | 59.2 ± 3.0 | 0.124 | 5.8 ± 0.6 | 32.4 ± 1.9 | 78.3 ± 2.6 |
| old weights + start-up fallback (36 ms, no retraining) | 23.6 ± 0.5 | 30.7 ± 0.9 | 61.3 ± 1.7 | 0.124 | 7.1 ± 1.6 | 32.2 ± 2.6 | 74.4 ± 2.8 |
| fallback variant, full budget (36 ms) | 19.4 ± 0.1 | 26.9 ± 1.2 | 59.4 ± 1.1 | 0.125 | 13.0 ± 1.5 | 34.1 ± 1.2 | 74.8 ± 1.5 |
| fallback variant, full budget, run at 25 ms | 20.7 ± 0.1 | 29.7 ± 0.5 | 61.4 ± 0.7 | 0.145 | 25.6 ± 1.0 | 39.5 ± 0.9 | 77.1 ± 2.5 |


### Straight corridors, mode B (`tools/straight/straight_cs.py`): wall errors, 1x

| model | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| old (report setup, 25 ms) | 87 ± 6 | 65 ± 13 | 65 ± 13 | 37 ± 3 | 67 ± 6 |
| old, 36 ms | 87 ± 3 | 65 ± 13 | 65 ± 13 | 30 ± 10 | 55 ± 18 |
| normal recipe, full budget (36 ms) = old (not improved) | 87 ± 3 | 65 ± 13 | 65 ± 13 | 30 ± 10 | 55 ± 18 |
| old weights + start-up fallback (36 ms, no retraining) | 87 ± 3 | 27 ± 6 | 0 ± 0 | 17 ± 6 | 60 ± 13 |
| fallback variant, full budget (36 ms) | 83 ± 8 | 23 ± 8 | 0 ± 0 | 20 ± 5 | 25 ± 0 |
| fallback variant, full budget, run at 25 ms | 92 ± 3 | 28 ± 8 | 0 ± 0 | 22 ± 6 | 38 ± 3 |


### Section tracks (59 tracks, failure analysis): crash % at 0x / 1x / 2x

| section type | old (report setup, 25 ms) | old, 36 ms | normal recipe, full budget (36 ms) = old (not improved) | old weights + start-up fallback (36 ms, no retraining) | fallback variant, full budget (36 ms) | fallback variant, full budget, run at 25 ms |
|---|---|---|---|---|---|---|
| 90-deg corner L | 100 / 78 / 79 | 57 / 68 / 72 | 57 / 68 / 72 | 58 / 70 / 69 | 37 / 42 / 66 | 40 / 77 / 83 |
| 90-deg corner R | 75 / 60 / 78 | 75 / 85 / 86 | 75 / 85 / 86 | 80 / 87 / 84 | 98 / 65 / 64 | 100 / 93 / 88 |
| S-bend (90/90) | 92 / 93 / 98 | 95 / 95 / 98 | 95 / 95 / 98 | 98 / 95 / 100 | 82 / 98 / 99 | 100 / 98 / 97 |
| 105-deg turn | 89 / 84 / 89 | 75 / 88 / 88 | 75 / 88 / 88 | 75 / 88 / 85 | 22 / 63 / 76 | 100 / 94 / 89 |
| 135-deg turn | 100 / 96 / 97 | 100 / 94 / 96 | 100 / 94 / 96 | 100 / 95 / 96 | 85 / 89 / 96 | 100 / 99 / 96 |
| 180-deg turn | 100 / 99 / 99 | 100 / 100 / 100 | 100 / 100 / 100 | 100 / 100 / 100 | 98 / 99 / 99 | 100 / 100 / 100 |
| wall gap 5 cm | 0 / 0 / 12 | 0 / 0 / 12 | 0 / 0 / 12 | 0 / 0 / 9 | 0 / 0 / 10 | 0 / 0 / 14 |
| wall gap 8 cm | 0 / 0 / 16 | 0 / 0 / 13 | 0 / 0 / 13 | 0 / 0 / 9 | 0 / 0 / 12 | 0 / 1 / 11 |
| wall gap 12 cm | 0 / 0 / 17 | 0 / 0 / 14 | 0 / 0 / 14 | 0 / 0 / 10 | 0 / 0 / 10 | 0 / 0 / 14 |
| width step 2 cm | 0 / 2 / 20 | 0 / 3 / 18 | 0 / 3 / 18 | 0 / 2 / 15 | 0 / 2 / 16 | 0 / 2 / 19 |
| bump 2 cm | 0 / 2 / 17 | 0 / 2 / 17 | 0 / 2 / 17 | 0 / 2 / 13 | 0 / 2 / 13 | 0 / 2 / 16 |
| tilted wall piece | 0 / 1 / 16 | 0 / 1 / 14 | 0 / 1 / 14 | 0 / 1 / 11 | 0 / 1 / 10 | 0 / 2 / 13 |
| crooked start 0-4 deg | 0 / 4 / 8 | 0 / 4 / 8 | 0 / 4 / 8 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 2 |
| crooked start 4-8 deg | 7 / 16 / 20 | 9 / 17 / 20 | 9 / 17 / 20 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 2 |
| crooked start 8-11 deg | 30 / 41 / 35 | 30 / 39 / 36 | 30 / 39 / 36 | 0 / 0 / 1 | 0 / 0 / 1 | 0 / 0 / 2 |
| crooked start 11-14 deg | 98 / 77 / 56 | 98 / 75 / 56 | 98 / 75 / 56 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| start beside an open side | 32 / 27 / 27 | 32 / 25 / 26 | 32 / 25 / 26 | 100 / 100 / 100 | 52 / 59 / 64 | 53 / 57 / 63 |
| straight, 1 cm jitter | 0 / 2 / 30 | 0 / 1 / 31 | 0 / 1 / 31 | 0 / 1 / 30 | 0 / 1 / 28 | 0 / 1 / 29 |
| **all 59 tracks** | 25.4 / 26.3 / 33.0 | 24.6 / 26.3 / 32.3 | 24.6 / 26.3 / 32.3 | 25.2 / 26.1 / 31.7 | 17.3 / 20.1 / 27.2 | 21.3 / 22.5 / 29.8 |


## Why NN-LineFit crashes in the straight corridors

**1. Start-up blindness (20-30 cm).**
- Most crashes there happen in the first 0.6 s, after about 5 cm of driving (cause `spawn`).
- A trace of the inputs shows the reason: until LineFit has fitted an axis, every LineFit input is blank. Axis known 0,
  heading error 0, centre error 0, both walls "none" (2.5). Only the front reading and the wheel speeds are real.
- So the network drives straight on, into the wall it starts aimed at.
- The straight benchmark's starts are more crooked and closer to a wall than the training starts.
- With heading 0 at the start, 25 cm drops from 65 % to 5 %.
- **The fallback fixes it:** 25 cm goes to 0 %, 20 cm to 23-27 %, 30 cm to 17-22 %. On the section tracks the crooked
  starts go from up to 77 % to 0 %.

**The fallback's cost.**
- **Open-side starts:** "start beside an open side" gets worse: 100 % without retraining, 59 % after it, vs 25 %. The
  PID law turns toward the missing wall, as PID itself does.
- **Main benchmark:** worse, 26.9 % vs 25.1 % at 36 ms and 29.7 % vs 25.1 % at 25 ms.
- **Hidden tracks:** worse, 34.1 % vs 32.4 % at 1x.

**2. 40 cm is outside the training range (reported only, not fixed).**
- Every controller is trained only on 18-20 cm tracks.
- In a 40 cm corridor the wall-distance inputs reach 1.0-1.44 (5-95 % range), against at most 0.51 on a 20 cm
  training track.
- The centre error reaches ±2 (normalised), against -0.14 to +0.27 in training.
- These crashes come later, about 2 m in, at the wall gaps.
- Not fixed: wide corridors in NN-LineFit's training set would be an unfair advantage over the other controllers.

## Files

- `nnlf_full/` (normal recipe) and `nnlf_fb/` (fallback): `dagger.*`, `es.*`, `select.json`, `model.txt`
- per-label `main/`, `hidden/`, `straight/runs_B_*.csv`, `failure/<label>/`
- old-model rows: `nnlf_full/*/eval_old_*`; old weights with the fallback: `nnlf_fb/*/eval_old_36ms*`
