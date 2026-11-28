# Classic controllers at the 36 ms tick

`python tools/exp/classic_36ms.py run` and `table`.
- Each current model is benchmarked at 25 ms (the report) and at 36 ms (`nnmap_36ms.T36`).
- Benchmarks: main 72 tracks, 3 seeds × 10, 0x/1x/2x; hidden `hr_*` 3 × 30; straight corridors mode B; section
  tracks 59 × 3 × 20.
- The tables are in `tables.md`.

**Retraining rule:** retrain only a controller that is worse at 36 ms beyond the seed spread at 1x (36 ms minus its std
above 25 ms plus its std). Only LineFit-RANSAC qualified: 41.8 ± 0.3 vs 40.2 ± 0.8.

**LineFit-RANSAC** was retrained with its own recipe at 36 ms in 209 min on Kaggle, and is better at 36 ms: 1x 38.0 ± 1.1 vs
41.8 ± 0.3; it is installed as `LineFit/best_linefit_model_ransac_constspeed.txt` (the old one is in git history).

**PID, LineFit, LineFit-Hough and NN 5-8-2** are within the spread at 36 ms and keep their models.
