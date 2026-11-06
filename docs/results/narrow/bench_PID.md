# PID: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.0 | 0.0 | 12.5 | 22.4 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 133.6 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 14.4 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 12.5 | - | 14.6 |
| openings | train | 36 | 16.7 | 16.7 | 16.5 | - | 15.1 |
| corner 90 | train | 12 | 24.2 | 30.0 | 30.4 | - | 10.8 |
| mixed S90 | train | 6 | 65.0 | 68.3 | 68.3 | - | 16.8 |
| **ALL train** | | 80 | **16.0** | **17.1** | **18.9** | **8.3** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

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
- `c90_l_22` (train, corner 90): 90 / 80 / 65 / -; causes {'curve': 13}
- `c90_r_22` (train, corner 90): 65 / 65 / 70 / -; causes {'curve': 14}
- `c90_l_25` (train, corner 90): 10 / 15 / 10 / -; causes {'curve': 2}
- `c90_r_25` (train, corner 90): 0 / 10 / 15 / -; causes {'curve': 3}
- `c90_l_28` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_28` (train, corner 90): 0 / 0 / 10 / -; causes {'curve': 2}
- `long_track_rev` (train, other): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 15
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 5 / -; causes {'slant': 1}
- `o_gap_r_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_22_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_l_22_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_end_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_l_25_rev` (train, openings): 100 / 100 / 95 / -; causes {'width_step': 19}
- `o_end_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_l_28_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_end_28_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_22_rev` (train, corner 90): 30 / 80 / 65 / -; causes {'curve': 13}
- `c90_r_22_rev` (train, corner 90): 95 / 80 / 75 / -; causes {'curve': 15}
- `c90_l_25_rev` (train, corner 90): 0 / 15 / 20 / -; causes {'curve': 4}
- `c90_r_25_rev` (train, corner 90): 0 / 10 / 25 / -; causes {'curve': 5}
- `c90_l_28_rev` (train, corner 90): 0 / 0 / 0 / -
- `c90_r_28_rev` (train, corner 90): 0 / 5 / 10 / -; causes {'curve': 2}
- `m_s90_22` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 19, 'width_step': 1}
- `m_s90_25` (train, mixed S90): 100 / 95 / 75 / -; causes {'curve': 15}
- `m_s90_28` (train, mixed S90): 0 / 0 / 10 / -; causes {'curve': 2}
- `m_s90_22_rev` (train, mixed S90): 95 / 100 / 95 / -; causes {'curve': 19}
- `m_s90_25_rev` (train, mixed S90): 95 / 90 / 90 / -; causes {'curve': 8, 'spawn': 10}
- `m_s90_28_rev` (train, mixed S90): 0 / 25 / 40 / -; causes {'curve': 3, 'spawn': 5}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
