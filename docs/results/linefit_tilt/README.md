# LineFit tilt: root cause and fix (JOB 1, tasks A4)

**What.** In the replay, LineFit's fitted wall lines were visibly tilted against the real walls. Question: what tilts
them? Tested: (a) no ToF cone (`tof_rays 1`) vs the cone model, (b) the TRUE pose instead of odometry for placing the
points, (c) more axis iterations, plus no ToF latency. Then the cause was fixed.

**How.** `tools/linefit_tilt/tilt.cpp` (LineFit folder build; `python tools/exp/job1_linefit.py tilt`). Each tick
every fitted line is rotated into the world with the robot's TRUE current heading (so odometry drift before the
window does not count) and compared with the corridor axis and with the real wall pieces under its points.
16 straight 18/19 cm tracks (`t18_*` perfect walls, `t19_*` 30 cm tiles each set off by up to 1 cm, both directions),
10 runs each, **start-up included** (the old tool skipped the first 3 s, which hid the cause). Noise 0x = every noise
source and the wall jitter off.

**Replay (A4).** New layer "Fit window only" (key **O**) in every replay: only LineFit's window points of each wall
(left yellow, right magenta squares), the points the outlier step dropped (grey crosses), and each wall's line in
the colour of its own points; the panel shows each line's tilt against the real wall piece under its points.
`replay_fit_window.png`: t18_angle_l at 1.5 s, 1x noise.

## Numbers (rms tilt vs the track axis, degrees; `tilt_variants.csv`)

| variant | t18 perfect walls 0x | t18 1x | t19 tiles 0x | t19 1x |
|---|---|---|---|---|
| before fix | **1.30** | 1.47 | 2.26 | 3.72 |
| a) tof_rays 1 (no cone, no correction) | 0.02 | 0.45 | 1.46 | 3.07 |
| a') cone, no correction | 0.09 | 0.43 | 1.39 | 3.07 |
| b) true pose instead of odometry | 1.30 | 1.41 | 2.27 | 3.77 |
| b') true pose + no ToF latency | 1.30 | 1.38 | 2.26 | 3.77 |
| c) 6 axis iterations instead of 2 | 1.30 | 1.47 | 2.26 | 3.72 |
| **fix** | **0.016** | **0.42** | **1.42** | **3.05** |

Distance of LineFit's points from the real wall, 0x: before fix 0.7 mm, a') no correction 10.7 mm, fix 0.0 mm.

**Only (a) removes the tilt; (b) and (c) change nothing.** So it is not odometry, not latency, not the split/fit loop.

## Cause

The ToF reports the NEAREST return in its 19 deg cone, which against a wall at 45 deg comes from the cone edge, not the
axis. LineFit's cone correction places each point along that edge, but only once it knows the wall direction
(`axis_known`). The points seen before the first line were placed along the sensor axis, ~13 mm short of the wall.
For the next ~0.35 m (one window) the fit mixed both kinds of point: a 13 mm step inside the window, so the line
was tilted by up to 4.5 deg while the robot drove perfectly straight (`tilt.png`, right). It lasted until the old
points had left the window.

**Fix** (`PointDirection`, simulator AND firmware `LineFitCtrl`, equivalence test 0 mismatches): before the first
line, use the robot's heading as the axis guess (the same guess `UpdateLines` starts from), so every point is placed
the same way. `lf_cone_from_start 0` in `linefit_params.txt` restores the old behaviour.

What is left is not a fitting error: at 1x it is ToF noise over a 0.35 m window (0.4 deg); on the tile tracks
it is the tiles themselves (each slanted up to ~2 deg), and the line correctly follows the wall it sees.

## Effect on crashes (current model, 72 real-width tracks, 3 seeds x 10 runs per track; `crash_before_after.csv`)

| | 0x | 1x | 2x |
|---|---|---|---|
| before fix | 35.2 ± 0.3 % | 39.2 ± 0.7 % | 65.7 ± 1.5 % |
| after fix | **33.8 ± 0.1 %** | **37.8 ± 0.6 %** | 65.2 ± 1.5 % |

(± = std between the 3 seeds; 95 % CI of one value is about ± 2 points, 2 160 runs per cell; the seeds are the same
for both rows, so the 1.4-point drop at 0x and 1x is consistent, while 2x is within noise.)

**Conclusion.** The tilt came from LineFit switching how it places points (with the cone correction only after the
first line), not from the cone model itself, the odometry or the iterations. Fixed: tilt with perfect walls and no
noise 1.30 -> 0.016 deg, crashes -1.4 points at 0x and 1x. LineFit's crashes are dominated by other things: 90-degree
corners and crooked starts (see `../linefit_window/README.md`).
