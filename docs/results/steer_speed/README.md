# JOB 10: steering output + controller-chosen speed (software only, simulator)

**Speed definitions** as in `../speed_sweep`: forward speed = (v_left + v_right) / 2, turn = (v_right - v_left) / 2.
Everything here is a simulator option that is off by default (old models and the firmware are unchanged; equivalence
test 0 mismatches). Same evaluation as everywhere: 72 real-width tracks, 0x/1x/2x, 3 seeds x 10 runs per track (2 160
runs per cell, CI about ± 2 points); NN-map also on the 12 held-out real-width tracks. Mean speed = mean ground speed
while driving (1x, finished runs). Slowing down trades speed for safety, so both are reported.

## PID and LineFit: speed chosen by the controller

* **PID**: speed = clamp(v_max - k_slow |err| - k_slow_d |d err/dt|, v_min, v_max), err = left - right reading (clipped).
* **LineFit**: its fixed cos^2(heading - axis) slow-down replaced by the same law on the heading relative to the fitted
  axis (rel): speed = clamp(v_max - k_slow |rel| - k_slow_d |d rel/dt|, v_min, v_max).
* k_slow, k_slow_d, v_min (>= 0.03 m/s) are mutated by the same GA as the gains (model keys `k_slow`, `k_slow_d`,
  `v_min`). Budget: from the committed model, GA 15 generations with and without the law; the better of start / GA (crash
  %, seed 7) is kept. `python tools/exp/job10.py speed PID LineFit` (Kaggle `str-exp-pack-a`).

| variant | 0x | 1x | 2x | mean speed (m/s) | heading std (deg) | lateral std (mm) | model |
|---|---|---|---|---|---|---|---|
| PID, fixed speed (committed) | 33.3 ± 1.3 | 33.9 ± 0.5 | **61.4 ± 0.8** | 0.142 | 3.9 | 9.0 | kp 0.59 ki 0.016 kd 0.38 (GA did not beat it) |
| **PID, speed law** | **24.6 ± 0.2** | 34.0 ± 1.1 | 67.4 ± 1.6 | 0.144 | **3.2** | 9.8 | kp 0.16 ki 0.026 kd 0.26, k_slow 0.48, k_slow_d 0.05, v_min 0.048 m/s |
| LineFit, cos^2 slow-down | 34.3 ± 0.3 | 38.4 ± 0.6 | 64.8 ± 1.9 | 0.143 | 4.6 | 11.6 | GA model |
| LineFit, speed law | 34.3 ± 0.4 | 38.2 ± 0.7 | 65.4 ± 1.9 | 0.141 | 6.3 | 13.4 | the start values (GA did not beat them) |

**PID**: with the law the GA found a very different PID (kp 0.16 instead of 0.59, plus slowing by up to 0.48 m/s per m of
left-right error, never below 0.048 m/s): 9 points fewer crashes without noise and less heading wobble, the SAME at 1x and
6 points worse at 2x. It does not drive slower on average (0.144 m/s): it slows briefly where the error is large.
**LineFit**: no difference (its crashes are corners and starts, `../speed_sweep`).

## NN-map: speed range [v_min, top] instead of [0, top]

speed = v_min + (top - v_min) x sigmoid(out0). The imitation stage cannot learn a floor through the sigmoid, so v_min is a
trained hyper-parameter: three values trained the same way as JOB 7/9 (DAgger + ES 30), `nnmap_variants.py vmin03/06/09`
(Kaggle `str-exp-pack-c`).

| v_min | train 0x | train 1x | train 2x | held-out 0x | held-out 1x | held-out 2x | mean speed 1x |
|---|---|---|---|---|---|---|---|
| **0 (today, same budget `base`)** | 3.6 | **13.9 ± 1.1** | 51.5 | 0.0 | **16.9 ± 2.2** | 67.7 | 0.146 |
| 0.03 m/s | 2.8 | 14.9 ± 1.2 | 51.2 | 0.0 | 21.7 ± 1.8 | 68.0 | 0.143 |
| 0.06 m/s | 2.3 | 14.8 ± 0.6 | 51.7 | 8.2 | 20.8 ± 1.5 | 67.4 | 0.143 |
| 0.09 m/s | 2.0 | 14.5 ± 0.9 | 53.3 | 3.3 | 21.8 ± 1.8 | 69.1 | 0.144 |

A floor does not make NN-map faster (0.143-0.144 m/s, it already drives near the top speed) and it is 4-5 points worse on
new layouts at 1x (why was not measured; presumably it loses the option of a near-stop in tight spots). Keep [0, top].

## Old NN (B1, B2)

Pending: Kaggle `str-exp-pack-b` (`job10.py nn base b1 tof prevtof prevcmd`): B1 = outputs (speed, turn) instead of two wheel
speeds; B2 = inputs 3 ToF only / + encoders (today) / + previous ToF / + previous command. Results will be in
`nn_<variant>.json` and this table.
