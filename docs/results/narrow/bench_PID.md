# PID: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.0 | 0.0 | 14.2 | 22.5 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 134.3 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 3.3 | - | 14.4 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 10.0 | - | 14.5 |
| openings | train | 36 | 16.7 | 16.7 | 16.6 | - | 15.2 |
| corner 90 | train | 12 | 23.1 | 31.9 | 34.2 | - | 10.9 |
| **ALL train** | | 74 | **11.8** | **13.3** | **15.0** | **10.0** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 17
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 13
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'gap_edge': 1, 'spawn': 2, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 2, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'gap_edge': 1, 'spawn': 2, 'width_step': 1}
- `o_gap_r_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_22` (train, openings): 0 / 0 / 0 / -
- `o_start_l_22` (train, openings): 0 / 0 / 0 / -
- `o_end_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25` (train, openings): 0 / 0 / 0 / -
- `o_start_l_25` (train, openings): 0 / 0 / 0 / -
- `o_end_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28` (train, openings): 0 / 0 / 0 / -
- `o_start_l_28` (train, openings): 0 / 0 / 0 / -
- `o_end_28` (train, openings): 0 / 0 / 0 / -
- `c90_l_22` (train, corner 90): 90 / 87 / 73 / -; causes {'curve': 22}
- `c90_r_22` (train, corner 90): 53 / 67 / 73 / -; causes {'curve': 22}
- `c90_l_25` (train, corner 90): 7 / 23 / 30 / -; causes {'curve': 9}
- `c90_r_25` (train, corner 90): 0 / 10 / 13 / -; causes {'curve': 4}
- `c90_l_28` (train, corner 90): 0 / 0 / 7 / -; causes {'curve': 2}
- `c90_r_28` (train, corner 90): 0 / 0 / 10 / -; causes {'curve': 3}
- `long_track_rev` (train, other): 0 / 0 / 0 / 3
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 3
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 23
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `o_gap_r_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_22_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 30}
- `o_start_l_22_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 30}
- `o_end_22_rev` (train, openings): 0 / 0 / 3 / -; causes {'spawn': 1}
- `o_gap_r_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25_rev` (train, openings): 100 / 100 / 97 / -; causes {'width_step': 29}
- `o_start_l_25_rev` (train, openings): 100 / 100 / 93 / -; causes {'width_step': 28}
- `o_end_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 30}
- `o_start_l_28_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 30}
- `o_end_28_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_22_rev` (train, corner 90): 30 / 80 / 67 / -; causes {'curve': 20}
- `c90_r_22_rev` (train, corner 90): 97 / 80 / 80 / -; causes {'curve': 24}
- `c90_l_25_rev` (train, corner 90): 0 / 17 / 23 / -; causes {'curve': 7}
- `c90_r_25_rev` (train, corner 90): 0 / 17 / 27 / -; causes {'curve': 8}
- `c90_l_28_rev` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_28_rev` (train, corner 90): 0 / 3 / 7 / -; causes {'curve': 2}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
