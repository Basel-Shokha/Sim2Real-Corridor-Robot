# NN-map retrained at the 36 ms control tick

**What.** NN-map trained at the fastest useful control tick: 36 ms, a new ToF reading every tick. Script:
`tools/exp/nnmap_36ms.py`; it ran on Kaggle (`str-exp-n36-base` for the baselines, `str-exp-n36-train` for training and
the new model's benchmarks).

**Recipe.** The same as the previous final model's (`tools/exp/nnmap_sharp.py`, PLAN=1, full):
- planning teacher: t-ref chosen from 0.11 / 0.08 at 36 ms; a tie, so the recipe's 0.11 was kept (`teacher.json`);
  t-look 0.04, t-plan 1, t-centre 3;
- DAgger: 6 iterations × 8 episodes, cap 700 000, rec-every 1, seed 21, started from `NNMap/best_nnmap_model_run25.txt`;
- tracks: the usual training tracks plus the sharp-turn set;
- ES: `--crash-extra 3000 --eval-every 10 --eval-trials 4`, seed 22, for 2 h;
- selection: the better of DAgger and ES on the training tracks, 1x, seed 7. ES won, 8.2 % vs 29.1 % (`select.json`).

**Timing.** ToF period 36 ms, control tick 36 ms, reading age 13-41 ms (`tof_latency` 0.013 + U(0, 0.028)), smoothing
0.0159 per tick (the same 0.44 m/s per s as at 68 ms).

**Training time on Kaggle (4 CPUs).** DAgger about 2.5 h of collection (9 141 s) plus fitting; ES 2 h.

## Benchmarks (crash %, ± = spread over the 3 seeds)

- **Main benchmark:** as `docs/results/constspeed`: 72 tracks, 3 seeds × 10 runs, noise 0x / 1x / 2x.
- **Hidden tracks:** the 12 held-out `hr_*` tracks and the held-out sharp `sx_*` tracks (`_105_`, `_135_`, `_165_`,
  `sx_s90` at 22 cm), 3 seeds × 30 runs.
- **Timing:** every model is run at its own tick. "Previous main model, 25 ms" is the report's setup
  (each folder's `sim_config.txt`), and it reproduces the published constspeed numbers.

| model | main 0x | main 1x | main 2x | speed 1x (m/s) | full-track 0x crashes | hr_* 0x / 1x / 2x | sharp held-out 0x / 1x / 2x |
|---|---|---|---|---|---|---|---|
| **new 36 ms model** | 2.3 ± 0.2 | 12.7 ± 0.9 | 53.9 ± 3.4 | 0.126 | 49 / 2160 | 0.0 / 14.9 ± 1.9 / 67.2 | 0.0 / 9.7 ± 0.6 / 43.7 |
| previous main model, 25 ms (report setup) | 2.8 ± 0.1 | 12.7 ± 1.3 | 51.4 ± 1.7 | 0.143 | 60 / 2160 | 0.0 / 19.4 ± 1.9 / 66.8 | 0.0 / 17.1 ± 2.6 / 53.6 |
| previous main model at 36 ms | 2.8 ± 0.1 | 12.7 ± 0.3 | 52.5 ± 3.0 | 0.123 | 61 / 2160 | 0.0 / 16.1 ± 1.8 / 66.9 | 0.1 / 22.4 ± 3.7 / 58.8 |
| run25 firmware model, 68 ms | 3.5 ± 0.3 | 13.9 ± 1.2 | 54.1 ± 3.8 | 0.101 | 75 / 2160 | 0.0 / 16.9 ± 2.1 / 66.4 | 1.2 / 12.1 ± 2.5 / 50.3 |

**Decision rule (task step 4).** The new model must be as safe at 1x, within the seed spread, and not worse on the
hidden tracks.
- 1x: 12.7 ± 0.9 vs 12.7 ± 1.3 (25 ms) and 12.7 ± 0.3 (36 ms): equal.
- Hidden `hr_*`: 14.9 vs 19.4 / 16.1: better.
- Held-out sharp tracks: 9.7 vs 17.1 / 22.4: better.

**So it is now the main model** (`NNMap/best_nnmap_model.txt`; a copy is `model.txt` here).
- It drives slower on the benchmark (0.126 vs 0.143 m/s), because each command is held for 36 ms instead of 25 ms.
- 2x is slightly worse (53.9 vs 51.4 / 52.5), within about one seed spread.

## Section tracks (failure analysis, 59 tracks, `failure_analysis.py eval`)

Crash % at 0x / 1x / 2x per type (20 runs × 3 seeds per track; runs that end within the first 0.06 s are dropped, as in
`docs/results/failure_analysis`).

| section type | new 36 ms model | previous main model, 25 ms (report setup) | previous main model at 36 ms | run25 firmware model, 68 ms |
|---|---|---|---|---|
| 90-deg corner L | 0 / 12 / 38 | 0 / 23 / 47 | 0 / 17 / 48 | 7 / 20 / 47 |
| 90-deg corner R | 0 / 8 / 36 | 0 / 17 / 36 | 0 / 17 / 48 | 0 / 5 / 32 |
| S-bend (90/90) | 0 / 28 / 63 | 0 / 30 / 67 | 16 / 37 / 74 | 17 / 31 / 69 |
| 105-deg turn | 0 / 13 / 42 | 0 / 25 / 53 | 0 / 27 / 58 | 2 / 15 / 50 |
| 135-deg turn | 0 / 22 / 55 | 0 / 33 / 68 | 0 / 29 / 74 | 2 / 24 / 63 |
| 180-deg turn | 0 / 33 / 76 | 0 / 48 / 82 | 0 / 50 / 87 | 2 / 34 / 80 |
| wall gap 5 cm | 0 / 0 / 11 | 0 / 0 / 8 | 0 / 0 / 9 | 0 / 0 / 16 |
| wall gap 8 cm | 0 / 0 / 12 | 0 / 0 / 7 | 0 / 0 / 9 | 0 / 0 / 16 |
| wall gap 12 cm | 0 / 1 / 14 | 0 / 0 / 11 | 0 / 0 / 10 | 0 / 0 / 20 |
| width step 2 cm | 0 / 2 / 21 | 0 / 2 / 20 | 0 / 3 / 20 | 0 / 4 / 26 |
| bump 2 cm | 0 / 2 / 19 | 0 / 2 / 14 | 0 / 4 / 16 | 0 / 5 / 27 |
| tilted wall piece | 0 / 1 / 12 | 0 / 1 / 11 | 0 / 0 / 12 | 0 / 1 / 20 |
| crooked start 0-4 deg | 0 / 0 / 2 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 1 / 17 |
| crooked start 4-8 deg | 0 / 0 / 2 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 2 / 21 |
| crooked start 8-11 deg | 0 / 0 / 2 | 0 / 0 / 1 | 0 / 0 / 1 | 0 / 5 / 29 |
| crooked start 11-14 deg | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 9 / 40 |
| start beside an open side | 0 / 4 / 11 | 0 / 1 / 4 | 0 / 2 / 7 | 0 / 3 / 18 |
| straight, 1 cm jitter | 0 / 2 / 38 | 0 / 2 / 33 | 0 / 2 / 35 | 0 / 3 / 52 |
| **all 59 tracks** | 0.0 / 4.4 / 17.4 | 0.0 / 5.7 / 16.6 | 0.6 / 6.1 / 18.2 | 0.9 / 6.0 / 28.7 |

The gain is in the turns: 105, 135 and 180 deg, and both 90-deg corners. "Start beside an open side" is slightly worse
(4 vs 1-2 % at 1x). All 59 tracks at 1x: 4.4 % vs 5.7 % (25 ms) and 6.1 % (36 ms).

## Firmware

- `firmware/robot_fw_run25_constspeed/nnmap_model.h`: regenerated from the new main model
  (`python tools/gen_nnmap_header.py --constspeed`).
- `ctrl_min_ms` default: 36 (was 68; `params.h`, and the comment in the `.ino`).
- `tools/equiv/run_equiv_run25_constspeed.sh` has a new NN-map block, run at the 36 ms clocks: 0 mismatching ticks in
  both wheel models, along with PID, LineFit and Hough (all PASS / IDENTICAL).
- `tools/fwcheck/run.sh robot_fw_run25_constspeed`: OK.
- `tools/equiv/run_equiv.sh` (firmware/robot_fw, which loads the model file at run time): PASS.
- `firmware/robot_fw/nnmap_model.h` and `firmware/robot_fw_run25_nnmap` were not regenerated: not part of this task.

## Crash replays

The NN-map replays in `docs/results/failure_analysis/replays/` are re-recorded with the new model at 36 ms; all 5
reproduce the evaluation crash exactly. See the NN-map section of `docs/results/failure_analysis/README.md`.

## Files

- `teacher.json`, `dagger.txt` / `dagger.log`, `es.txt` / `es.log`, `select.json`, `model.txt`
- `main/`, `hidden/`: per-model `eval_*.json`
- `failure/per_track.csv`, `failure/crashes.csv`: all four models
