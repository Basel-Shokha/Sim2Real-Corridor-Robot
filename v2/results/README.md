# v2 training round — results

Everything for v2 lives in `v2/` (simulator copy `v2/sim`, tracks `v2/tracks`, scripts `v2/scripts`, models `v2/models`,
results here). Nothing outside `v2/` was changed. The v1 models are copied unchanged into `v2/models/old/`. Run on the
v2 simulator, they reproduce the v1 report (`docs/results/startrule/tables.md`) number for number, so the copy itself
changes nothing.

Setup for every number, the same as the v1 start-rule round:
- 36 ms control tick
- robot values: track 118 mm, 8340.4 ticks/rev, wheel feed-forward 2.7 / 15, v_min 0.0115 m/s

## What changed in v2

1. **Openings are a jump, not a far reading.**
   - v1 rule: a side was "open" when its reading was ≥ 0.30 m.
   - v2 rule (`BlindStart.hpp`, model key `bs_jump_m`): a side opens only when its reading jumps up by more than
     `bs_jump_m` from the previous tick. It stays open until the reading drops back below the old value + `bs_jump_m` / 2.
   - A reading ≥ 1.0 m (no echo) still counts as open.
   - Training searched `bs_jump_m` over 5 / 8 / 12 cm.
   - Chosen values: PID 12 cm, LineFit 8 cm, LineFit-Hough 12 cm, LineFit-RANSAC 5 cm, NN-LineFit 5 cm.
   - The two NNs without a rule (NN 5-8-2, NN-map) learn openings from the tracks.
2. **Fitness weights.** Changed in `error_params.txt` (the GA / ES reward) and in the selection score (`tune.py`):

   | weight | v1 | v2 |
   |---|---|---|
   | `parallel_weight` | 4 | 10 |
   | `center_weight` | 10 | 20 |
   | `crash_penalty` | 200 | 413 (×2.07, scaled with the reward) |
   | ES `--crash-extra` | 3000 | 6200 (×2.07) |
   | selection: centring (points per mm off-centre) | 0.5 | 1.0 |
   | selection: heading error (points per degree) | – | 1.0 (new) |

   The finish bonus is unchanged. Centring and heading are measured against the track's centre line, so they are
   correct on wide tracks too.
3. **Training set.** The 72 v1 tracks (copied unchanged) plus 15 snake tracks (`gen_snake_tracks.py`):
   - Shape: right, left, left, right 90° bends with short straights, repeated 1–3 times.
   - Widths 20 / 25 / 30 / 35 / 40 cm. Bend radius = max(sweep-check design radius, 0.9 W + 0.05).
   - Every track passes the body sweep-clearance check.
   - Wall errors: slanted boards and bumps; 5–8 cm gaps on a few tracks only.
   - 10 held-out snake tracks (other seeds, mirrored layout) are never trained on.

Training ran on Kaggle (`v2/scripts/kaggle/`; logs in `kaggle_logs/`, details in `training/`) with the v1 recipes and
4 CPU threads each:

| controller | recipe | time |
|---|---|---|
| PID | grid × jump + GA | 172 min |
| LineFit | grid × jump + GA | 199 min |
| LineFit-Hough | grid × jump + GA | 285 min |
| LineFit-RANSAC | grid × jump + GA | 237 min |
| NN-LineFit | DAgger + ES 80 min | 276 min |
| NN 5-8-2 | imitation + GA, and GA from v1; the best by crash rate (GA from v1 won) | 194 min |
| NN-map | DAgger (3 rounds; 6 hit Kaggle's 12 h limit) + ES 2 h | 421 min |

## Results (old v1 vs v2, same seeds; "no rule" = the same model with the opening / start rule removed)

Benchmarks (`v2_bench.py`): crash % with ± the spread between the 3 seeds.
- main = the 72 real-width tracks, 3 seeds × 10 runs, 0x / 1x / 2x noise
- hidden = the 12 hr_* tracks
- straight corridors mode B
- the 59 section tracks
- snake training and held-out tracks per width

Full tables, including per-width snake results and centring on straight corridors: `tables.md`.

| controller | model | main 0x | main 1x | main 2x | hidden hr_* 1x | straight 20 / 25 / 30 / 40 cm (1x, errors) | 59 section tracks 0x / 1x / 2x | snake train 1x | snake held-out 1x |
|---|---|---|---|---|---|---|---|---|---|
| PID | v1 | 25.7 ± 0.5 | 27.9 ± 1.8 | 61.1 ± 1.8 | 38.2 ± 2.0 | 40 / 2 / 0 / 78 | 17.1 / 17.0 / 25.7 | 41.1 | 39.7 |
| PID | v1 no rule | 33.6 ± 0.7 | 32.9 ± 1.2 | 62.2 ± 1.8 | 40.6 ± 2.2 | 42 / 2 / 0 / 0 | 15.7 / 16.8 / 24.8 | 27.3 | 24.3 |
| PID | v2 | 28.3 ± 0.2 | 32.8 ± 1.5 | 60.2 ± 1.9 | 47.3 ± 2.3 | 72 / 0 / 0 / 0 | 16.9 / 17.9 / 24.0 | 38.7 | 40.3 |
| PID | v2 no rule | 36.1 ± 0.1 | 41.5 ± 2.0 | 65.7 ± 2.2 | 49.4 ± 2.2 | 68 / 0 / 0 / 0 | 16.9 / 18.3 / 24.8 | 42.0 | 39.7 |
| LineFit | v1 | 22.0 ± 0.6 | 31.4 ± 0.7 | 62.9 ± 2.3 | 41.6 ± 1.2 | 17 / 0 / 18 / 0 | 20.2 / 21.2 / 27.5 | 65.3 | 64.7 |
| LineFit | v1 no rule | 25.3 ± 0.2 | 34.1 ± 0.5 | 63.6 ± 1.6 | 42.4 ± 0.8 | 20 / 0 / 13 / 2 | 26.9 / 24.5 / 30.2 | 65.1 | 64.7 |
| LineFit | v2 | 26.9 ± 0.2 | 34.1 ± 0.7 | 65.7 ± 2.5 | 42.8 ± 0.8 | 17 / 0 / 17 / 7 | 27.1 / 25.9 / 31.0 | 65.1 | 64.0 |
| LineFit | v2 no rule | 25.1 ± 0.2 | 34.0 ± 0.3 | 64.5 ± 2.2 | 43.1 ± 1.2 | 20 / 0 / 13 / 3 | 27.1 / 24.7 / 30.3 | 62.9 | 63.0 |
| LineFit-Hough | v1 | 23.1 ± 0.2 | 33.6 ± 1.0 | 67.7 ± 1.2 | 35.1 ± 1.7 | 38 / 0 / 0 / 0 | 18.8 / 21.6 / 33.0 | 54.0 | 52.0 |
| LineFit-Hough | v1 no rule | 24.1 ± 0.4 | 34.0 ± 0.6 | 66.1 ± 1.9 | 35.7 ± 1.4 | 35 / 0 / 0 / 0 | 19.4 / 23.3 / 33.1 | 53.3 | 51.7 |
| LineFit-Hough | v2 | 22.5 ± 0.6 | 34.2 ± 1.2 | 68.6 ± 2.1 | 32.2 ± 1.4 | 35 / 0 / 8 / 3 | 26.6 / 25.6 / 37.3 | 13.8 | 13.0 |
| LineFit-Hough | v2 no rule | 25.1 ± 1.1 | 34.9 ± 0.9 | 67.9 ± 2.7 | 31.8 ± 1.2 | 37 / 0 / 5 / 3 | 26.3 / 25.4 / 35.9 | 12.2 | 12.0 |
| LineFit-RANSAC | v1 | 24.0 ± 0.1 | 35.3 ± 0.5 | 63.7 ± 2.3 | 41.8 ± 1.2 | 22 / 0 / 7 / 2 | 20.9 / 23.0 / 29.1 | 82.7 | 82.3 |
| LineFit-RANSAC | v1 no rule | 26.5 ± 0.4 | 36.9 ± 0.2 | 65.3 ± 1.3 | 40.7 ± 0.8 | 23 / 0 / 5 / 2 | 26.9 / 25.9 / 30.8 | 82.2 | 82.0 |
| LineFit-RANSAC | v2 | 25.9 ± 0.7 | 37.7 ± 1.1 | 67.4 ± 1.2 | 34.0 ± 1.3 | 20 / 0 / 5 / 0 | 27.1 / 26.5 / 32.6 | 19.1 | 18.3 |
| LineFit-RANSAC | v2 no rule | 27.7 ± 1.1 | 39.6 ± 1.3 | 67.8 ± 2.0 | 33.5 ± 0.5 | 27 / 0 / 7 / 0 | 27.1 / 26.7 / 33.0 | 19.8 | 16.0 |
| NN-LineFit | v1 | 12.4 ± 1.3 | 21.1 ± 0.3 | 55.4 ± 2.8 | 28.6 ± 1.0 | 15 / 0 / 13 / 67 | 17.4 / 17.7 / 24.8 | 83.1 | 83.3 |
| NN-LineFit | v1 no rule | 11.1 ± 0.5 | 23.1 ± 0.7 | 59.7 ± 2.6 | 32.0 ± 1.0 | 72 / 65 / 20 / 67 | 24.9 / 26.8 / 32.7 | 83.8 | 85.3 |
| NN-LineFit | v2 | 19.0 ± 0.3 | 27.3 ± 0.6 | 59.5 ± 2.7 | 36.1 ± 1.3 | 17 / 0 / 13 / 0 | 16.1 / 20.7 / 28.3 | 37.3 | 39.3 |
| NN-LineFit | v2 no rule | 53.1 ± 3.5 | 50.5 ± 1.9 | 72.6 ± 2.3 | 56.9 ± 0.7 | 63 / 43 / 18 / 12 | 33.0 / 38.6 / 45.7 | 40.7 | 46.7 |
| NN 5-8-2 | v1 | 27.3 ± 0.1 | 37.6 ± 2.2 | 66.8 ± 1.9 | 31.6 ± 0.7 | 17 / 0 / 0 / 0 | 22.8 / 23.2 / 28.9 | 12.0 | 15.7 |
| NN 5-8-2 | v2 | 24.3 ± 0.2 | 36.0 ± 0.7 | 67.1 ± 2.2 | 30.4 ± 2.4 | 27 / 0 / 0 / 0 | 15.4 / 20.2 / 27.0 | 14.9 | 19.7 |
| NN-map | v1 | 1.8 ± 0.1 | 10.9 ± 0.6 | 52.5 ± 3.8 | 11.6 ± 1.5 | 22 / 2 / 2 / 50 | 0.0 / 3.3 / 16.5 | 11.3 | 10.0 |
| NN-map | v2 | 1.8 ± 0.1 | 10.9 ± 0.6 | 52.5 ± 3.8 | 11.6 ± 1.5 | 22 / 2 / 2 / 50 | 0.0 / 3.3 / 16.5 | 11.3 | 10.0 |

### Wide corridors only (25-40 cm): crash % at 1x / mean off-centre mm / mean heading error deg
Straight = the straight corridors (both wall kinds); snake = snake training + held-out tracks of that width.

| controller | model | straight 25 | straight 30 | straight 40 | snake 25 | snake 30 | snake 35 | snake 40 |
|---|---|---|---|---|---|---|---|---|
| PID | v1 | 1 / 5 / 1.0 | 0 / 6 / 1.2 | 39 / 65 / 2.1 | 15 / 16 / 6.8 | 2 / 23 / 8.1 | 15 / 42 / 9.1 | 95 / 74 / 10.5 |
| PID | v1 no rule | 1 / 5 / 1.0 | 0 / 6 / 1.1 | 0 / 7 / 1.3 | 51 / 22 / 7.0 | 4 / 29 / 7.2 | 0 / 35 / 7.5 | 0 / 40 / 7.3 |
| PID | v2 | 0 / 5 / 1.1 | 0 / 6 / 1.2 | 0 / 7 / 1.3 | 77 / 20 / 7.3 | 1 / 24 / 8.3 | 17 / 31 / 8.8 | 4 / 26 / 10.5 |
| PID | v2 no rule | 0 / 5 / 1.1 | 0 / 6 / 1.2 | 0 / 7 / 1.3 | 96 / 24 / 7.7 | 11 / 34 / 7.8 | 1 / 38 / 7.9 | 0 / 43 / 7.7 |
| LineFit | v1 | 0 / 5 / 0.9 | 9 / 6 / 1.0 | 0 / 8 / 1.4 | 99 / 18 / 6.4 | 91 / 27 / 8.3 | 48 / 37 / 9.6 | 40 / 44 / 11.6 |
| LineFit | v1 no rule | 0 / 5 / 0.9 | 7 / 6 / 0.9 | 1 / 8 / 1.2 | 100 / 18 / 6.6 | 89 / 28 / 7.9 | 52 / 38 / 8.5 | 38 / 45 / 8.2 |
| LineFit | v2 | 0 / 5 / 0.9 | 8 / 6 / 1.0 | 3 / 8 / 1.3 | 99 / 18 / 6.3 | 90 / 28 / 8.0 | 46 / 38 / 9.1 | 30 / 47 / 10.2 |
| LineFit | v2 no rule | 0 / 5 / 0.9 | 7 / 6 / 1.0 | 2 / 7 / 1.2 | 99 / 18 / 6.5 | 85 / 28 / 8.2 | 43 / 38 / 8.7 | 31 / 46 / 10.0 |
| LineFit-Hough | v1 | 0 / 5 / 0.9 | 0 / 6 / 1.0 | 0 / 7 / 1.3 | 88 / 22 / 6.3 | 59 / 31 / 7.6 | 17 / 41 / 9.3 | 4 / 45 / 8.5 |
| LineFit-Hough | v1 no rule | 0 / 5 / 0.8 | 0 / 6 / 1.0 | 0 / 7 / 1.1 | 89 / 21 / 6.5 | 58 / 31 / 7.5 | 14 / 42 / 8.7 | 5 / 45 / 9.0 |
| LineFit-Hough | v2 | 0 / 5 / 0.8 | 4 / 6 / 0.9 | 2 / 7 / 1.1 | 13 / 16 / 4.8 | 5 / 26 / 6.0 | 1 / 34 / 7.0 | 1 / 40 / 7.1 |
| LineFit-Hough | v2 no rule | 0 / 5 / 0.8 | 2 / 6 / 0.9 | 2 / 7 / 1.1 | 12 / 16 / 4.8 | 6 / 26 / 6.0 | 1 / 34 / 7.0 | 0 / 40 / 7.1 |
| LineFit-RANSAC | v1 | 0 / 5 / 0.8 | 3 / 6 / 1.0 | 1 / 8 / 1.4 | 100 / 19 / 6.5 | 88 / 28 / 10.2 | 71 / 39 / 24.7 | 55 / 45 / 30.8 |
| LineFit-RANSAC | v1 no rule | 0 / 5 / 0.8 | 2 / 6 / 0.9 | 1 / 7 / 2.2 | 100 / 18 / 6.7 | 91 / 29 / 9.6 | 73 / 40 / 19.2 | 47 / 48 / 27.5 |
| LineFit-RANSAC | v2 | 0 / 6 / 0.9 | 2 / 6 / 1.0 | 0 / 7 / 1.1 | 37 / 17 / 5.0 | 17 / 27 / 6.5 | 1 / 34 / 7.6 | 1 / 39 / 8.3 |
| LineFit-RANSAC | v2 no rule | 0 / 5 / 0.8 | 3 / 6 / 0.9 | 0 / 7 / 1.1 | 35 / 17 / 5.1 | 15 / 27 / 6.6 | 3 / 34 / 7.6 | 1 / 39 / 7.8 |
| NN-LineFit | v1 | 0 / 6 / 0.9 | 8 / 36 / 1.5 | 59 / 96 / 2.6 | 98 / 13 / 5.3 | 95 / 25 / 7.1 | 100 / 44 / 11.0 | 100 / 60 / 19.9 |
| NN-LineFit | v1 no rule | 59 / 7 / 1.4 | 18 / 37 / 1.7 | 50 / 96 / 2.1 | 100 / 14 / 13.8 | 95 / 28 / 9.9 | 99 / 45 / 11.6 | 100 / 63 / 12.6 |
| NN-LineFit | v2 | 0 / 5 / 1.0 | 7 / 6 / 1.1 | 0 / 8 / 1.4 | 93 / 14 / 5.3 | 31 / 18 / 5.2 | 19 / 26 / 6.1 | 9 / 34 / 6.4 |
| NN-LineFit | v2 no rule | 42 / 5 / 1.3 | 16 / 6 / 1.4 | 8 / 8 / 1.6 | 97 / 13 / 12.6 | 40 / 18 / 7.2 | 16 / 25 / 6.7 | 6 / 34 / 6.7 |
| NN 5-8-2 | v1 | 0 / 6 / 1.0 | 0 / 8 / 1.2 | 0 / 14 / 1.5 | 30 / 9 / 4.5 | 3 / 12 / 4.6 | 0 / 15 / 5.4 | 0 / 19 / 6.1 |
| NN 5-8-2 | v2 | 0 / 8 / 1.0 | 0 / 11 / 1.2 | 0 / 19 / 1.5 | 28 / 10 / 4.7 | 6 / 14 / 5.1 | 4 / 18 / 6.1 | 1 / 22 / 6.8 |
| NN-map | v1 | 1 / 5 / 0.9 | 1 / 7 / 1.1 | 25 / 77 / 2.6 | 1 / 9 / 4.2 | 0 / 13 / 4.6 | 2 / 36 / 6.8 | 40 / 65 / 11.1 |
| NN-map | v2 | 1 / 5 / 0.9 | 1 / 7 / 1.1 | 25 / 77 / 2.6 | 1 / 9 / 4.2 | 0 / 13 / 4.6 | 2 / 36 / 6.8 | 40 / 65 / 11.1 |

## What the numbers say

**Main tracks (narrow, 18–20 cm). v2 is worse for PID (27.9 → 32.8), LineFit (31.4 → 34.1),
LineFit-RANSAC (35.3 → 37.7) and NN-LineFit (21.1 → 27.3).** It is the same for LineFit-Hough (33.6 → 34.2) and a
little better for NN 5-8-2 (37.6 → 36.0).

**The new jump rule is not the cause.** Removing the rule from the v2 models makes them worse on the main tracks, not
better:
- PID: 32.8 → 41.5
- NN-LineFit: 27.3 → 50.5
- LineFit-RANSAC: 37.7 → 39.6
- LineFit and LineFit-Hough: about the same with and without it

The loss comes from retraining on the wide snake tracks: the trained gains moved towards wide corridors.
- PID v2 matches v1-without-the-rule on the main tracks (32.8 vs 32.9).
- PID v2 crashes more on 20–25 cm snakes (98 / 77 % vs 73 / 51 %).
- LineFit loses the 2.7 points that v1's start rule gave it; its jump version gives about 0.

**The v1 rule is what broke wide corridors.** PID v1 on straight 40 cm: 39 % crashes, 65 mm off-centre. The same model
without the rule: 0 % and 7 mm. v2 (jump rule): 0 % and 7 mm. Same on 40 cm snakes: 95 % (v1), 0 % (v1 no rule),
4 % (v2).

**Wide corridors (25–40 cm), v2 vs v1:**
- **NN-LineFit**
  - straight 30 cm: 36 → 6 mm off-centre
  - straight 40 cm: 59 % / 96 mm → 0 % / 8 mm
  - snake 30 / 35 / 40 cm: 95 / 100 / 100 % → 31 / 19 / 9 % crashes; heading error at 40 cm 19.9° → 6.4°
- **LineFit-Hough:** snakes 54 → 13 % crashes; hidden 35.1 → 32.2 %
- **LineFit-RANSAC:** snakes 83 → 15–20 % crashes; hidden 41.8 → 34.0 %
- **PID:** 40 cm fixed (see above); 25 cm snakes worse
- **LineFit:** barely changes; it still crashes on 25–30 cm snakes (≈ 90–100 %) with or without the rule
- **NN 5-8-2:** same crash rates; a little more off-centre on wide straights (40 cm: 14 → 19 mm). The higher centring
  weight did not make it centre better.
- **NN-map:** v2 = v1, byte for byte. DAgger and ES keep a checkpoint only if it crashes less than the start model on the training tracks; the v1 model crashed 58 / 556 there, DAgger never got below 197 and the best ES checkpoint matched 58, so the v1 model was kept. Its rows are therefore identical. (On the wide tracks NN-map v1 still drifts at 40 cm: straight 25 % / 77 mm, snake 40 %.)

## Reproduce

```
python3 v2/scripts/gen_snake_tracks.py              # snake tracks + v2 track lists
python3 v2/scripts/v2_train.py <controller>          # or on Kaggle: v2/scripts/kaggle/launch.sh NAME "cd v2 && python3 scripts/v2_train.py ..."
python3 v2/scripts/v2_bench.py run                   # every label whose model exists
python3 v2/scripts/v2_bench.py table                 # -> tables.md
```

Not done in v2: the firmware is unchanged (the jump rule exists only in the simulator copy).
