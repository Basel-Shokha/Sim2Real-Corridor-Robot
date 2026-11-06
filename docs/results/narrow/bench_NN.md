# NN: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.0 | 0.0 | 12.5 | 21.3 |
| loop | train | 2 | 0.0 | 0.0 | 5.0 | - | 130.1 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 7.5 | - | 14.2 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 35.6 | - | 14.3 |
| openings | train | 36 | 7.2 | 7.6 | 10.1 | - | 14.3 |
| corner 90 | train | 12 | 50.4 | 52.1 | 55.0 | - | 10.6 |
| mixed S90 | train | 6 | 98.3 | 97.5 | 96.7 | - | - |
| **ALL train** | | 80 | **18.2** | **18.6** | **24.5** | **8.3** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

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
- `long_track_rev` (train, other): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 10
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 5
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'gap_edge': 1, 'slant': 4, 'straight_wall': 2}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'gap_edge': 1, 'slant': 5, 'straight_wall': 2}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'gap_edge': 2, 'slant': 4, 'straight_wall': 2}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'gap_edge': 1, 'slant': 4, 'straight_wall': 2}
- `o_gap_r_22_rev` (train, openings): 0 / 0 / 30 / -; causes {'width_step': 6}
- `o_gap_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_22_rev` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_start_r_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_22_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_25_rev` (train, openings): 0 / 10 / 15 / -; causes {'width_step': 3}
- `o_start_l_25_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_25_rev` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 2}
- `o_gap_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_28_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_28_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_22_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_22_rev` (train, corner 90): 0 / 10 / 35 / -; causes {'curve': 7}
- `c90_l_25_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_25_rev` (train, corner 90): 0 / 0 / 0 / -
- `c90_l_28_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_28_rev` (train, corner 90): 0 / 0 / 0 / -
- `m_s90_22` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 19, 'width_step': 1}
- `m_s90_25` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_28` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_22_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_25_rev` (train, mixed S90): 90 / 85 / 80 / -; causes {'curve': 6, 'spawn': 10}
- `m_s90_28_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 18, 'spawn': 2}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
