# NN: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.0 | 0.0 | 6.7 | 21.4 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 132.7 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 3.3 | - | 14.4 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 11.7 | - | 14.3 |
| openings | train | 36 | 7.0 | 7.3 | 8.1 | - | 14.3 |
| corner 90 | train | 12 | 0.0 | 1.4 | 4.4 | - | 10.8 |
| **ALL train** | | 74 | **3.4** | **3.8** | **6.3** | **5.0** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 13
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 3
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `o_gap_r_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 0 / -
- `o_start_r_22` (train, openings): 50 / 43 / 53 / -; causes {'spawn': 16}
- `o_start_l_22` (train, openings): 80 / 77 / 77 / -; causes {'spawn': 23}
- `o_end_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25` (train, openings): 0 / 23 / 30 / -; causes {'spawn': 9}
- `o_start_l_25` (train, openings): 87 / 87 / 90 / -; causes {'spawn': 27}
- `o_end_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28` (train, openings): 0 / 0 / 3 / -; causes {'spawn': 1}
- `o_start_l_28` (train, openings): 37 / 30 / 17 / -; causes {'spawn': 5}
- `o_end_28` (train, openings): 0 / 0 / 0 / -
- `c90_l_22` (train, corner 90): 0 / 13 / 23 / -; causes {'curve': 7}
- `c90_r_22` (train, corner 90): 0 / 0 / 7 / -; causes {'curve': 2}
- `c90_l_25` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_25` (train, corner 90): 0 / 0 / 0 / -
- `c90_l_28` (train, corner 90): 0 / 0 / 3 / -; causes {'curve': 1}
- `c90_r_28` (train, corner 90): 0 / 0 / 0 / -
- `long_track_rev` (train, other): 0 / 0 / 0 / 3
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 3
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 7
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 1, 'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 1, 'straight_wall': 3}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 1, 'straight_wall': 3}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 1, 'straight_wall': 3}
- `o_gap_r_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_22_rev` (train, openings): 0 / 0 / 3 / -; causes {'spawn': 1}
- `o_gap_r_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_l_25_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_end_25_rev` (train, openings): 0 / 3 / 7 / -; causes {'spawn': 2}
- `o_gap_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_28_rev` (train, openings): 0 / 0 / 3 / -; causes {'spawn': 1}
- `c90_l_22_rev` (train, corner 90): 0 / 0 / 3 / -; causes {'curve': 1}
- `c90_r_22_rev` (train, corner 90): 0 / 3 / 13 / -; causes {'curve': 4}
- `c90_l_25_rev` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_25_rev` (train, corner 90): 0 / 0 / 0 / -
- `c90_l_28_rev` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_28_rev` (train, corner 90): 0 / 0 / 3 / -; causes {'curve': 1}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
