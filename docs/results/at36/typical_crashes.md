# Typical crash on each controller's worst section type, 1x, 36 ms tick

`python tools/exp/typical36.py`.
- **Data:** the 36 ms section-track runs: 59 tracks × 3 seeds × 20 runs (`docs/results/classic_36ms/failure/`,
  `docs/results/nnmap_36ms/failure/`).
- **Worst type:** the highest 1x crash %. When several types tie at 100 %, the first in `failure_analysis.TYPES` order
  is taken; the ties are listed below.
- **Worst track:** that type's track with the highest 1x crash %.
- **Typical crash:** the crash closest to the median crash position (as `failure_analysis.py replays`).
- **Check:** every run was re-recorded with `record.cpp` and crashes at the same time as in the evaluation.

| controller | worst type (1x) | track | eval seed / trial | start pose (x, y, deg) | crash time | replay check |
|---|---|---|---|---|---|---|
| PID | S-bend (90/90) (100.0 %) | `sec_sbend_l` (60/60) | 2 / 3 | 0.35, 0.0, 0.0 | 4.788 s | CRASHED at 4.788 s ✓ |
| LineFit | 105-deg turn (100.0 %) | `sec_t105_l` (60/60) | 0 / 5 | 0.35, 0.0, 0.0 | 5.616 s | CRASHED at 5.616 s ✓ |
| LineFit-Hough | 90-deg corner R (100.0 %) | `sec_c90_r` (60/60) | 2 / 5 | 0.35, 0.0, 0.0 | 5.58 s | CRASHED at 5.58 s ✓ |
| LineFit-RANSAC | S-bend (90/90) (100.0 %) | `sec_sbend_l` (60/60) | 0 / 19 | 0.35, 0.0, 0.0 | 6.444 s | CRASHED at 6.444 s ✓ |
| NN 5-8-2 | 180-deg turn (98.3 %) | `sec_t180_l` (59/60) | 2 / 9 | 0.35, 0.0, 0.0 | 5.148 s | CRASHED at 5.148 s ✓ |
| NN-map | 180-deg turn (33.3 %) | `sec_t180_r` (23/60) | 0 / 5 | 0.35, 0.0, 0.0 | 7.416 s | CRASHED at 7.416 s ✓ |

**Ties at 100 % (1x).**
- PID: S-bend, 105, 135 and 180-deg turns.
- LineFit: 105, 135 and 180-deg turns.
- LineFit-Hough: 90-deg corner R, 105, 135 and 180-deg turns.
- LineFit-RANSAC: S-bend and 180-deg turn.

**Models.**
- PID / LineFit / LineFit-Hough: the constant-speed models (`*_constspeed.txt`).
- LineFit-RANSAC: the 36 ms retrained model.
- NN 5-8-2: `NN/best_robot_model.txt`.
- NN-map: the 36 ms main model.

**Recorded replays:** `replays/*_36ms.html`.

## Replaying a run yourself (36 ms setup)

1. **Build `record` in the controller's folder** (as `failure_analysis.record_exe`):
   `g++ -std=c++17 -O2 -I. -I../firmware/robot_fw record.cpp -o record`. LineFit-RANSAC uses the `LineFit/` folder.
2. **Make a work copy of that folder's `sim_config.txt` and `error_params.txt`** (and `tracks/`), and change exactly
   these lines. This is `tools/exp/nnmap_36ms.py` T36; everything else stays as committed.
   - `sim_config.txt`: `tof_period_s 0.036`, `control_period_s 0.036`
   - `error_params.txt`: `tof_latency_s 0.013`, `tof_latency_jitter_s 0.028`, `steer_max_step 0.0159`
3. **Put the model into the work folder under the name the folder's tools load** (`best_pid_model.txt`,
   `best_linefit_model.txt`, `best_robot_model.txt` or `best_nnmap_model.txt`).
   The constant-speed models carry `const_speed 1` themselves, so no extra flag is needed.
4. **Run `record` with these flags.**
   - `--perturb` jitters the walls with the run's rng, as the evaluation does.
   - `--seed` = 2000 + eval seed × 100003 + trial.
   - Start pose: none is given, so it is the track's own spawn. That equals the evaluation's `--fixed-spawn`.
   - Noise: 1x is the config as committed, so no flag.

   The automatic way, which makes the same work folder: `failure_analysis.workdir(label)` with
   `failure_analysis.OVR = {label: nnmap_36ms.T36}` (see `tools/exp/typical36.py`).

```
# PID: model PID/best_pid_model_constspeed.txt copied into the work folder as best_pid_model.txt
cd <work folder made from PID/>
./record --track failure/sec_sbend_l --seed 202009 --perturb --model best_pid_model.txt --out PID__sec_sbend_l_36ms.html
# LineFit: model LineFit/best_linefit_model_constspeed.txt copied into the work folder as best_linefit_model.txt
cd <work folder made from LineFit/>
./record --track failure/sec_t105_l --seed 2005 --perturb --model best_linefit_model.txt --out LineFit__sec_t105_l_36ms.html
# LineFit-Hough: model LineFitHough/best_linefit_model_constspeed.txt copied into the work folder as best_linefit_model.txt
cd <work folder made from LineFitHough/>
./record --track failure/sec_c90_r --seed 202011 --perturb --model best_linefit_model.txt --out LineFit-Hough__sec_c90_r_36ms.html
# LineFit-RANSAC: model LineFit/best_linefit_model_ransac_constspeed.txt copied into the work folder as best_linefit_model.txt
cd <work folder made from LineFit/>
./record --track failure/sec_sbend_l --seed 2019 --perturb --model best_linefit_model.txt --out LineFit-RANSAC__sec_sbend_l_36ms.html
# NN 5-8-2: model NN/best_robot_model.txt copied into the work folder as best_robot_model.txt
cd <work folder made from NN/>
./record --track failure/sec_t180_l --seed 202015 --perturb --model best_robot_model.txt --out NN_5-8-2__sec_t180_l_36ms.html
# NN-map: model NNMap/best_nnmap_model.txt copied into the work folder as best_nnmap_model.txt
cd <work folder made from NNMap/>
./record --track failure/sec_t180_r --seed 2005 --perturb --model best_nnmap_model.txt --out NN-map__sec_t180_r_36ms.html
```
