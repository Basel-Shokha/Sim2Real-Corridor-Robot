# NN: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.0 | 0.0 | 10.8 | 21.4 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 130.7 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 14.0 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 16.2 | - | 14.1 |
| openings | train | 24 | 38.8 | 41.9 | 44.9 | - | 14.5 |
| corner 90 | train | 8 | 28.8 | 28.8 | 47.9 | - | 11.8 |
| mixed S90 | train | 4 | 49.2 | 81.7 | 90.8 | - | 19.6 |
| **ALL train** | | 80 | **24.5** | **27.0** | **33.6** | **7.8** | |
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
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 1, 'straight_wall': 3}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 1, 'straight_wall': 3}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 1, 'straight_wall': 3}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 1, 'straight_wall': 3}
- `long_track_rev` (train, other): 0 / 0 / 0 / 3
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 7
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 13
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'slant': 1, 'spawn': 2, 'straight_wall': 2}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 2}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 2}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 2}
- `o_gap_r_18` (train, openings): 7 / 50 / 60 / -; causes {'width_step': 18}
- `o_gap_l_18` (train, openings): 100 / 97 / 77 / -; causes {'spawn': 1, 'width_step': 22}
- `o_gaps_18` (train, openings): 100 / 100 / 97 / -; causes {'spawn': 1, 'width_step': 28}
- `o_start_r_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 30}
- `o_start_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 30}
- `o_end_18` (train, openings): 0 / 0 / 7 / -; causes {'spawn': 2}
- `o_gap_r_20` (train, openings): 0 / 0 / 10 / -; causes {'width_step': 3}
- `o_gap_l_20` (train, openings): 0 / 0 / 17 / -; causes {'width_step': 5}
- `o_gaps_20` (train, openings): 0 / 3 / 23 / -; causes {'width_step': 7}
- `o_start_r_20` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 30}
- `o_start_l_20` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 23, 'width_step': 7}
- `o_end_20` (train, openings): 0 / 0 / 0 / -
- `c90_l_18` (train, corner 90): 100 / 63 / 67 / -; causes {'curve': 19, 'spawn': 1}
- `c90_r_18` (train, corner 90): 0 / 20 / 50 / -; causes {'curve': 14, 'spawn': 1}
- `c90_l_20` (train, corner 90): 0 / 17 / 60 / -; causes {'curve': 18}
- `c90_r_20` (train, corner 90): 7 / 17 / 27 / -; causes {'curve': 8}
- `m_s90_18` (train, mixed S90): 0 / 63 / 87 / -; causes {'curve': 25, 'spawn': 1}
- `m_s90_20` (train, mixed S90): 97 / 90 / 87 / -; causes {'curve': 26}
- `o_gap_r_18_rev` (train, openings): 100 / 97 / 87 / -; causes {'width_step': 26}
- `o_gap_l_18_rev` (train, openings): 3 / 23 / 37 / -; causes {'width_step': 11}
- `o_gaps_18_rev` (train, openings): 100 / 93 / 93 / -; causes {'width_step': 28}
- `o_start_r_18_rev` (train, openings): 0 / 0 / 7 / -; causes {'spawn': 1, 'width_step': 1}
- `o_start_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_18_rev` (train, openings): 100 / 87 / 60 / -; causes {'spawn': 18}
- `o_gap_r_20_rev` (train, openings): 0 / 10 / 27 / -; causes {'width_step': 8}
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 10 / 27 / -; causes {'width_step': 8}
- `o_start_r_20_rev` (train, openings): 0 / 17 / 23 / -; causes {'width_step': 7}
- `o_start_l_20_rev` (train, openings): 0 / 3 / 7 / -; causes {'width_step': 2}
- `o_end_20_rev` (train, openings): 20 / 17 / 20 / -; causes {'spawn': 6}
- `c90_l_18_rev` (train, corner 90): 0 / 10 / 37 / -; causes {'curve': 10, 'straight_wall': 1}
- `c90_r_18_rev` (train, corner 90): 100 / 67 / 70 / -; causes {'curve': 21}
- `c90_l_20_rev` (train, corner 90): 23 / 33 / 37 / -; causes {'curve': 11}
- `c90_r_20_rev` (train, corner 90): 0 / 3 / 37 / -; causes {'curve': 11}
- `m_s90_18_rev` (train, mixed S90): 0 / 73 / 90 / -; causes {'curve': 22, 'spawn': 5}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 30}
- `w20_err_A` (train, other): 0 / 0 / 20 / -; causes {'gap_edge': 1, 'shift_bump': 1, 'slant': 4}
- `w20_err_B` (train, other): 0 / 3 / 3 / -; causes {'gap_edge': 1}
- `w20_err_C` (train, other): 0 / 0 / 3 / -; causes {'straight_wall': 1}
- `w20_gaps_A` (train, other): 0 / 0 / 10 / -; causes {'gap_edge': 3}
- `w20_gaps_B` (train, other): 0 / 0 / 3 / -; causes {'gap_edge': 1}
- `w20_bumps` (train, other): 0 / 0 / 3 / -; causes {'slant': 1}
- `w20_bend_l` (train, other): 33 / 53 / 63 / -; causes {'curve': 19}
- `w20_bend_r` (train, other): 3 / 17 / 47 / -; causes {'curve': 13, 'width_step': 1}
- `w20_s` (train, other): 100 / 100 / 100 / -; causes {'curve': 30}
- `w20_err_A_rev` (train, other): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 2}
- `w20_err_B_rev` (train, other): 0 / 0 / 7 / -; causes {'gap_edge': 2}
- `w20_err_C_rev` (train, other): 0 / 0 / 0 / -
- `w20_gaps_A_rev` (train, other): 100 / 100 / 100 / -; causes {'gap_edge': 9, 'straight_wall': 21}
- `w20_gaps_B_rev` (train, other): 83 / 77 / 73 / -; causes {'spawn': 22}
- `w20_bumps_rev` (train, other): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, other): 100 / 67 / 70 / -; causes {'curve': 21}
- `w20_bend_r_rev` (train, other): 87 / 83 / 83 / -; causes {'curve': 5, 'spawn': 20}
- `w20_s_rev` (train, other): 100 / 97 / 100 / -; causes {'curve': 9, 'spawn': 20, 'width_step': 1}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
