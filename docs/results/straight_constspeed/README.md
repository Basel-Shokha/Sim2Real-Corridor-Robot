# Straight corridors with the constant-speed models

**Reused unchanged from `docs/results/straight`** (`tools/straight/straight_bench.py`):

| Item | Setting |
|---|---|
| Tracks | The 20 tracks of `tracks/straight/`: 7 m long, 18 / 20 / 25 / 30 / 40 cm wide, perfect walls or walls with errors, each also reversed |
| Starts | As far off-centre and as crooked as fits: 10 mm margin, heading cap 30° |
| Budget | 3 seeds × 10 runs per track, noise 0x / 1x / 2x |
| Control tick | 25 ms |
| Metrics | The same as `docs/results/straight` |

That folder is not touched. Code: `tools/straight/straight_cs.py`.

## Modes

**Mode A (`A010`, `A014`): everyone at one fixed forward speed (0.10 or 0.14 m/s), steering only.**
- PID and the three LineFits: the constant-speed models, with base = that speed.
- NN 5-8-2: turn = (v_r − v_l) / 2 of its outputs.
- NN-map, NN-map wide and NN-LineFit: their turn output; the speed output is ignored (`fixed_speed_mps`).

**Mode B: as designed.**
- The constant-speed models at their own 0.120 m/s.
- The NNs with their learned speed, so their rows are the same runs as in `docs/results/straight`.

## Crash %, 1x noise, walls with errors (mean ± std over 3 seeds; 60 runs per cell)

### Mode A, everyone at 0.10 m/s

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 83.3 ± 9.4 | 55.0 ± 7.1 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | 83.3 ± 6.2 | 23.3 ± 4.7 | 0.0 ± 0.0 | 20.0 ± 0.0 | 3.3 ± 2.4 |
| LineFit-Hough | 78.3 ± 10.3 | 26.7 ± 13.1 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | 85.0 ± 0.0 | 20.0 ± 8.2 | 1.7 ± 2.4 | 8.3 ± 4.7 | 0.0 ± 0.0 |
| NN 5-8-2 | 95.0 ± 4.1 | 56.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | 93.3 ± 2.4 | 60.0 ± 10.8 | 58.3 ± 6.2 | 53.3 ± 6.2 | 48.3 ± 4.7 |
| NN-map | 76.7 ± 11.8 | 23.3 ± 13.1 | 3.3 ± 4.7 | 1.7 ± 2.4 | 1.7 ± 2.4 |
| NN-map wide | 91.7 ± 4.7 | 28.3 ± 8.5 | 11.7 ± 9.4 | 43.3 ± 6.2 | 76.7 ± 12.5 |

### Mode A, everyone at 0.14 m/s

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 83.3 ± 6.2 | 33.3 ± 2.4 | 8.3 ± 2.4 | 1.7 ± 2.4 | 1.7 ± 2.4 |
| LineFit | 88.3 ± 2.4 | 23.3 ± 10.3 | 0.0 ± 0.0 | 11.7 ± 2.4 | 0.0 ± 0.0 |
| LineFit-Hough | 81.7 ± 4.7 | 21.7 ± 11.8 | 0.0 ± 0.0 | 0.0 ± 0.0 | 1.7 ± 2.4 |
| LineFit-RANSAC | 93.3 ± 2.4 | 26.7 ± 11.8 | 0.0 ± 0.0 | 8.3 ± 4.7 | 0.0 ± 0.0 |
| NN 5-8-2 | 83.3 ± 6.2 | 23.3 ± 4.7 | 1.7 ± 2.4 | 0.0 ± 0.0 | 1.7 ± 2.4 |
| NN-LineFit | 91.7 ± 2.4 | 66.7 ± 11.8 | 68.3 ± 6.2 | 31.7 ± 6.2 | 66.7 ± 9.4 |
| NN-map | 80.0 ± 7.1 | 25.0 ± 4.1 | 3.3 ± 4.7 | 3.3 ± 2.4 | 3.3 ± 2.4 |
| NN-map wide | 81.7 ± 4.7 | 28.3 ± 6.2 | 11.7 ± 9.4 | 33.3 ± 8.5 | 40.0 ± 10.8 |

### Mode B: constant-speed models at 0.120 m/s, NNs as designed

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 81.7 ± 8.5 | 40.0 ± 4.1 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | 88.3 ± 9.4 | 21.7 ± 2.4 | 0.0 ± 0.0 | 16.7 ± 2.4 | 1.7 ± 2.4 |
| LineFit-Hough | 90.0 ± 4.1 | 28.3 ± 12.5 | 0.0 ± 0.0 | 1.7 ± 2.4 | 3.3 ± 2.4 |
| LineFit-RANSAC | 91.7 ± 8.5 | 26.7 ± 8.5 | 0.0 ± 0.0 | 1.7 ± 2.4 | 0.0 ± 0.0 |
| NN 5-8-2 | 90.0 ± 4.1 | 26.7 ± 4.7 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | 86.7 ± 4.7 | 65.0 ± 10.8 | 65.0 ± 10.8 | 36.7 ± 2.4 | 66.7 ± 4.7 |
| NN-map | 76.7 ± 8.5 | 31.7 ± 4.7 | 3.3 ± 4.7 | 3.3 ± 2.4 | 3.3 ± 4.7 |
| NN-map wide | 83.3 ± 2.4 | 26.7 ± 6.2 | 8.3 ± 8.5 | 26.7 ± 8.5 | 38.3 ± 4.7 |

### Old: everyone as designed (`docs/results/straight/runs_25ms.csv`)

The old benchmark had no LineFit-RANSAC.

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 86.7 ± 2.4 | 38.3 ± 8.5 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | 88.3 ± 2.4 | 21.7 ± 8.5 | 1.7 ± 2.4 | 18.3 ± 2.4 | 3.3 ± 2.4 |
| LineFit-Hough | 88.3 ± 2.4 | 21.7 ± 11.8 | 0.0 ± 0.0 | 1.7 ± 2.4 | 5.0 ± 4.1 |
| NN 5-8-2 | 90.0 ± 4.1 | 26.7 ± 4.7 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | 86.7 ± 4.7 | 65.0 ± 10.8 | 65.0 ± 10.8 | 36.7 ± 2.4 | 66.7 ± 4.7 |
| NN-map | 76.7 ± 8.5 | 31.7 ± 4.7 | 3.3 ± 4.7 | 3.3 ± 2.4 | 3.3 ± 4.7 |
| NN-map wide | 83.3 ± 2.4 | 26.7 ± 6.2 | 8.3 ± 8.5 | 26.7 ± 8.5 | 38.3 ± 4.7 |

### Perfect walls, 1x

**Mode A at 0.10 m/s:**

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | 26.7 ± 2.4 | 40.0 ± 10.8 | 46.7 ± 12.5 | 13.3 ± 6.2 | 6.7 ± 6.2 |
| NN-map | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | 0.0 ± 0.0 | 0.0 ± 0.0 | 13.3 ± 2.4 | 21.7 ± 4.7 | 5.0 ± 0.0 |

**Mode B:**

| method | 18 cm | 20 cm | 25 cm | 30 cm | 40 cm |
|---|---|---|---|---|---|
| PID | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-Hough | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| LineFit-RANSAC | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN 5-8-2 | 1.7 ± 2.4 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-LineFit | 23.3 ± 6.2 | 50.0 ± 8.2 | 53.3 ± 18.4 | 21.7 ± 2.4 | 16.7 ± 12.5 |
| NN-map | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 | 0.0 ± 0.0 |
| NN-map wide | 0.0 ± 0.0 | 0.0 ± 0.0 | 15.0 ± 4.1 | 18.3 ± 4.7 | 6.7 ± 2.4 |

## Full tables and plots

- **Full tables** (0x / 1x / 2x, centring, settle, progress): `tables_A010.md`, `tables_A014.md`, `tables_B.md`.
- **Crash % vs width:**

  ![A010](crash_vs_width_A010.png)
  ![A014](crash_vs_width_A014.png)
  ![B](crash_vs_width_B.png)

- **Other plots:** `centring_vs_width_<mode>.png`, `trajectories_20cm_errors_<mode>.png`.
- **Raw runs:** `runs_<mode>.csv`, `traj_<mode>.csv`.

## What we see

**Perfect walls**
- PID, LineFit, LineFit-Hough, LineFit-RANSAC, NN 5-8-2 and NN-map crash at most 1.7 % in every width and mode.
- NN-LineFit crashes 7–58 % and NN-map wide crashes 0–22 % in every mode.

**18 cm with wall errors**
- Every method crashes 77–95 % in every mode.

**20 cm with wall errors, 0.10 m/s**
- PID (55 %) and NN 5-8-2 (57 %) crash about twice as often as the LineFits (20–27 %) and NN-map (23 %).
- At 0.14 m/s, PID is 33 % and NN 5-8-2 is 23 %.
- So PID and NN 5-8-2 crash less here when they drive faster.

**25–40 cm with wall errors**
- PID, the LineFits, NN 5-8-2 and NN-map crash at most 20 %.
- LineFit has a bump at 30 cm in every mode: 20.0 / 11.7 / 16.7 %. The old benchmark had it too: 18.3 %.
- NN-LineFit (32–68 %) and NN-map wide (8–77 %) crash much more at 25–40 cm than the other methods.

**Mode B against the old as-designed numbers**
- The constant-speed PID / LineFit / Hough are within one seed std of the old numbers at every width.
- The NN rows match the old runs exactly, as they should.
