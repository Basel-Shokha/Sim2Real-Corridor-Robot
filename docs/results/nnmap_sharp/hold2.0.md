# NN-map on sharp turns (glitch hold 2.0 s)

DAgger from the run25 model at the run25 clocks, usual training tracks + 22 sharp ones; 3645 s.
Held-out sharp tracks: sx_105_l_20, sx_105_r_20, sx_135_l_20, sx_135_r_20, sx_105_l_22, sx_105_r_22, sx_135_l_22, sx_135_r_22, sx_s90_lr_22, sx_s90_rl_22. 20 runs per track, measured noise.

| tracks | n | baseline crash % | new crash % | baseline centre mm | new centre mm |
|---|---|---|---|---|---|
| sharp, trained on | 22 | 17.5 | 11.4 | 6.91 | 7.10 |
| sharp, HELD OUT | 10 | 24.5 | 12.5 | 7.27 | 7.53 |
| usual tracks (train + held-out) | 82 | 12.3 | 11.5 | 20.39 | 23.76 |
