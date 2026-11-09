# JOB 9: NN-map capacity (wider / deeper)

**What.** Today: per-point network 4 -> 16 -> 16 (shared by all 60 points), head 34 -> 24 -> 16 -> 2. Variants:
**wide** per-point 32-32; **deep** head 32-32-16-2; **both**; and **wide_k25** = wide + the best other history length
of JOB 7 (25 readings; JOB 7 found 20 readings best, 25 second).

**How.** As JOB 7 (`nnmap_variants.py`, sizes set by the `NNMAP_*` compile-time macros; defaults and firmware unchanged,
gradient check passes for every shape): the same imitation + ES budget, the same seed, 72 real-width training tracks, report
on the training tracks (2 160 runs per cell) and the 12 held-out real-width tracks `hr_*` (1 080 runs per cell).
Kaggle notebooks `str-exp-nv-wide/deep/both/widek25`.

**ESP32 cost** = multiply-adds per tick with a full map (60 points); estimate of the time with ~20 ns per float
multiply-add and ~0.5 us per tanh at 240 MHz (an ESTIMATE: the firmware logs `compute_us`; check it on the robot).

## Numbers (crash %)

| variant | MACs / tick | tanh / tick | est. ESP32 | train 0x | train 1x | train 2x | held-out 0x | held-out 1x | held-out 2x | speed 1x |
|---|---|---|---|---|---|---|---|---|---|---|
| base (today, retrained) | 20 432 | 1 960 | ~1.4 ms | 3.6 | 13.9 ± 1.1 | 51.5 | 0.0 | 16.9 ± 2.2 | 67.7 | 0.146 |
| **wide** (per-point 32-32) | 71 120 | 3 880 | ~3.4 ms | **1.4** | **11.2 ± 0.5** | **51.2** | **0.0** | **16.2 ± 1.4** | **65.6** | 0.144 |
| deep (head 32-32-16-2) | 21 856 | 2 000 | ~1.4 ms | 2.7 | 13.4 ± 1.2 | 51.4 | 0.6 | 20.4 ± 1.9 | 66.2 | 0.143 |
| both | 72 800 | 3 920 | ~3.4 ms | 2.0 | 12.9 ± 0.5 | 52.1 | 0.1 | 18.1 ± 2.3 | 66.4 | 0.143 |
| wide_k25 | 88 400 | 4 840 | ~4.2 ms | 2.8 | 12.7 ± 0.6 | **50.3** | 0.0 | 19.1 ± 1.0 | 67.2 | 0.142 |
| pp3x24 (per-point 24-24-24, 3 layers) | 76 496 | 4 360 | ~3.7 ms | 1.9 | 11.6 ± 0.7 | 50.5 | 0.0 | 16.0 ± 1.8 | 65.7 | 0.143 |

All are under the 5 ms per tick limit (wide_k25 the closest).

**Overfitting check.** A variant that improves on the training tracks but not on the held-out tracks / at 2x is
over-fitting. **deep** and **both** are exactly that: on the training tracks 13.4 / 12.9 % (better than base 13.9) but
on the held-out tracks 20.4 / 18.1 % (worse than base 16.9) - the bigger head memorises the training layouts. **wide** is
better everywhere: training 1x 11.2 vs 13.9 %, 0x 1.4 vs 3.6 %, held-out 1x 16.2 vs 16.9 % (within noise), 2x 65.6 vs
67.7 % on held-out: no sign of over-fitting. A wider per-point network sees the shape of each wall piece better; the head
does not need to be bigger.

**Combined with the history length (JOB 7):** JOB 7 found today's 20 readings best, so "wide" already is the combination;
wide + 25 readings (the second-best history) is worse than wide alone at 0x/1x on the training tracks (2.8 / 12.7 vs
1.4 / 11.2 %) and on new layouts (19.1 vs 16.2 %), equal at 2x, and costs 25 % more compute (~4.2 ms, close to the limit).

**Wider and deeper per-point net (pp3x24, added later).** Three shared per-point layers of 24 instead of two of 32
(fewer weights: 2 978 vs 3 258; slightly more compute, ~3.7 vs ~3.4 ms, because of more tanh). Kaggle `str-exp-nv-pp3x24`,
same budget as the others (ES model chosen). Result: a tie with wide - training 1x 11.6 vs 11.2 %, new layouts 16.0 vs
16.2 %, 2x 50.5 vs 51.2 %, all within the seed spread. A third per-point layer does not buy anything measurable.

**Conclusion.** Use the **wide per-point network (32-32) with 20 readings**: -2.7 points at 1x on the training tracks, no worse on new
layouts, ~3.4 ms per tick on the ESP32 (estimate, under 5 ms). A deeper head over-fits; a third per-point layer (24-24-24) ties with wide at slightly more compute. Not in the firmware yet (the
firmware's `nnmap.h` would need `NNMAP_H1/H2 32` and the new model in `nnmap_model.h`; the equivalence test must then pass).
