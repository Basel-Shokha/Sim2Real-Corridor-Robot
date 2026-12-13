# NNMap - the NN-map controller (Nicole's idea, 6 Nov 2026)

The network does not only see this instant's three ToF readings: it sees a **map of the recent wall points drawn
around the car** (origin = drive-axle midpoint, x forward, y left), so it can see a wall that just ended, a corner
it is entering, which way the corridor bends. Design and references: [`docs/design_nn_map.md`](../docs/design_nn_map.md).

## What is where

| File | What |
|---|---|
| `../firmware/shared_with_simulator/nnmap.h` | **the controller itself**: odometry, point memory, PointNet network, output mapping. Plain C++, included by BOTH the simulator and the firmware (nothing is ported by hand). |
| `MapBrain.hpp` | the simulator's wrapper (model file load / save, weight init) |
| `Robot.hpp` | copy of `NN/Robot.hpp`; the only differences: `MapBrain`, `Observe` every tick, and a teacher override used in training |
| `Teacher.hpp` | the imitation teacher: sees the TRUE pose and track (never the robot), steers a point 5 cm ahead of the axle onto the middle between the actual walls, slows for bends |
| `MapTrain.hpp` | backpropagation through the network (max pool -> arg-max point) + Adam |
| `train.cpp` | phases `teacher`, `gradcheck`, `dagger`, `es`, `eval` (see the comment at the top) |
| `best_nnmap_model.txt` | the trained model (`topology nnmap ...`, 1 626 weights, `map` line) |
| `sim_config.txt`, `error_params.txt`, other `*.hpp` | copies of `NN/` (same tracks, same noise, same reward weights) |

## The network

```
per point (x, y, age, valid)  -> 16 -> 16   shared weights, tanh   (60 points: 20 sets x 3 sensors)
max + mean over the points    -> 32
+ 2 wheel speeds (encoders)   -> 34 -> 24 -> 16 -> 2    tanh, tanh, linear
speed = top * sigmoid(out0)   (0 .. 0.156 m/s: it cannot ask for reverse)
turn  = 2.5 rad/s * tanh(out1),  wheels = speed -/+ turn * track / 2  (scaled down together if one would exceed top)
then steer smoothing + NoReverse, as for NN / PID / LineFit
```

Points: every tick the three readings become points (sensor position + reading along its axis; a reading of 1 m or
more is "no wall": put at 1 m and flagged valid = 0). This tick's three are always in; a copy is **stored every 1 cm
driven or 3 degrees turned**, the last 19 kept. Why not "the last 20 ticks": at 0.156 m/s and 25 ms, 20 ticks are
only 8 cm of driving, less than the car; 20 sets 1 cm apart cover ~20 cm of wall at any speed.

## Train / check

```
cd NNMap
g++ -std=c++17 -O3 -fopenmp -I. train.cpp -o train
./train --phase gradcheck           # backprop = finite differences, trainer forward = firmware forward
./train --phase teacher             # the teacher's own crash rate (must be low: it is what the net copies)
./train --phase dagger              # imitation, 6 rounds (~10 min on 4 threads)
./train --phase es --resume best_nnmap_model.txt --seconds 3600   # evolution strategies on the NN reward
./train --phase eval --trials 20
```

From the repo root: `python tools/train.py NNMap [--minutes 40] [--scratch]` (kept only if the crash rate improves),
`python tools/train.py bench NNMap`, `python tools/gen_nnmap_header.py` (firmware weights), `sh tools/equiv/run_equiv.sh`
(sim = firmware, tick by tick). Kaggle: `kaggle-train.yml` with `only = NNMap` (or e.g. `NN,NNMap`).

## On the robot

`firmware/shared_with_simulator` (not `robot_fw_run25`): web page button **NN-map**, or `MODE MAP`. The weights are compiled in
from `firmware/shared_with_simulator/nnmap_model.h`; the top speed is `model_vmax`, as for the NN. Log channels c0..c3: speed
fraction, turn fraction, number of map points, odometry heading.
