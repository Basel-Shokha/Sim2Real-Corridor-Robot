# NN: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 0.0 | 0.0 | 1.7 | 18.3 | 22.9 |
| loop | train | 1 | 0.0 | 0.0 | 6.7 | - | 131.3 |
| narrow 18 cm | train | 4 | 0.0 | 0.0 | 3.3 | - | 14.1 |
| tiles 19 cm | train | 4 | 0.0 | 0.0 | 30.8 | - | 14.1 |
| openings | train | 18 | 13.7 | 13.9 | 15.7 | - | 14.5 |
| corner 90 | train | 6 | 50.6 | 54.4 | 57.8 | - | 10.7 |
| **ALL train** | | 37 | **14.9** | **15.6** | **21.0** | **12.2** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **3.3** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 3 / 27; causes {'spawn': 1}
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 10
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 7 / -; causes {'curve': 2}
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 33 / -; causes {'gap_edge': 4, 'spawn': 2, 'straight_wall': 4}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'gap_edge': 2, 'spawn': 2, 'straight_wall': 5}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'gap_edge': 2, 'spawn': 2, 'straight_wall': 5}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'gap_edge': 2, 'spawn': 2, 'straight_wall': 5}
- `o_gap_r_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_22` (train, openings): 0 / 3 / 17 / -; causes {'spawn': 5}
- `o_start_l_22` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 30}
- `o_end_22` (train, openings): 0 / 0 / 7 / -; causes {'width_step': 2}
- `o_gap_r_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 3}
- `o_start_l_25` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 26, 'width_step': 4}
- `o_end_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28` (train, openings): 0 / 0 / 0 / -
- `o_start_l_28` (train, openings): 47 / 47 / 47 / -; causes {'spawn': 14}
- `o_end_28` (train, openings): 0 / 0 / 0 / -
- `c90_l_22` (train, corner 90): 0 / 23 / 33 / -; causes {'curve': 10}
- `c90_r_22` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `c90_l_25` (train, corner 90): 3 / 3 / 13 / -; causes {'curve': 3, 'spawn': 1}
- `c90_r_25` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `c90_l_28` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_28` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 3
