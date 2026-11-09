# LineFit: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 0.0 | 0.0 | 5.0 | 28.3 | 27.8 |
| loop | train | 1 | 0.0 | 0.0 | 0.0 | - | 130.6 |
| narrow 18 cm | train | 4 | 0.0 | 0.0 | 3.3 | - | 13.9 |
| tiles 19 cm | train | 4 | 0.0 | 0.0 | 14.2 | - | 14.3 |
| openings | train | 18 | 16.5 | 17.6 | 17.2 | - | 15.3 |
| corner 90 | train | 6 | 99.4 | 97.8 | 92.8 | - | 13.1 |
| **ALL train** | | 37 | **24.4** | **24.9** | **25.9** | **18.9** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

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
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
