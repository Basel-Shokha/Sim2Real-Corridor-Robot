# LineFitHough - LineFit with Hough-transform wall finding (suggested by Dr. David Dovrat, 6 Nov 2026)

A copy of `../LineFit`; the ONLY change is how the two wall lines are found (`LineFitController.hpp`,
`HoughWalls` / `UpdateLinesHough`). Odometry, the steering law, the PID fallback and the tuned k_heading / k_center /
window are LineFit's, so a benchmark difference is the Hough effect alone.

**Hough transform:** a straight line is described by its direction and its distance from the robot. Every wall point
votes, for each candidate direction (2-degree steps), for its distance (1 cm bins). Points on one straight wall all vote
for the same (direction, distance) cell; a point in a gap's alcove, on a bump or a stray reading votes for some other
cell. Here: for each direction, the best cell LEFT of the robot plus the best cell RIGHT of it (a corridor = two
parallel walls); the direction with the most votes wins. Then the points within +-1.2 cm of each winner get the same
least-squares fit and the same wall checks as LineFit (>= 6 points, long enough, straight enough). Once the corridor
direction is known, only +-45 degrees around it are searched. Original fit kept as `UpdateLinesLsq()`.

| crash %, 20 runs per track | all tracks 0x | all tracks 1x | 20 cm error/gap tracks 1x |
|---|---|---|---|
| LineFit, 25 ms | 30.9 | 36.4 | 44.7 |
| **LineFitHough, 25 ms** | **29.5** | **33.7** | **43.6** |
| LineFit, 68 ms (run25 timing) | 32.0 | 40.5 | 45.0 |
| **LineFitHough, 68 ms** | **25.8** | **37.1** | **42.8** |

Where it helps / does not (crash causes, 1x): crooked starts much better (spawn 222 -> 165 before tuning), gaps and
bumps were already rare for LineFit (6 crashes), 90-degree bends dominate both (~300 crashes): a bend is not a straight
line, which neither method models. Tuning grid (10 runs/track, 1x): band 1.2 / 2 / 3 cm x search 15 / 30 / 45 deg:
32.7-35.1 %, wider search better, band hardly matters.

Not in any firmware yet. Benchmark: `tools/tune` folder name `LineFitHough` (evalrun with CTRL_LINEFIT in this folder).
Track lists are a copy of LineFit's: re-copy `sim_config.txt` when the track set changes.
