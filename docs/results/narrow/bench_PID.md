# PID: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.0 | 0.0 | 10.8 | 22.7 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 136.2 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 6.7 | - | 14.6 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 11.2 | - | 14.7 |
| openings | train | 24 | 29.3 | 27.9 | 28.6 | - | 15.0 |
| corner 90 | train | 8 | 98.3 | 74.2 | 68.3 | - | 12.1 |
| mixed S90 | train | 4 | 73.3 | 80.8 | 84.2 | - | 21.0 |
| **ALL train** | | 80 | **30.5** | **27.2** | **29.8** | **8.3** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 3
- `n_straight_short` (train, straight): 0 / 0 / 0 / 23
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 10
- `tight_broken` (train, other): 0 / 0 / 3 / -; causes {'curve': 1}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'gap_edge': 1, 'slant': 1, 'spawn': 2}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'slant': 1, 'spawn': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'slant': 1, 'spawn': 2, 'width_step': 1}
- `long_track_rev` (train, other): 0 / 0 / 0 / 3
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 10
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'slant': 1, 'spawn': 3, 'straight_wall': 1}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'gap_edge': 1, 'slant': 1, 'spawn': 2}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 2}
- `o_gap_r_18` (train, openings): 0 / 0 / 7 / -; causes {'width_step': 2}
- `o_gap_l_18` (train, openings): 0 / 0 / 17 / -; causes {'spawn': 1, 'width_step': 4}
- `o_gaps_18` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 1, 'width_step': 2}
- `o_start_r_18` (train, openings): 100 / 90 / 80 / -; causes {'spawn': 24}
- `o_start_l_18` (train, openings): 100 / 93 / 73 / -; causes {'spawn': 22}
- `o_end_18` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 3}
- `o_gap_r_20` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20` (train, openings): 30 / 53 / 60 / -; causes {'spawn': 17, 'width_step': 1}
- `o_start_l_20` (train, openings): 73 / 47 / 43 / -; causes {'spawn': 13}
- `o_end_20` (train, openings): 0 / 0 / 0 / -
- `c90_l_18` (train, corner 90): 100 / 77 / 70 / -; causes {'curve': 20, 'spawn': 1}
- `c90_r_18` (train, corner 90): 100 / 70 / 67 / -; causes {'curve': 19, 'spawn': 1}
- `c90_l_20` (train, corner 90): 97 / 90 / 67 / -; causes {'curve': 19, 'spawn': 1}
- `c90_r_20` (train, corner 90): 97 / 67 / 60 / -; causes {'curve': 18}
- `m_s90_18` (train, mixed S90): 70 / 83 / 93 / -; causes {'curve': 27, 'spawn': 1}
- `m_s90_20` (train, mixed S90): 100 / 93 / 100 / -; causes {'curve': 30}
- `o_gap_r_18_rev` (train, openings): 0 / 0 / 20 / -; causes {'width_step': 6}
- `o_gap_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_18_rev` (train, openings): 0 / 0 / 20 / -; causes {'width_step': 6}
- `o_start_r_18_rev` (train, openings): 100 / 100 / 90 / -; causes {'width_step': 27}
- `o_start_l_18_rev` (train, openings): 100 / 97 / 83 / -; causes {'width_step': 25}
- `o_end_18_rev` (train, openings): 0 / 0 / 7 / -; causes {'spawn': 2}
- `o_gap_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_20_rev` (train, openings): 100 / 100 / 90 / -; causes {'width_step': 27}
- `o_start_l_20_rev` (train, openings): 100 / 90 / 73 / -; causes {'width_step': 22}
- `o_end_20_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_18_rev` (train, corner 90): 100 / 60 / 63 / -; causes {'curve': 18, 'spawn': 1}
- `c90_r_18_rev` (train, corner 90): 100 / 80 / 80 / -; causes {'curve': 24}
- `c90_l_20_rev` (train, corner 90): 93 / 70 / 70 / -; causes {'curve': 21}
- `c90_r_20_rev` (train, corner 90): 100 / 80 / 70 / -; causes {'curve': 21}
- `m_s90_18_rev` (train, mixed S90): 70 / 90 / 90 / -; causes {'curve': 24, 'spawn': 3}
- `m_s90_20_rev` (train, mixed S90): 53 / 57 / 53 / -; causes {'spawn': 16}
- `w20_err_A` (train, other): 0 / 3 / 30 / -; causes {'gap_edge': 1, 'shift_bump': 2, 'slant': 5, 'straight_wall': 1}
- `w20_err_B` (train, other): 0 / 3 / 10 / -; causes {'gap_edge': 2, 'straight_wall': 1}
- `w20_err_C` (train, other): 0 / 0 / 0 / -
- `w20_gaps_A` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B` (train, other): 0 / 0 / 13 / -; causes {'gap_edge': 3, 'straight_wall': 1}
- `w20_bumps` (train, other): 0 / 0 / 3 / -; causes {'slant': 1}
- `w20_bend_l` (train, other): 100 / 83 / 87 / -; causes {'curve': 26}
- `w20_bend_r` (train, other): 100 / 70 / 73 / -; causes {'curve': 21, 'width_step': 1}
- `w20_s` (train, other): 100 / 100 / 97 / -; causes {'curve': 29}
- `w20_err_A_rev` (train, other): 0 / 0 / 27 / -; causes {'shift_bump': 3, 'spawn': 4, 'straight_wall': 1}
- `w20_err_B_rev` (train, other): 0 / 0 / 10 / -; causes {'gap_edge': 2, 'slant': 1}
- `w20_err_C_rev` (train, other): 0 / 0 / 10 / -; causes {'spawn': 3}
- `w20_gaps_A_rev` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, other): 63 / 67 / 67 / -; causes {'spawn': 20}
- `w20_bumps_rev` (train, other): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, other): 90 / 77 / 53 / -; causes {'curve': 16}
- `w20_bend_r_rev` (train, other): 100 / 83 / 90 / -; causes {'curve': 7, 'spawn': 20}
- `w20_s_rev` (train, other): 100 / 100 / 100 / -; causes {'curve': 6, 'spawn': 24}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
