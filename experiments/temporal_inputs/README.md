# Does temporal information help the 5-8-2 controller?

Three input layouts, hidden size fixed at 8, trained and benchmarked identically.

| variant | inputs | extra information |
|---|---|---|
| BASELINE | 5 | 3 ToF + 2 wheel commands |
| V1 | 8 | + per-sensor closing speed: EMA `s = 0.7s + 0.3d`, then `(s - s_prev)/dt`, normalized by max speed, clamped to [-1,1] |
| V2 | 8 | + the previous tick's 3 ToF distances, scaled like the current ones |

## Protocol

15 runs: 3 variants x 5 training seeds (0, 100, 200, 300, 400). Every run used 1000 generations,
the same tracks from `sim_config.txt`, the same `error_params.txt`, and the same evaluation RNG
streams. `seed_offset` shifts only population init and mutation, so runs differ in search but are
scored on identical episodes. Each trained model was then benchmarked with `benchmark.cpp` over all
four noise multipliers and all five tracks, 50 trials per track per tier.

Reproduce:

    g++ -std=c++17 -O3 -fopenmp -DNN_VARIANT=$V train.cpp -o train_v$V -lxlsxwriter -lpthread
    ./train_v$V model_v${V}_s${SEED}.txt 1000 train_v${V}_s${SEED}.csv $SEED
    ./benchmark_v$V model_v${V}_s${SEED}.txt bench_v${V}_s${SEED}.csv
    python3 analyze.py [--drop-degenerate]

## Result

V1 is worse than baseline on completion at every one of the 5 seeds, and 2 of its 5 runs collapsed
entirely. V2 edges out baseline on crash rate and is far more consistent, but beats it on completion
in only 3 of 5 seeds -- within noise at n=5. Between-seed variance of a single variant is larger
than the gap between variants.

`model_v*_s*.txt` are the trained champions. They are NOT drop-in replacements for
`best_robot_model.txt`: V1/V2 models are 8-input networks and the topology line makes a baseline
binary refuse them, which is intended.
