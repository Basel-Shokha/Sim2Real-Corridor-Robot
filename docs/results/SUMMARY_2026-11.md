# Summary, Nov 2026 experiment batch

All numbers: simulator, the **72 real-width tracks** (18-20 cm incl. `w20_*`; the 25-49 cm tracks left out), noise
0x / 1x / 2x on every track, **3 seeds x 10 runs per track** (2 160 runs per cell). ± = std between the 3 seeds; the 95 %
interval of one cell is about ± 2 points. Mean speed = mean ground speed while driving (1x, finished runs).
Evaluation code: `tools/exp/common.py` (C++ `evalrun --nocap --seed0`). Topic folders: `docs/results/<topic>/README.md`.

**Cleanup.** L1 / least-absolute-deviations line fitting: no mention of it was found anywhere in the repository
(tasks.txt, docs, code comments; checked with `git grep`), so there was nothing to remove and it was not implemented.

## Controllers as committed (+ the LineFit tilt fix)

| controller | 0x | 1x | 2x | mean speed | where / why it fails |
|---|---|---|---|---|---|
| **NN-map** | **2.8 ± 0.1** | **12.7 ± 1.3** | **51.4 ± 1.7** | 0.143 | 90-degree corners and S-bends at 1x (215 of 274 crashes); on new layouts 19.4 % (held-out, `nnmap_*`) |
| PID | 33.3 ± 1.3 | 33.9 ± 0.5 | 61.4 ± 0.8 | 0.141 | corners (it only sees left - right: 364 of 2 160 runs) and crooked starts (208) |
| LineFit-Hough | 31.2 ± 0.1 | 36.2 ± 1.0 | 71.0 ± 1.8 | 0.146 | corners (a straight line cannot fit a bend, ~440) and starts (~210) |
| LineFit (tilt fixed) | 33.8 ± 0.1 | 37.8 ± 0.6 | 65.2 ± 1.5 | 0.143 | corners (~455), starts (~255) |
| NN (old 5-8-2) | 27.2 ± 1.0 | 37.7 ± 1.3 | 67.1 ± 1.3 | 0.147 | corners (~300), starts (~270), width changes (~190) |

## Results per job

| job | result | folder |
|---|---|---|
| 1 LineFit tilt | **cause found and fixed**: the cone correction was applied only after the first line, so one window mixed points 13 mm apart; tilt (perfect walls, no noise) 1.30 -> 0.016 deg, crash -1.4 points at 0x and 1x. Cone model, odometry and iterations were not the cause | `linefit_tilt` |
| 1 A1 window (m) | best 0.3 m (1x 38.2 %); 0.1 m 85 %; 0.8 m 43.6 % | `linefit_window` |
| 1 A2 fit quality -> PID | no real gain (best 36.8 vs 37.8 % at 1x, within noise); falling back often is worse (45 %) | `linefit_fallback` |
| 1 A3 width changes | step handling makes no difference on abrupt 1-2 cm steps (identical crash counts) | `linefit_width_changes` |
| 3 speed sweep | every controller is SAFEST at its trained 0.156 m/s and worse when slower (PID 34 -> 65 % at 0.05 m/s: the turn law in m/s gives tight curves into gaps at low speed); above the real max the old NN breaks first (0.21 m/s: 68 %), NN-map 21 %; saturation at 0.156 m/s does not raise crashes (it slows the robot down) | `speed_sweep` |
| 8 what-if-faster replay | built: re-simulation at x speed or a ramp, ghost synced by time / distance, split > 2 cm and crash marked, labelled RE-SIMULATION (real runs: approximate) | `replay_resim` |
| 7 NN-map history | pending (Kaggle `str-exp-nv-base/k25/d10/d30/d40`) | `nnmap_history` |
| 9 NN-map capacity | pending (Kaggle `str-exp-nv-wide/deep/both`) | `nnmap_capacity` |
| 6 NN-LineFit | pending (Kaggle `str-exp-nv-nnlf`) | `nnlf` |
| 2 fit methods | pending (Kaggle `str-exp-fit`) | `linefit_fit_methods` |
| 4 heading PID | pending (Kaggle `str-exp-hpid-pso`) | `linefit_heading_pid` |
| 5 PSO vs GA | pending (Kaggle `str-exp-hpid-pso`) | `pso_vs_ga` |
| 10 steering + speed | pending (Kaggle `str-exp-j10-*`, `str-exp-nv-vmin*`) | `steer_speed` |
| 11 fixed clock | pending (Kaggle `str-exp-j11-*`) | `fixed_clock` |
