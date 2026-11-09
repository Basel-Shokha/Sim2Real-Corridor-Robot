# Benchmark: all controllers on the current tracks (9 Nov 2026)

Simulator, C++ `evalrun` (`tools/train.py bench <controller> --trials 20`): every track 20 times (trial 0 = the track's
own start, the others random crooked starts), same seeds for every controller. Crash % = runs that touched a wall.
Noise: 1x = the measured robot noise (`error_params.txt`); 2x is only run on the few tracks without a noise cap.
Per-controller detail and crash causes: `docs/results/narrow/bench_<controller>.md`.

## 25 ms control tick (`firmware/robot_fw` timing)

| | tracks | NN-map | NN | PID | LineFit | LineFit-Hough |
|---|---|---|---|---|---|---|
| **all 80 training tracks, 0x** | 80 | **2.7** | **24.3** | **30.7** | **31.7** | **27.4** |
| **all 80 training tracks, 1x** | 80 | **11.2** | **33.3** | **29.4** | **37.3** | **34.1** |
| held-out tracks (never trained on), 1x | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 |

Crash % at 1x per track type (training tracks):

| track type | tracks | NN-map | NN | PID | LineFit | LineFit-Hough | mean finish s (NN-map) |
|---|---|---|---|---|---|---|---|
| straight | 6 | 0.0 | 0.0 | 0.0 | 2.5 | 5.0 | 28.5 |
| loop | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 132.7 |
| tight broken | 2 | 0.0 | 0.0 | 2.5 | 22.5 | 22.5 | 36.8 |
| narrow 18 cm | 8 | 5.0 | 7.5 | 10.0 | 7.5 | 5.0 | 14.1 |
| tiles 19 cm | 8 | 15.6 | 11.9 | 12.5 | 31.9 | 29.4 | 14.2 |
| 20 cm errors/gaps | 18 | 16.7 | 38.6 | 36.1 | 45.3 | 42.5 | 16.6 |
| openings | 24 | 1.5 | 45.6 | 28.8 | 25.0 | 20.6 | 14.0 |
| corner 90 | 8 | 21.9 | 42.5 | 60.0 | 99.4 | 89.4 | 13.8 |
| mixed S90 | 4 | 56.2 | 95.0 | 86.2 | 100.0 | 100.0 | 22.4 |

## 68 ms control tick (`firmware/robot_fw_run25_nnmap`, the firmware to flash)

`python tools/nnmap_run25.py bench`: the same tracks at that firmware's clocks (68 ms tick, smoothing 0.03 per tick, ToF
reading age spread 44 ms). NN-map = the model trained at this timing (`NNMap/best_nnmap_model_run25.txt`, in the firmware);
the other rows are the current models of the main folders (the run25 firmware itself carries run25's original NN / PID / LineFit).

| | all tracks 0x | all tracks 1x | 20 cm errors/gaps 0x | 20 cm errors/gaps 1x |
|---|---|---|---|---|
| **NN-map** | **4.2** | **12.3** | **14.7** | **18.3** |
| LineFit-Hough | 22.6 | 35.5 | 40.3 | 42.5 |
| PID | 23.7 | 36.4 | 42.8 | 45.3 |
| LineFit | 32.0 | 40.5 | 41.7 | 45.0 |
| NN | 34.9 | 41.4 | 36.4 | 41.9 |

## Checks of the NN-map firmware

* Simulator = firmware, tick by tick (`tools/equiv/run_equiv.sh`, `run_equiv_run25_nnmap.sh`): 0 mismatches.
* Real run logs (runs 25, 28, 29, 72, 73, 75 + the 6 Nov night logs, 11 028 ticks) replayed through
  `robot_fw_run25_nnmap` (`tools/fwreplay`): NN / PID / LineFit identical to what the robot did.
* Real ESP32 build (Arduino core 3.3.12): flash 91.1 %, RAM 37.3 % (run25 alone: 90.4 / 34.8 %).
* Not yet driven on the real robot.

## What did not help (journal 6 Nov)

* Evolution strategies on top of NN-map imitation (the reward makes a crash cheap: 200 vs ~15 000 per run).
* Halt + rotate 45 degrees at 9 cm (NN-map 11 -> 75 %: turning in place needs 15.7 cm, the corridor gives 9-10).
* Slowing down at 10 cm (NN-map 11 -> 15-21 %).
