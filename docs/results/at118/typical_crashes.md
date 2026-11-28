# Typical crash per controller (118 mm, 36 ms, final models)

Worst section type at 1x, its worst track, the crash nearest the median crash place; re-recorded normal and "faster x1.5" (battery_v x1.5 = 12.075 V, exp_wheel_max_mps 0.234, --top-speed 0.234), same seed.

| controller | worst type (1x crash) | track (crashes) | crash t / cause | normal replay | x1.5 replay |
|---|---|---|---|---|---|
| PID | S-bend (90/90) (90.0 %) | sec_sbend_l (57/60) | 4.61 s, curve | CRASHED 4.61 s (reproduced) | CRASHED 3.49 s |
| LineFit | 90-deg corner R (100.0 %) | sec_c90_r (60/60) | 6.77 s, curve | CRASHED 6.77 s (reproduced) | CRASHED 5.62 s |
| LineFit-Hough | 180-deg turn (100.0 %) | sec_t180_l (60/60) | 6.30 s, curve | CRASHED 6.30 s (reproduced) | CRASHED 4.54 s |
| LineFit-RANSAC | 90-deg corner R (100.0 %) | sec_c90_r (60/60) | 6.44 s, curve | CRASHED 6.44 s (reproduced) | CRASHED 5.33 s |
| NN-LineFit | 180-deg turn (100.0 %) | sec_t180_l (60/60) | 7.88 s, curve | CRASHED 7.88 s (reproduced) | CRASHED 7.38 s |
| NN 5-8-2 | start beside an open side (97.7 %) | sec_startopen_l_0 (60/60) | 2.56 s, spawn | CRASHED 2.56 s (reproduced) | CRASHED 2.12 s |
| NN-map | 180-deg turn (25.8 %) | sec_t180_r (18/60) | 7.78 s, curve | CRASHED 7.78 s (reproduced) | CRASHED 4.50 s |
