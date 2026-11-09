# JOB 11: fixed-clock control vs wait-for-all-3 (comparison only)

**What.** Today the controller runs when all three ToF sensors have a fresh sample (25 ms ToF period, reading age
13-31 ms). Alternative: run the controller on a **fixed clock** (10, 20 or 38 ms) with the **newest** reading of each
sensor. Nothing in the firmware, the defaults or the committed models was changed; this is a simulator comparison.

**Simulator option** (`fixed_clock 1` in error_params.txt, off by default; equivalence test 0 mismatches with it off):
each sensor ranges on its own: period 25 ms x (1 + N(0, 1 %)) per run (clock tolerance), random phase per run, a sample
is usable 2 ms after it completes (poll + I2C read, as the firmware) and describes the robot's pose at the middle of the
20 ms timing budget before completion. At a control tick each sensor gives its newest usable sample; an old sample is
held unchanged (no new noise). **PID updates its D term only when a new side reading arrived**; LineFit adds a wall point
only from a new reading; NN and NN-map simply see the held values. The per-tick wheel step limit of the output smoothing
is scaled with the tick (same m/s per second).

**How.** `python tools/exp/job11.py <controller> <timing>` on Kaggle (`str-exp-j11-lf`, `str-exp-pack-a` (PID),
`str-exp-pack-d/e` (NN-map), `str-exp-pack-f` (NN)). Every controller was **retrained in every timing with the same
budget** (PID / LineFit: GA 15 generations from the committed model; NN: PID imitation + GA 15; NN-map: DAgger + ES 30),
including the wait-for-all-3 baseline. Report: 72 real-width tracks, 0x/1x/2x, 3 seeds x 10 runs per track (2 160 runs per
cell, CI about ± 2 points); wobble over finished runs at 1x. **Max safe speed**: with motors that can reach 0.31 m/s, the
highest top speed of 0.156 / 0.18 / 0.21 / 0.25 m/s whose crash % at 1x stays within 5 points of the same model at
0.156 m/s. Table: `table.csv` (from `tools/exp/report.py fixed_clock`), models `model_<controller>_<timing>.txt`.

## Numbers (crash %, ± = std between seeds)

| controller | timing | 0x | 1x | 2x | heading std (deg) | lateral std (mm) | mean speed (m/s) | max safe speed |
|---|---|---|---|---|---|---|---|---|
| NN-map | **wait-for-all-3 (25 ms)** | 1.4 | 13.5 ± 0.9 | 52.3 | 1.81 | 6.4 | 0.144 | 0.18 |
| NN-map | fixed 10 ms | 2.8 | 13.5 ± 0.5 | 50.6 | 1.78 | 6.4 | 0.143 | 0.18 |
| NN-map | fixed 20 ms | 3.0 | 13.5 ± 0.7 | 51.4 | 1.80 | 6.4 | 0.141 | 0.18 |
| NN-map | fixed 38 ms | 4.2 | 14.0 ± 1.0 | 50.1 | 1.70 | 6.3 | 0.114 | 0.156 |
| LineFit | **wait-for-all-3 (25 ms)** | 34.3 | 38.4 ± 0.6 | 64.8 | 4.62 | 11.6 | 0.143 | 0.21 |
| LineFit | fixed 10 ms | 33.9 | 38.0 ± 1.5 | 64.7 | 4.52 | 12.2 | 0.141 | 0.21 |
| LineFit | fixed 20 ms | 34.1 | 38.1 ± 1.4 | 64.8 | 5.19 | 12.1 | 0.141 | 0.21 |
| LineFit | fixed 38 ms | 34.1 | 37.6 ± 1.7 | 66.6 | 5.12 | 12.7 | 0.112 | (0.25)* |
| NN (old) | **wait-for-all-3 (25 ms)** | 30.5 | 42.4 ± 0.9 | 69.5 | 4.25 | 10.3 | 0.148 | 0.18 |
| NN (old) | fixed 10 ms | 31.1 | 44.2 ± 2.6 | 70.8 | 4.27 | 10.5 | 0.146 | 0.156 |
| NN (old) | fixed 20 ms | 25.3 | 41.6 ± 1.7 | 69.3 | 4.67 | 10.6 | 0.145 | **0.25** |
| NN (old) | fixed 38 ms | 32.1 | 41.9 ± 1.5 | 68.8 | 4.45 | 11.8 | 0.116 | (0.25)* |
| PID | **wait-for-all-3 (25 ms)** | 33.3 | 33.9 ± 0.5 | 61.4 | 3.91 | 9.0 | 0.142 | 0.25 |
| PID | fixed 10 ms | 31.2 | 35.6 ± 1.1 | 63.8 | 4.07 | 8.9 | 0.140 | 0.25 |
| PID | fixed 20 ms | 26.3 | 35.2 ± 2.0 | 65.4 | 2.92 | 8.9 | 0.142 | 0.25 |
| PID | fixed 38 ms | 26.8 | 35.0 ± 1.0 | 65.5 | 3.35 | 10.2 | 0.113 | (0.25)* |

\* A 38 ms tick makes every controller drive much slower (0.11-0.12 m/s instead of 0.14; it already does with today's
loop at a 38 ms tick: PID 0.116 m/s), so at a "top speed" of 0.25 m/s it really drives ~0.19 m/s: the higher "max safe
speed" is that slowness, not a better loop.

**One real difference: the old NN at a fixed 20 ms tolerates speed far better.** Crash % at 1x vs top speed (actual
speed in brackets): fixed 20 ms 43.1 / 44.6 / 44.3 / 46.6 % at 0.156 / 0.18 / 0.21 / 0.25 m/s (it really drives 0.241
m/s at the last point), today's loop 43.4 / 45.8 / 55.4 / 73.3 %, fixed 10 ms 45.4 / 53.8 / 75.8 / 86.6 %. This is one
trained model per timing, so it needs a second training seed before it is trusted.

PID (D term updated only on a new reading): at 20 / 38 ms it is better without noise (0x 26 vs 33 %, the GA found a
better start behaviour in that timing) but 1-2 points worse at 1x and 4 points worse at 2x (65 vs 61 %); its wait25
"retrained" model is the committed one (the GA did not beat it).

**Conclusion.** At 10 or 20 ms the fixed clock gives **the same crash rate as today's loop** for every controller
(differences ≤ 1.8 points, inside the ± 2 point interval) and the same wobble. The one exception is the old NN at
20 ms, which stayed safe up to 0.25 m/s where today's NN breaks at 0.21 m/s (see above; one training seed). At 38 ms the robot is slower and NN-map is slightly worse (0x 4.2 vs 1.4 %, max safe speed 0.156 vs
0.18). Reading the newest sample at a fixed rate gains nothing in the simulator because the ToF itself delivers a new
sample only every 25 ms: a faster clock mostly re-uses old readings, a slower one throws fresh ones away. **Keep the
wait-for-all-3 loop** for PID / LineFit / NN-map (simplest, equal results); a fixed 20 ms clock is only worth a second look
for the old NN at higher speeds.
