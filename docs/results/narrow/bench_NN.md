# NN: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.0 | 0.8 | 14.2 | 21.4 |
| loop | train | 2 | 0.0 | 0.0 | 3.3 | - | 130.9 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 14.1 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 35.0 | - | 14.2 |
| openings | train | 24 | 42.1 | 48.1 | 54.9 | - | 14.6 |
| corner 90 | train | 8 | 75.0 | 79.6 | 80.4 | - | 12.1 |
| mixed S90 | train | 4 | 96.7 | 99.2 | 99.2 | - | 20.9 |
| **ALL train** | | 80 | **35.0** | **37.3** | **44.9** | **10.0** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **1.7** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 3 / 27; causes {'spawn': 1}
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 10
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 7 / -; causes {'curve': 2}
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 33 / -; causes {'gap_edge': 4, 'spawn': 2, 'straight_wall': 4}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'gap_edge': 2, 'spawn': 2, 'straight_wall': 5}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'gap_edge': 2, 'spawn': 2, 'straight_wall': 5}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'gap_edge': 2, 'spawn': 2, 'straight_wall': 5}
- `long_track_rev` (train, other): 0 / 0 / 0 / 3
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 7
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 13
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'gap_edge': 1, 'slant': 6, 'spawn': 2, 'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 37 / -; causes {'gap_edge': 1, 'slant': 5, 'spawn': 2, 'straight_wall': 3}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'gap_edge': 1, 'slant': 5, 'spawn': 3, 'straight_wall': 3}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'gap_edge': 2, 'slant': 4, 'spawn': 3, 'straight_wall': 3}
- `o_gap_r_18` (train, openings): 0 / 30 / 63 / -; causes {'width_step': 19}
- `o_gap_l_18` (train, openings): 100 / 100 / 93 / -; causes {'spawn': 1, 'width_step': 27}
- `o_gaps_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 2, 'width_step': 28}
- `o_start_r_18` (train, openings): 100 / 90 / 90 / -; causes {'spawn': 27}
- `o_start_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 28, 'width_step': 2}
- `o_end_18` (train, openings): 100 / 77 / 67 / -; causes {'spawn': 2, 'width_step': 18}
- `o_gap_r_20` (train, openings): 0 / 0 / 7 / -; causes {'width_step': 2}
- `o_gap_l_20` (train, openings): 23 / 30 / 33 / -; causes {'width_step': 10}
- `o_gaps_20` (train, openings): 13 / 43 / 70 / -; causes {'width_step': 21}
- `o_start_r_20` (train, openings): 67 / 70 / 80 / -; causes {'spawn': 24}
- `o_start_l_20` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 20, 'width_step': 10}
- `o_end_20` (train, openings): 0 / 33 / 33 / -; causes {'width_step': 10}
- `c90_l_18` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 25, 'spawn': 2}
- `c90_r_18` (train, corner 90): 0 / 37 / 50 / -; causes {'curve': 14, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 93 / 87 / -; causes {'curve': 26}
- `c90_r_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `m_s90_18` (train, mixed S90): 100 / 97 / 97 / -; causes {'curve': 27, 'spawn': 2}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 30}
- `o_gap_r_18_rev` (train, openings): 100 / 97 / 93 / -; causes {'spawn': 1, 'width_step': 27}
- `o_gap_l_18_rev` (train, openings): 0 / 7 / 30 / -; causes {'width_step': 9}
- `o_gaps_18_rev` (train, openings): 100 / 100 / 97 / -; causes {'width_step': 29}
- `o_start_r_18_rev` (train, openings): 0 / 3 / 27 / -; causes {'spawn': 1, 'straight_wall': 1, 'width_step': 6}
- `o_start_l_18_rev` (train, openings): 0 / 0 / 3 / -; causes {'straight_wall': 1}
- `o_end_18_rev` (train, openings): 67 / 33 / 37 / -; causes {'spawn': 10, 'straight_wall': 1}
- `o_gap_r_20_rev` (train, openings): 23 / 50 / 67 / -; causes {'width_step': 20}
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 10 / 40 / 63 / -; causes {'width_step': 19}
- `o_start_r_20_rev` (train, openings): 7 / 50 / 53 / -; causes {'width_step': 16}
- `o_start_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_20_rev` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 3}
- `c90_l_18_rev` (train, corner 90): 0 / 13 / 40 / -; causes {'curve': 11, 'straight_wall': 1}
- `c90_r_18_rev` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 27}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `c90_r_20_rev` (train, corner 90): 100 / 93 / 87 / -; causes {'curve': 26}
- `m_s90_18_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 18, 'spawn': 12}
- `m_s90_20_rev` (train, mixed S90): 87 / 100 / 100 / -; causes {'spawn': 30}
- `w20_err_A` (train, other): 0 / 10 / 30 / -; causes {'gap_edge': 1, 'shift_bump': 1, 'slant': 6, 'straight_wall': 1}
- `w20_err_B` (train, other): 0 / 3 / 23 / -; causes {'gap_edge': 3, 'shift_bump': 2, 'slant': 2}
- `w20_err_C` (train, other): 0 / 0 / 3 / -; causes {'straight_wall': 1}
- `w20_gaps_A` (train, other): 100 / 100 / 100 / -; causes {'gap_edge': 10, 'slant': 20}
- `w20_gaps_B` (train, other): 0 / 0 / 3 / -; causes {'gap_edge': 1}
- `w20_bumps` (train, other): 0 / 0 / 17 / -; causes {'slant': 5}
- `w20_bend_l` (train, other): 100 / 70 / 73 / -; causes {'curve': 22}
- `w20_bend_r` (train, other): 100 / 100 / 97 / -; causes {'curve': 29}
- `w20_s` (train, other): 100 / 100 / 100 / -; causes {'curve': 30}
- `w20_err_A_rev` (train, other): 0 / 0 / 17 / -; causes {'spawn': 2, 'straight_wall': 3}
- `w20_err_B_rev` (train, other): 0 / 3 / 7 / -; causes {'gap_edge': 2}
- `w20_err_C_rev` (train, other): 0 / 0 / 23 / -; causes {'gap_edge': 1, 'spawn': 6}
- `w20_gaps_A_rev` (train, other): 0 / 10 / 20 / -; causes {'gap_edge': 6}
- `w20_gaps_B_rev` (train, other): 100 / 100 / 100 / -; causes {'spawn': 30}
- `w20_bumps_rev` (train, other): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, other): 100 / 100 / 97 / -; causes {'curve': 29}
- `w20_bend_r_rev` (train, other): 100 / 100 / 93 / -; causes {'curve': 5, 'spawn': 23}
- `w20_s_rev` (train, other): 100 / 100 / 100 / -; causes {'curve': 5, 'spawn': 25}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 3
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
