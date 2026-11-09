# JOB 5: PSO vs our GA (same budget)

**What.** Particle swarm optimisation as an alternative trainer for the PID gains (kp, ki, kd, cruise speed) and the
LineFit parameters (k_heading, k_center, window), compared with the GA.

**How.** `tools/exp/pso.hpp`, switched on by `train.cpp --pso` (PID/ and LineFit/). Everything except the update rule is
the GA's: the same 64-member population, the same random start population (`--resume none`, same seed), the same
fitness per generation (EvaluateOnTracks: 72 real-width tracks x 4 episodes, curriculum weights, per-generation wall
jitter) and the same checkpoint rule (fewest crashed training episodes). PSO: each particle moves in log-parameter space
with v = 0.72 v + 1.49 r1 (pbest - x) + 1.49 r2 (gbest - x), velocity limited to 20 % of the range. 15 generations each
= 281 000 simulator episodes per run; **3 seeds per optimiser**. `python tools/exp/job245_train.py pso` on Kaggle
(`str-exp-pack-b`). Final models evaluated as everywhere (72 tracks, 0x/1x/2x, 3 evaluation seeds x 10 runs per track).
Files: `final.csv` (each run), `curves.csv` (every generation), `convergence.png`.

## Final crash % (each training seed; mean of the 3 in bold)

| | 0x | 1x | 2x |
|---|---|---|---|
| PID, GA (seeds 1 / 2 / 3) | 20.1 / 26.3 / 28.6 = **25.0** | 31.9 / 33.0 / 37.8 = **34.2** | 65.4 / 64.9 / 69.4 = **66.6** |
| PID, PSO | 23.0 / 19.5 / 21.2 = **21.2** | 32.7 / 30.8 / 36.6 = **33.4** | 66.2 / 65.2 / 70.2 = **67.2** |
| LineFit, GA | 35.7 / 34.6 / 35.9 = **35.4** | 39.6 / 40.9 / 39.5 = **40.0** | 66.9 / 66.4 / 67.0 = **66.8** |
| LineFit, PSO | 34.8 / 36.3 / 38.0 = **36.3** | 41.3 / 40.8 / 40.7 = **40.9** | 67.9 / 67.3 / 65.8 = **67.0** |

(For reference, the committed PID: 33.3 / 33.9 / 61.4 %; LineFit: 33.8 / 37.8 / 65.2 % - trained much longer.)

**Convergence** (`convergence.png`, fewest crashed training episodes of 288 so far, generation 5 -> 15): PID GA 74 / 80 /
113 -> 74 / 75 / 107, PSO 75 / 90 / 113 -> 75 / 76 / 101; LineFit GA 104 / 107 / 106 -> 101 / 102 / 105, PSO 106 / 114 / 111
-> 102 / 107 / 107. Both reach their level within ~5 generations; the seed (the random start population) matters more
than the optimiser: for PID, seed 3 is the worst for both GA and PSO.

**Conclusion.** No meaningful difference. PID: PSO 0.8 points better at 1x (33.4 vs 34.2 %) and 3.8 better at 0x, 0.6
worse at 2x - all within the spread between seeds (± 2-4 points). LineFit: GA 0.9 points better at 1x, equal at 2x. With
only 3-4 parameters and a noisy fitness (the walls are re-jittered every generation), both optimisers find the same
region; a better use of compute is more evaluation episodes per candidate, not a different optimiser.
