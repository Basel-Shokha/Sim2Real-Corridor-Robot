# LineFit: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.8 | 2.5 | 6.7 | 20.8 | 27.7 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 131.5 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 14.0 |
| tiles 19 cm | train | 8 | 0.0 | 0.8 | 25.0 | - | 14.5 |
| openings | train | 24 | 23.1 | 22.9 | 23.8 | - | 15.3 |
| corner 90 | train | 8 | 100.0 | 100.0 | 99.6 | - | 17.8 |
| mixed S90 | train | 4 | 100.0 | 100.0 | 100.0 | - | - |
| **ALL train** | | 80 | **31.7** | **32.0** | **36.4** | **14.4** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 3 / 3 / 7 / 23; causes {'spawn': 2}
- `n_straight_short2` (train, straight): 0 / 3 / 13 / 30; causes {'spawn': 4}
- `tight_broken` (train, other): 10 / 17 / 40 / -; causes {'curve': 4, 'gap_edge': 1, 'spawn': 4, 'straight_wall': 3}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'spawn': 5, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'spawn': 4, 'straight_wall': 1, 'width_step': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'spawn': 4, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'spawn': 4, 'width_step': 1}
- `long_track_rev` (train, other): 0 / 0 / 0 / 3
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 3
- `n_straight_short2_rev` (train, straight): 0 / 3 / 7 / 27; causes {'spawn': 2}
- `tight_broken_rev` (train, other): 0 / 3 / 3 / -; causes {'curve': 1}
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 3 / 37 / -; causes {'slant': 1, 'spawn': 8, 'straight_wall': 2}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 33 / -; causes {'slant': 1, 'spawn': 7, 'straight_wall': 2}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 3 / 30 / -; causes {'slant': 1, 'spawn': 7, 'straight_wall': 1}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 27 / -; causes {'slant': 1, 'spawn': 5, 'straight_wall': 2}
- `o_gap_r_18` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_18` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 1, 'width_step': 2}
- `o_gaps_18` (train, openings): 0 / 0 / 17 / -; causes {'width_step': 5}
- `o_start_r_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 29, 'width_step': 1}
- `o_start_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 30}
- `o_end_18` (train, openings): 0 / 7 / 13 / -; causes {'spawn': 2, 'width_step': 2}
- `o_gap_r_20` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_20` (train, openings): 97 / 90 / 83 / -; causes {'spawn': 12, 'width_step': 13}
- `o_start_l_20` (train, openings): 90 / 90 / 70 / -; causes {'spawn': 12, 'width_step': 9}
- `o_end_20` (train, openings): 7 / 0 / 17 / -; causes {'width_step': 5}
- `c90_l_18` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 29, 'spawn': 1}
- `c90_r_18` (train, corner 90): 100 / 100 / 97 / -; causes {'curve': 28, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `c90_r_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 29, 'spawn': 1}
- `m_s90_18` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 30}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 30}
- `o_gap_r_18_rev` (train, openings): 0 / 3 / 17 / -; causes {'width_step': 5}
- `o_gap_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_18_rev` (train, openings): 0 / 3 / 20 / -; causes {'width_step': 6}
- `o_start_r_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_18_rev` (train, openings): 100 / 100 / 77 / -; causes {'spawn': 21, 'width_step': 2}
- `o_gap_r_20_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 0 / 3 / -; causes {'width_step': 1}
- `o_start_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_20_rev` (train, openings): 60 / 57 / 37 / -; causes {'spawn': 4, 'width_step': 7}
- `c90_l_18_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `c90_r_18_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `c90_r_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 30}
- `m_s90_18_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 27, 'spawn': 3}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 30}
- `w20_err_A` (train, other): 0 / 0 / 17 / -; causes {'shift_bump': 2, 'slant': 3}
- `w20_err_B` (train, other): 0 / 3 / 7 / -; causes {'gap_edge': 2}
- `w20_err_C` (train, other): 0 / 0 / 3 / -; causes {'straight_wall': 1}
- `w20_gaps_A` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B` (train, other): 0 / 0 / 3 / -; causes {'gap_edge': 1}
- `w20_bumps` (train, other): 0 / 0 / 3 / -; causes {'slant': 1}
- `w20_bend_l` (train, other): 100 / 100 / 100 / -; causes {'curve': 30}
- `w20_bend_r` (train, other): 100 / 100 / 100 / -; causes {'curve': 30}
- `w20_s` (train, other): 100 / 100 / 100 / -; causes {'curve': 30}
- `w20_err_A_rev` (train, other): 67 / 63 / 73 / -; causes {'spawn': 22}
- `w20_err_B_rev` (train, other): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'shift_bump': 2}
- `w20_err_C_rev` (train, other): 0 / 3 / 20 / -; causes {'spawn': 6}
- `w20_gaps_A_rev` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, other): 100 / 100 / 100 / -; causes {'spawn': 30}
- `w20_bumps_rev` (train, other): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, other): 100 / 100 / 100 / -; causes {'curve': 29, 'gap_edge': 1}
- `w20_bend_r_rev` (train, other): 100 / 100 / 100 / -; causes {'curve': 7, 'spawn': 22, 'straight_wall': 1}
- `w20_s_rev` (train, other): 100 / 100 / 100 / -; causes {'curve': 7, 'spawn': 23}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
