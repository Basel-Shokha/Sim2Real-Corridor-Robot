# NN: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 0.0 | 0.0 | 0.0 | 3.3 | 23.0 |
| loop | train | 1 | 0.0 | 0.0 | 0.0 | - | 138.0 |
| narrow 18 cm | train | 4 | 0.0 | 0.0 | 3.3 | - | 15.1 |
| tiles 19 cm | train | 4 | 0.0 | 0.0 | 10.8 | - | 14.8 |
| openings | train | 18 | 1.5 | 2.6 | 3.9 | - | 14.7 |
| corner 90 | train | 6 | 0.0 | 7.8 | 12.8 | - | 10.8 |
| **ALL train** | | 37 | **0.7** | **2.5** | **5.5** | **2.2** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 7
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 0
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1, 'width_step': 1}
- `o_gap_r_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 0 / -
- `o_start_r_22` (train, openings): 0 / 7 / 23 / -; causes {'spawn': 7}
- `o_start_l_22` (train, openings): 27 / 40 / 43 / -; causes {'spawn': 13}
- `o_end_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25` (train, openings): 0 / 0 / 0 / -
- `o_start_l_25` (train, openings): 0 / 0 / 3 / -; causes {'spawn': 1}
- `o_end_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28` (train, openings): 0 / 0 / 0 / -
- `o_start_l_28` (train, openings): 0 / 0 / 0 / -
- `o_end_28` (train, openings): 0 / 0 / 0 / -
- `c90_l_22` (train, corner 90): 0 / 40 / 43 / -; causes {'curve': 13}
- `c90_r_22` (train, corner 90): 0 / 7 / 30 / -; causes {'curve': 9}
- `c90_l_25` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_25` (train, corner 90): 0 / 0 / 3 / -; causes {'curve': 1}
- `c90_l_28` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_28` (train, corner 90): 0 / 0 / 0 / -
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
