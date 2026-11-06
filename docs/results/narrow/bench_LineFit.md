# LineFit: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.8 | 2.5 | 23.3 | 26.3 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 130.3 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 3.3 | - | 13.9 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 19.2 | - | 14.2 |
| openings | train | 36 | 9.2 | 9.7 | 10.1 | - | 15.5 |
| corner 90 | train | 12 | 99.4 | 98.6 | 94.4 | - | 13.2 |
| **ALL train** | | 74 | **20.7** | **21.0** | **23.0** | **16.1** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 3 / 27; causes {'spawn': 1}
- `n_straight_short2` (train, straight): 0 / 0 / 7 / 30; causes {'spawn': 2}
- `tight_broken` (train, other): 10 / 17 / 13 / -; causes {'curve': 1, 'spawn': 3}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 3, 'straight_wall': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 3, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'spawn': 3, 'straight_wall': 1, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'gap_edge': 1, 'spawn': 3}
- `o_gap_r_22` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_22` (train, openings): 87 / 80 / 77 / -; causes {'spawn': 19, 'width_step': 4}
- `o_start_l_22` (train, openings): 83 / 87 / 83 / -; causes {'spawn': 15, 'width_step': 10}
- `o_end_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25` (train, openings): 43 / 37 / 33 / -; causes {'spawn': 6, 'width_step': 4}
- `o_start_l_25` (train, openings): 30 / 33 / 30 / -; causes {'spawn': 5, 'width_step': 4}
- `o_end_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28` (train, openings): 20 / 43 / 43 / -; causes {'shift_bump': 1, 'spawn': 9, 'width_step': 3}
- `o_start_l_28` (train, openings): 33 / 37 / 37 / -; causes {'spawn': 6, 'width_step': 5}
- `o_end_28` (train, openings): 0 / 0 / 0 / -
- `c90_l_22` (train, corner 90): 100 / 100 / 93 / -; causes {'curve': 28}
- `c90_r_22` (train, corner 90): 100 / 100 / 97 / -; causes {'curve': 29}
- `c90_l_25` (train, corner 90): 100 / 100 / 97 / -; causes {'curve': 29}
- `c90_r_25` (train, corner 90): 100 / 93 / 97 / -; causes {'curve': 29}
- `c90_l_28` (train, corner 90): 100 / 97 / 87 / -; causes {'curve': 26}
- `c90_r_28` (train, corner 90): 97 / 97 / 87 / -; causes {'curve': 26}
- `long_track_rev` (train, other): 0 / 0 / 0 / 3
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 7
- `n_straight_short2_rev` (train, straight): 0 / 3 / 0 / 30
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'spawn': 3, 'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'slant': 1, 'spawn': 5, 'straight_wall': 3}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 23 / -; causes {'spawn': 4, 'straight_wall': 3}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 23 / -; causes {'spawn': 5, 'straight_wall': 2}
- `o_gap_r_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_22_rev` (train, openings): 17 / 20 / 23 / -; causes {'spawn': 2, 'width_step': 5}
- `o_gap_r_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_25_rev` (train, openings): 7 / 13 / 23 / -; causes {'spawn': 4, 'width_step': 3}
- `o_gap_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_28_rev` (train, openings): 10 / 0 / 3 / -; causes {'spawn': 1}
- `c90_l_22_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `c90_r_22_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `c90_l_25_rev` (train, corner 90): 100 / 100 / 93 / -; causes {'curve': 28}
- `c90_r_25_rev` (train, corner 90): 100 / 100 / 97 / -; causes {'curve': 29}
- `c90_l_28_rev` (train, corner 90): 97 / 97 / 93 / -; causes {'curve': 28}
- `c90_r_28_rev` (train, corner 90): 100 / 100 / 93 / -; causes {'curve': 28}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
