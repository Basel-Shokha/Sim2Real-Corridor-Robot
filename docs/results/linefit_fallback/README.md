# A2: fit-quality score + fallback to PID

**What.** Each fitted line gets a quality score; when the fit is poor the robot steers with the PID law until a good
line is back. Quality of a line = coverage x straightness = min(1, spread / 0.24 m) x (1 - rms of the perpendicular
residuals / 2 cm); the better wall counts (one good wall already gives the direction). Hysteresis: fall back
below q_low, return above q_high. Fallback gains = the trained PID (`PID/best_pid_model.txt`). Already in
`LineFitController.hpp` and firmware `LineFitCtrl` (`lf_fallback`), equivalence-tested; this measures it.

**How.** `python tools/exp/job1_linefit.py fallback`. Current LineFit model + tilt fix; 72 real-width tracks, 0x/1x/2x,
3 seeds x 10 runs per track (2 160 runs per cell).

## Numbers (`fallback.csv`, causes `fallback_causes.csv`)

| | 0x | 1x | 2x | per-seed 1x |
|---|---|---|---|---|
| off | 33.8 % | 37.8 % | 65.2 % | 37.6 / 37.2 / 38.6 |
| q < 0.2 -> PID, back > 0.4 | 33.9 % | 38.1 % | 64.7 % | 37.9 / 37.9 / 38.3 |
| q < 0.3 -> PID, back > 0.5 | 34.1 % | 37.4 % | 64.8 % | 37.1 / 37.2 / 37.8 |
| **q < 0.5 -> PID, back > 0.7** | 33.8 % | **36.8 %** | 66.3 % | 36.3 / 37.4 / 36.7 |
| q < 0.7 -> PID, back > 0.9 | 34.4 % | 45.1 % | 71.7 % | 44.3 / 44.6 / 46.5 |

![](fallback.png)

**Conclusion.** A moderate fallback (0.3/0.5 or 0.5/0.7) is at best 1 point better at 1x, within the 95 % interval
(± 2 points), and slightly worse at 2x: not a real gain. Falling back often (0.7/0.9) is clearly worse (+7 points
at 1x): the PID is the weaker controller here, so handing it the wheel more often costs. The poor-fit moments are not
where LineFit crashes; the corners (a line cannot fit a bend) and the starts are. Left off by default.
