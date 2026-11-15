# PID: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 2.5 | 2.5 | 8.3 | 40.0 | 41.4 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 195.1 |
| tight broken | train | 2 | 55.0 | 42.5 | 62.5 | - | 50.7 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 208.5 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 7.5 | - | 20.8 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 15.6 | - | 20.9 |
| 20 cm errors/gaps | train | 18 | 85.6 | 85.3 | 84.7 | - | 23.5 |
| openings | train | 24 | 90.4 | 90.0 | 87.5 | - | 21.2 |
| corner 90 | train | 8 | 50.0 | 63.8 | 76.2 | - | 18.7 |
| mixed S90 | train | 4 | 100.0 | 100.0 | 100.0 | - | - |
| **ALL train** | | 80 | **57.9** | **58.8** | **62.4** | **40.0** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 5 / 10; causes {'spawn': 1}
- `n_straight_short` (train, straight): 10 / 10 / 15 / 35; causes {'spawn': 3}
- `n_straight_short2` (train, straight): 5 / 5 / 20 / 85; causes {'gap_edge': 2, 'spawn': 2}
- `tight_broken` (train, tight broken): 40 / 40 / 75 / -; causes {'gap_edge': 10, 'slant': 3, 'straight_wall': 2}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 5
- `n_straight_short_rev` (train, straight): 0 / 0 / 5 / 40; causes {'spawn': 1}
- `n_straight_short2_rev` (train, straight): 0 / 0 / 5 / 65; causes {'spawn': 1}
- `tight_broken_rev` (train, tight broken): 70 / 45 / 50 / -; causes {'curve': 1, 'gap_edge': 3, 'slant': 4, 'straight_wall': 2}
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 2, 'spawn': 1, 'straight_wall': 1}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 2}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 2, 'straight_wall': 1}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `o_gap_r_18` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 1, 'width_step': 19}
- `o_gaps_18` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_r_18` (train, openings): 100 / 95 / 85 / -; causes {'spawn': 17}
- `o_start_l_18` (train, openings): 100 / 100 / 80 / -; causes {'spawn': 16}
- `o_end_18` (train, openings): 100 / 100 / 95 / -; causes {'spawn': 2, 'width_step': 17}
- `o_gap_r_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_r_20` (train, openings): 70 / 85 / 85 / -; causes {'spawn': 17}
- `o_start_l_20` (train, openings): 100 / 100 / 90 / -; causes {'spawn': 18}
- `o_end_20` (train, openings): 100 / 80 / 80 / -; causes {'width_step': 16}
- `c90_l_18` (train, corner 90): 0 / 30 / 45 / -; causes {'curve': 8, 'spawn': 1}
- `c90_r_18` (train, corner 90): 0 / 40 / 70 / -; causes {'curve': 13, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 19, 'spawn': 1}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `o_gap_r_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 18, 'width_step': 2}
- `o_start_r_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_l_18_rev` (train, openings): 100 / 100 / 95 / -; causes {'width_step': 19}
- `o_end_18_rev` (train, openings): 0 / 5 / 10 / -; causes {'spawn': 2}
- `o_gap_r_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 12, 'width_step': 8}
- `o_start_r_20_rev` (train, openings): 100 / 100 / 95 / -; causes {'width_step': 19}
- `o_start_l_20_rev` (train, openings): 100 / 95 / 85 / -; causes {'width_step': 17}
- `o_end_20_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_18_rev` (train, corner 90): 0 / 25 / 45 / -; causes {'curve': 9}
- `c90_r_18_rev` (train, corner 90): 0 / 15 / 50 / -; causes {'curve': 10}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_err_A` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 9, 'straight_wall': 11}
- `w20_err_B` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 8, 'shift_bump': 1, 'straight_wall': 11}
- `w20_err_C` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 7, 'straight_wall': 13}
- `w20_gaps_A` (train, 20 cm errors/gaps): 100 / 95 / 90 / -; causes {'gap_edge': 3, 'straight_wall': 15}
- `w20_gaps_B` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 9, 'straight_wall': 11}
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'slant': 1}
- `w20_bend_l` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 1, 'spawn': 19}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 5, 'slant': 2, 'spawn': 5, 'straight_wall': 8}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 1, 'spawn': 14, 'straight_wall': 5}
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 13, 'slant': 7}
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 40 / 40 / 35 / -; causes {'spawn': 7}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 100 / 100 / 95 / -; causes {'curve': 19}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 4, 'spawn': 15, 'straight_wall': 1}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 20}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
