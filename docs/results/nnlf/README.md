# JOB 6: "NN-LineFit" (Dr. Dovrat) vs NN-map

**What.** A small network whose inputs are LineFit's OUTPUTS instead of a point map: axis known (0/1), heading error to
LineFit's axis, centre error, left and right wall distance (sideways, along the axis), the front reading, fit quality, walls
seen, and the two wheel speeds (10 inputs) -> 16 -> 16 -> 2, the same outputs as NN-map (speed = top x sigmoid, turn rate =
omega_max x tanh). LineFit itself runs inside it for the features (its own steering is not used). `NNMap/LfNet.hpp`,
built with `-DNNLF` in the NN-map simulator; 482 weights, ~450 multiply-adds per tick plus LineFit's fit.

**How.** Trained exactly like NN-map (the same trainer `NNMap/train.cpp`: DAgger with the same teacher, 6 x 4 episodes per
track, then ES 30 generations, same seed and budget as the JOB 7/9 variants), `python tools/exp/nnmap_variants.py both nnlf`
on Kaggle (`str-exp-pack-c`). Evaluation as JOB 7/9: 72 real-width training tracks (2 160 runs per cell) and the 12 held-out
real-width tracks `hr_*` (1 080 runs per cell).

## Numbers (crash %)

| controller | train 0x | train 1x | train 2x | held-out 0x | held-out 1x | held-out 2x | mean speed 1x |
|---|---|---|---|---|---|---|---|
| **NN-map** (same budget, `base`) | **3.6** | **13.9 ± 1.1** | **51.5** | **0.0** | **16.9 ± 2.2** | **67.7** | 0.146 |
| NN-LineFit | 7.6 | 25.1 ± 1.1 | 59.1 | 8.2 | 32.7 ± 1.6 | 77.2 | 0.145 |
| (LineFit itself, for reference) | 33.8 | 37.8 | 65.2 | | | | 0.143 |

ES did not improve NN-LineFit over its imitation model (chosen: `dagger.txt`).

**Conclusion.** Learning the steering on top of LineFit's outputs is a big step up from LineFit's own law (25 % vs 38 % at
1x), but it is far behind
NN-map (14 %) on every track set and noise level, and twice as bad on new layouts (33 vs 17 %). A likely reason (not separately
measured): LineFit's outputs summarise the walls as one straight line per side, so the shape ahead (a bend, a gap) that
NN-map sees in its point map is lost. NN-map stays
the better design; NN-LineFit is the cheapest network (~450 multiply-adds vs ~20 000).


**Update (full budget).** Trained again with the final NN-map recipe (DAgger 6 × 8 with the planning teacher, then 2 h of ES, 36 ms tick): no improvement, so the model is unchanged. A variant with LineFit's start-up PID fallback fixes the straight-corridor start crashes but is worse on the main benchmark. See [`../nnlf_full/README.md`](../nnlf_full/README.md).
