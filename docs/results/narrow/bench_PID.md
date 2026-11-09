# PID: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 0.0 | 0.0 | 0.0 | 11.7 | 23.9 |
| loop | train | 1 | 0.0 | 0.0 | 0.0 | - | 134.7 |
| narrow 18 cm | train | 4 | 0.0 | 0.0 | 3.3 | - | 14.4 |
| tiles 19 cm | train | 4 | 0.0 | 0.0 | 7.5 | - | 14.5 |
| openings | train | 18 | 0.0 | 0.2 | 1.7 | - | 15.0 |
| corner 90 | train | 6 | 0.6 | 2.8 | 13.9 | - | 10.9 |
| **ALL train** | | 37 | **0.1** | **0.5** | **4.2** | **7.8** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 20
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 3
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 2, 'width_step': 1}
- `o_gap_r_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 0 / -
- `o_start_r_22` (train, openings): 0 / 3 / 17 / -; causes {'spawn': 5}
- `o_start_l_22` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 3}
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
- `c90_l_22` (train, corner 90): 0 / 10 / 37 / -; causes {'curve': 11}
- `c90_r_22` (train, corner 90): 3 / 3 / 27 / -; causes {'curve': 8}
- `c90_l_25` (train, corner 90): 0 / 3 / 10 / -; causes {'curve': 2, 'spawn': 1}
- `c90_r_25` (train, corner 90): 0 / 0 / 7 / -; causes {'curve': 2}
- `c90_l_28` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_28` (train, corner 90): 0 / 0 / 3 / -; causes {'curve': 1}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
