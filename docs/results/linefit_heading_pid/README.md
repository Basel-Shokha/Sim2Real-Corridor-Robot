# JOB 4: full PID on LineFit's heading error (Tom)

**What.** LineFit steers with turn = k_heading x (aim - heading). Replaced by a full PID on e = aim - heading:
turn = k_heading e + ki_heading ∫e + kd_heading de/dt (integral clamped to ± 0.5 rad s, derivative low-passed like the PID
controller's, both reset whenever LineFit is not steering on its lines). Model keys `ki_heading` / `kd_heading` switch it
on (`LineFit/LineFitController.hpp`, simulator only; old models unchanged).

**How.** `python tools/exp/job245_train.py hpid` on Kaggle (`str-exp-pack-a`): both variants trained the same way - the
48-point grid (k_heading x k_center x window; for the PID variant with ki 0.1, kd 0.02 to start) then the GA 15 generations
(which also mutates ki / kd), better of the two by crash % (seed 7); report on 72 real-width tracks, 3 seeds x 10 runs.

## Numbers (`heading_pid.csv`)

| steering law | 0x | 1x | 2x | heading std (deg, 1x) | lateral std (mm, 1x) | chosen model |
|---|---|---|---|---|---|---|
| turn = k_heading x e (today) | 35.9 ± 0.4 | 39.5 ± 0.6 | 65.0 ± 2.0 | 4.7 | 11.8 | grid: k_heading 1, k_center 3.5, 0.3 m |
| turn = PID(e) | **33.2 ± 0.3** | 39.5 ± 1.4 | 65.8 ± 1.1 | 5.5 | 12.3 | grid: + ki 0.1, kd 0.02, k_center 6 |

The GA improved neither (selection seed 7: P 35.6 grid vs 35.8 GA, PID 36.4 vs 38.6), so both are grid winners.

**Conclusion.** The integral + derivative help only without noise (0x 33.2 vs 35.9 %, it corrects a steady heading offset
after a crooked start a little faster); at the real noise (1x) and at 2x there is no difference (39.5 vs 39.5 %, 65.8 vs
65.0 %), and the robot wobbles slightly more (heading std 5.5 vs 4.7 deg). LineFit's heading error is not the problem:
its line direction is already good (`../linefit_tilt`), it fails in corners where there is no straight line to follow.
Keep the P law.
