# "What if faster?" - re-simulation in the replay (JOB 8, experimental)

**What.** A replay can now carry re-runs of the same episode at other speeds: same track, same start pose, same noise
seed (and so the same hardware draw, wall jitter and sensor noise stream), only the controller's forward top speed
changed. Shown in the replay as an orange ghost robot and path next to the recording, with a banner
**"RE-SIMULATION, not a recording"** whenever one is selected.

**How to make one** (any controller folder: `NN/`, `PID/`, `LineFit/`, `LineFitHough/`, `NNMap/`; build with
`g++ -std=c++17 -O2 -I. -I../firmware/robot_fw record.cpp -o record`):

```
record --track w20_err_B --top-speed 0.08 --resim auto --ramp --out videos/whatif.html
```

* `--top-speed V`: the recorded (original) run's forward top speed. The controllers are trained at the real maximum
  0.156 m/s, so a faster re-run needs a slower original (or a real run made at reduced `speed_scale`).
* `--resim auto` = x1.0, x1.25, x1.5, ... of V, the last one capped at 0.156 m/s (the motors' maximum, `--resim
  1.25,1.5` for a list). x1.0 is a control: it must equal the recording exactly (it does: same ticks, same outcome).
* `--ramp`: one more re-run whose top speed rises linearly from V at the start to 0.156 m/s at the original run's end time.
* `--spawn x,y,deg`: another start pose.
* Forward speed = (v_left + v_right)/2; the top speed caps it (PID / LineFit cruise speed, NN-map's v output, old
  NN: both wheel outputs scaled), see `docs/results/speed_sweep/README.md`.

**In the replay** (panel "What if faster? (experimental)", key **X** cycles):

* choose a re-run; **sync by time** (ghost at the same time) or **sync by distance along the track** (ghost where it
  had driven as far along the track as the recording at this moment);
* full re-run path faint orange, driven part bright orange, ghost robot orange;
* yellow ring + text where the re-run first leaves the recorded path by **more than 2 cm** (compared at the same
  distance along the track); red cross + time where the re-run **crashed**;
* below the selector: re-run time, its speed, and how far the ghost is from the recorded robot.

**Real robot runs** (`tools/log_to_replay.py`, now also reads the firmware run logs of `docs/real_runs/`):

```
python tools/log_to_replay.py docs/real_runs/2026-11-06/robot_run28_PID.csv --resim-track t19_straight --resim-spawn 0.35,0.004,3 --ramp
```

The run is re-simulated in the SIMULATOR on the given track file, from the given start pose (default: the track's
spawn; `tools/analyze_run.py` section 5 prints an estimate of the real start heading and offset), with simulator
noise, at x1.0 ... of the run's top speed (95th percentile of the logged forward command). Drawn in the robot's
odometry frame (its origin = the start pose), distance sync by path length. The banner says it is
**APPROXIMATE**: the real walls and noise are not known.

## Screenshots

* `resim_distance_sync.png`: PID on `o_gap_l_20`, recorded at 0.08 m/s, ghost = x1.75 (0.14 m/s), synced by distance;
  the yellow ring marks where the faster run leaves the recorded path by 2 cm.
* `resim_corner.png`: PID on `c90_l_20`: the recording at 0.08 m/s crashes in the corner, the x1.95 (0.156 m/s)
  re-run finishes. The PID was trained at 0.156 m/s; its turn law is in m/s, so slower = a tighter curve
  for the same error (see the speed sweep).
* `resim_real_run28.png`: real run 28 (PID) re-simulated on `t19_straight` from the track's spawn: the real odometry
  path bends off where the simulated corridor is straight, which is exactly why real-run re-simulations are labelled
  approximate (give the real start pose with `--resim-spawn`).

**Conclusion.** The tool answers "would this run have survived faster / slower" for one concrete run. It showed on
its first use that the trained PID survives a corner at its trained 0.156 m/s and crashes at 0.08-0.14 m/s on the
same seed. The quantitative answer over all tracks is the speed sweep (JOB 3).
