# LineFit: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 1.2 | 2.5 | 21.2 | 26.1 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 129.5 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 14.0 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 23.1 | - | 14.2 |
| openings | train | 36 | 9.4 | 10.4 | 10.8 | - | 15.4 |
| corner 90 | train | 12 | 99.2 | 100.0 | 94.2 | - | 13.4 |
| mixed S90 | train | 6 | 97.5 | 89.2 | 90.8 | - | 22.4 |
| **ALL train** | | 80 | **26.4** | **26.6** | **28.9** | **14.2** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 5 / 25; causes {'spawn': 1}
- `n_straight_short2` (train, straight): 0 / 0 / 5 / 30; causes {'spawn': 1}
- `tight_broken` (train, other): 0 / 15 / 15 / -; causes {'curve': 1, 'spawn': 2}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'spawn': 3, 'straight_wall': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'spawn': 3, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 25 / -; causes {'spawn': 3, 'straight_wall': 1, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'gap_edge': 1, 'spawn': 3}
- `o_gap_r_22` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_gap_l_22` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_start_r_22` (train, openings): 95 / 95 / 90 / -; causes {'spawn': 16, 'width_step': 2}
- `o_start_l_22` (train, openings): 90 / 85 / 85 / -; causes {'spawn': 9, 'width_step': 8}
- `o_end_22` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25` (train, openings): 45 / 45 / 35 / -; causes {'spawn': 4, 'width_step': 3}
- `o_start_l_25` (train, openings): 30 / 35 / 30 / -; causes {'spawn': 4, 'width_step': 2}
- `o_end_25` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_28` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28` (train, openings): 25 / 40 / 40 / -; causes {'shift_bump': 1, 'spawn': 6, 'width_step': 1}
- `o_start_l_28` (train, openings): 35 / 45 / 50 / -; causes {'spawn': 5, 'width_step': 5}
- `o_end_28` (train, openings): 0 / 0 / 0 / -
- `c90_l_22` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 18}
- `c90_r_22` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 19}
- `c90_l_25` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_25` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 19}
- `c90_l_28` (train, corner 90): 100 / 100 / 85 / -; causes {'curve': 17}
- `c90_r_28` (train, corner 90): 95 / 100 / 90 / -; causes {'curve': 18}
- `long_track_rev` (train, other): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short2_rev` (train, straight): 0 / 5 / 0 / 30
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'spawn': 1, 'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'spawn': 3, 'straight_wall': 3}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 25 / -; causes {'spawn': 2, 'straight_wall': 3}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 25 / -; causes {'spawn': 3, 'straight_wall': 2}
- `o_gap_r_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_22_rev` (train, openings): 15 / 15 / 20 / -; causes {'spawn': 2, 'width_step': 2}
- `o_gap_r_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_25_rev` (train, openings): 0 / 15 / 30 / -; causes {'spawn': 4, 'width_step': 2}
- `o_gap_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_28_rev` (train, openings): 5 / 0 / 0 / -
- `c90_l_22_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_22_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_l_25_rev` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 19}
- `c90_r_25_rev` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 19}
- `c90_l_28_rev` (train, corner 90): 95 / 100 / 95 / -; causes {'curve': 19}
- `c90_r_28_rev` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 18}
- `m_s90_22` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_25` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_28` (train, mixed S90): 100 / 85 / 90 / -; causes {'curve': 18}
- `m_s90_22_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_25_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 19, 'spawn': 1}
- `m_s90_28_rev` (train, mixed S90): 85 / 50 / 55 / -; causes {'curve': 10, 'spawn': 1}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
