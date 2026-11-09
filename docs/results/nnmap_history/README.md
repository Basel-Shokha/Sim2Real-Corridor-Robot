# JOB 7: NN-map history length

**What.** The NN-map sees a map of its recent readings. Today: K = 20 point sets, one stored every **1 cm driven** (or 3 deg
turned), so "the last 20 readings" is in fact a window of ~20 cm of travel at any speed. Tested: the last **25** readings
(Basel's request, K 25 at 1 cm = 25 cm) and windows of **D = 10, 20, 30, 40 cm** (K 20, spacing D/20). Each retrained.

**How.** `python tools/exp/nnmap_variants.py both <variant>` on Kaggle (notebooks `str-exp-nv-base/k25/d10/d30/d40`).
Same training for every variant: the 72 real-width tracks, imitation (DAgger, 6 iterations x 4 episodes per track) then
evolution strategies (30 generations x 24 antithetic pairs x 24 tracks), the same training seed; the better of the two
by crash % on the training tracks (1x, selection seed 7) is kept. Report: seeds 0/1/2 x 10 runs per track (2 160 runs per
cell) on the training tracks, and 3 x 30 runs on the **12 held-out real-width tracks** (`hr_*`, never trained on,
1 080 runs per cell). ± = std between seeds; 95 % CI about ± 2 points (training) / ± 2.5 (held-out).
Models: `docs/results/nnmap_models/<variant>.txt`; numbers: `nnmap_models/summary.csv`, `eval_<variant>.json`.

## Numbers (crash %)

| variant | window | train 0x | train 1x | train 2x | held-out 0x | held-out 1x | held-out 2x | mean speed 1x |
|---|---|---|---|---|---|---|---|---|
| D10 | 10 cm (20 x 0.5 cm) | 2.1 ± 0.2 | 14.2 ± 0.9 | 51.4 ± 2.0 | 0.7 | 20.1 ± 0.7 | 66.9 | 0.144 |
| **base** (today) | 20 cm (20 x 1 cm) | 3.6 ± 0.1 | 13.9 ± 1.1 | 51.5 ± 2.0 | 0.0 | **16.9 ± 2.2** | 67.7 | 0.146 |
| K25 (25 readings) | 25 cm (25 x 1 cm) | 2.6 ± 0.2 | 14.2 ± 1.2 | **50.5 ± 1.9** | 0.4 | 18.9 ± 2.0 | 68.1 | 0.143 |
| D30 | 30 cm (20 x 1.5 cm) | 3.3 ± 0.1 | 14.7 ± 0.7 | 51.4 ± 1.7 | 0.7 | 21.2 ± 2.1 | 69.0 | 0.144 |
| D40 | 40 cm (20 x 2 cm) | 3.8 ± 0.1 | 14.7 ± 1.0 | 52.8 ± 2.4 | 3.7 | 21.0 ± 0.5 | 69.4 | 0.144 |
| committed model (reference, 80 tracks, larger budget) | 20 cm | 2.8 | 12.7 | 51.4 | 0.0 | 19.4 | 66.8 | 0.143 |

Training time per variant on a Kaggle CPU: 31-38 min. ES beat imitation only for `base` (chosen `es.txt`); the
others kept the imitation model.

**Conclusion.** The history length barely matters: at 1x every window from 10 to 40 cm is within ± 1 point on the
training tracks (13.9-14.7 %, inside the noise). On the held-out tracks the 20 cm window of today is best (16.9 %), 25
readings is second (18.9 %), and the long windows 30-40 cm are worst (21 %) and also worst at 0x/2x - an old stretch of
wall a robot has already left behind is no help in a bend. **Keep 20 readings at 1 cm** (25 is not better, and costs
25 % more compute). Mean speed is the same for all (0.143-0.146 m/s).
