# LineFit: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 0.0 | 0.0 | 5.0 | 28.3 | 27.7 |
| loop | train | 1 | 0.0 | 0.0 | 0.0 | - | 130.5 |
| narrow 18 cm | train | 4 | 0.0 | 0.0 | 3.3 | - | 13.9 |
| tiles 19 cm | train | 4 | 0.0 | 0.0 | 19.2 | - | 14.1 |
| openings | train | 18 | 16.1 | 19.1 | 19.1 | - | 15.7 |
| corner 90 | train | 6 | 13.3 | 23.9 | 44.4 | - | 11.6 |
| **ALL train** | | 37 | **10.3** | **13.2** | **19.6** | **18.9** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 3 / 23; causes {'spawn': 1}
- `n_straight_short2` (train, straight): 0 / 0 / 7 / 33; causes {'spawn': 2}
- `tight_broken` (train, other): 10 / 3 / 17 / -; causes {'curve': 2, 'gap_edge': 1, 'spawn': 2}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 23 / -; causes {'gap_edge': 1, 'slant': 2, 'spawn': 2, 'straight_wall': 1, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'spawn': 2, 'straight_wall': 2, 'width_step': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 1, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'spawn': 2, 'straight_wall': 2, 'width_step': 1}
- `o_gap_r_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_22` (train, openings): 97 / 97 / 90 / -; causes {'spawn': 20, 'width_step': 7}
- `o_start_l_22` (train, openings): 100 / 100 / 93 / -; causes {'spawn': 19, 'width_step': 9}
- `o_end_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25` (train, openings): 20 / 23 / 30 / -; causes {'spawn': 5, 'width_step': 4}
- `o_start_l_25` (train, openings): 10 / 20 / 30 / -; causes {'spawn': 3, 'width_step': 6}
- `o_end_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28` (train, openings): 23 / 60 / 53 / -; causes {'shift_bump': 1, 'spawn': 13, 'width_step': 2}
- `o_start_l_28` (train, openings): 40 / 43 / 43 / -; causes {'spawn': 11, 'width_step': 2}
- `o_end_28` (train, openings): 0 / 0 / 0 / -
- `c90_l_22` (train, corner 90): 27 / 53 / 77 / -; causes {'curve': 23}
- `c90_r_22` (train, corner 90): 17 / 30 / 53 / -; causes {'curve': 16}
- `c90_l_25` (train, corner 90): 0 / 3 / 27 / -; causes {'curve': 8}
- `c90_r_25` (train, corner 90): 7 / 20 / 43 / -; causes {'curve': 13}
- `c90_l_28` (train, corner 90): 20 / 10 / 27 / -; causes {'curve': 8}
- `c90_r_28` (train, corner 90): 10 / 27 / 40 / -; causes {'curve': 12}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
