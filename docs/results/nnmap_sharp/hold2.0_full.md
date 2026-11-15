# NN-map on sharp turns (glitch hold 2.0 s, horseshoes + both directions)

DAgger from the run25 model at the run25 clocks, usual training tracks + 52 sharp ones; 2254 s.
Held-out sharp tracks: sx_105_l_20, sx_105_r_20, sx_135_l_20, sx_135_r_20, sx_165_l_20, sx_165_r_20, sx_105_l_22, sx_105_r_22, sx_135_l_22, sx_135_r_22, sx_165_l_22, sx_165_r_22, sx_s90_lr_22, sx_s90_rl_22, sx_105_l_20_rev, sx_105_r_20_rev, sx_135_l_20_rev, sx_135_r_20_rev, sx_165_l_20_rev, sx_165_r_20_rev, sx_105_l_22_rev, sx_105_r_22_rev, sx_135_l_22_rev, sx_135_r_22_rev, sx_165_l_22_rev, sx_165_r_22_rev, sx_s90_lr_22_rev, sx_s90_rl_22_rev. 20 runs per track, measured noise.

| tracks | n | baseline crash % | new crash % | baseline centre mm | new centre mm |
|---|---|---|---|---|---|
| sharp, trained on | 52 | 24.0 | 24.0 | 6.94 | 6.94 |
| sharp, HELD OUT | 28 | 29.8 | 29.8 | 7.24 | 7.24 |
| usual tracks (train + held-out) | 82 | 12.4 | 12.4 | 20.39 | 20.39 |
