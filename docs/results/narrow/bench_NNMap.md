# NNMap: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.0 | 0.0 | 12.5 | 22.6 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 133.4 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 3.3 | - | 14.0 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 15.0 | - | 14.2 |
| openings | train | 24 | 0.0 | 0.0 | 1.5 | - | 14.1 |
| corner 90 | train | 8 | 0.0 | 3.3 | 26.7 | - | 13.9 |
| mixed S90 | train | 4 | 0.8 | 4.2 | 53.3 | - | 22.5 |
| **ALL train** | | 80 | **2.6** | **2.8** | **11.5** | **8.9** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **3.3** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 7
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 13
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'slant': 2, 'spawn': 1, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'slant': 2, 'spawn': 1, 'width_step': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'slant': 3, 'spawn': 1, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 2, 'spawn': 1}
- `long_track_rev` (train, other): 0 / 0 / 0 / 3
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 13
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 17
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'spawn': 2, 'straight_wall': 4}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'slant': 1, 'straight_wall': 4}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'spawn': 1, 'straight_wall': 3}
- `o_gap_r_18` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_18` (train, openings): 0 / 0 / 3 / -; causes {'spawn': 1}
- `o_gaps_18` (train, openings): 0 / 0 / 7 / -; causes {'width_step': 2}
- `o_start_r_18` (train, openings): 0 / 0 / 0 / -
- `o_start_l_18` (train, openings): 0 / 0 / 3 / -; causes {'spawn': 1}
- `o_end_18` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 3}
- `o_gap_r_20` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20` (train, openings): 0 / 0 / 0 / -
- `o_start_l_20` (train, openings): 0 / 0 / 0 / -
- `o_end_20` (train, openings): 0 / 0 / 0 / -
- `c90_l_18` (train, corner 90): 0 / 7 / 33 / -; causes {'curve': 9, 'spawn': 1}
- `c90_r_18` (train, corner 90): 0 / 3 / 50 / -; causes {'curve': 14, 'spawn': 1}
- `c90_l_20` (train, corner 90): 0 / 0 / 23 / -; causes {'curve': 7}
- `c90_r_20` (train, corner 90): 0 / 0 / 20 / -; causes {'curve': 6}
- `m_s90_18` (train, mixed S90): 3 / 17 / 77 / -; causes {'curve': 19, 'gap_edge': 4}
- `m_s90_20` (train, mixed S90): 0 / 0 / 37 / -; causes {'curve': 11}
- `o_gap_r_18_rev` (train, openings): 0 / 0 / 10 / -; causes {'width_step': 3}
- `o_gap_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_18_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_20_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_18_rev` (train, corner 90): 0 / 7 / 30 / -; causes {'curve': 9}
- `c90_r_18_rev` (train, corner 90): 0 / 3 / 27 / -; causes {'curve': 8}
- `c90_l_20_rev` (train, corner 90): 0 / 3 / 20 / -; causes {'curve': 6}
- `c90_r_20_rev` (train, corner 90): 0 / 3 / 10 / -; causes {'curve': 3}
- `m_s90_18_rev` (train, mixed S90): 0 / 0 / 67 / -; causes {'curve': 18, 'spawn': 2}
- `m_s90_20_rev` (train, mixed S90): 0 / 0 / 33 / -; causes {'curve': 10}
- `w20_err_A` (train, other): 0 / 0 / 7 / -; causes {'shift_bump': 1, 'slant': 1}
- `w20_err_B` (train, other): 0 / 0 / 3 / -; causes {'gap_edge': 1}
- `w20_err_C` (train, other): 0 / 0 / 0 / -
- `w20_gaps_A` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B` (train, other): 0 / 0 / 0 / -
- `w20_bumps` (train, other): 0 / 0 / 0 / -
- `w20_bend_l` (train, other): 10 / 30 / 50 / -; causes {'curve': 15}
- `w20_bend_r` (train, other): 0 / 0 / 23 / -; causes {'curve': 7}
- `w20_s` (train, other): 100 / 97 / 87 / -; causes {'curve': 26}
- `w20_err_A_rev` (train, other): 0 / 0 / 23 / -; causes {'gap_edge': 1, 'slant': 2, 'spawn': 3, 'straight_wall': 1}
- `w20_err_B_rev` (train, other): 0 / 0 / 10 / -; causes {'gap_edge': 2, 'slant': 1}
- `w20_err_C_rev` (train, other): 0 / 0 / 0 / -
- `w20_gaps_A_rev` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, other): 0 / 0 / 0 / -
- `w20_bumps_rev` (train, other): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, other): 0 / 0 / 20 / -; causes {'curve': 6}
- `w20_bend_r_rev` (train, other): 0 / 0 / 30 / -; causes {'curve': 8, 'spawn': 1}
- `w20_s_rev` (train, other): 93 / 50 / 57 / -; causes {'curve': 17}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 3
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 3
