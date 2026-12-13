# Robot in a corridor (Sim-to-Real)

A small two-wheel robot (ESP32, wheel encoders, three VL53L1X distance sensors) has to drive down a corridor,
centred and parallel to the walls, without hitting them, also through turns, S-bends and gaps in the walls.

We built a simulator in C++ that matches our real robot (size, motors, encoders, sensor noise and delay), trained 7
controllers in it, and then ran the same controllers on the real robot. The firmware runs exactly the same controller
code as the simulator, and there is a test that checks this.

Basel Shokha and Nicole Shaer, Technion, 2026.

- **Report:** [report/Robot_in_a_corridor_report.pdf](report/Robot_in_a_corridor_report.pdf) (Hebrew)
- **Videos of the real robot:** [Google Drive folder](https://drive.google.com/drive/folders/1KoBAcAedAMGkQZl8pZ7KOlv2uKB5980P?usp=sharing)
- **Robot Tuner** (a website for students to tune PID for their own robot, separate repo): https://basel-shokha.github.io/Robot-Tuner/

## The 7 controllers

| Controller | In short | Crashes in the simulator* |
|---|---|---|
| **NN-map** | our network: looks at the last wall points around the robot, like a small map | **10.9%** |
| NN-LineFit | a network that gets LineFit's wall lines as input | 21.1% |
| PID | left minus right distance, with a rule for gaps in the wall | 27.9% |
| LineFit | fits straight lines to the walls, steers on angle and centre | 31.4% |
| LineFit-Hough | LineFit, lines found with a Hough transform | 33.6% |
| LineFit-RANSAC | LineFit, lines found with RANSAC | 35.3% |
| NN 5-8-2 | a small network on the three sensors and the two wheel speeds | 37.6% |

\* Main test tracks, with the noise we measured on the real robot. Full results and how they were measured: the report.

On the real robot, NN-map drove our test loop 10 times in a row without touching a wall, and we stopped it by hand.

## Which firmware ran on the robot

**[`firmware/loaded_on_robot/`](firmware/loaded_on_robot/)**. It is the one that was on the robot for every recorded run
(28 Nov 2026). It has all 7 controllers and the values we measured on the robot. How to flash it and talk to it:
[firmware/README.md](firmware/README.md).

`firmware/shared_with_simulator/` is not a firmware: it holds code that the simulator and the robot share.

## Running it on your computer

You need **g++** (C++17 with OpenMP) and **Python 3**. On Windows: g++ from MSYS2 / MinGW in your PATH, and run the `sh`
commands from Git Bash. Run everything from the repo folder.

**Watch a controller drive** (saves a replay you open in the browser):

```
python tools/run_controller.py list
python tools/run_controller.py watch NN-map long_track
python tools/run_controller.py watch PID hr_s2 --seed 3
```

The replay goes into `replays/`. In it you can play, pause, zoom, and see every sensor reading and graph over time.
The first run of each controller takes a few seconds longer because it compiles the simulator.

**Count crashes** (N runs per track, each with a different start and noise; noise 0 = none, 1 = measured, 2 = double):

```
python tools/run_controller.py score NN-map long_track,smooth_loop,hr_s2 --runs 20 --noise 1
```

**Check that the simulator and the firmware give the same commands** (about a minute, every line should say PASS):

```
sh tools/equiv/run_equiv_startrule.sh
```

**Check that the firmware compiles** (a quick syntax check on the PC, it does not replace the Arduino IDE):

```
sh tools/fwcheck/run.sh
```

**Get a run log off the robot** (USB cable, Arduino IDE closed): double-click `get_log.bat`, or
`python tools/get_log.py` (needs `pip install pyserial`). Drag the CSV onto `view_log.bat` to see the run.

## What is where

| Folder | What |
|---|---|
| `firmware/` | the firmware that ran on the robot, the code shared with the simulator, Tom's original sketch |
| `NNMap/` | simulator + training for NN-map and NN-LineFit |
| `NN/` | simulator + training for NN 5-8-2 |
| `PID/` | simulator + training for PID |
| `LineFit/` | simulator + training for LineFit and LineFit-RANSAC |
| `LineFitHough/` | simulator + training for LineFit-Hough |
| `tracks/` | all the test and training tracks, and `track_builder.html` to draw new ones |
| `tools/` | benchmarks, equivalence tests, firmware checks, log download, model export |
| `robot_hardware.txt` | every measured value of our robot (geometry, motors, sensors) |
| `docs/results/` | the raw results behind the numbers in the report |
| `docs/project_history.md` | our development notes |
| `calib/` | calibration measurements of the motors |
| `kaggle/`, `gpu/` | the scripts we used to train on Kaggle |
| `BONUS/` | a side experiment: the same robot with 5 sensors |
| `report/` | the final report |
