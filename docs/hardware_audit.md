# Real-robot hardware audit (Nov 2026)

What changed in the simulator now that the physical robot exists, why, and what it does to the existing
(not retrained) models. Hardware values live in [`robot_hardware.txt`](../robot_hardware.txt); everything else
is generated from it by `tools/gen_hardware.py`.

## 1. Geometry: the robot is bigger, and turns about its rear axle

| | Old sim | Real robot |
|---|---|---|
| Body | 100 x 80 mm, origin 40 % from the rear | 180 x 140 mm, **axle 40 mm from the rear** |
| Wheels | 12 cm track, 15 mm wide, stick out past an 8 cm chassis, 30 mm behind the origin | 12 cm track, 20 mm wide, inside the 140 mm body, **on the axle** |
| Rotation centre | 30 mm ahead of the wheels (kinematically wrong) | axle midpoint (= robot origin) |
| ToF origin | all three rays from the robot origin | each ray from its own sensor, ~100 mm ahead of the axle |
| Turn-in-place radius | ~92 mm | **156.5 mm** (front corners: hypot(140, 70)) |

**ToF poses** (`python tools/gen_hardware.py --show-poses`), mm, CCW degrees, sim order:

```
front face centre             = (105.00, 0.00), facing 0
right corner C                = (105.00, -6.00)
right centre = C + 6*(-sin 45, -cos 45) = (100.76, -10.24), facing -45.0
left  before shift            = (100.76, 10.24), facing 45.0
left  = that - 3*(cos 45, sin 45) = (98.64, 8.12)
```

The right face is hinged at the front face's right corner and runs toward the rear. Its direction along the face is
perpendicular to its facing (cos -45, sin -45), pointing back and outward: (-sin 45, -cos 45). Its centre is
6 mm along that from the corner. The left sensor is the mirror image, then moved 3 mm back along its own axis.
The poses are derived from the description (`tof_front_x_mm`, `tof_face_width_mm`, `tof_*_yaw_deg`,
`tof_left_backshift_mm`), so a re-measured angle moves the position correctly. An explicit `tof_pose_*`
line overrides that.

Ambiguities flagged:
- The pose is the **centre of the sensor face**. The VL53L1X's optical centre (emitter/receiver) is not
  exactly there, and a reading is measured from the module's front glass. Both are mm-level.
- The front ToF face and the caster are both at x = 105 mm (they are at different heights). Check that the front
  sensor's cone is not partly blocked by the chassis edge 35 mm ahead of it: at 9.6 deg half-angle the cone is
  ±6 mm wide there, well inside the 140 mm body width, but a lip or screw on the front edge would show up as
  a constant short reading.
- "Turned 45 deg toward the rear" read as: the facing direction is -45 deg (front-right), and the face plane
  runs from the corner backward. The other reading (face running forward from the corner) would put the
  sensor ~8.5 mm further forward.

## 2. Physics / sensor audit: every assumption checked

| Item | Before | Now | Why |
|---|---|---|---|
| Differential-drive kinematics | v = mean, ω = Δv / `brain.hw.track_width` (from the model file) | ω = Δv / `cfg.track_width_m` (the real robot) | physics must not depend on what a controller believes; same value today (0.12) |
| Rotation centre / outline | rectangle 60/40 around the origin, wheels 30 mm behind it | `chassis_front_m` / `chassis_rear_m` around the axle; wheels on the axle | the real robot pivots about its rear axle: the nose sweeps 156 mm |
| Collision | chassis + wheels | same, real outline. The wheels are inside the body now, so the body is what hits | |
| Turn-in-place radius (spawn randomisation in training) | hypot of the old outline | from the real outline about the axle | `Robot::TurnInPlaceRadius` |
| Spawn point | robot origin | robot origin = axle (`spawn_at_body_center 0`); the option to place the body centre there is kept | with body-centre placement, `Straight_Error`'s spawn overlaps a wall |
| Sensor ray origin | robot origin | each sensor's own pose | rays now start ~10 cm ahead of the axle |
| ToF FoV | 27° diagonal → 19.27° horizontal (full 16x16 ROI) | unchanged, now from `robot_hardware.txt` | DATASHEET |
| ToF range | 0.03 – 4 m clamp | **0.04** – 4 m (`tof_min_range_m`) | VL53L1X ranges from 4 cm |
| ToF noise | 8 mm or 1 % of range, 2 % dropout | unchanged (PLACEHOLDER until calibration f / tasks.txt D2) | no real data yet |
| Control rate vs ToF rate | every tick sees a fresh reading of the current pose | `tof_delay_steps 1`: the controller sees the reading taken one tick earlier | the robot reads the newest sample of a free-running sensor: 33 ms exposure, 50 ms period, not synchronised to the control tick, so the centre of the exposure is on average 16 + 25 = 41 ms old. 33 ms is the shortest budget allowed in long mode; 50 ms period = 20 Hz = the control rate |
| Encoder model (C1) | reports the **command** + noise | `encoder_model 1`: reports the **wheel's real speed** (lag + per-run wheel scale, not slip) + noise | a wheel encoder measures the wheel. The scan turn now measures its rotation from the encoders too (the robot has no other gyro), exactly as the firmware does |
| Motor dynamics (C2) | wheel = command instantly | first-order lag `motor_tau_s 0.10` (+ optional `motor_max_accel_mps2`) | PLACEHOLDER: `CAL STEP` measures tau63 of the real closed wheel loop |
| Slip | from command changes | from the real wheel's acceleration | consistent with the lag |
| Max speed | 0.45 m/s | unchanged (PLACEHOLDER, `CAL MAXSPEED`) | the models were trained at 0.45 |

All new keys default to the old behaviour, so old config files reproduce the old results (variant B below).
Noise values stay in `error_params.txt` (identical in the three folders). Hardware values went from
`sim_config.txt` (generated block) to `robot_hardware.txt`.

**Datasheet sources.** VL53L1X datasheet DS12385 (ST): distance-mode / max-range table (long mode: up to
4 m in the dark at a long budget, less with ambient light and short budgets), timing-budget limits (20 ms only in
short mode, 33 ms minimum in long mode), ranging up to 50 Hz, ranging from 4 cm, 27° FoV with the default
16x16 SPAD ROI (15° with the minimum 4x4 ROI), and the ULD API user manual (UM2510) for the timing-budget and
inter-measurement settings. **I could not open the PDFs from this environment** (st.com is blocked by the
network policy), so these come from memory: check the table numbers against your copy before citing them in
the report.

## 3. Benchmark of the existing models (not retrained)

`benchmark.cpp`, 12 straight tracks x 50 runs per noise level, crash rate (%). Variants:
- **A**: old code and old geometry (README table, re-run here: matches within 0.2 pp).
- **B**: new code with the old config files (checks that nothing else changed).
- **C**: real geometry only (outline, axle, sensor poses, 4 cm min range).
- **D**: real geometry + encoder model 1 + motor lag 0.1 s + 1-tick ToF latency. **This is the committed
  configuration.**

All 12 tracks:

| Variant | NN 0× | 0.5× | 1× | 2× | PID 0× | 0.5× | 1× | 2× | LineFit 0× | 0.5× | 1× | 2× |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| A old | 0.0 | 0.2 | 1.0 | 12.7 | 0.0 | 3.2 | 8.3 | 19.0 | 0.0 | 4.2 | 9.8 | 22.7 |
| B new code, old cfg | 0.0 | 0.3 | 1.2 | 12.0 | 0.0 | 3.2 | 7.5 | 17.7 | 0.0 | 4.2 | 9.8 | 22.7 |
| C real geometry | 16.7 | 16.8 | 16.8 | 22.5 | 16.7 | 16.7 | 17.3 | 22.2 | 25.0 | 25.3 | 27.2 | 34.0 |
| **D real geometry + timing** | **50.0** | 43.8 | **46.2** | 62.0 | **16.7** | 18.2 | **20.8** | 26.8 | **16.7** | 20.5 | **26.2** | 35.0 |

**Two tracks are physically impossible for this robot**: `straight_long_narrow` (26 cm corridor, spawn at
+70°) and `straight_mixed_widths` (starts 30 cm wide at -60°). Turning in place needs a 313 mm wide corridor;
the emergency scan and LineFit's wall search both turn in place, so the robot hits a wall at 0x noise too.
Without those two (10 feasible tracks):

| Variant | NN 0× | 0.5× | 1× | 2× | PID 0× | 0.5× | 1× | 2× | LineFit 0× | 0.5× | 1× | 2× |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| A old | 0.0 | 0.0 | 1.0 | 8.2 | 0.0 | 3.4 | 7.2 | 13.0 | 0.0 | 4.0 | 8.8 | 17.6 |
| C real geometry | 0.0 | 0.2 | 0.4 | 7.4 | 0.0 | 0.0 | 1.0 | 7.4 | 10.0 | 10.4 | 12.8 | 22.0 |
| **D real geometry + timing** | **40.0** | 32.6 | **35.4** | 54.6 | **0.0** | 1.8 | **5.4** | 12.2 | **0.0** | 4.6 | **11.6** | 22.0 |

Which timing change hurts (all 12 tracks, from D, one factor turned back off):

| Variant | NN 0× / 1× / 2× | PID 0× / 1× / 2× | LineFit 0× / 1× / 2× |
|---|---|---|---|
| D (all on) | 50.0 / 46.2 / 62.0 | 16.7 / 20.8 / 26.8 | 16.7 / 26.2 / 35.0 |
| no ToF delay | **16.7 / 16.7 / 24.7** | 16.7 / 19.5 / 24.0 | 16.7 / 22.5 / 30.8 |
| no motor lag | 25.0 / 34.5 / 48.8 | 16.7 / 17.8 / 23.5 | 16.7 / 30.7 / 39.3 |
| legacy encoder (command) | 25.0 / 42.3 / 58.2 | 16.7 / 20.8 / 26.3 | **33.3 / 42.8 / 48.8** |

Reading it:
- **Geometry alone does not hurt the NN or PID** on tracks the robot fits in (NN 0.4 %, PID 1.0 % at 1x, both
  better than before; probably because the side sensors now see the walls from 10 cm further forward). LineFit loses one track at 0x.
- **The NN is the controller most sensitive to timing.** A one-tick-old ToF reading alone takes it from
  16.7 % to 46 % (all tracks): it was trained on zero-latency readings and its policy reacts too late. PID barely
  notices. **This is the main sim-to-real risk.** It is not fixed here (no retraining, as asked). The options are
  (a) retrain with `tof_delay_steps 1` and `encoder_model 1`, or (b) reduce the latency on the robot by
  starting each control tick on the ToF data-ready (then the reading is ~17 ms old instead of ~41 ms).
- **LineFit needs the real encoder model.** With motor lag, encoders that echo the command make its
  odometry wrong (33 % crashes at 0x). With encoders that measure the wheel it is fine. The firmware measures,
  so this is the realistic case.
- `motor_tau_s 0.10` is a guess; the step test (e) replaces it with a measurement.

Reproduce: build `benchmark.cpp` in each folder and run it there. libxlsxwriter is only used for the xlsx charts;
the numbers above were produced with a no-op stub of it.

## 4. Sim vs firmware equivalence

`sh tools/equiv/run_equiv.sh` runs 60 noisy episodes per controller (12 tracks x 5), records each tick's
raw ToF readings and encoder speeds, feeds them to the firmware's `controllers.h` and compares the wheel commands
and scan states: **bit-identical for NN, PID and LineFit (0 mismatching ticks in ~20 000 per controller,
including emergency scans)**. On the ESP32 itself, `tanhf`/`atan2f` may differ from the PC in the last bit;
the logic is otherwise the same code.

## 6. Two control loops (wheel_model pid)

```
 ToF x3 ─┐    OUTER LOOP, 20 Hz (controllers.h = sim)            INNER LOOP, per wheel, 50 ms (wheel_pid.h)
         ├──► NN / PID / LineFit + emergency scan ──► v_l, v_r ──► ticks/50ms ─► PID + feedforward ─► PWM ±pwm_limit
 encoders┘          (m/s targets)                                       ▲                              │
     ▲                                                                  │ measured ticks/50ms           ▼
     └──────────────── encoder speeds (m/s, last 50 ms) ◄── quantised encoder ticks ◄── wheel ◄── DC motor
                                                                                       (k, static PWM, tau, battery)
```

The outer controller only chooses wheel **speeds**. On the robot, each wheel's speed PID turns them into PWM.
The motor then turns the wheel, and the encoders report what actually happened. With `wheel_model simple` the
sim replaces the whole inner loop by a first-order lag (`motor_tau_s`). With `wheel_model pid`
(`NN|PID|LineFit/MotorModel.hpp`, identical in the three folders) it runs:

- **The firmware's own wheel PID**: `firmware/robot_fw/wheel_pid.h` is included by the sim, the firmware, the
  equivalence test and the tuner, so the code is the same file, not a copy. It runs every
  `wheel_pid_period_ms` inside `sim_substeps` (10) physics sub-steps per 50 ms tick.
- **A DC-motor model per wheel**: steady speed `k*(|pwm| - static)*V/V_nominal` (0 below `static`: stiction),
  first-order with `tau`. The pack voltage is `battery_v`. Per run, the pack variation and a per-wheel
  `motor_mismatch_std` scale the motor (the PID can correct both until it hits the clamp).
- **Quantised encoders** (`enc_ticks_per_rev`): the PID and the outer controller see tick counts, exactly as
  the firmware does. No Gaussian encoder noise is added in this mode. Slip and `wheel_scale` (diameter error)
  act on the ground speed only, which the encoders cannot see.

**Equivalence**: `tools/equiv/run_equiv.sh` now also runs every controller with `wheel_model pid`. It replays
each sim wheel-PID tick into a fresh firmware `fw::WheelPid`, including the m/s → ticks/50ms conversion:
0 mismatches in 24 000–43 000 PID outputs per controller. The outer loop also matches bit for bit with
quantised encoders.

**Fitting and tuning**:
- `tools/fit_motor.py` fits k, static PWM and tau per wheel from CAL MAXSPEED / CAL FF / CAL STEP telemetry.
  It plots fit and residuals, and writes `robot_hardware.txt` (MEASURED). On synthetic logs from a known motor
  it recovers k and static exactly and tau within 2 %.
- `sh tools/wheelsim/run.sh tune` searches Kp/Ki/Kd with feedforward from the model. It uses the firmware
  CAL AUTOTUNE objective (`fw::StepCost`), averaged over nominal battery, 6.6 V and ±10 % motor mismatch
  (on the nominal step alone the optimum is pure feedforward, which misses on a flat battery). It also checks
  the PWM clamp.

**With the PLACEHOLDER motor (k 0.00318, static 35, tau 0.08 s), `wheelsim tune` reports:**
- `pwm_limit 120` gives at most **0.27 m/s** per wheel at 7.4 V (0.24 m/s at 6.6 V). The outer models ask for
  up to **0.45 m/s**, so it is **not enough**. It recommends **`pwm_limit 210`** (0.45 m/s + 10 % headroom at
  6.6 V). This conclusion is only as good as the placeholder `k`: rerun it after `fit_motor.py`.
- Tom's gains with the placeholder feedforward (`ff_gain 2.0`) overshoot a 0.20 m/s step by 36 % and settle
  35 % high. The motor model implies `ff_gain ≈ 0.89`, so the two placeholders disagree.
- Tuned: Kp 0.65, Ki 0.001, Kd 0.21, ff 35 / 0.89. Rise 50 ms with 1.8 % overshoot. At 6.6 V it settles 7 % low:
  the objective weights steady-state error lightly, as the firmware's does.

**Benchmark, existing models (not retrained), all 12 tracks, crash % at noise 0× / 0.5× / 1× / 2×:**

| Inner loop | NN | PID | LineFit |
|---|---|---|---|
| `simple` (committed default, = section 3 variant D) | 50.0 / 43.8 / 46.2 / 62.0 | 16.7 / 18.2 / 20.8 / 26.8 | 16.7 / 20.5 / 26.2 / 35.0 |
| `pid`, placeholders (Tom's gains, ff 35/2.0, clamp 120) | 49.0 / 44.5 / 48.0 / 55.2 | 55.2 / 56.0 / 57.2 / 61.8 | 91.3 / 90.0 / 87.7 / 83.7 |
| `pid`, clamp 120 → 210 only | 91.8 / 91.7 / 93.7 / 91.5 | 30.0 / 32.3 / 33.3 / 40.3 | 69.2 / 71.0 / 72.5 / 76.0 |
| `pid`, tuned gains only (clamp 120) | 50.8 / 43.3 / 45.8 / 53.0 | 25.7 / 28.8 / 31.2 / 43.2 | 37.8 / 39.3 / 40.7 / 46.7 |
| `pid`, tuned gains + clamp 210 (`wheelsim tune`) | 47.8 / 47.2 / 49.3 / 58.8 | 16.7 / 17.0 / 18.3 / 26.2 | 21.7 / 29.5 / 32.8 / 39.3 |

Reading it:
- **A badly tuned inner loop is worse for the robot than any noise level.** With the placeholder gains
  (feedforward 2.25x too strong for this motor), PID crashes 57 % and LineFit 88 % at 1x. Mean finishing time
  goes from ~33 s to ~48 s: the wheels overshoot every target, and at clamp 120 they cannot exceed 0.27 m/s, so a
  turn while cruising saturates both wheels and the turn is lost. Lifting the clamp without fixing the gains makes
  the NN much worse (94 %): bigger overshoot.
- **With a tuned inner loop and enough PWM headroom, PID matches the `simple` model** (18.3 % vs 20.8 % at 1x).
  LineFit is 6.6 pp worse (its odometry now sees quantised, lagging encoders). The NN is about the same; it is
  limited by the ToF latency (section 3).
- So the order on the robot is: **fit the motor, tune the wheel PID, fix `pwm_limit`, then judge the outer
  controllers**. A "PID crashes" result on the real robot with untuned wheels says little about the PID
  steering law.
- At 0× noise the rates are not exact multiples of 1/12 in `pid` mode: `motor_mismatch_std` (5 %) is a per-run
  draw and the benchmark's noise multiplier does not scale it.

## 5. Assumptions (all of them)

1. **Motor sign** (`motor_*_sign -1`) is derived, not measured: Tom's direct-acting PID on raw counts was stable
   and raw counts go negative when driving forward, so a negative `motors()` value must drive forward. `CAL DIR`
   checks it, and the firmware stops on a sign fault.
2. **Spawn point = axle** (`spawn_at_body_center 0`): the track files were written for the old robot.
3. **`tof_delay_steps 1`**: average sample age 41 ms ≈ 1 tick (asynchronous free-running sensors).
4. **`motor_tau_s 0.10`**, `motor_max_accel_mps2 0`: placeholders until `CAL STEP`.
5. **`encoder_model 1`** is the realistic one; the existing models were trained with 0.
6. **Encoder ticks/rev 1000**: placeholder (`CAL TICKS`). The wheel PID's ticks/50ms targets scale with it, so
   speeds in m/s are wrong until it is calibrated (the robot will drive at the wrong speed, not unsafely: the PWM
   limit still applies).
7. **ToF timing budget 33 ms, period 50 ms, long mode**: chosen for a 20 Hz control loop.
8. **Invalid VL53L1X range status → "no return" (4 m)**: the sim's dropout semantics. The raw value and status
   are logged anyway.
9. **I2C at 400 kHz**; OLED redraw in the control task (single bus owner) at 1 Hz while running.
10. **`pwm_limit 120`** (Tom's clamp) kept as the default: the controllers may ask for more than the wheels
    can do at 120/255. `CAL MAXSPEED` measures at full PWM; raise `pwm_limit` if needed.
11. **Feedforward placeholders** `ff_static 35` (Tom's deadband value), `ff_gain 2.0`: replaced by `CAL FF`.
12. **Wheel PID gains** Kp 0.4, Ki 0.001, Kd 0.05 per 50 ms sample (Tom's), interpreted as a discrete PID
    on ticks/50ms (ArduPID 0.2's exact discretisation was not checked).
13. **LineFit's and the scan's track width** use the calibrated `track_w` on the robot (the sim uses the model
    file's 0.12); identical until calibration changes it.
14. The battery reading is used as-is (`adc/4095*3.3*2.44`), without ADC calibration (the ESP32 ADC is
    non-linear near the rails; 6.6 V is mid-range, so this is fine for a threshold).
15. Datasheet facts (FoV, min range, timing-budget limits) are from memory: st.com was not reachable.
16. The raylib visualizer still draws y-down (mirrored, as before); the HTML replay is now y-up and not mirrored.
17. **wheel_model pid assumptions** (section 6):
    - The motor is first-order with a linear speed above a static PWM and no back-EMF / load dependence. The
      ground does not load the motor (load torque is folded into k and static, so the fit must be done on the
      floor for driving values; wheels-in-air fits will overestimate k).
    - Battery voltage scales k linearly; the sim battery is constant during a run (no sag under load).
    - The wheel PID runs in phase with the 20 Hz control tick (on the robot the two tasks are asynchronous);
      targets apply at the next PID tick.
    - Encoders are ideal counters (quantisation only, no Gaussian noise, no missed counts).
    - The firmware's ticks->m/s conversion is perfectly calibrated (`wscale` = 1); the per-run `wheel_scale`
      is the residual calibration / diameter error the encoders cannot see.
    - The fitter treats each telemetry row as the 50 ms mean speed under the PWM logged in that row; the real
      firmware's wheel and control tasks are not phase-locked, so up to one PID period of misalignment
      ends up in tau.
    - The tuner's robustness set (nominal, 6.6 V, ±10 % mismatch) and its 10 % headroom for the pwm_limit
      recommendation are choices.
    - Placeholder motor values (k 0.00318, static 35, tau 0.08 s, 7.4 V nominal) are invented so that
      full PWM gives ~0.7 m/s; `wheel_model simple` stays the default until they are fitted.
