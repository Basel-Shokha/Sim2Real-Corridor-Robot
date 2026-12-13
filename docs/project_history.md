# Project history (development notes, Nov 2026)

This was the main README while we worked on the project. It is kept as a record; paths in it may be older than the current folders. The current README is [../README.md](../README.md).


> **Latest (6 Nov 2026):** real-robot fixes, run logging, no reversing, new narrow tracks: see
> [`docs/journal_2026-11-05.md`](journal_2026-11-05.md). Real run logs: [`docs/real_runs/`](real_runs/).

Goal: start badly placed (rotated up to ±80°, off-centre), then drive the whole straight track
**parallel to the walls** and **centred between them**, without being fooled by wall errors
(slanted segments, bumps, gaps, per-episode jitter) or sensor/encoder noise.

The same simulator, tracks, noise model (`error_params.txt`) and reward drive three controllers:

| Folder | Controller | What training chooses |
|---|---|---|
| [`NN/`](../NN/) | 5-8-2 neural network (3 ToF + 2 encoder inputs → 2 wheel speeds) | 66 weights and biases |
| [`PID/`](../PID/) | PID on `err = left − right` (the ±45° side sensors) | Kp, Ki, Kd (optionally the cruise speed) |
| [`LineFit/`](../LineFit/) | Fits straight lines to the walls from odometry + ToF points; steers on heading and centre separately | k_heading, k_center, window |

All three are trained by the same genetic algorithm (`train.cpp`) on the same 12 straight tracks with the
same reward, and tested by the same noise sweep (`benchmark.cpp`), so the comparison is like for like.
Each folder is self-contained: build and run it from inside that folder.

## Real robot (Nov 2026)

- **Tracks**: all `.track` files and the track builder (`tracks/track_builder.html`) live in ONE shared folder, `tracks/` at the repository root; NN/, PID/ and LineFit/ read `../tracks/`. New narrow tracks: `python tools/gen_narrow_tracks.py`.
- **[`robot_hardware.txt`](../robot_hardware.txt)** is the single source of truth for pins, geometry, sensor poses,
  drive train and ToF settings (each value tagged MEASURED / DATASHEET / DERIVED / PLACEHOLDER / ASSUMED).
  `python tools/gen_hardware.py` writes every folder's `sim_config.txt` hardware block, `firmware/shared_with_simulator/config.h`
  and the embedded copy in `robot_hardware_builder.html` (which loads and saves that file).
- The sim now uses the real outline (180 x 140 mm, rotating about an axle 40 mm from the rear), sensor rays
  starting at each sensor, a 4 cm ToF minimum range, real-encoder / motor-lag / ToF-latency models.
  **[docs/hardware_audit.md](hardware_audit.md)** lists every change and the benchmark of the existing models
  on the new geometry. In short: geometry alone is fine for NN and PID (2 of the 12 tracks are narrower
  than the robot's 31 cm turning circle), but a one-tick ToF latency breaks the current NN model.
- **[firmware/](../firmware/README.md)**: ESP32 firmware running NN, PID, LineFit and MANUAL on the robot, tunable over
  WiFi / TCP / serial, with calibration routines. `tools/equiv/run_equiv.sh` proves the firmware's controllers
  match the simulator's bit for bit. `tools/robot_link.py` logs telemetry and `tools/log_to_replay.py` turns
  a real run into the same HTML replay as a simulated one.

**Two control loops.** On the robot the outer controller only chooses wheel speeds; a per-wheel speed PID
(firmware `wheel_pid.h`) turns them into PWM:

```
ToF + encoders ─► NN / PID / LineFit (20 Hz) ─► wheel speeds ─► wheel PID + feedforward (50 ms) ─► PWM ─► motor
      ▲                                                                ▲                                   │
      └──────────────────────── encoder ticks ◄────────────────────────┴───────────── wheel ◄─────────────┘
```

`wheel_model pid` in `error_params.txt` simulates that inner loop with the firmware's own PID code and a fitted
DC-motor model (`MotorModel.hpp`; `tools/fit_motor.py`, `tools/wheelsim`); `wheel_model simple` (default until
the motor is fitted) keeps the old first-order lag. See
[docs/hardware_audit.md, section 6](hardware_audit.md#6-two-control-loops-wheel_model-pid).

## Current results: the real robot in simulation (Nov 2026)

Real geometry, measured motor + firmware wheel PID (0.156 m/s), ToF short mode with the outer controller on
ToF data-ready (20 ms, 12 ms reading age), ToF noise 2 mm (measured). Crash %, 50 runs per track per noise level.
Models retrained for this configuration where that helped (docs/hardware_audit.md section 9).

| Noise | NN train | NN held-out | PID train | PID held-out | LineFit train | LineFit held-out |
|---|---|---|---|---|---|---|
| 0× | 0.0 | 0.0 | 0.0 | 0.0 | 5.7 | 0.0 |
| 0.5× | 0.2 | 0.0 | 0.2 | 0.0 | 8.5 | 0.2 |
| 1× | **2.5** | **0.2** | **1.8** | **0.2** | **8.3** | **1.5** |
| 2× | 12.7 | 3.8 | 8.5 | 3.0 | 17.0 | 6.0 |

Training set = the 12 straight tracks (`straight_long_narrow` and `straight_mixed_widths` widened to 0.34 m, the
real robot's turning circle + margin; originals kept as `*_old`). Held-out = 8 new tracks never trained on
(`heldout_01..08`, `benchmark --heldout`). A run takes ~100 s at the real speed (35 s at the old 0.45 m/s).

The tables below are from BEFORE the real geometry (the small 10 x 8 cm model).

## Collision includes the wheels

The robot's wheels (12 cm between centres, about 1.5 cm wide) stick out past the 8 cm chassis. The simulator
now collides with the chassis **and** both wheels (`Robot::ChassisHitsWall`), and spawn randomization uses
the real turn-in-place radius. All three models were retrained after this change; the NN model from before
it is kept as `NN/best_robot_model_pre_wheels.txt`.

## Results (simulation, wheels included)

Benchmark: 50 runs per track per noise level; noise level = multiplier on every value in `error_params.txt`.

**12 straight tracks (the task):**

| Noise | NN crash | PID crash | LineFit crash |
|---|---|---|---|
| 0× (noise-free) | 0.0% | 0.0% | 0.0% |
| 0.5× | 0.2% | 3.2% | 4.2% |
| 1× (configured noise) | **1.0%** | 8.5% | 9.8% |
| 2× | 12.7% | 19.0% | 22.5% |

**`smooth_loop` (not trained on; 20 m lap, 20.25 cm corridor = 3.4 cm clearance per side):**

| Noise | NN finished | PID finished | LineFit finished |
|---|---|---|---|
| 0× | 100% | 100% | 100% |
| 0.5× | 100% | 100% | 50% |
| 1× | 32% | 26% | 6% |

- The NN is the most robust at every noise level.
- PID and LineFit both solve every track without noise; under noise they crash several times more often.
- The trained PID is close to a pure P controller (Kd ≈ 0): differentiating noisy ToF readings mostly
  amplifies the noise, and training turned it down by itself.
- LineFit fails mostly where the corridor steps sideways (`straight_mixed_offset`, 54% crashes at 1×): its
  model assumes long straight walls, and a 13 cm jog breaks that assumption. On the loop it fails as
  expected: curved walls are not lines.
- With the wheels counted, the loop's corridor leaves only 3.4 cm per side, and at the configured noise all
  three controllers struggle there.

## How LineFit works

1. **Odometry:** the encoders give the robot its own pose estimate (it drifts, but the last second is good).
2. **Points:** every side ToF reading becomes a wall point at that pose. The last `window` are kept.
3. **Lines:** points are split into left/right of the corridor direction, and a straight line is fitted to
   each side (least squares, "direction + point" form, because y = mx + b fails for vertical walls).
   Outliers (bumps, gaps) are dropped and the fit repeated. If the newest points of a side sit off its line,
   the wall has moved (the corridor stepped) and the old points of that side are forgotten.
4. **Heading from the lines, centring from the current readings:** the lines give the corridor direction;
   each current side reading is converted to "how far is that wall sideways" using that direction. So a
   rotated robot no longer looks off-centre (the plain PID mixes the two), and a step in the wall is seen at once.
5. **One wall** (facing a wall at the start): its direction is still the corridor direction (walls are
   parallel); forward is the one closer to the current heading (spawns are within ±80°). The robot turns to
   it, then sees both walls. With no line at all yet, it turns in place toward the more open side to find one.
6. **Brake reflex:** a side reading much shorter than its fitted line predicts means the wall juts in ahead;
   the robot slows down so it has time to move over.

The visualizer draws what LineFit believes: its wall points (orange) and fitted lines (blue), through its
own odometry, so drift is visible.

## Smooth loop

`tracks/smooth_loop.track` (repo root, `NN/`, `PID/`, `LineFit/`): one 20 m closed lap, corridor =
robot width + min(0.5 × robot width, 10 cm) = 20.25 cm for the 13.5 cm robot, walls built from 15 cm
straight pieces (1.5 × robot length). Regenerate with `python tools/gen_smooth_loop.py` from a project folder.
It needs `max_episode_steps` of at least ~1000; the root project's default of 800 is shorter than one lap.

## Interactive replays (`viz rep`)

`viz rep` (Windows) or `make replay` (Linux) runs one episode on `view_track` (or `viz rep TRACK`) and saves it
as a single HTML file in `videos/`, then opens it. It works in every folder (root, NN, PID, LineFit) and needs
no xlsxwriter or raylib. Anyone can open the file in a browser, offline.

- Play, pause, scrub, step (arrow keys), 0.25×–4× speed; zoom with the wheel, drag to pan, double-click to fit.
- Every ToF reading is a dot where it hit, one colour per sensor; the dots build up the map the robot saw.
  The current readings are labelled in cm, and hovering a dot shows its reading and time.
- Layers on and off: walls (**W**), dots (**D**), last 3 s only (**3**), labels (**L**), rays (**R**), trail (**T**),
  LineFit's fitted wall lines.
- **Graphs panel** (**G**), synced to playback, click to jump: motor command (PWM, % of max speed); wheel
  speed as the encoders report it vs the real ground speed (slip, weak motor); the three ToF readings; and
  ground truth: heading error and off-centre relative to the local walls, and clearance (closest distance from
  chassis or wheels to a wall).

The same replay can later be built from a log of the real robot (ESP32: ToF readings + encoder counts per tick)
and compared side by side with the simulated run.
