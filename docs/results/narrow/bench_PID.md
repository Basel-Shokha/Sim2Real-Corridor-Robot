# PID: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.0 | 0.0 | 9.2 | 22.4 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 134.3 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 3.3 | - | 14.4 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 7.5 | - | 14.5 |
| openings | train | 24 | 30.0 | 31.1 | 37.1 | - | 14.8 |
| corner 90 | train | 8 | 99.6 | 89.2 | 77.5 | - | 12.0 |
| mixed S90 | train | 4 | 100.0 | 95.8 | 96.7 | - | 20.5 |
| **ALL train** | | 80 | **32.5** | **31.2** | **34.0** | **6.7** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 20
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 3
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 2, 'width_step': 1}
- `long_track_rev` (train, other): 0 / 0 / 0 / 3
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 3
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 10
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `o_gap_r_18` (train, openings): 0 / 0 / 33 / -; causes {'width_step': 10}
- `o_gap_l_18` (train, openings): 0 / 3 / 17 / -; causes {'spawn': 1, 'width_step': 4}
- `o_gaps_18` (train, openings): 0 / 7 / 40 / -; causes {'spawn': 1, 'width_step': 11}
- `o_start_r_18` (train, openings): 100 / 97 / 90 / -; causes {'spawn': 27}
- `o_start_l_18` (train, openings): 100 / 100 / 90 / -; causes {'spawn': 27}
- `o_end_18` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 3}
- `o_gap_r_20` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_gap_l_20` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_20` (train, openings): 23 / 60 / 73 / -; causes {'spawn': 21, 'width_step': 1}
- `o_start_l_20` (train, openings): 87 / 53 / 53 / -; causes {'spawn': 16}
- `o_end_20` (train, openings): 0 / 0 / 0 / -
- `c90_l_18` (train, corner 90): 100 / 93 / 87 / -; causes {'curve': 25, 'spawn': 1}
- `c90_r_18` (train, corner 90): 100 / 80 / 77 / -; causes {'curve': 22, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 87 / -; causes {'curve': 26}
- `c90_r_20` (train, corner 90): 100 / 87 / 53 / -; causes {'curve': 16}
- `m_s90_18` (train, mixed S90): 100 / 93 / 97 / -; causes {'curve': 29}
- `m_s90_20` (train, mixed S90): 100 / 97 / 100 / -; causes {'curve': 30}
- `o_gap_r_18_rev` (train, openings): 0 / 10 / 43 / -; causes {'width_step': 13}
- `o_gap_l_18_rev` (train, openings): 0 / 0 / 7 / -; causes {'width_step': 2}
- `o_gaps_18_rev` (train, openings): 0 / 7 / 40 / -; causes {'width_step': 12}
- `o_start_r_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 30}
- `o_start_l_18_rev` (train, openings): 100 / 100 / 90 / -; causes {'width_step': 27}
- `o_end_18_rev` (train, openings): 10 / 17 / 27 / -; causes {'spawn': 8}
- `o_gap_r_20_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_20_rev` (train, openings): 100 / 100 / 83 / -; causes {'width_step': 25}
- `o_start_l_20_rev` (train, openings): 100 / 93 / 77 / -; causes {'width_step': 23}
- `o_end_20_rev` (train, openings): 0 / 0 / 3 / -; causes {'spawn': 1}
- `c90_l_18_rev` (train, corner 90): 100 / 80 / 70 / -; causes {'curve': 21}
- `c90_r_18_rev` (train, corner 90): 100 / 97 / 87 / -; causes {'curve': 26}
- `c90_l_20_rev` (train, corner 90): 97 / 90 / 73 / -; causes {'curve': 22}
- `c90_r_20_rev` (train, corner 90): 100 / 87 / 87 / -; causes {'curve': 26}
- `m_s90_18_rev` (train, mixed S90): 100 / 97 / 97 / -; causes {'curve': 27, 'spawn': 2}
- `m_s90_20_rev` (train, mixed S90): 100 / 97 / 93 / -; causes {'spawn': 28}
- `w20_err_A` (train, other): 0 / 0 / 30 / -; causes {'gap_edge': 1, 'shift_bump': 2, 'slant': 5, 'straight_wall': 1}
- `w20_err_B` (train, other): 0 / 3 / 13 / -; causes {'gap_edge': 4}
- `w20_err_C` (train, other): 0 / 0 / 3 / -; causes {'straight_wall': 1}
- `w20_gaps_A` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B` (train, other): 0 / 0 / 3 / -; causes {'gap_edge': 1}
- `w20_bumps` (train, other): 0 / 0 / 3 / -; causes {'slant': 1}
- `w20_bend_l` (train, other): 100 / 97 / 80 / -; causes {'curve': 24}
- `w20_bend_r` (train, other): 100 / 87 / 87 / -; causes {'curve': 26}
- `w20_s` (train, other): 100 / 100 / 100 / -; causes {'curve': 30}
- `w20_err_A_rev` (train, other): 0 / 0 / 27 / -; causes {'shift_bump': 1, 'slant': 1, 'spawn': 5, 'straight_wall': 1}
- `w20_err_B_rev` (train, other): 0 / 0 / 13 / -; causes {'gap_edge': 3, 'slant': 1}
- `w20_err_C_rev` (train, other): 0 / 0 / 3 / -; causes {'spawn': 1}
- `w20_gaps_A_rev` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, other): 100 / 100 / 97 / -; causes {'spawn': 29}
- `w20_bumps_rev` (train, other): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, other): 83 / 73 / 80 / -; causes {'curve': 24}
- `w20_bend_r_rev` (train, other): 100 / 93 / 93 / -; causes {'curve': 8, 'spawn': 20}
- `w20_s_rev` (train, other): 100 / 100 / 100 / -; causes {'curve': 6, 'spawn': 24}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
