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
| NN-map | DAgger + ES 2 h | (see below) |

## Results (old v1 vs v2, same seeds; "no rule" = the same model with the opening / start rule removed)

Benchmarks (`v2_bench.py`): crash % with ± the spread between the 3 seeds.
- main = the 72 real-width tracks, 3 seeds × 10 runs, 0x / 1x / 2x noise
- hidden = the 12 hr_* tracks
- straight corridors mode B
- the 59 section tracks
- snake training and held-out tracks per width

Full tables, including per-width snake results and centring on straight corridors: `tables.md`.

TABLES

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
- **NN-map:** NNMAP_LINE

## Reproduce

```
python3 v2/scripts/gen_snake_tracks.py              # snake tracks + v2 track lists
python3 v2/scripts/v2_train.py <controller>          # or on Kaggle: v2/scripts/kaggle/launch.sh NAME "cd v2 && python3 scripts/v2_train.py ..."
python3 v2/scripts/v2_bench.py run                   # every label whose model exists
python3 v2/scripts/v2_bench.py table                 # -> tables.md
```

Not done in v2: the firmware is unchanged (the jump rule exists only in the simulator copy).
