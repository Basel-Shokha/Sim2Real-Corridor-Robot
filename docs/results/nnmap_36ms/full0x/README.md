# NN-map: all 82 tracks with no noise (0x), 3 seeds × 20 runs = 4 920 runs

Script: `python tools/exp/nnmap_full0x.py run`.
- The 82 tracks are the 80 training tracks plus the 2 held-out tracks of `tune.track_sets("NNMap")`.
- 20 runs per track and seed (seeds 0, 1, 2), `evalrun --crashlog` for the crash positions.
- The previous main model gives exactly the earlier **118 / 4 920**.

| model | crashes / runs |
|---|---|
| **new 36 ms model** (`NNMap/best_nnmap_model.txt`, 36 ms timing) | **105 / 4 920 (2.1 %)** |
| previous main model, 25 ms (git 5efe51b, `prev_model_25ms.txt`) | 118 / 4 920 (2.4 %) |

## New model: tracks with crashes, and where

x, y = the robot's position at the crash (track frame, m); s = distance along the centre line.

| track | crashes / runs | crash x, y (m) | s along track | what is there |
|---|---|---|---|---|
| w20_s | 60 / 60 | 1.10, 0.14 | 1.15 of 3.18 m | Inside the first 90-deg bend (left, R 0.28 m; it starts after the 0.9 m straight): contact with the inner wall, cause `curve`, at 6.8 s. The design clearance there is 5.9 mm (the tightest in the training set). The same place as before. |
| w20_s_rev | 27 / 60 | 1.14, 0.22 | 1.94 of 3.18 m | The same bend driven the other way (its exit end): inner wall, `curve`, 13.0 s. It was 49 / 60 before. |
| w20_bend_r_rev | 15 / 60 | 1.24, -0.94 | 0.50 of 2.54 m | A 15 cm gap in the right wall (y -0.97 to -0.82), 13 cm after the start. The robot turns into the gap (heading 69 deg, 21 deg toward it) and hits the far end of the gap at 1.4 s (cause `spawn` = in the first 4 s / 0.4 m). New: 0 / 60 before. |
| tight_broken1 (held-out) | 2 / 60 | -2.62, -0.79 | 0.55 of 21.2 m | 3 s after the start, 10 cm off the centre line of a 24 cm corridor with broken (segmented, misaligned) walls. |
| n_straight_short2 | 1 / 60 | -2.03, -0.00 | 0.10 of 4.68 m | 0.9 s after a steep start (spawn heading 25.6 deg): the body touches the wall right at the start. |

Gone compared with the previous model: `w20_bend_l` (6 / 60, the inner wall of its bend) and `m_s90_18` (3 / 60, a wall-gap edge).

**Places:** three places carry 102 of the 105 crashes:
1. the first bend of `w20_s` (60, both models);
2. the same bend in `w20_s_rev` (27, was 49);
3. the right-wall gap after the start of `w20_bend_r_rev` (15, new).

Raw data: `per_track_*.csv` (track, seed, runs, crashes) and `crashes_*.csv` (track, seed, trial, time, x, y, heading, cause).

## Runs for the figures and recordings (replayable with the new model)

**NN-map's typical crash on its worst section type at 1x.**
- The worst type is the 180-deg turn: 33 % at 1x (`docs/results/nnmap_36ms/README.md`).
- The typical crash is `tracks/failure/sec_t180_r.track`, evaluation seed 0, trial 5.
- Start: the track's spawn (0.35, 0.00, 0 deg), with `--fixed-spawn` as in the failure analysis.

Record it with the new model at its own 36 ms timing (`tools/exp/failure_analysis.py`, `record_exe` and `workdir` with
`OVR = nnmap_36ms.T36`), in a work folder that has the T36 config:

    record --track failure/sec_t180_r --seed 2005 --perturb --model best_nnmap_model.txt --out NN_map__sec_t180_r.html

`--seed 2005` = 2000 + 0 × 100003 + 5. It crashes at 7.38 s, the same as the evaluation; the committed replay is
`docs/results/failure_analysis/replays/NN_map__sec_t180_r.html`.

**The 2 recordings.** The same run twice: normal, and the "faster ×1.5" one.
- With `speed_scale 1.5` in `sim_config.txt` (the firmware's wheel-target scale) the run is identical: the same crash
  at 7.38 s. NN-map already commands about the top speed, and the wheels saturate at 0.156 m/s.
- So ×1.5 needs a faster virtual motor (a higher wheel maximum), as in the earlier recording. Use that recording's own
  settings; they are not in the repo.
