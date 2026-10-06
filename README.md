# Simulation-To-Real-Life

**Sim-to-Real Autonomous 3-ToF Differential Drive Suite.**

A C++17 simulator that *evolves* a tiny neural network to drive a two-wheeled robot down corridors
using only three time-of-flight (ToF) distance sensors, then exports the trained network as a
plain C header you can flash onto a microcontroller.

```
  train in simulation  ──►  stress-test against noise  ──►  watch it drive  ──►  export weights.h  ──►  real robot
      train.exe                  benchmark.exe              visualizer.exe        export_weights.exe
```

There is no backpropagation anywhere: the network is improved by a genetic algorithm
(mutate → evaluate → keep the best), and everything the robot experiences in simulation is
deliberately noisy so the result survives contact with real hardware.

---

## Contents

1. [Quick start](#1-quick-start)
2. [Building](#2-building)
3. [The programs](#3-the-programs)
4. [Architecture](#4-architecture)
5. [How one simulation step works](#5-how-one-simulation-step-works)
6. [The ToF sensor model](#6-the-tof-sensor-model)
7. [The brain (neural network)](#7-the-brain-neural-network)
8. [Training: the genetic algorithm](#8-training-the-genetic-algorithm)
9. [Reward function (main project)](#9-reward-function-main-project)
10. [Straight_Wall_Project](#10-straight_wall_project)
11. [Tracks](#11-tracks)
12. [Configuration reference](#12-configuration-reference)
13. [Outputs and generated files](#13-outputs-and-generated-files)
14. [Deploying to hardware](#14-deploying-to-hardware)
15. [Tools](#15-tools)
16. [Troubleshooting](#16-troubleshooting)

---

## 1. Quick start

From the repo root, in PowerShell or cmd:

```powershell
mingw32-make all              # build everything
.\train.exe                   # train (Ctrl+C to stop; resumes from best_robot_model.txt next time)
.\benchmark.exe               # how robust is the trained brain to extra noise?
viz all                       # watch the brain drive every track, one after another
mingw32-make export           # write weights.h for the real robot
```

`viz` is a PowerShell function (in your PowerShell profile) that runs the `viz.bat` in the
current folder. Without the profile function, use `.\viz all` in PowerShell or `viz all` in cmd.

> **Always run the programs from the project root.** Every config, model, track and output path
> is relative to the working directory.

---

## 2. Building

**Requirements**

| Dependency | Used by | Default location (Makefile) |
|---|---|---|
| g++ with C++17 and OpenMP (MinGW-w64 / WinLibs on Windows) | everything | on `PATH` |
| [libxlsxwriter](https://github.com/jmcnamara/libxlsxwriter) | `train`, `benchmark`, `visualizer` (Excel charts) | `C:/libxlsxwriter-install` |
| [raylib](https://www.raylib.com/) | `visualizer` only | `C:/raylib/raylib/src` |

`BUILD_INSTRUCTIONS.txt` explains installing libxlsxwriter from source or MSYS2.

**Make targets**

```
mingw32-make all             # train, benchmark, export_weights, visualizer, tof_experiment
mingw32-make run-train       # build + run train.exe
mingw32-make run-benchmark   # build + run benchmark.exe
mingw32-make export          # build + run export_weights.exe -> weights.h
mingw32-make visual          # build + run visualizer.exe
mingw32-make tof-experiment  # build the sensor-model experiment harness
mingw32-make clean
```

Libraries installed somewhere else:

```
mingw32-make all XLSX_INC="-I C:/libxlsxwriter/include" XLSX_LIB="-L C:/libxlsxwriter/lib -lxlsxwriter -lz"
```

There is no unit-test suite. A change is validated by training and benchmarking, then reading
the fitness curves and crash rates.

---

## 3. The programs

There are five programs. All of them are thin `.cpp` entry points over the same header-only
simulation core, so a robot behaves identically in all five.

### `train.exe` — evolve a brain

Runs the genetic algorithm (section 8) on every track listed in `train_tracks`, forever or until
stopped. It saves the best brain to `best_robot_model.txt` whenever it improves, so stopping and
re-running continues where it left off.

"Improves" is judged on **fixed validation episodes** (16 per track by default), not on the
generation's own training episodes. The resumed brain is scored on them first, and a challenger
is saved only if it crashes less on those same episodes, or crashes the same and scores higher.
Judged on fresh training episodes instead, the saved score is the luckiest draw seen so far, and a
run can replace a good brain with a lucky worse one.

```
.\train.exe [--seed N] [--gens N] [--seconds N] [--out PATH] [--resume PATH|none]
            [--signal-model 0|1] [--rays N] [--quiet] [--val-episodes N]
            [--recombine MU] [--adapt-sigma] [--stall-steps N] [--solved-episodes K]
```

| Flag | Meaning |
|---|---|
| `--seed N` | Mixed into every random stream. With the default seed (0) the trainer is fully deterministic, so a repeat run returns the identical brain. |
| `--gens N` | Stop after N generations instead of waiting for Ctrl+C. |
| `--seconds N` | Stop after N seconds of training (checked between generations). |
| `--patience N` | Convergence stop: end the run once N generations pass without a new best checkpoint. |
| `--out PATH` | Checkpoint file to write (default `best_robot_model.txt`). |
| `--resume PATH\|none` | Brain to start from; `none` starts from a random population. |
| `--signal-model 0\|1`, `--rays N` | Override the ToF model settings from `error_params.txt`. |
| `--quiet` | Don't write `training_log.csv` or the xlsx chart (for batch experiments). |
| `--val-episodes N` | Validation episodes per track that gate every checkpoint (default 16). `0` restores the old rule: save on the generation's training episodes. |
| `--recombine MU` | *(off by default)* Next parent = rank-weighted mean of the generation's MU best brains instead of the single best. |
| `--adapt-sigma` | *(off by default)* Self-adaptive mutation step size: each mutant carries its own sigma, and selection picks it. |
| `--stall-steps N` | *(off by default)* End an episode early once the robot moves less than 5 cm over N steps. |
| `--solved-episodes K` | *(off by default)* Population runs only K episodes on tracks the champion has finished cleanly for 10 generations running. |

Every 25 generations it prints a per-track breakdown (score, finished/crashed out of 4, average
steps, curriculum weight) and refreshes the convergence chart.

### `benchmark.exe` — sim-to-real robustness check

Loads `best_robot_model.txt` and runs **50 trials per noise tier per track** with every noise
source scaled by **0×, 0.5×, 1×, 2×**: ToF noise, encoder noise, wall jitter and so on. It
reports crash rate, completion rate and mean finish time, which answers *"how much worse can
the real sensors be than the simulated ones before this brain breaks?"*.
Output: console table, `benchmark_results.csv`, and an xlsx in `Graphs/benchmark_graphs/`.

### `visualizer.exe` — watch it drive (raylib)

Replays the brain in real time with sensor rays, a motor/ToF telemetry panel, and graphs.

```
.\visualizer.exe                          # loops view_track from sim_config.txt forever
.\visualizer.exe --all                    # every tracks/*.track once, one after another
.\visualizer.exe --tracks a,b,c           # just these tracks, in order
.\visualizer.exe --model champion.txt     # any saved brain
```

`viz.bat` wraps this: `viz all`, `viz NAME NAME ...`, or plain `viz`.

| Key / mouse | Action |
|---|---|
| `Space` / `.` | pause / single-step |
| `1` `2` `3` | speed 0.25× / 1× / 3× |
| `R` | restart the run |
| `N` | next track (playlist mode) |
| `[` `]`, `-` `=` | tweak side-sensor angle, wheel axle width live |
| wheel, left-drag, right-click | zoom, pan, re-follow the robot |

**Sensor beams** are drawn as each sensor's real cone, at its true angle (including this run's
mounting error), out to the reported distance. The reading is the nearest wall *anywhere* in the
cone, so the arc often stops at a side wall touched by the cone's edge while the centre line still
has open space ahead. That is what the sensor measures, not a drawing error. A **yellow** beam means
the glitch filter is currently holding back a sudden jump in that reading.

In playlist mode each track ends on finish, crash, or `max_episode_steps`. The window closes
3 s after the last track and the console prints a FINISHED / CRASHED / TIMED OUT summary.
A normal (non-playlist) run exports per-run motor and sensor telemetry to `Graphs/visual_graphs/`.

### `export_weights.exe` — the sim-to-real handoff

Converts `best_robot_model.txt` into `weights.h`: a dependency-free, static, C99 header with the
network weights, an `NN_Forward()` function, a hardware safety check, and `#define`s for the
robot geometry (wheel radius, axle width, max speed, each sensor's mount offset and angle).
See section 14.

### `tof_experiment.exe` — sensor-model research harness

Compares the two ToF models (section 6). It writes CSV to stdout and has three subcommands:

- `cost` — wall-clock time per generation-equivalent of work, for a given model and ray count.
- `eval` — crash and completion rate of a saved brain under a chosen model, used to test brains
  trained under one model against the other.
- `conservatism` — walks a real trajectory and compares both models' noiseless readings at
  identical poses.

`experiments/` holds the scripts and results of that study.

---

## 4. Architecture

### Big picture

```mermaid
flowchart LR
    subgraph Inputs["Plain-text inputs"]
        SC[sim_config.txt<br/>geometry + track list]
        EP[error_params.txt<br/>noise + reward knobs]
        TR[tracks/*.track]
    end

    subgraph Core["Header-only simulation core"]
        CFG[SimConfig.hpp] --> ROB[Robot.hpp]
        TRK[Track.hpp] --> ROB
        RAY[Raycast.hpp] --> ROB
        BR[Brain.hpp] --> ROB
        TY[Types.hpp]
    end

    SC --> CFG
    EP --> CFG
    TR --> TRK

    ROB --> TRAIN[train.exe]
    ROB --> BENCH[benchmark.exe]
    ROB --> VIS[visualizer.exe]
    ROB --> TOFX[tof_experiment.exe]

    TRAIN -->|best_robot_model.txt| BENCH
    TRAIN -->|best_robot_model.txt| VIS
    TRAIN -->|best_robot_model.txt| EXP[export_weights.exe]
    EXP -->|weights.h| MCU[(Microcontroller<br/>firmware)]
```

### Source files

| File | Responsibility |
|---|---|
| `Types.hpp` | `Vec2` (2-D vector maths), `Wall` (a line segment obstacle), `HardwareConfig`. |
| `SimConfig.hpp` | The `SimConfig` struct with every tunable, and `LoadConfig()`, which reads `sim_config.txt` and `error_params.txt`. Unknown or missing keys fall back to defaults. |
| `Raycast.hpp` | VL53L1X ToF sensor model: cone raycasting against walls, noise, dropouts, and the optional returned-signal model. |
| `WallGrid.hpp` | Uniform-grid index over an episode's walls, so rays and the chassis test only nearby walls. Results are bit-identical to testing every wall; it only makes training faster (2-3×). |
| `Track.hpp` | Loads `.track` files (two formats), the hard-coded `benchmark` track, the finish line, `PerturbTrack()` (per-episode wall jitter), and `LoadedTrack`/`LoadTrackSet()`. |
| `Brain.hpp` | `NeuralBrain`: the 5-8-2 tanh network, `Forward()`, `Mutate()`, `Save()`/`Load()`. |
| `Robot.hpp` | One physics + behaviour step: sensing, glitch filter, collision, the hybrid state machine, network control, wheel slip, hardware bias, kinematics, finish detection. |
| `GraphExportHelper.hpp` | Shared xlsxwriter helpers; auto-numbers output files so runs never overwrite each other. |
| `train.cpp`, `benchmark.cpp`, `visualizer.cpp`, `export_weights.cpp`, `tof_experiment.cpp` | The five programs. |
| `StraightGuide.hpp` | *(Straight_Wall_Project only)* ground-truth track axis and robust centreline for the reward. |

### Coordinate conventions

- Metres and radians internally. Degrees in config and track files.
- x to the right, y **down** (screen convention, matching raylib). Heading 0 points along +x.
  Positive heading turns clockwise on screen.
- `SIMULATION_DT = 0.05 s`, so 20 simulation ticks per simulated second.

---

## 5. How one simulation step works

`Robot::Step()` (in `Robot.hpp`) runs once per tick, in this order:

```mermaid
flowchart TD
    A[Cast 3 ToF sensors<br/>+ per-run mounting-angle bias] --> B[Asymmetric glitch filter]
    B --> C{Chassis rectangle<br/>touches a wall?}
    C -- yes --> D[alive = false → crash]
    C -- no --> E{State}
    E -- NAVIGATING --> F{centre ToF < 0.12 m?}
    F -- yes --> G[start SCAN]
    F -- no --> H[Network: 3 distances + 2 noisy wheel speeds<br/>→ left/right wheel commands]
    E -- SCAN_TURN_LEFT --> I[rotate +90°, record distance]
    E -- SCAN_TURN_RIGHT --> J[rotate to −90°, record distance]
    E -- SCAN_ALIGN_BEST --> K[turn to the more open side,<br/>hand control back to the network]
    H --> L[Wheel slip under acceleration<br/>× per-run wheel/battery bias]
    G --> L
    I --> L
    J --> L
    K --> L
    L --> M[Differential-drive kinematics:<br/>v = (vL+vR)/2, ω = (vR−vL)/axle]
    M --> N{Chassis crosses<br/>finish line?}
```

**Details that matter for sim-to-real:**

- **Hybrid controller.** The network drives in `NAVIGATING`. If the centre sensor reads below
  `emergency_stop_threshold` (0.12 m), a hard-coded routine takes over: look left 90°, look right
  90°, turn toward whichever side read farther, then return control to the network. This is the
  dead-end recovery the network never has to learn.
- **Asymmetric glitch filter with a bounded hold.** A sudden *increase* in a reading larger than
  `tof_glitch_threshold_m` is rejected as a dropout, and the last valid value is held, but only
  for up to `tof_glitch_max_hold_steps` (3) ticks in a row. After that the new distance is accepted
  as real (a corridor opening, the end of a turn). A *decrease* is always accepted, because an
  obstacle getting closer must never be ignored. *(Before this bound existed the filter could latch
  a too-short reading for seconds, and the robot was blind to openings.)*
- **Scan turns use accumulated rotation**, not absolute heading, and `theta` is wrapped into
  (−π, π] like a real IMU, so a scan that starts near ±180° can't spin forever.
- **Wheel slip.** Effective wheel speed drops by up to 15 % in proportion to acceleration.
- **Per-run hardware bias** (`SampleHardwareBias`). Each episode gets its own sensor
  mounting-angle errors, left/right wheel mismatch, and battery scale. These stay constant for the
  run and the robot cannot sense them. This models the *systematic* error that real builds have,
  not only random jitter.
- **The encoder inputs report the commanded speed** (plus noise), not the true one. Like on
  hardware, the robot can't see its own slip; it can only be robust to it.
- **Collision** uses the true rectangular chassis footprint (front 0.6 L, rear 0.4 L of
  `chassis_length_m`), not a circle.

---

## 6. The ToF sensor model

Each sensor is a VL53L1X. It is modelled as a cone of `tof_rays` rays (default 3) spanning
±`TOF_CONE_HALF_ANGLE` = 0.168 rad (about ±9.6°). That is the **horizontal** half-angle, derived
from the datasheet's 27° *diagonal* field of view for the default 16×16 SPAD region of interest.
If the firmware ever programs a smaller ROI, re-derive it.

Two models, chosen by `tof_signal_model` in `error_params.txt`:

| | `0` — min() (default) | `1` — returned-signal model |
|---|---|---|
| Reading | nearest hit across the cone | strongest histogram peak, reported at its signal-weighted centroid |
| Per-ray signal | — | `reflectance × cos^k(incidence) × off-axis weight / d²` |
| Dropout | random at `tof_dropout_rate` | reading lost when the signal falls below the sensor's threshold, plus random dropouts |
| Noise | Gaussian, `tof_noise_std_m` + % of range | grows as `1/√signal` for weak returns (capped) |
| Cost | cheap | more expensive |

Every signal-model coefficient is named in `error_params.txt` and tagged with its source:
**DATASHEET** (published), **DERIVED** (computed from published values) or **ASSUMED**
(chosen here). Any change to `Raycast.hpp` changes what the robot sees and invalidates saved
brains.

---

## 7. The brain (neural network)

A fixed-topology multilayer perceptron: **5 inputs → 8 hidden (tanh) → 2 outputs (tanh)**,
which is 66 weights and biases in total.

| Input | Value |
|---|---|
| 0, 1, 2 | left / centre / right ToF distance ÷ `tof_max_range_m` |
| 3, 4 | left / right wheel speed (with encoder noise), mapped to [0, 1] |

| Output | Value |
|---|---|
| 0, 1 | left / right wheel speed command in [−1, 1] × `max_linear_speed_mps` |

- **Learning = `Mutate()`.** Each weight has a 20 % chance of a Gaussian nudge (σ = 0.08),
  clamped to ±8. There is no gradient anywhere.
- **Model file format** (`best_robot_model.txt`, `champion_*.txt`, …) is whitespace-separated
  text: `topology 5 8 2`, a line `right_angle_deg track_width`, then W1 (5×8), B1 (8),
  W2 (8×2), B2 (2). `Load()` rejects a file of a different shape (for example the 5-16-2
  `master_brain.txt`), and still accepts older files that have no topology line. It ignores the
  stored angle; sensor angles always come from `sim_config.txt`.
- **Changing the 5-8-2 shape breaks every saved model and `export_weights.cpp`.**

---

## 8. Training: the genetic algorithm

```mermaid
flowchart LR
    A[Population of 64 brains<br/>pop 0 = current champion,<br/>63 = mutated copies] --> B[Evaluate every brain on every track,<br/>4 episodes each, in parallel with OpenMP]
    B --> C[Sort by curriculum-weighted fitness]
    C --> D[Re-evaluate the winner<br/>with uniform weights]
    D --> E{Fewer crashed episodes,<br/>or same crashes and a<br/>higher score than saved?}
    E -- yes --> F[Save best_robot_model.txt]
    E -- no --> G
    F --> G[Update curriculum weights]
    G --> H[Next generation:<br/>winner + 63 mutants of it]
    H --> B
```

- **Population 64, strict elitism.** The winner is carried over unmutated and re-tested every
  generation on fresh noise, so a lucky score can't freeze it in place.
- **4 episodes per track per generation.** Each one has a different wall perturbation, sensor and
  encoder noise sequence, and hardware bias. Whether a brain crashes is a probability, and one
  episode is a coin flip.
- **Curriculum.** A track the champion crashed on has its weight multiplied by 1.6 (up to 8×). A
  finished track decays back toward 1, and running out of steps leaves the weight alone. Selection
  pressure goes wherever the brain is currently failing.
- **Checkpoint rule.** Fewer total crashed episodes always wins. The *uniform* mean score only
  breaks ties, so shifting curriculum weights can never make a worse brain look better.
- **Domain randomization.** `PerturbTrack()` jitters every wall endpoint by `wall_noise_std_m`
  each episode, so the robot never sees exactly the same corridor twice.

---

## 9. Reward function (main project)

`EvaluateRobot()` in `train.cpp` scores one episode:

```
score =  100 × metres driven forward          (progress; reversing earns nothing)
       −   5 × Σ (tick-to-tick change in wheel commands)²   (smoothness)
       −   2 × Σ (closing speed on nearest wall beyond noise)²   (don't charge walls)
       −  20 if crashed
       +   3 × centering score                 (side-sensor symmetry, rewarded/penalised quadratically)
  if finished:
       + progress forfeited by ending early (at the episode's average speed)
       + finish_bonus × (1 − steps_used / max_episode_steps)   (faster finish = more)
```

The centering score only applies when both side sensors see a wall (< 0.70 m). Inside the
`centering_deadband_lo` / `_hi` band it is neutral.

---

## 10. Straight_Wall_Project

`Straight_Wall_Project/` is a **self-contained copy** of the whole suite (same build, same
programs) specialised for one job:

> Start badly placed (rotated up to ±80°, off-centre), then drive the entire straight track
> **parallel to the walls** and **centred between them**, without being fooled by wall errors.

Its tracks are straight corridors only. The other differences:

**Ground-truth guide (`StraightGuide.hpp`).** Built once per track from the unperturbed walls
and used *only* by the reward; the robot never sees it.
- **Track axis:** a length-weighted average of all wall directions. One slanted segment barely
  moves it, so "parallel" means parallel to the track, not to the nearest crooked wall.
- **Centreline:** at each point along the track, the **median** position of each wall over
  ±0.6 m, then the midpoint between the two. A median ignores short bumps, slants, gaps and
  per-episode jitter, but still follows real width changes. One limit: the centre still comes from
  the walls (error segments included); the median only makes it robust to them.

**Reward.** Every metre gained along the track axis earns:

```
100 × (1 + parallel_weight × p + center_weight × c)
p = exp(−(heading error / heading_sigma_deg)²)                   1 when perfectly parallel
c = exp(−(centre error / (center_sigma_frac × free half width))²)   1 when perfectly centred
```

With the defaults (4 and 6), a metre driven parallel and centred is worth about **11×** a sloppy
one. Because the bonus is per metre, standing still centred earns nothing, and getting aligned
quickly earns the most. On top of that:
- Going backwards along the axis costs the full rate.
- A crash costs `crash_penalty` (200).
- The same smoothness and wall-approach penalties as the main project apply.
- **Wobble penalty:** every reversal of turning direction (left → right or right → left, both
  faster than `wobble_omega_deadband` rad/s) costs `wobble_weight × min(|turn rate|, 3)`. Small
  centring corrections, one long recovery turn, and the scripted scan are not penalised.
- The finish credit and bonus work as in the main project.

**Spawn randomization.** Episode 0 on each track uses the file's spawn exactly. Episodes 1–3 pick
a heading within ±`spawn_heading_random_deg` (80°) of the track axis, and a lateral offset within
`spawn_lateral_random_frac` of the room the robot has to turn in place.

**Extras:** `train.exe --seconds N` (timed run that stops cleanly), and
`tools/gen_straight_tracks.py`, which regenerates the seven long `straight_*` tracks.

```powershell
cd Straight_Wall_Project
mingw32-make all
.\train.exe --seconds 120     # 2-minute training run
viz all
```

---

## 11. Tracks

Tracks live in `tracks/<name>.track` and are selected by name (without `.track`) in
`sim_config.txt`. Coordinates are in metres, headings in degrees.

**Freeform format** (what the browser track builder exports):

```
# comment
spawn  X Y HEADING_DEG
wall   X1 Y1 X2 Y2          # one line segment, as many as you like
finish X1 Y1 X2 Y2          # optional; crossing it ends the run as "finished"
```

**Corridor format** (a centreline built from turns, offset into two walls):

```
corridor_width 0.30
segment_length 0.25
start_heading 0
segments:
0
0
15        # turn 15° then advance one segment
...
```

The name `benchmark` is a built-in double-loop track.

**Finish lines.** Every track has a finish that reaches both walls, with a 2 cm overlap, so no
path can slip past it. On **closed loops** (`tight`, `hybrid`, `new`) the finish sits on the last
stretch before the spawn, so crossing it means a full lap.

**Included tracks**

| Track | Description |
|---|---|
| `corridor_long` | Straight 7 m corridor, 0.30 m wide |
| `corridor_widening` | Width grows 0.25 → 0.60 m, irregular non-parallel walls |
| `Straight_Error`, `Straight_Error_FIXED` | 7 m straight, 0.51 m wide, with deliberate wall errors (slanted and shifted segments); the first spawns rotated −43° and off-centre |
| `straight` | Straight that widens in steps 0.32 → 0.46 → 0.78 m, open ends |
| `straight_long_narrow` | 20 m, 0.26 m wide, spawn +70° |
| `straight_long_wide` | 22 m, 0.60 m wide, spawn −80°, 12 cm off-centre |
| `straight_long_medium` | 18 m, 0.40 m wide, spawn +45°, heavy wall errors |
| `straight_long_errors` | 25 m, 0.34 m wide, spawn −30°, very heavy wall errors |
| `straight_mixed_widths` | 20 m, five 4 m sections 0.30/0.50/0.26/0.60/0.36 m, spawn −60° |
| `straight_mixed_offset` | 21 m, sections of different width *and* shifted centre, spawn +80° |
| `straight_width_ladder` | 21 m, seven 3 m sections stepping 0.26 → 0.62 → 0.28 m, spawn +15° |
| `tight_uniform`, `tight_progressive` | Narrow corridors (0.16 m; 0.32 → 0.20 m) with smooth curves |
| `mixed_turns` | Sharp 90°/120° corners, alternating wide and tight sections |
| `maze_deadends` | Four 90° dead ends that exercise the scan recovery |
| `tight`, `hybrid`, `new` | Hand-drawn closed circuits |
| `grand_tour` | Large showcase circuit (needs about 3400 steps) |

The seven `straight_*` tracks have wall errors built in: slanted segments (up to 10 cm), shifted
segments, small gaps narrower than the chassis, and endpoint jitter. The free corridor is never
narrower than 22 cm.

> A long track needs `max_episode_steps × 0.05 s` of simulated time to finish. At the 0.45 m/s
> top speed, 800 steps (40 s) covers at most 18 m, which left the 25 m straights unfinishable;
> both projects now use 2400 steps (120 s).

---

## 12. Configuration reference

Both files are plain `key value` text; `#` starts a comment. They apply to **all** programs, so
train, benchmark and visualizer always agree.

### `sim_config.txt` — robot geometry and track selection

| Key | Meaning |
|---|---|
| `train_tracks` | Comma-separated tracks for `train` / `benchmark` |
| `view_track` | Track for the visualizer's normal mode |
| `track_width_m` | Wheel axle width (distance between the wheels) |
| `wheel_radius_m`, `max_linear_speed_mps` | Drivetrain |
| `chassis_length_m`, `chassis_width_m`, `chassis_collision_radius_m` | Body footprint |
| `wheel_offset_from_center_m`, `wheel_length_m`, `wheel_width_m` | Wheel placement (drawing) |
| `sensor_0_pose` … `sensor_2_pose` | `x y angle_deg` of each ToF: left, centre, right |

`robot_hardware_builder.html` generates this file visually.

### `error_params.txt` — noise, physics and reward knobs

| Key | Meaning |
|---|---|
| `tof_noise_std_m`, `tof_noise_pct_of_range` | ToF Gaussian noise: fixed + proportional |
| `tof_dropout_rate`, `tof_max_range_m` | Random dropouts, maximum range |
| `tof_glitch_threshold_m` | Jump size the glitch filter rejects |
| `tof_glitch_max_hold_steps` | Maximum consecutive ticks a rejected jump is held before it is accepted (default 3) |
| `encoder_noise_base`, `encoder_noise_speed_coeff` | Wheel-speed sensor noise |
| `wheel_slip_coefficient` | Slip under acceleration |
| `wall_noise_std_m` | Per-episode wall jitter (domain randomization) |
| `sensor_angle_bias_std_deg`, `wheel_scale_bias_std`, `max_speed_bias_std` | Per-run systematic hardware error (0 disables) |
| `max_episode_steps` | Episode length cap (× 0.05 s) |
| `tof_signal_model`, `tof_rays`, `tof_signal_*`, `tof_wall_reflectance`, `tof_cos_power`, `tof_offaxis_sigma_frac`, `tof_peak_merge_m`, `tof_weak_signal_sigma_cap` | ToF model selection and signal-model coefficients (section 6) |
| `approach_deadband_mps`, `centering_deadband_lo/hi`, `centering_weight`, `finish_bonus` | Main-project reward knobs |
| `parallel_weight`, `center_weight`, `heading_sigma_deg`, `center_sigma_frac`, `crash_penalty`, `wobble_weight`, `wobble_omega_deadband`, `spawn_heading_random_deg`, `spawn_lateral_random_frac` | *Straight_Wall_Project* reward and spawn knobs (section 10) |

---

## 13. Outputs and generated files

| Path | Written by | Contents |
|---|---|---|
| `best_robot_model.txt` | `train` | Current best brain (resumed from on the next run) |
| `champion_*.txt`, `master_brain.txt`, `best_robot_model_*.txt` | earlier runs | Saved brains from past experiments: generated artifacts, not source |
| `training_log.csv` | `train` | One row per generation: best / average fitness, elapsed time |
| `Graphs/training_graphs/generation_to_fitness/*.xlsx` | `train` | Convergence chart |
| `benchmark_results.csv`, `Graphs/benchmark_graphs/noise_to_crash_rate/*.xlsx` | `benchmark` | Crash rate and finish time vs noise |
| `Graphs/visual_graphs/time_to_motor_velocity/*.xlsx` | `visualizer` | Per-run motor and sensor telemetry |
| `weights.h` | `export_weights` | Firmware header |

xlsx files are auto-numbered per track set (`corridor_long_1.xlsx`, `_2`, …), so nothing is
ever overwritten.

---

## 14. Deploying to hardware

```
mingw32-make export        # best_robot_model.txt → weights.h
```

`weights.h` is static, C99 and dependency-free. It contains:
- `W1`, `B1`, `W2`, `B2` as `static const float` arrays, plus `NN_Forward(in[5], out[2])`.
  This is the exact same network the simulator ran.
- `Hardware_Safety_Check()`, a distance-based emergency stop.
- `#define`s for axle width, wheel radius, max speed, the safety cutoff, and each sensor's
  mounting offset and angle, all taken from `sim_config.txt`.

On the robot, each control tick: read the three ToF sensors and the two wheel encoders,
normalise them exactly as in section 7, call `NN_Forward`, and scale the outputs by the max speed.
Keep the same 0.05 s tick, sensor angles and dead-end scan behaviour the brain was trained with.

---

## 15. Tools

| Tool | Purpose |
|---|---|
| `track_builder.html` | Draw freeform tracks in the browser and export a `.track` (move it into `tracks/`) |
| `robot_hardware_builder.html` | Visual robot and sensor-geometry editor that exports `sim_config.txt` |
| `tools/gen_tracks.py`, `tools/gen_grand_tour.py`, `tools/track_lib.py` | Generate and verify the curved and maze training tracks |
| `Straight_Wall_Project/tools/gen_straight_tracks.py` | Regenerate the seven long straight tracks |
| `viz.bat` | `viz all` / `viz NAME ...` playlist launcher (both projects) |
| `experiments/` | ToF sensor-model study: `run_training.sh`, `analyze.sh`, results CSVs |

---

## 16. Troubleshooting

| Symptom | Fix |
|---|---|
| `viz : The term 'viz' is not recognized` in PowerShell | Use `.\viz all`, or reload your profile with `. $PROFILE` |
| A program exits instantly with code 127 from **Git Bash** | Git Bash loads its own, incompatible `libstdc++`. Run from PowerShell or cmd, or put the WinLibs `mingw64\bin` first on `PATH`. |
| Can't rebuild `train.exe` | A training run is still using it; stop it first (Windows locks running `.exe` files) |
| Long tracks always show "TIMED OUT" | Raise `max_episode_steps` (see the note in section 11) |
| A loaded brain drives randomly | It was saved under a different topology, sensor model or geometry; retrain or use a matching file |
| Training resumed from an unexpected brain | `train` resumes from `best_robot_model.txt` by default; use `--resume none` for a fresh start |
