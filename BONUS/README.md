# BONUS: a 5-sensor robot (for fun, separate from the project)

**Question:** what if the robot had two more ToF sensors, at **90 deg left and right**, so the 45 deg sensors look
ahead and the 90 deg ones say "you are here"? Can NN-map get to ~0 % crashes with them?

Nothing in here changes the project: no firmware, no committed model, no project track is touched. Everything this
experiment needs is in this folder.

| path | what |
|---|---|
| `NNMap5/` | the NN-map simulator + trainer, copied from `NNMap/` and converted to **5 sensors everywhere** (`NS = 5` in `SimConfig.hpp`): sensor table, ToF noise / dropouts / mounting error / reading age / fixed-clock timing, the glitch filter, the delay buffers, the reward's closest-wall term, the log recorder. Sensors: 0 right 45, 1 front, 2 left 45 (the real robot's, same indices as the project, so the emergency / reflex code that reads 0..2 is unchanged) + 3 right 90, 4 left 90 on the body edges (6 cm ahead of the axle, +-7 cm). `nnmap5.h` = own copy of the network with `S = 5`. Firmware headers (wheel PID, smoothing, emergency) are used read-only from the project. |
| network | built **deeper** than the main NN-map: per-point layers 24-24 (main 16-16), head 32-32-16 (main 24-16), 5 points per tick in the map (main 3) |
| `tracks/` | the **big test tracks** (`gen_big_tracks.py`): ~12 m each, widths **0.19 m (robot + 5 cm) to 0.40 m**, turns of **30 / 45 / 60 / 90 / 120 / 150 / 180 deg** left and right at the tightest radius the body can drive, each track also reversed. Every layout is checked: the body sweeps through everywhere, no wall crosses another. **Test only, never trained on.** |
| `run_bonus.py` | trains and benchmarks (below) |
| `results/` | `benchmark.md`, the trained model, the log, `big_tracks.svg` (picture of the big tracks) |

**Training** (robot's clocks: 68 ms tick, glitch hold 2 s, measured noise): the usual training tracks + the sharp-turn
tracks (60-180 deg incl. horseshoes, both directions); DAgger from scratch, then evolution strategies with the x4
centring reward on straight tracks only. Runs on Kaggle (`python3 BONUS/run_bonus.py`).

**Benchmark:** the firmware's 3-sensor NN-map vs the 5-sensor one, 20 runs per track: usual tracks, held-out sharp
turns, the big tracks.

To use it on the real robot you would need two more VL53L1X sensors, their wiring and a firmware port of `nnmap5.h`:
not done, this is a what-if.
