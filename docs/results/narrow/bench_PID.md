# PID: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 0.0 | 0.0 | 0.0 | 17.5 | 24.0 |
| loop | train | 1 | 0.0 | 0.0 | 0.0 | - | 133.9 |
| narrow 18 cm | train | 4 | 0.0 | 0.0 | 5.0 | - | 14.4 |
| tiles 19 cm | train | 4 | 0.0 | 0.0 | 16.2 | - | 14.5 |
| openings | train | 18 | 16.7 | 16.7 | 16.7 | - | 15.1 |
| **ALL train** | | 31 | **9.7** | **9.7** | **12.4** | **11.7** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 20
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 15
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'gap_edge': 1, 'spawn': 2, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'gap_edge': 1, 'spawn': 2, 'width_step': 1}
- `o_gap_r_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 0 / -
- `o_start_r_22` (train, openings): 0 / 0 / 0 / -
- `o_start_l_22` (train, openings): 0 / 0 / 0 / -
- `o_end_22` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_r_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25` (train, openings): 0 / 0 / 0 / -
- `o_start_l_25` (train, openings): 0 / 0 / 0 / -
- `o_end_25` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_r_28` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28` (train, openings): 0 / 0 / 0 / -
- `o_start_l_28` (train, openings): 0 / 0 / 0 / -
- `o_end_28` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
