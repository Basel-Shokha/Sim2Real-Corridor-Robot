# Start rule for the LineFit family (+ PID gap rule) — Nov 28 2026

Code: `LineFit/BlindStart.hpp` (copies in LineFitHough/, PID/, NNMap/), firmware `firmware/newest_firmware/controllers.h`
BlindStart. Script: `tools/exp/startrule.py` (train / run / table). Setup for everything here: 36 ms tick, track 118 mm,
enc 8340.4 ticks/rev, wheel_ff 2.7 / 15, cs_v_min 0.0115 (`startrule.SETUP`).

**Rule** (only while there is no corridor axis yet): slow start (speed_frac 0.25), and gap-aware steering on the side
readings: both < width + margin → PID law; one side far → follow the seen wall at width / 2; both far → straight.
Defaults: width 0.20 m, margin 0.10 m (a side ≥ 0.30 m is "far"). min_fit_spread_m was added to every training grid
(0.03 / 0.05 / 0.08 / 0.12). The rule doesn't lower the 6-point minimum for a line fit.

## Decisions (keep only if better at main 1x)

| controller | baseline 1x | new 1x | kept | min spread | training time |
|---|---|---|---|---|---|
| PID (gap rule) | 34.0 ± 1.1 | **27.9 ± 1.8** | yes | – | 96 min (no-gap retrain: 55 min) |
| LineFit | 35.4 ± 0.4 | **31.4 ± 0.7** | yes | 0.12 | 130 min |
| LineFit-Hough | 35.5 ± 0.5 | **33.6 ± 1.0** | yes | 0.05 | ~7 h (GA stopped by hand at gen 20; grid winner used) |
| LineFit-RANSAC | 35.8 ± 0.7 | 35.3 ± 0.5 | yes (marginal, within seed spread; hidden 1x worse 41.8 vs 35.1) | 0.12 | 247 min |
| NN-LineFit | 23.7 ± 0.8 | **21.1 ± 0.3** | yes | 0.12 | 164 min |

Trained on Kaggle (4 CPU threads each). Caveat: LineFit and LF-RANSAC are worse on the hidden hr_* tracks (41.6 / 41.8 vs
36.8 / 35.1); Hough and NN-LineFit are better there.

Full tables (main 0x/1x/2x, hidden, straight corridors B 20/25/30/40 cm, 59 section tracks, ± seed spread): `tables.md`.

## PID with and without the gap rule

| | main 1x | hidden 1x |
|---|---|---|
| baseline | 34.0 | 40.3 |
| baseline + gap rule (no retrain) | 29.4 | 38.6 |
| retrained without gap | 37.4 | 37.0 |
| **retrained with gap (installed)** | **27.9** | 38.2 |

## Track 124.9 → 118 mm, models not retrained (main 1x / hidden 1x)

NN 5-8-2 39.3 → 37.6 / 34.9 → 31.6; NN-map 13.4 → 10.9 / 15.4 → 11.6; NN-LineFit 25.4 → 23.7. None got worse.

## Firmware (newest_firmware)

`constspeed_defaults.h` and `nnlf_model.h` were regenerated from the installed models. The start rule is on for all 5
controllers. Equivalence at 36 ms with the rule on (`tools/equiv/run_equiv_startrule.sh`, now with LF-Hough too): PID,
LineFit, LF-Hough, LF-RANSAC, NN-LineFit, both wheel models, 0 mismatching ticks. The existing suite
`run_equiv_run25_constspeed.sh` passes, and fwcheck is OK.
