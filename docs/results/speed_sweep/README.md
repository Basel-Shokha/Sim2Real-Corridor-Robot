# Speed sweep (JOB 3): crash %, wobble and steering saturation vs top speed

**Speed definitions** (all controllers): forward speed = (v_left + v_right) / 2, turn = (v_right − v_left) / 2.
A fixed **forward top speed V** (sim key `exp_top_speed_mps`, off by default) replaces 0.156 m/s inside each controller:
PID and LineFit cruise at V with their turn law unchanged; NN-map's speed output is V × sigmoid; the old NN (two wheel
outputs) has **both outputs scaled** by V / 0.156. Wheels are still clamped to the real ceiling 0.156 m/s.

**How.** `python tools/exp/job3_speed.py`. 72 real-width tracks, 0x/1x/2x on every track, 3 seeds × 10 runs per track
per point (2 160 runs per cell, 95 % CI about ± 2 points; ± below = std between seeds). Wobble = std of the heading
error and of the lateral offset over finished runs after the first 3 s (1x). **Steering saturation** = share of
driving ticks where more than 2 mm/s of the requested turn was lost because a wheel hit the ceiling (old NN: a wheel
output pinned at |tanh| > 0.98); **PWM saturation** = a wheel PID at PWM 255. Three passes:

* **real**: 0.05-0.156 m/s, the real motors (they top out at ~0.155 m/s);
* **virtual wheel max**: motors twice as strong (battery 16.1 V, wheel-PID gains halved so the inner loop behaves the
  same in m/s), wheel ceiling 0.31 m/s: removes saturation, and lets the top speed go past the real maximum
  (0.18, 0.21 m/s). Control check: at 0.11 m/s it matches the real pass (PID 41.2 vs 40.7 %);
* **virtual + no reaction delay**: as above plus no ToF reading age (13-31 ms) and no output smoothing.

Files: `speed_sweep.csv` (all numbers), `speed_causes.csv` (crash causes), `speed_sweep.png`.

## Crash % at 1x (real motors)

| top speed | 0.05 | 0.07 | 0.09 | 0.11 | 0.13 | **0.156** |
|---|---|---|---|---|---|---|
| PID | 65.1 | 54.1 | 44.8 | 42.6 | 39.6 | **33.9** |
| LineFit | 65.0 | 51.3 | 46.6 | 41.9 | 39.0 | **37.8** |
| LineFit-Hough | 57.9 | 43.1 | 39.1 | 36.6 | 36.0 | **36.2** |
| NN (old) | 70.8 | 66.3 | 56.5 | 49.6 | 42.3 | **37.7** |
| NN-map | 26.0 | 23.2 | 21.3 | 17.8 | 15.1 | **12.7** |

0x / 2x and wobble per point are in the CSV. Mean speed at V = 0.156: 0.141-0.147 m/s (the motors' ceiling).

## Above the real maximum (virtual motors), crash % at 1x

| top speed | 0.13 | 0.156 | 0.18 | 0.21 |
|---|---|---|---|---|
| PID | 39.6 | 38.1 | 40.4 | 38.7 |
| PID, no reaction delay | 39.6 | 38.8 | 37.5 | 36.6 |
| LineFit-Hough | 36.9 | 37.0 | 36.5 | 36.4 |
| LineFit-Hough, no delay | 35.1 | 34.7 | 34.7 | 33.8 |
| NN (old) | 42.3 | 40.1 | 47.7 | **67.9** |
| NN (old), no delay | 37.7 | 34.3 | 40.0 | **60.2** |
| NN-map | 15.1 | 12.6 | 13.8 | **21.1** |
| NN-map, no delay | 14.6 | 12.3 | 13.0 | **17.7** |

Steering saturation at 0.156 m/s with the real motors: PID 72 %, LineFit 69 %, LineFit-Hough 70 %, NN 81 %, NN-map
0.5 % (it scales both wheels down together instead); with the virtual motors it drops to < 1 % for PID / LineFit /
NN-map. PWM saturation (a wheel at PWM 255): 37-67 % of ticks at 0.156 m/s, 0 % at 0.13 m/s and below.

![](speed_sweep.png)

## Where each controller can no longer correct, and why

**No controller gets worse as it gets faster within the real range: every one is SAFEST at its trained 0.156 m/s and
crashes more the SLOWER it drives.** All were trained at 0.156 m/s.

* **PID / LineFit** (65 % at 0.05 m/s vs 34-38 % at 0.156): their turn command is in m/s (k × error), independent of
  the forward speed, so at low speed the same error gives a much tighter curve (curvature = turn / speed), held for
  longer in front of a gap. The extra crashes are almost all at **openings and missing wall pieces**: at 0.05 m/s the PID
  crashes on 100 % of the runs on `o_gaps_*`, `o_gap_*`, `o_end_*` and `w20_gaps_A` (0 % at 0.156): one side reads "no
  wall", the controller turns hard toward the gap, and at walking pace it has turned into the edge before the gap is
  passed (crash cause "width_step"/"gap_edge" 617 at 0.05 vs 86 at 0.156 for LineFit). Scaling both wheels instead
  (the firmware's `speed_scale`, same curvature) is no better (PID 55 % at 0.05, 44 % at 0.09, 1 seed): a slower robot
  also spends 3x longer next to each gap.
* **Old NN**: both outputs scaled (curvature kept), still 71 % at 0.05: its encoder inputs at a third of the speed are
  far outside what it was trained on. Above the real maximum it is the first to break: **0.18 m/s +8 points, 0.21 m/s
  +28 points** (40 -> 68 %), still +26 points without any reaction delay, so it is not reaction time: the steering is
  pinned (saturation 94 % at 0.18-0.21 m/s - a wheel output at its limit, the network asks for more turn than it can).
* **NN-map**: smoothest (heading std 1.8 deg, lateral 6.4 mm) and best everywhere; it breaks above the real maximum:
  13.8 % at 0.18, **21.1 % at 0.21 m/s** (from 12.6 %). Its point map is spaced by distance, so the map is fine; the
  network's steering was learned at 0.156 m/s and corners need more lead at 0.21 m/s ("curve" crashes grow).
* **PID / LineFit-Hough** do not break up to 0.21 m/s (within ± 2 points): their failures are the corners and the
  starts at every speed (a straight-line fit cannot follow a bend), not the speed.

**Saturation vs reaction time at the real top speed (0.156 m/s).** Removing saturation (virtual motors) does NOT
lower the crash rate: PID 33.9 -> 38.1 %, NN 37.7 -> 40.1 %, NN-map 12.7 -> 12.6 %, LineFit-Hough 36.2 -> 37.0 %. The
reason is that the saturated wheel also slows the robot down: with saturation the robot actually drives 0.141-0.146
m/s, without it 0.150-0.153 m/s, so the "cost" of saturation is paid back as a lower speed. Removing the reaction delay
(ToF age + smoothing) on top helps a little: PID 38.1 -> 38.8 (none), LineFit-Hough 37.0 -> 34.7, NN 40.1 -> 34.3 %.
So at today's speed **neither saturation nor reaction time is what limits the crash rate**; the corners and the
crooked starts are (curve ~430 and spawn ~200-250 of 2 160 runs for PID / LineFit at every speed). Above 0.156 m/s
the NN's failure is saturation (it stays bad without delay: 68 -> 60 % at 0.21 m/s, steering pinned 98 %); NN-map's
rise at 0.21 m/s (12.6 -> 21.1 %) is about 40 % reaction time (no delay: 12.3 -> 17.7 %) and the rest its steering
learned at 0.156 m/s (it never saturates).
