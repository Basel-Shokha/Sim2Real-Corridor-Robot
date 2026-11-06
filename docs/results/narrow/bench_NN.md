# NN: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 0.0 | 0.0 | 0.0 | 17.5 | 22.8 |
| loop | train | 1 | 0.0 | 0.0 | 10.0 | - | 130.2 |
| narrow 18 cm | train | 4 | 0.0 | 0.0 | 5.0 | - | 14.2 |
| tiles 19 cm | train | 4 | 0.0 | 0.0 | 33.8 | - | 14.2 |
| openings | train | 18 | 14.4 | 14.7 | 16.9 | - | 14.4 |
| corner 90 | train | 6 | 50.8 | 52.5 | 54.2 | - | 10.6 |
| **ALL train** | | 37 | **15.3** | **15.7** | **21.5** | **11.7** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 25
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 10
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 10 / -; causes {'curve': 2}
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'gap_edge': 2, 'spawn': 2, 'straight_wall': 3}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'gap_edge': 1, 'spawn': 2, 'straight_wall': 4}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'gap_edge': 1, 'spawn': 2, 'straight_wall': 3}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'gap_edge': 1, 'spawn': 2, 'straight_wall': 4}
- `o_gap_r_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_start_r_22` (train, openings): 0 / 5 / 25 / -; causes {'spawn': 5}
- `o_start_l_22` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 20}
- `o_end_22` (train, openings): 0 / 0 / 10 / -; causes {'width_step': 2}
- `o_gap_r_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25` (train, openings): 0 / 0 / 5 / -; causes {'spawn': 1}
- `o_start_l_25` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 17, 'width_step': 3}
- `o_end_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28` (train, openings): 0 / 0 / 0 / -
- `o_start_l_28` (train, openings): 60 / 60 / 60 / -; causes {'spawn': 12}
- `o_end_28` (train, openings): 0 / 0 / 0 / -
- `c90_l_22` (train, corner 90): 0 / 10 / 15 / -; causes {'curve': 3}
- `c90_r_22` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_l_25` (train, corner 90): 5 / 5 / 10 / -; causes {'curve': 1, 'spawn': 1}
- `c90_r_25` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_l_28` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_28` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
