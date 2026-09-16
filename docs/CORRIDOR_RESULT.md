# Corridor navigation: result

The brief was a robot that drives a corridor straight, copes when the corridor is
not straight, and shows its working in graphs. This is that result, measured.

Everything below comes from `benchmark.exe` (50 trials per tier per track) with
per-run hardware bias enabled, driving the trained champion in
`best_robot_model.txt`.

## Result

| Track | Noise | Crash rate | Completion | Mean time |
|---|---|---|---|---|
| corridor_long | 0x | 0.0% | 100% | 14.30 s |
| corridor_long | 0.5x | 0.0% | 100% | 14.40 s |
| corridor_long | **1.0x** | **0.0%** | **100%** | 14.55 s |
| corridor_long | 2.0x | 8.0% | 92% | 14.89 s |
| corridor_widening | 0x | 0.0% | 100% | 15.05 s |
| corridor_widening | 0.5x | 0.0% | 100% | 15.12 s |
| corridor_widening | **1.0x** | **0.0%** | **100%** | 15.23 s |
| corridor_widening | 2.0x | 8.0% | 92% | 15.68 s |

Zero crashes on either corridor at or below the modelled hardware noise. The only
failures are at 2x — double the error we expect the real sensors to have.

6.45 m in 14.55 s is 0.443 m/s against a 0.45 m/s ceiling: **98% of the maximum
speed the drivetrain can produce.** Mean speed is `(v_left + v_right) / 2`, so
0.45 m/s requires both wheels at full and therefore a perfectly straight line.
Every correction costs speed, and the robot is giving up 2% of it to stay alive.

## "Straight corridor" is not what it drove

No run in this project has ever used a geometrically perfect corridor.

- **Every wall endpoint is displaced every episode.** `PerturbTrack` jitters all
  four coordinates of every wall by `wall_noise_std_m` (0.010 m) with a fresh seed
  per episode. The corridor is a different shape each run.
- **`corridor_widening` is a deliberately bad corridor**: width grows 0.25 -> 0.60 m,
  the centerline wobbles +/-3 degrees, and the two walls are built from independently
  jittered segments, so they are not parallel anywhere.
- **The robot has a wrong body too.** `SampleHardwareBias` gives each run its own
  ToF mounting-angle error, left/right wheel mismatch and battery scale, constant
  for that run. It cannot sense any of it.

So "copes when the corridor has an error" is not a separate feature to add. It is
the only condition under which the controller was ever trained or measured.

## Why this is not a PID

A PID on `(left - right)` would hold a straight corridor perfectly well, and it
would be easier to explain and tune than 66 network weights. That case is conceded.

The argument for a learned controller is not that it drives the corridor better. It
is that **the corridor is one region of a control problem that has discontinuities a
single control law cannot cross**:

- A PID needs a setpoint. In a corridor whose width grows 0.25 -> 0.60 m there is no
  fixed one: the correct lateral target changes as the walls move apart, and the
  sensor readings that mean "centred" at one width mean "drifting" at another.
- At a dead end the correct action is not a correction of any size. It is stop,
  rotate, look, choose. That is a mode change, not a gain.
- The same two outputs must produce smooth centring, decisive cornering, and a
  handoff to the recovery routine, from the same three distance readings.

The learned policy covers the smooth case *and* the transitions. The corridor result
above is what that costs on the easy end: nothing.

## What the sensors can actually reconstruct

Projecting each reading from its mount pose to a world point, and comparing against
the true wall it should have landed on, over one `corridor_widening` run:

| Projected from | Median error | p90 | Max |
|---|---|---|---|
| Left ToF (-45 deg) | 31.9 mm | 43.2 mm | 59.1 mm |
| Right ToF (+45 deg) | 36.6 mm | 61.5 mm | 82.1 mm |
| Centre ToF (0 deg) | 183.8 mm | 225.7 mm | 257.3 mm |

**The side sensors map the corridor to about 3 cm even at 45 degrees.** Good enough
to draw the walls the robot believes it is driving between.

**The centre sensor does not, and the error is not noise.** `SampleToFSensorAtMount`
casts three rays across a +/-12.5 degree cone and returns the nearest, so the
distance that comes back does not belong to the direction the sensor is pointing.
Along a corridor the cone clips a side wall long before the ray reaches anything
ahead, and the projected point lands ~18 cm from any real surface. Plot the centre
channel against time, never as a point on a map.

## Graphs

| Graph | Where |
|---|---|
| Crash rate vs noise multiplier | `Graphs/benchmark_graphs/noise_to_crash_rate/` |
| ToF readings vs time, per run | `Graphs/visual_graphs/time_to_sensor_readings/` |
| Wheel velocity vs time, per run | `Graphs/visual_graphs/time_to_motor_velocity/` |
| Fitness vs generation | `Graphs/training_graphs/generation_to_fitness/` |

Reference trace with the sim-vs-hardware checks written out:
https://claude.ai/artifact/NVZ4s3mcW1XwRYyTXTeKPC

Ideas not built yet, including motor PWM/RPM traces: `docs/TELEMETRY_BACKLOG.md`.
