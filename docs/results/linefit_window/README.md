# A1: LineFit window sweep in metres

**What.** Crash % of LineFit as a function of its window (the wall points of the last W metres driven), at fixed
gains (the current model: k_heading 0.708, k_center 4.59; its trained window is 0.346 m).

**How.** `python tools/exp/job1_linefit.py window`. 72 real-width tracks (18-20 cm incl. `w20_*`), 0x/1x/2x noise on
every track, 3 seeds x 10 runs per track (2 160 runs per cell). Tilt fix included. Error bars: 95 % Wilson interval.

## Numbers (`window_sweep.csv`, crash causes `window_causes.csv`)

| window | 0x | 1x | 2x | mean finish 1x |
|---|---|---|---|---|
| 0.1 m | 65.3 % | 85.0 % | 95.1 % | 17.5 s |
| 0.2 m | 34.4 % | 43.1 % | 68.5 % | 20.5 s |
| **0.3 m** | **33.9 %** | **38.2 %** | **65.2 %** | 20.3 s |
| 0.5 m | 33.8 % | 39.6 % | 69.1 % | 20.9 s |
| 0.8 m | 33.8 % | 43.6 % | 72.8 % | 22.1 s |

(std between seeds 0.1-2.3 points; 95 % CI about ± 2 points.)

Crash causes at 1x (of 2 160 runs): curve (90-degree corners, S-turns) ~450 for EVERY window, start (spawn) ~250 for
every window; what the window changes is the straight-wall crashes: width_step 90 / straight wall 6 at 0.3 m vs
498 / 347 at 0.1 m and 142 / 52 at 0.8 m.

![](window_sweep.png)

**Conclusion.** 0.3 m is best, 0.3-0.5 m is flat within noise at 0x and 1x; under 2x noise the longer window loses
(more points from where the robot was, slower to see a change). 0.1 m (~6 points per side at 0.156 m/s and 25 ms)
cannot average the ToF noise at all. The trained 0.346 m is already at the optimum. The 34 % floor at 0x is
not a window question: ~2/3 of it are the 90-degree corners (a line cannot fit a bend) and the rest crooked
starts.
