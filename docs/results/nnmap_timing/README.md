# NN-map at the measured ToF timing: 68 ms vs 36 ms vs 10 ms tick (comparison only)

**Why.** On the robot each ToF delivers a sample about every 36 ms (TOF TEST, after the run-log fix); the firmware paces the
control tick to 68 ms (`ctrl_min_ms`) only because NN-map was trained at 68 ms. In JOB 11 (`fixed_clock`) NN-map at a fast
tick saw FROZEN points between readings. This asks whether a faster tick, and moving the map with odometry between
readings, helps. Simulator only: firmware, defaults and committed models unchanged.

**ToF timing (all variants).** 36 ms per sensor; reading age 13-41 ms as measured (run 53): `tof_latency_s` 0.013 +
U(0, 0.028). For C/D each sensor ranges on its own clock (36 ms x (1 + N(0, 1 %)), random phase, usable 3 ms after
completion, ranged at budget/2 before it: age 13-49 ms). Smoothing: the same 0.44 m/s per s everywhere.

| | tick | map |
|---|---|---|
| **A** | 68 ms (as committed), all three readings fresh | as on the robot (`nnmap.h` Memory) |
| **B** | 36 ms: every fresh sensor set | as on the robot |
| **C** | 10 ms, newest reading of each sensor | a point is added only from a NEW reading; every 10 ms all stored points move into the current robot frame by the encoder odometry (quantised encoders, wheel PID, wheel-scale / motor errors as always); ages in real time (age 1 = 1.22 s) |
| **D** | 10 ms | as C, but the network sees the map frozen at the last new reading (isolates the odometry update) |

Simulator option: `nnmap_map_timing` 1 (C) / 2 (D) in error_params.txt, default 0 = unchanged (checked: identical crash
counts and speeds to the previous code). The new map memory equals the robot's when every reading is fresh (unit check:
0 difference over 400 ticks).

**How.** `python tools/exp/nnmap_timing.py teacher | train V SEED | eval V SEED | committed | report`. Each variant trained
the same way, **3 seeds each**: DAgger 6 x 4 + ES 30 on the 72 real-width tracks, teacher look-ahead picked per timing
(`teacher.json`: A 0.11 m as committed, B/C/D 0.08 m), model chosen DAgger vs ES on the training tracks at 1x, seed 7.
~14 min per training on 4 cores. Evaluation: **all** = 72 real-width tracks x 10 runs x 3 seeds; **held-out** = 12 `hr_*`
tracks x 30 x 3; **sharp** = 32 `sx_*` tracks (60-150 deg turns at 0.22 m radius and 90-deg S-bends, 20/22 cm; none
trained on) x 30 x 3. Per variant the counts are pooled over the 3 trained models; ± = std between the 3 models.
Max safe speed as in JOB 11 (highest of 0.156/0.18/0.21/0.25 m/s top speed with 1x crash within 5 points of 0.156).
Table: `table.csv`; per model `eval_*.json`, `model_*.txt`.

## Numbers (crash %)

| variant | all 0x | all 1x | all 2x | held-out 1x | sharp 0x | sharp 1x | sharp 2x |
|---|---|---|---|---|---|---|---|
| A committed (1 model) | 3.5 | 13.9 | 54.1 | 16.9 | 2.0 | 10.4 | 42.1 |
| **A** 68 ms | 3.1 ± 0.4 | 14.0 ± 0.3 | 52.3 ± 0.6 | 19.3 ± 0.6 | 12.1 ± 11.8 | 20.9 ± 4.0 | 49.7 ± 1.0 |
| **B** 36 ms | 2.6 ± 0.1 | 14.0 ± 0.6 | 52.3 ± 0.8 | 20.2 ± 1.0 | 10.5 ± 14.9 | 20.3 ± 8.1 | 49.5 ± 6.5 |
| **C** 10 ms + odometry | 3.2 ± 1.1 | 15.1 ± 0.3 | 53.0 ± 0.7 | 22.1 ± 1.3 | 0.4 ± 0.6 | 17.1 ± 4.7 | 51.4 ± 3.7 |
| **D** 10 ms frozen | 2.7 ± 0.4 | 14.5 ± 0.9 | 52.8 ± 0.5 | 20.6 ± 0.3 | 6.2 ± 4.3 | 22.4 ± 4.5 | 53.6 ± 4.3 |

Held-out 0x: A 0.6, B 3.4, C 7.6, D 1.7 %; held-out 2x 66-68 % for all.

| variant | 90-deg corners, 1x (all / sharp) | S-bends, 1x (all / held-out / sharp) | heading std (deg) | lateral std (mm) | mean speed (m/s) | max safe speed (per model) |
|---|---|---|---|---|---|---|
| A committed | 78/240 / 28/360 | 97/180 / 73/180 / 61/360 | 1.55 | 6.8 | 0.101 | 0.21 |
| A | 235/720 / 113/1080 | 336/540 / 276/540 / 232/1080 | 1.69 | 6.5 | **0.099** | 0.21 / 0.156 / 0.21 * |
| B | 226/720 / 114/1080 | 339/540 / 282/540 / 231/1080 | 1.78 | 6.4 | 0.124 | 0.18 / 0.18 / 0.18 |
| C | 214/720 / 105/1080 | 356/540 / 296/540 / 223/1080 | 1.83 | 6.4 | 0.141 | 0.156 / 0.18 / 0.18 |
| D | 216/720 / 122/1080 | 362/540 / 293/540 / 238/1080 | 1.81 | 6.5 | 0.142 | 0.156 / 0.18 / 0.18 |

(crashes / runs. "all" corners = `c90_*`, S-bends = `m_s90_*`, `w20_s*`; held-out S-bends = `hr_s2*`; sharp corners =
`sx_90_*`, S-bends = `sx_s90_*`.)
\* As in JOB 11: a 68 ms tick makes NN-map drive much slower (0.10 vs 0.14 m/s at the same top speed), so A's higher "max
safe speed" is that slowness (at a 0.21 m/s top speed it really drives ~0.16 m/s), not a better loop.

## What it shows

* **Same crash rate at every tick.** On all tracks at 1x: A 14.0, B 14.0, C 15.1, D 14.5 % (the 95 % interval of one cell
  is about ± 1 point, 6 480 runs pooled); 0x and 2x equal within a point. Wobble equal (heading 1.7-1.8 deg, lateral 6.4-6.5 mm).
* **The faster tick drives faster at equal safety.** Mean speed 0.099 (A) -> 0.124 (B) -> 0.141-0.142 m/s (C, D): the
  68 ms tick costs ~30 % of the speed, the 36 ms tick ~12 %. This is the real gain of not pacing to 68 ms.
* **Moving the map by odometry between readings (C vs D) gains nothing measurable.** All tracks 15.1 vs 14.5 %, sharp
  17.1 vs 22.4 % (seed spread 4-5 points), held-out 22.1 vs 20.6 %, corners and S-bends equal. In 10 ms the robot moves
  1.5 mm; between two 36 ms readings at most ~5.6 mm and ~2 deg, which the network tolerates as well frozen as moved.
* **New layouts slightly worse at a fast tick.** Held-out 1x: A 19.3, B 20.2, D 20.6, C 22.1 %; C also 7.6 % at 0x
  (A 0.6). Small, but in the same direction for all three C models.
* **Sharp tracks are dominated by seed spread** (one model per variant fails at 0x on ~30 % of runs: A_s3, B_s2); no
  variant is reliably better. The committed model (10.4 %) is better here than any retrained one, likely because its
  training recipe differed (DAgger only, 8 episodes per track).
* **Where it fails is unchanged:** S-bends are the weak spot for every variant (51-67 % of S-bend runs crash at 1x on the
  usual tracks); 90-degree corners 30-33 %.

**Conclusion.** Running NN-map at the ToF's own 36 ms (B), or every 10 ms (C/D), is as safe as the 68 ms tick and drives
25-43 % faster. Updating the map with odometry between readings is not worth the extra code. If the 68 ms pacing is
dropped, retrain at 36 ms (B: simplest, map code unchanged). Caveat: simulator only; the 36 ms age model is from run 53.
