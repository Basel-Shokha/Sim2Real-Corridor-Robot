# Straight_Wall_Project

Goal: start badly placed (rotated up to ±80°, off-centre), then drive the whole straight track
**parallel to the walls** and **centred between them**, without being fooled by wall errors
(slanted segments, bumps, gaps, per-episode jitter) or sensor/encoder noise.

The same simulator, tracks, noise model (`error_params.txt`) and reward drive two controllers:

| Folder | Controller | What training chooses |
|---|---|---|
| [`NN/`](NN/) | 5-8-2 neural network (3 ToF + 2 encoder inputs → 2 wheel speeds) | 66 weights and biases |
| [`PID/`](PID/) | PID on `err = left − right` (the ±45° side sensors) | Kp, Ki, Kd (optionally the cruise speed) |

Both are trained by the same genetic algorithm (`train.cpp`) on the same 12 straight tracks with the
same reward, and tested by the same noise sweep (`benchmark.cpp`), so the comparison is like for like.
Each folder is self-contained: build and run it from inside that folder.

## Result so far (simulation)

Benchmark: 12 tracks × 50 runs per noise level; noise level = multiplier on every value in `error_params.txt`.

| Noise | NN crash rate | PID crash rate | NN finished | PID finished |
|---|---|---|---|---|
| 0× (noise-free) | 0.0% | 0.0% | 100.0% | 100.0% |
| 0.5× | 0.0% | 0.0% | 100.0% | 100.0% |
| 1× (configured noise) | 0.0% | 1.0% | 99.5% | 99.0% |
| 2× | 0.8% | 3.8% | 97.2% | 94.2% |

Training score on the shared reward (higher is better): NN 55,238, PID 52,553.

- Both controllers solve the straight-track task at the configured noise level.
- The NN degrades more gracefully as noise grows; the PID's failures concentrate on the narrow and
  mixed-offset tracks.
- The trained PID ends up close to a pure **P** controller (Ki ≈ 0.003, Kd ≈ 0.0005): with noisy ToF
  readings, the derivative mostly amplifies noise, and training turned it down by itself.
- Training also drove the cruise speed to the maximum when allowed to choose it (the reward pays for
  finishing fast).

PID model: `PID/best_pid_model.txt` (Kp 0.696, Ki 0.0033, Kd 0.00054, cruise 100% of 0.45 m/s),
trained 120 generations from random gains with `--seed 7`.
