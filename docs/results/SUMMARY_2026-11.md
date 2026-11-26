# Summary, Nov 2026 experiment batch

All numbers: simulator, the **72 real-width tracks** (18-20 cm incl. `w20_*`; the 25-49 cm tracks left out), noise
0x / 1x / 2x on every track, **3 seeds x 10 runs per track** (2 160 runs per cell). ± = std between the 3 seeds; the 95 %
interval of one cell is about ± 2 points. Mean speed = mean ground speed while driving (1x, finished runs).
Evaluation code: `tools/exp/common.py` (C++ `evalrun --nocap --seed0`). Topic folders: `docs/results/<topic>/README.md`.
Diagrams of every network with these numbers: `docs/results/networks/nn_atlas.html`.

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

## Best variant per controller (same evaluation; trained in this batch unless noted)

| controller / variant | 0x | 1x | 2x | mean speed | where / why it still fails |
|---|---|---|---|---|---|
| **NN-map, wide per-point net (32-32)** | **1.4** | **11.2 ± 0.5** | **51.2** | 0.144 | corners and S-bends; new layouts 16.2 % at 1x; ~3.4 ms/tick on the ESP32 (estimate) |
| NN-map, committed | 2.8 | 12.7 | 51.4 | 0.143 | same; new layouts 19.4 % |
| PID, committed | 33.3 | 33.9 | 61.4 | 0.141 | corners (sees only left - right), crooked starts; best 2x of the classic controllers |
| PID + speed law | 24.6 | 34.0 | 67.4 | 0.144 | same at 1x; slowing helps only without noise |
| LineFit + RANSAC fit | 32.7 | 38.1 | 66.0 | not recorded | corners (a straight line cannot follow a bend) |
| LineFit-Hough, committed | 31.2 | 36.2 | 71.0 | 0.146 | corners; worst under heavy noise |
| old NN + previous ToF input | 27.7 | 36.2 | 64.4 | 0.147 | corners, starts, width changes |
| NN-slot B (4 own nodes per point, no pooling) | 3.1 | 13.0 | 49.7 | 0.141 | same as NN-map base (13.9 %) at ~0.3 ms/tick; new layouts 16.9 % (A, 1 node: 12.9 / 19.8 %) |
| NN-LineFit | 7.6 | 25.1 | 59.1 | 0.145 | new layouts 32.7 % (likely: the line summary loses the shape of the walls ahead) |

## Results per job

| job | result | folder |
|---|---|---|
| 1 LineFit tilt | **cause found and fixed**: the cone correction was applied only after the first line, so one window mixed points 13 mm apart; tilt (perfect walls, no noise) 1.30 -> 0.016 deg, crash -1.4 points at 0x and 1x. Cone model, odometry and iterations were not the cause | `linefit_tilt` |
| 1 A1 window (m) | best 0.3 m (1x 38.2 %); 0.1 m 85 %; 0.8 m 43.6 % | `linefit_window` |
| 1 A2 fit quality -> PID | no real gain (best 36.8 vs 37.8 % at 1x, within noise); falling back often is worse (45 %) | `linefit_fallback` |
| 1 A3 width changes | step handling makes no difference on abrupt 1-2 cm steps (identical crash counts) | `linefit_width_changes` |
| 3 speed sweep | every controller is SAFEST at its trained 0.156 m/s and worse when slower (PID 34 -> 65 % at 0.05 m/s: the turn law in m/s gives tight curves into gaps at low speed); above the real max the old NN breaks first (0.21 m/s: 68 %), NN-map 21 %; saturation at 0.156 m/s does not raise crashes (it slows the robot down) | `speed_sweep` |
| 8 what-if-faster replay | built: re-simulation at x speed or a ramp, ghost synced by time / distance, split > 2 cm and crash marked, labelled RE-SIMULATION (real runs: approximate) | `replay_resim` |
| 7 NN-map history | window length barely matters on the training tracks (1x 13.9-14.7 %); today's 20 readings (~20 cm) is best on new layouts (16.9 %), 25 readings 18.9 %, 30-40 cm 21 %: keep 20 | `nnmap_history` |
| 9 NN-map capacity | **wide per-point net (32-32) best**: 1x 11.2 vs 13.9 % (training), 16.2 vs 16.9 % (new layouts), ~3.4 ms/tick (est.); deeper head over-fits (better on training, 18-20 % on new layouts); per-point 24-24-24 ties with wide (11.6 / 16.0 %, ~3.7 ms); wide + 25 readings worse than wide + 20 | `nnmap_capacity` |
| NN-slot | own node(s) per map point, no pooling, fully connected head: B 13.0 % at 1x (16.9 % new layouts) = NN-map base, ~1/5 of the compute; A 12.9 / 19.8 %; not better than wide | `nnslot` |
| 6 NN-LineFit | 25.1 % at 1x: much better than LineFit (38 %), far behind NN-map (13.9 %, same budget); new layouts 32.7 vs 16.9 % | `nnlf` |
| 2 fit methods | RANSAC best compromise (0x/1x/2x 32.7 / 38.1 / 66.0 vs least squares 35.9 / 39.5 / 65.0 %, ~2 ms/tick est.); Hough best at 0x/1x but worst at 2x (70 %), ~4 ms; tilt equal for all three | `linefit_fit_methods` |
| 4 heading PID | PID on the heading error helps only at 0x (33.2 vs 35.9 %); 1x equal (39.5 %), slightly more wobble: keep the P law | `linefit_heading_pid` |
| 5 PSO vs GA | no meaningful difference (3 seeds each, same budget): PID 1x PSO 33.4 vs GA 34.2 %, LineFit 40.9 vs 40.0 %, within the seed spread; the start population matters more than the optimiser | `pso_vs_ga` |
| 10 steering + speed | controller-chosen speed helps only without noise (PID 0x 33 -> 25 %, 1x equal, 2x worse); LineFit law no change; NN-map v_min floor worse on new layouts (21 vs 17 %); old NN: speed+turn output no gain (42.5 vs 42.4 %), **previous ToF input helps** (36.2 %), ToF-only 38.9 %, previous command no gain; speeds 0.141-0.148 m/s everywhere | `steer_speed` |
| 11 fixed clock | at 10/20 ms the same crash rate as wait-for-all-3 for every controller (within ± 2 points); 38 ms makes the robot slower; one exception: the old NN at 20 ms stayed safe up to 0.25 m/s (one training seed) | `fixed_clock` |
| NN-map timing (36 ms ToF) | retrained, 3 seeds each: 68 ms tick 14.0 %, 36 ms 14.0 %, 10 ms + odometry 15.1 %, 10 ms frozen 14.5 % at 1x (all within noise); faster tick drives faster (0.099 -> 0.124 -> 0.142 m/s); odometry update between readings gains nothing; held-out slightly worse at 10 ms + odometry (A 19.3 vs C 22.1 %) | `nnmap_timing` |
| failure analysis | per SECTION type, 6 controllers, 60-720 runs per cell: **curves are the problem for all** (1x: PID 67-98 %, LineFit / LineFit-Hough 100 %, also at 0x; NN 5-8-2 37-92 %; NN-map 17-48 %, wide 10-52 %); start beside an open side next (NN 98 %, LineFit 59 %, Hough 43 %, PID 21 %, NN-map 1 %); gaps / steps / bumps / tilts / 1 cm jitter <= 4 %; crooked starts up to 14 deg 0 %. NN-map's curve crashes need the wall jitter (0 % without, passable instances); shortening the ToF glitch hold makes corners worse for all. Worst-case tracks with build sheets in `tracks/failure/`, 30 exact crash replays | `failure_analysis` |

## Constant cruise speed (2026-11-26)

`docs/results/constspeed` (+ `docs/results/straight_constspeed`):

- **What was done:** PID, LineFit, LineFit-Hough and LineFit-RANSAC were retrained at one constant speed,
  base = v_min + 0.75 (v_max − v_min) = 0.120 m/s.
- **Main benchmark, crash % at 1x, as designed → constant speed:**

  | Controller | As designed | Constant speed |
  |---|---|---|
  | PID | 34.0 % | 35.5 % |
  | LineFit | 35.7 % | 36.0 % |
  | LineFit-Hough | 36.0 % | 35.8 % |
  | LineFit-RANSAC | 38.0 % | 40.2 % |

- **Finish time:** about 4 s longer.
- **Failure analysis:** fewer crashes in the 90° corners for the LineFits, more crashes on `startopen`.
- **Firmware:** `firmware/robot_fw_run25_constspeed`.
