# LineFit: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 0.0 | 0.8 | 2.5 | 12.5 | 28.0 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 130.5 |
| tight broken | train | 2 | 5.0 | 5.0 | 20.0 | - | 34.9 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 159.8 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 7.5 | - | 14.3 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 24.4 | - | 14.3 |
| 20 cm errors/gaps | train | 18 | 39.2 | 40.3 | 44.2 | - | 16.1 |
| openings | train | 24 | 19.4 | 18.5 | 21.0 | - | 15.5 |
| corner 90 | train | 8 | 100.0 | 100.0 | 93.8 | - | 16.6 |
| mixed S90 | train | 4 | 100.0 | 100.0 | 100.0 | - | - |
| **ALL train** | | 80 | **29.8** | **29.8** | **34.5** | **12.5** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 20
- `n_straight_short2` (train, straight): 0 / 5 / 5 / 25; causes {'spawn': 1}
- `tight_broken` (train, tight broken): 10 / 10 / 30 / -; causes {'gap_edge': 2, 'spawn': 4}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'spawn': 3}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'spawn': 3}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 5 / 5; causes {'spawn': 1}
- `n_straight_short2_rev` (train, straight): 0 / 0 / 5 / 25; causes {'spawn': 1}
- `tight_broken_rev` (train, tight broken): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'straight_wall': 1}
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 2}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'slant': 1, 'spawn': 5, 'straight_wall': 2}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 2}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 2}
- `o_gap_r_18` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_gap_l_18` (train, openings): 0 / 0 / 15 / -; causes {'spawn': 1, 'width_step': 2}
- `o_gaps_18` (train, openings): 0 / 0 / 10 / -; causes {'width_step': 2}
- `o_start_r_18` (train, openings): 85 / 80 / 80 / -; causes {'spawn': 1, 'width_step': 15}
- `o_start_l_18` (train, openings): 90 / 80 / 70 / -; causes {'spawn': 1, 'width_step': 13}
- `o_end_18` (train, openings): 10 / 5 / 5 / -; causes {'spawn': 1}
- `o_gap_r_20` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20` (train, openings): 90 / 85 / 90 / -; causes {'width_step': 18}
- `o_start_l_20` (train, openings): 90 / 90 / 70 / -; causes {'width_step': 14}
- `o_end_20` (train, openings): 0 / 5 / 5 / -; causes {'width_step': 1}
- `c90_l_18` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 18}
- `c90_r_18` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 17, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `o_gap_r_18_rev` (train, openings): 0 / 5 / 25 / -; causes {'width_step': 5}
- `o_gap_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_18_rev` (train, openings): 0 / 0 / 15 / -; causes {'width_step': 3}
- `o_start_r_18_rev` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_start_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_18_rev` (train, openings): 75 / 80 / 80 / -; causes {'spawn': 9, 'width_step': 7}
- `o_gap_r_20_rev` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_20_rev` (train, openings): 25 / 15 / 25 / -; causes {'spawn': 2, 'width_step': 3}
- `c90_l_18_rev` (train, corner 90): 100 / 100 / 80 / -; causes {'curve': 16}
- `c90_r_18_rev` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 18}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 17, 'spawn': 3}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_err_A` (train, 20 cm errors/gaps): 0 / 0 / 20 / -; causes {'shift_bump': 1, 'slant': 3}
- `w20_err_B` (train, 20 cm errors/gaps): 0 / 5 / 5 / -; causes {'gap_edge': 1}
- `w20_err_C` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'slant': 1}
- `w20_bend_l` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 5 / 20 / 45 / -; causes {'shift_bump': 1, 'slant': 1, 'spawn': 7}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'shift_bump': 1}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'spawn': 2}
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 3, 'spawn': 17}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 9, 'spawn': 11}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
