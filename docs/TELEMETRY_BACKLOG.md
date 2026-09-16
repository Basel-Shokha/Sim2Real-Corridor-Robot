# Telemetry backlog

Plot ideas we have not built yet. From a maze-runner team Tom showed us.
Nothing here is committed to — this is the "check whether we should implement it" list.

Status of what already exists, for comparison:

| Plot | Exists? | Where |
|---|---|---|
| 3 ToF readings vs time | yes | `Graphs/visual_graphs/time_to_sensor_readings/` |
| Wheel speed (commanded, m/s) vs time | yes | `Graphs/visual_graphs/time_to_motor_velocity/` |
| Crash rate vs noise multiplier | yes | `Graphs/benchmark_graphs/noise_to_crash_rate/` |
| Fitness vs generation | yes | `Graphs/training_graphs/generation_to_fitness/` |

---

## 1. "How the robot sees the world" — spatial sensor plot

Their version plotted the side sensor readings as the robot advanced, so the picture
was the wall profile the robot believes it is driving through, rather than a line
chart of distances over time.

In sim this is cheap: for each tick we know `pos`, `theta` and the mount angle, so
project each reading to a world point and scatter those points over the true walls.
Two layers on one figure:

- ground truth walls (we have them — `LoadedTrack::walls`)
- the robot's perceived wall points

The gap between the layers *is* the sensor model error, drawn spatially instead of
summarised as a number. Glitch rejection holding a stale value, dropouts returning
max range, and the cone taking the nearest return would all be visible as specific
distortions rather than as wiggles in a time series.

**Their sensors were at 90°, ours are at ±45°.** That is not a detail. A
perpendicular sensor measures lateral distance to the wall directly, so the scatter
is the wall. At 45° the reading mixes lateral offset with heading error — the same
number means different things depending on which way the robot is pointed — so our
version needs the pose to un-mix it, and the plot is only as good as our heading
estimate. Worth asking whether a 90° pair would give a cleaner picture on real
hardware, but that is a geometry change (`sensor_0_pose` / `sensor_2_pose` in
`sim_config.txt`) and would invalidate every trained model.

## 2. Motor PWM and RPM — four plots

Left PWM, right PWM, left RPM, right RPM, each vs time.

We have none of these. What we log is the *commanded* wheel speed in m/s, which is
upstream of both:

- **PWM** does not exist in the sim at all. There is no motor model — `v_l`/`v_r`
  are velocities, not duty cycles. Adding one means a motor curve (duty → speed
  under load), which is a real modelling decision, not a plotting change. Might be
  the honest way to capture battery sag, which `max_speed_bias_std` currently fakes
  as a speed scale.
- **RPM** is a unit conversion away: `rpm = v / (2 * pi * wheel_radius_m) * 60`.
  At 0.45 m/s and r = 0.032 m that is ~134 RPM. Trivial to add to the existing
  velocity export.

The pairing is what makes these useful: **commanded RPM vs measured RPM on the same
axes**. Since `SampleHardwareBias` added per-run wheel scale error, commanded and
delivered now genuinely differ in sim, and that plot would show the mismatch
directly — which is exactly the quantity that makes a robot curve when it thinks it
is going straight. On real hardware the same pair of traces is the encoder
calibration check.

---

## Why these matter for sim-to-real

Both are comparison plots, not diagnostics. The value is running the same plot on
sim and on hardware and overlaying them: where they disagree tells you which
parameter in `error_params.txt` is wrong. See the corridor trace reference for the
worked version of that argument.
