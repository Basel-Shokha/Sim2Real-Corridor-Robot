# Firmware

| Folder | What |
|---|---|
| `loaded_on_robot/` | **the one to flash on the robot**: constant-speed PID / LineFit / LineFit-Hough, NN 5-8-2, NN-map |
| `shared_with_simulator/` | the original firmware; the simulator also compiles its shared files (wheel PID, controllers, equivalence test) |
| `tom_reference/` | Tom's original sketch, for reference |

Older versions (`robot_fw_run25`, `robot_fw_run25_nnmap`) were removed; they are in git history.

## shared_with_simulator: on-board firmware

Everything runs on the ESP32: ToF sensing, the outer controller (**NN**, **PID**, **LineFit** or **MANUAL**),
the simulator's emergency scan, and a speed PID per wheel. Tuning works over WiFi (web page or TCP) or USB serial,
with one command set, and needs no reflash. `tom_reference/` holds Tom's original sketch, which this firmware is
based on.

| File | What |
|---|---|
| `shared_with_simulator/robot_fw.ino` | tasks, hardware access, commands, WiFi/web/TCP, calibration, OLED, telemetry |
| `shared_with_simulator/controllers.h` | NN / PID / LineFit / scan logic, a 1:1 port of the sim (also compiled into the equivalence test) |
| `shared_with_simulator/params.h` | every tunable value: name, default, range, help |
| `shared_with_simulator/config.h` | **generated** from `robot_hardware.txt` by `tools/gen_hardware.py` |
| `shared_with_simulator/model_defaults.h` | **generated** from the trained model files by `tools/gen_fw_models.py` |
| `shared_with_simulator/webpage.h` | the tuning page |
| `shared_with_simulator/calib_types.h` | calibration state |
| `shared_with_simulator/sensor_log.h` | SENSORS profile: record format, flash ring buffer, summary |
| `shared_with_simulator/wheel_pid.h` | wheel PID + step objective, shared with the simulator |

## 1. Build and upload (Arduino IDE 2.x)

1. **Boards Manager**: install *esp32 by Espressif Systems* **3.3.x** (Tom's binary used 3.3.11).
2. **Library Manager**: install the same libraries Tom's sketch uses:
   - **ESP32Encoder** (Kevin Harrington / madhephaestus)
   - **VL53L1X** by **Pololu** (*not* the SparkFun one, which has a different API)
   - **Adafruit SH110X** (pulls in **Adafruit GFX** and **Adafruit BusIO**)

   `ArduPID` is **not** needed any more: the wheel PID is now ~20 lines in `wheelTask`, because a feedforward
   term replaces Tom's PWM deadband (see below). WiFi, WebServer and Preferences come with the ESP32 core.
3. Open `firmware/shared_with_simulator/robot_fw.ino`. Board **ESP32 Dev Module**, port **COM3**, defaults for everything
   else (partition scheme "Default 4MB with spiffs" is fine).
4. Upload. Open the Serial Monitor at **115200** baud, line ending **Newline**. You should see the ToF sensors
   come up at 0x30/0x31/0x32, the WiFi access point name, then `Ready. Motors STOPPED.`

> This firmware was checked on a PC (the controller code is compiled and tested bit-for-bit against the
> simulator, and the sketch compiles against stand-in Arduino headers with `-Wall -Wextra`), but it could
> **not** be compiled against the real ESP32 core in this environment (no download access). If the IDE
> reports an error, it is most likely a library-version detail: send me the message.

After changing `robot_hardware.txt` or a trained model file, regenerate the headers and re-upload:

```bash
python tools/gen_hardware.py
```

```bash
python tools/gen_fw_models.py
```

Values you tune at runtime are saved in NVS and **override** the compiled-in defaults until you send `DEFAULTS`.

## 2. Connecting

- **WiFi (default: the PC's hotspot `A`, password `00000000`)**: turn on the PC's mobile hotspot with that name and
  password on **2.4 GHz** (the ESP32 has no 5 GHz). The robot joins it by itself at every boot and rejoins after a drop;
  open <http://robot.local> or the IP shown on the OLED / USB serial / the hotspot's device list. While the hotspot is
  not there, the robot ALSO opens its own access point `STR-Robot-XXXX` (password `robot1234`, <http://192.168.4.1>)
  and keeps trying; the web page log says when it joins. Other network: `WIFI STA <ssid> <password>` + `REBOOT`;
  own access point only: `WIFI AP` + `REBOOT`. (Defaults in `config.h`: `WIFI_DEFAULT_SSID` / `WIFI_DEFAULT_PASS`.)
- **USB serial**: 115200 baud, same commands.
- **TCP**, port 3333: same commands plus telemetry streaming; used by the PC script:

```bash
python tools/robot_link.py --host 192.168.4.1
```

```bash
python tools/robot_link.py --port COM3
```

Log a run straight to CSV, then make a replay of it in the same viewer as the simulator:

```bash
python tools/robot_link.py --host 192.168.4.1 --log run1.csv --cmd "MODE PID" --cmd START --duration 20
```

```bash
python tools/log_to_replay.py run1.csv
```

## 2b. Logs of every run (auto-download) and the sim comparison

Every control tick of every run (about 25 per second) is stored in the robot's flash, whether the WiFi works or not:
raw ToF readings, the controller's inputs, its own output (`ctrl_raw_l/r`), the wheel targets after smoothing,
measured wheel speeds, PWM, odometry, reading ages. A one-run download adds readable controller columns:
- **PID**: `pid_err_LminusR_m, pid_integral, pid_deriv, pid_turn_mps`
- **LineFit**: `lf_axis_rad, lf_walls_seen, lf_centre_err_m, lf_brake`
- **NN**: `nn_in_r, nn_in_f, nn_in_l, nn_in_enc_l, nn_in_enc_r` (its 5 inputs) and `nn_out_l, nn_out_r` (its outputs)

One log = START until STOP, or until **CUT LOG** (button or key **C**): CUT saves the log so far and starts a new
one while the robot keeps driving. With "auto-download" ticked (default) the page saves the finished log as
`robot_run<N>_<mode>_<time>.csv` after STOP and after CUT. **Download last log** gets the newest one any time,
also after a STOP that did not get through (the log is in flash). Up to ~4.5 min of driving is kept (oldest dropped).

What would the simulator have done with the same readings?

```bash
python tools/analyze_run.py
```

(no argument: the newest `robot_run*.csv` in Downloads). It writes `<log>_analysis/run<N>.md`: what the robot saw
and did, timing vs the sim, reaction delays, the **replay** (`run<N>_simdecisions.csv`: per tick the sim
controller's decision on the robot's exact readings next to the robot's; 0 differences = same controller and
parameters) and a **sim twin** (the same controller driving a simulated corridor from the same start).

**Slow / late steering?** Section 2b of the report splits the response into stages: what the controller wanted
(`ctrl_raw`), what the output smoothing let through (`out`), what the wheels did (`vel`), with the delay of each
stage and the worst moments as a table. The smoothing (`steer_step` 0.01 m/s per tick, `steer_turn_acc` 0.6 m/s per s,
`steer_tau_s` 0.1 s) needs ~1.2 s for a full left-to-right turn; if 2b shows it holding the controller back, try
`SET steer_step 0.03` + `SET steer_turn_acc 1.5` (or `SET steer_on 0`) and compare the next log.

## 3. Commands (serial, TCP and the web page all accept these)

```
HELP | STATUS | MODE NN|PID|LF|MANUAL | START [FORCE] | STOP | M <v_l> <v_r> | HB
GET [name] | SET <name> <value> | SAVE | LOAD | DEFAULTS | PARAMS
NNW <66 numbers or a pasted best_robot_model.txt> | NNGET
TEL ON|OFF | TELHDR
CAL DIR | CAL TICKS | CAL END | CAL DRIVE <m> | CAL DIST <m> [rot_deg] | CAL SPIN <turns> | CAL TURNS <real>
CAL MAXSPEED | CAL FF | CAL STEP [m/s] | CAL AUTOTUNE [m/s] | CAL TOF [n] [true_mm] | CAL APPLY | CAL STOP
WIFI AP | WIFI STA <ssid> <password> | REBOOT
LOAD FINAL | LOAD SENSORS | PROFILE | LOG STATUS|SUMMARY|GET|CLEAR [RUN|SENS]
REACT [v_mps] [threshold_mm]
```

- **Positive = forward everywhere**: wheel targets, speeds, encoder counts, telemetry and the OLED. The board's
  raw encoder sign and motor sign are applied in one place each (`readCounts()`, `setMotors()`), from
  `enc_*_sign` / `motor_*_sign` in `robot_hardware.txt`.
- `SET` applies at once; `SAVE` keeps it after a reboot; `DEFAULTS` restores the compiled-in values (generated
  from `robot_hardware.txt` and the model files) and erases NVS (WiFi credentials are kept).
- `speed_scale` (default 1.0) multiplies every controller's wheel targets: **start with `SET speed_scale 0.5`**.
- **The emergency manoeuvre is OFF by default** (`emerg_on 0`, Nov 2026: it reversed). In NN / PID / LineFit the robot
  **never drives backwards**: if a controller asks for a negative forward speed, both wheels are raised until it is 0
  (`emerg::NoReverse`, also in the sim): it keeps only the steering, it does not back up. `emerg_on 1` would bring the reversing back.
- **STOP**: the web page's STOP button and the Space / Esc keys also send a request to port 81 (`http://192.168.4.1:81/`),
  which stops the motors on any request without waiting behind the page's other requests on port 80.
- `emerg_m` / `emerg_side_m` are its front / side ToF triggers.
- **No turning in place anywhere** (Nov 2026): the old emergency scan (spin +-90 deg) and LineFit's wall search (spin
  until a wall is found) need a 313 mm wide corridor; the real ones are 200-250 mm. Both are gone.

### Safety

- Motors are off at boot, on `STOP`, on mode change, and on any calibration abort.
- **MANUAL** mode is remote-driven: the robot stops if no command or `HB` arrives for `link_to_s` (0.5 s).
  The web page and `robot_link.py` send heartbeats while MANUAL runs; closing the TCP link also stops it.
- `START` is refused below 6.6 V (the low-battery LED on GPIO2 lights too). `START FORCE` overrides it (bench
  tests only).
- **Sign fault**: if a wheel turns opposite to its command for 0.5 s, the motors stop and the log says so.

## 3b. Profiles: `LOAD FINAL` / `LOAD SENSORS` (no reflash, remembered across reboots)

| | `LOAD FINAL` | `LOAD SENSORS` |
|---|---|---|
| purpose | normal driving: NN / PID / LF / MANUAL, calibration | sensor + timing test |
| motors | as commanded | **disabled** (START and moving CALs are refused) |
| per control tick | telemetry `T,` lines (`TEL ON`) | a record of the three ToF readings + range status, data-ready time, consume time, age, loop period, encoder speeds |

`LOAD` without an argument still means "reload the saved parameters from NVS". `PROFILE` shows the current one; the
web page has two buttons and shows the profile in its header.

**SENSORS, PC connected** (robot_link.py over WiFi/TCP, or USB serial that has talked in the last 3 s; robot_link
sends a silent `HB` every second): every record is streamed as an `R,` line, after an `RH,` header:

```
t_ms, tof_r_mm, tof_f_mm, tof_l_mm, st_r, st_f, st_l, fresh, ready_r_us, ready_f_us, ready_l_us, consume_us,
age_r_ms, age_f_ms, age_l_ms, period_ms, enc_l_mms, enc_r_mms
```

`ready` = when the ~1 ms data-ready poll saw the sample, `consume` = when the control tick used it, `age = consume -
ready`, `fresh` = bit mask of sensors with a new sample in this tick. robot_link.py writes them to
`sensors_live_<time>.csv` and prints a summary line every 2 s (rate, period, age, mean distances).

**SENSORS, PC disconnected**: the robot keeps measuring and stores the records in flash (LittleFS ring buffer
`/senslog.bin`, 20 000 records = ~6.7 min at 50 Hz, oldest overwritten). The Arduino IDE's default partition
scheme ("Default 4MB with spiffs") has room for it; the partition is formatted on first use.

**On reconnect** the robot prints the summary of the stored log by itself (also `LOG SUMMARY`):

```
SENS SUMMARY: 20000 records over 406.0 s (ring of 20000)
SENS right: n 19800, mean 200.0 mm, std 1.74 mm, min 193, max 207, dropouts 200 (1.0 %), rate 49.3 Hz
SENS front: ...
SENS age (consume - data-ready seen): mean 2.80 ms, p5 1.15, p95 4.55, max 4.60 ms
SENS loop period: mean 20.30 ms, p95 23.00, max 23.00 ms (= 49.3 Hz)
SENS total reading delay = age 2.80 + budget/2 10.0 = 12.80 ms (mean)
SENS for the sim (error_params.txt): tof_latency_s 0.0111   tof_latency_jitter_s 0.0034
```

(numbers from the PC test of `sensor_log.h` with synthetic data). The **total delay** of a reading is its age plus
half the timing budget (the middle of the exposure). The last line is what to put into every folder's
`error_params.txt` before retraining: the sim draws each reading's age as `tof_latency_s + uniform(0,
tof_latency_jitter_s)`, so `tof_latency_s` = budget/2 + p5 age and the jitter = p95 - p5.

`LOG GET` downloads the whole log (robot_link.py saves it to `sensors_flash_<time>.csv`; over WiFi/TCP it is
paced so nothing is dropped), the web page's "Download log (CSV)" does the same over HTTP, `LOG CLEAR` erases it,
`LOG STATUS` shows its size.

A typical session:

```bash
python tools/robot_link.py --host 192.168.4.1
```

```
LOAD SENSORS
LOG CLEAR
(:quit, put the robot in the corridor / in front of a wall, wait a few minutes, reconnect: the summary prints)
LOG GET
LOAD FINAL
```

## 4. Telemetry (one line per control tick, `TEL ON`)

`t_ms, tick, mode, state, run, tof_r_mm, tof_f_mm, tof_l_mm` (raw sensor readings) `, st_r, st_f, st_l`
(VL53L1X range status, 0 = valid) `, filt_r_mm, filt_f_mm, filt_l_mm` (what the controller saw: invalid ->
4000, min/max clamp, glitch filter) `, fresh` (bit mask of sensors with a new sample this tick) `, ticks_l,
ticks_r, vel_l, vel_r` (m/s) `, cmd_l, cmd_r` (wheel targets m/s) `, pwm_l, pwm_r, bat, odo_x, odo_y, odo_th,
c0..c15, compute_us, period_us, age_r_ms, age_f_ms, age_l_ms`.

Controller internals `c0..c15`: **NN** the 5 normalised inputs; **PID** error, integral, filtered D, turn;
**LineFit** axis, walls seen, centre error, brake flag, then each fitted line as `ok, cx, cy, dx, dy, spread`
(left, right) in the odometry frame.

## 5. Loop timing (tasks.txt C4)

```
VL53L1X x3, short mode, 20 ms budget, back-to-back ──data-ready (polled ~1 ms over I2C)──┐
                                                                                        ▼
                         controlTask: all three fresh? ─► RobotLogic (NN/PID/LineFit, dt = measured period)
                                                                │ wheel targets (m/s)
                         wheelTask, every 10 ms: encoders ─► wheel PID + feedforward ─► PWM
```

- **ToF**: short distance mode (max 1.3 m: ST ULD API; corridors are 30-60 cm), **20 ms** timing budget (the
  short-mode minimum in Pololu's library; ST's ULD also lists 15 ms), inter-measurement period 20 ms, so each
  sensor ranges back to back at ~50 Hz. A reading beyond 1.3 m or with a non-valid status = "no return" (1.3 m).
- **Outer controller**: runs as soon as all three sensors have a fresh sample (the GPIO1 interrupt pins are not
  wired, so data-ready is polled about every 1 ms). It uses the **measured** period as dt. If a sensor stops
  answering it runs anyway after 3 ToF periods with the old sample. Expected period: ~20 ms (+ a little if the
  three sensors drift apart).
- **Reading age**: telemetry `age_r_ms, age_f_ms, age_l_ms` = time since each sensor's data-ready was seen
  (the last one ~0-1 ms, the others a few ms). Add half the budget (10 ms) for the centre of the exposure. The
  sim models this as `tof_latency_s` 12 ms + 0-4 ms jitter (error_params.txt).
- **Wheel PID**: every **10 ms** (`w_period_ms`), in ticks per 10 ms (see 6).
- **OLED**: a full redraw is ~25 ms of I2C, more than one ToF period, so it is **off while running** by default
  (`oled_run_ms 0`); idle it refreshes every 200 ms.
- **Telemetry**: ~50 lines/s. Over USB serial at 115200 baud that does not fit; lines are dropped rather than
  blocking (`STATUS` counts them). Log over WiFi/TCP (`robot_link.py --host`) for complete logs.
- **Measure the real rate**: `STATUS` prints the control period (last and max), compute time, overruns (> 1.5x the
  ToF period) and the reading ages; every telemetry line has `period_us` and the three ages.

## 6. Wheel speed control

`pwm = ff_static*sign(target) + ff_gain*target + Kp*e + Ki*sum(e) + Kd*de`, every 10 ms, all speeds in **ticks
per 10 ms** (the PID's own period). The OLED and `STATUS` still show ticks/50 ms.

Gains depend on the period. Tom's 50 ms gains were converted with `wheel_pid.h ConvertGains` (r = 10/50):
Kp 0.4 → 2.0 (Kp/r), Ki 0.001 → 0.001 (r times more samples, each error r times smaller), Kd 0.05 → 1.25 (Kd/r²),
ff_gain 2.0 → 10.0 (/r), ff_static 35 unchanged (PWM). This is the same continuous-time controller, not the same
numbers. Discretisation differs slightly, and 1 encoder tick is a bigger step at 10 ms.
Tom's deadband (any |PWM| < 35 forced to 0) made small targets chatter on/off. Now a zero target gives zero PWM
and a non-zero target always gets at least `ff_static` (the PWM at which the wheel starts turning), plus
`ff_gain` per tick/10ms. Both come from `CAL FF`; `CAL STEP` / `CAL AUTOTUNE` then tune Kp/Ki/Kd.

The PID itself lives in `wheel_pid.h`, which the simulator includes too (`wheel_model pid`), so a gain that
works in the sim is the same code on the robot. To get gains before touching the robot: record CAL MAXSPEED,
CAL FF and CAL STEP with `robot_link.py --log`, fit the motor (`python tools/fit_motor.py cal_*.csv`), then
`sh tools/wheelsim/run.sh tune` proposes Kp/Ki/Kd, the feedforward and whether `pwm_limit` is high enough.

## 7. Calibration, in this order

Each one prints its result and, where it computes a parameter, a suggestion: `CAL APPLY` uses it, `SAVE`
keeps it. Copy the final values into `robot_hardware.txt` (change the tag to MEASURED) and regenerate, so the
sim uses them too.

| # | Command | Robot | What you do | Gives |
|---|---|---|---|---|
| 0 | `CAL DIR` | wheels in the air | watch | each wheel's motor and encoder sign agree (else fix `motor_*_sign`) |
| 1 | `CAL TICKS` ... `CAL END` | motors off | turn each wheel exactly one revolution by hand (mark the tyre) | `ticks_rev` (a) |
| 2 | `CAL MAXSPEED` | wheels in the air | watch | `max_speed` per wheel at full PWM for 1 s (d) |
| 3 | `CAL FF`, then `CAL FF REV` | wheels in the air | watch | `ff_static`, `ff_gain` (forward) and `ff_static_rev`, `ff_gain_rev` (reverse) from PWM sweeps. Copy the printed `CAL FF:` lines into a file for `tools/fit_motor.py --terminal` |
| 4 | `CAL STEP [m/s]`, `CAL AUTOTUNE` | wheels in the air, then on the floor | watch | rise time / overshoot / tau63 (e). The target is clamped to 70 % of `max_speed`; AUTOTUNE gives a **suggestion** (`CAL APPLY`), trials that saturate or never reach 90 % are rejected |
| 5 | `CAL DRIVE 1.0` then `CAL DIST <m> [rot]` | floor, straight line | measure the real distance and the end rotation | `wscale_l`, `wscale_r`, ticks/m (b) |
| 6 | `CAL SPIN 5` then `CAL TURNS <real>` | floor | count the real turns (mark the floor) | effective `track_w` (c). The spin holds dL + dR = 0 and reports asymmetry and time at the PWM clamp; > 5 % / > 10 % = UNTRUSTED |
| 7 | `CAL TOF 300 <mm>` at 50/100/200/400/800 mm, plus `robot_link.py --log` + `tofstats` | facing a flat wall | measure each distance from the sensor face | bias, noise, dropout -> `error_params.txt` (f, tasks.txt D2) |

DRIVE, SPIN and STEP must run **below what the wheels can do** (`cal_speed`, `cal_turn`, `cal_step` default to
50 / 40 / 50 % of `max_speed`): at the PWM clamp the wheel PID has no authority, the wheels run open loop, and
the result says more about the motor driver than about the robot (that is what made the first CAL SPIN
asymmetric and the first CAL AUTOTUNE meaningless, see docs/hardware_audit.md section 8).

Why this order: ticks/rev is needed before anything is in metres; feedforward before PID tuning; a tuned wheel
loop before driving tests; wheel scales before the spin (the spin's rotation comes from both wheels' distances).

## 8. After flashing a new build

The measured values (ticks_rev 8291.5, max_speed 0.156, pwm_limit 255, ff 20 / 0.557 per tick/50ms, wheel gains
0.4 / 0.001 / 0.05 per 50 ms, track_w 0.1232, front ToF bias 7 mm) are the **compiled-in defaults** of this build
(robot_hardware.txt → `tools/gen_hardware.py` → `config.h`). The wheel PID now runs at 10 ms, so its gains are
stored converted: Kp 2.0, Ki 0.001, Kd 1.25, ff_gain 2.785 per tick/10ms (`GET w_kp` etc. show those).

Values saved in NVS override compiled defaults. Your robot's NVS holds values saved by the 50 ms build
(`pwm_limit 120`, `w_kp 0.24`, `w_ki 0.002`), which would mean something else at 10 ms. Therefore:

1. Flash. At boot the serial monitor prints either
   `NVS holds values from an older firmware ... They are IGNORED` (this build detects the old format and uses the
   compiled defaults), or a list `NVS values overriding the compiled-in defaults` with each value and its default.
2. Send **`DEFAULTS`** once. It erases the saved values (WiFi credentials are kept) and loads the compiled ones.
3. `GET` to check: `pwm_limit 255`, `ticks_rev 8291.5`, `w_kp 2` (= 0.4 per 50 ms), `ff_gain 2.785`.
4. Only `SAVE` again after you change something on purpose.

## 9. First real runs

1. Calibrate (above), `SAVE`, update `robot_hardware.txt` + `error_params.txt`, regenerate, benchmark the sim.
2. `SET speed_scale 0.5`, `MODE PID`, place the robot in a wide corridor, `START`, with `robot_link.py --log`.
3. `python tools/log_to_replay.py run.csv` and compare with `make replay` on a similar sim track.
4. Then NN and LineFit. Raise `speed_scale` step by step.

## 10. Narrow corridors (Nov 2026): emergency manoeuvre, smooth steering, run log, live view, REACT

**Emergency manoeuvre** (`emergency.h`, the same file in the simulator): when the front reading drops below
`emerg_m` (0.12 m) or a side reading below `emerg_side_m` (0.075 m), the robot stands still for `emerg_stop_s`, then
reverses at `emerg_back_v` while turning its nose away from the closer wall (`emerg_turn` x the reverse speed as wheel
difference), for at most `emerg_back_m` / `emerg_rot` / `emerg_max_s`, then the controller drives again. Telemetry
`state`: 0 navigating, 1 emergency stop, 2 emergency reverse.

**Smooth steering** (`steer_smooth.h`, also in the simulator): every controller output (NN, PID, LineFit) is split
into turn and speed; the turn is low-passed (`steer_tau_s` 0.10 s) and rate-limited (`steer_turn_acc` 0.6 m/s per s),
the speed rate-limited (`steer_lin_acc` 0.5 m/s per s). The models are trained WITH it, so do not switch it off on the
robot unless you retrain. `steer_on 0` restores the old twitchy behaviour.

**Run log (FINAL profile)**: every control tick of every run goes to flash (`run_log.h`, ring of 7000 ticks = ~4.6
min at 26 Hz), whether WiFi is connected or not. Each START increments the run number.

```
LOAD FINAL
LOG CLEAR RUN
MODE PID
START          (... the run; WiFi may drop, nothing is lost)
STOP
LOG GET        (robot_link.py saves runlog_<time>.csv; or http://192.168.4.1/runlog.csv)
```

```bash
python tools/analyze_run.py runlog_20261104_201500.csv --width 0.22
```

The analysis (`<log>_analysis/run<N>.md` + `.png`) shows what the robot saw and commanded, timing against the
simulator's settings, the reaction lag, whether the robot made exactly the simulator's decisions for the same
inputs (if not: which parameter differs), and the simulated twin run side by side.

**Live view**: the OLED shows a run page while running (state, controller terms, wheel target vs measured, period);
it is still off while running by default (`oled_run_ms 0`) because a redraw takes ~25 ms of I2C. `SET oled_run_ms 500`
to see it (costs one ~25 ms control delay every 0.5 s). The web page's **Live controller** box shows the same at
4 Hz without that cost.

**REACT [v] [mm]** (reaction-time test): `LOAD FINAL`, `MODE PID` (or NN / LF), put the robot on the floor ~0.5 m
from a wall at 10-30 deg, then `REACT 0.06 15`. It drives straight (controller ignored) until the side error
L - R changes by 15 mm, then hands over to the controller, and the wheel task (10 ms) times the response:

```
REACT: error 16 mm seen; turn cmd +0.021 m/s. exposure->tick 14.2 ms, tick->cmd 0.3 ms, cmd->PWM 9.8 ms,
PWM->wheel speed 31.0 ms. TOTAL exposure->wheels respond 55.3 ms
```

(example numbers). exposure = the reading's exposure centre (data-ready - budget/2). Note that with smoothing the
first tick's turn command is small by design; the time to a FULL turn is longer (steer_tau_s + rate limit).
