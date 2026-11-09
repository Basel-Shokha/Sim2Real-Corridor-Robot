# PID: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 0.0 | 0.0 | 0.0 | 7.5 | 29.1 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 135.6 |
| tight broken | train | 2 | 0.0 | 0.0 | 2.5 | - | 35.6 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 145.6 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 10.0 | - | 14.7 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 12.5 | - | 14.8 |
| 20 cm errors/gaps | train | 18 | 36.4 | 33.3 | 36.1 | - | 15.8 |
| openings | train | 24 | 29.2 | 28.1 | 28.8 | - | 15.0 |
| corner 90 | train | 8 | 97.5 | 68.1 | 60.0 | - | 12.0 |
| mixed S90 | train | 4 | 80.0 | 83.8 | 86.2 | - | 19.9 |
| **ALL train** | | 80 | **30.7** | **26.9** | **29.4** | **7.5** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 5
- `n_straight_short` (train, straight): 0 / 0 / 0 / 25
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 10
- `tight_broken` (train, tight broken): 0 / 0 / 5 / -; causes {'curve': 1}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'spawn': 2}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 1, 'spawn': 2, 'width_step': 1}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 5
- `tight_broken_rev` (train, tight broken): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 5 / -; causes {'slant': 1}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 1, 'spawn': 2, 'straight_wall': 1}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1}
- `o_gap_r_18` (train, openings): 0 / 0 / 10 / -; causes {'width_step': 2}
- `o_gap_l_18` (train, openings): 0 / 0 / 25 / -; causes {'spawn': 1, 'width_step': 4}
- `o_gaps_18` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_start_r_18` (train, openings): 100 / 90 / 75 / -; causes {'spawn': 15}
- `o_start_l_18` (train, openings): 100 / 95 / 80 / -; causes {'spawn': 16}
- `o_end_18` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 2}
- `o_gap_r_20` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20` (train, openings): 25 / 50 / 55 / -; causes {'spawn': 10, 'width_step': 1}
- `o_start_l_20` (train, openings): 75 / 55 / 50 / -; causes {'spawn': 10}
- `o_end_20` (train, openings): 0 / 0 / 0 / -
- `c90_l_18` (train, corner 90): 100 / 70 / 60 / -; causes {'curve': 11, 'spawn': 1}
- `c90_r_18` (train, corner 90): 100 / 65 / 60 / -; causes {'curve': 11, 'spawn': 1}
- `c90_l_20` (train, corner 90): 95 / 90 / 50 / -; causes {'curve': 9, 'spawn': 1}
- `c90_r_20` (train, corner 90): 95 / 60 / 60 / -; causes {'curve': 12}
- `m_s90_18` (train, mixed S90): 80 / 85 / 95 / -; causes {'curve': 18, 'spawn': 1}
- `m_s90_20` (train, mixed S90): 100 / 90 / 100 / -; causes {'curve': 20}
- `o_gap_r_18_rev` (train, openings): 0 / 0 / 30 / -; causes {'width_step': 6}
- `o_gap_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_18_rev` (train, openings): 0 / 0 / 15 / -; causes {'width_step': 3}
- `o_start_r_18_rev` (train, openings): 100 / 100 / 85 / -; causes {'width_step': 17}
- `o_start_l_18_rev` (train, openings): 100 / 95 / 80 / -; causes {'width_step': 16}
- `o_end_18_rev` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 2}
- `o_gap_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20_rev` (train, openings): 100 / 100 / 85 / -; causes {'width_step': 17}
- `o_start_l_20_rev` (train, openings): 100 / 90 / 75 / -; causes {'width_step': 15}
- `o_end_20_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_18_rev` (train, corner 90): 100 / 50 / 55 / -; causes {'curve': 10, 'spawn': 1}
- `c90_r_18_rev` (train, corner 90): 100 / 70 / 70 / -; causes {'curve': 14}
- `c90_l_20_rev` (train, corner 90): 90 / 65 / 60 / -; causes {'curve': 12}
- `c90_r_20_rev` (train, corner 90): 100 / 75 / 65 / -; causes {'curve': 13}
- `m_s90_18_rev` (train, mixed S90): 80 / 100 / 95 / -; causes {'curve': 16, 'spawn': 3}
- `m_s90_20_rev` (train, mixed S90): 60 / 60 / 55 / -; causes {'spawn': 11}
- `w20_err_A` (train, 20 cm errors/gaps): 0 / 5 / 25 / -; causes {'shift_bump': 1, 'slant': 3, 'straight_wall': 1}
- `w20_err_B` (train, 20 cm errors/gaps): 0 / 5 / 5 / -; causes {'gap_edge': 1}
- `w20_err_C` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'straight_wall': 1}
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l` (train, 20 cm errors/gaps): 100 / 90 / 85 / -; causes {'curve': 17}
- `w20_bend_r` (train, 20 cm errors/gaps): 100 / 65 / 70 / -; causes {'curve': 13, 'width_step': 1}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 20 / -; causes {'shift_bump': 2, 'spawn': 1, 'straight_wall': 1}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 2}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'spawn': 2}
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 65 / 70 / 65 / -; causes {'spawn': 13}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 90 / 80 / 55 / -; causes {'curve': 11}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 100 / 85 / 95 / -; causes {'curve': 2, 'spawn': 17}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 5, 'spawn': 15}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
