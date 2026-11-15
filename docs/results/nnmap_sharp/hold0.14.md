# NN-map on sharp turns (glitch hold 0.14 s)

DAgger from the run25 model at the run25 clocks, usual training tracks + 22 sharp ones; 3664 s.
Held-out sharp tracks: sx_105_l_20, sx_105_r_20, sx_135_l_20, sx_135_r_20, sx_105_l_22, sx_105_r_22, sx_135_l_22, sx_135_r_22, sx_s90_lr_22, sx_s90_rl_22. 20 runs per track, measured noise.

| tracks | n | baseline crash % | new crash % | baseline centre mm | new centre mm |
|---|---|---|---|---|---|
| sharp, trained on | 22 | 27.5 | 13.2 | 7.86 | 7.48 |
| sharp, HELD OUT | 10 | 28.5 | 14.0 | 8.40 | 8.11 |
| usual tracks (train + held-out) | 82 | 16.8 | 10.5 | 16.05 | 23.89 |
