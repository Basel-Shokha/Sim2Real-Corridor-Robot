# LineFit: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 4 | 0.0 | 0.8 | 3.3 | 22.5 | 26.2 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 130.1 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 13.9 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 20.8 | - | 14.1 |
| openings | train | 24 | 50.0 | 51.4 | 52.6 | - | 15.5 |
| corner 90 | train | 8 | 95.0 | 79.6 | 82.1 | - | 11.8 |
| mixed S90 | train | 4 | 69.2 | 89.2 | 97.5 | - | 20.5 |
| **ALL train** | | 80 | **36.8** | **37.2** | **42.5** | **16.1** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 3 / 23; causes {'spawn': 1}
- `n_straight_short2` (train, straight): 0 / 0 / 7 / 33; causes {'spawn': 2}
- `tight_broken` (train, other): 10 / 3 / 17 / -; causes {'curve': 2, 'gap_edge': 1, 'spawn': 2}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 23 / -; causes {'gap_edge': 1, 'slant': 2, 'spawn': 2, 'straight_wall': 1, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'spawn': 2, 'straight_wall': 2, 'width_step': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 1, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'spawn': 2, 'straight_wall': 2, 'width_step': 1}
- `long_track_rev` (train, other): 0 / 0 / 0 / 7
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 7
- `n_straight_short2_rev` (train, straight): 0 / 3 / 3 / 27; causes {'spawn': 1}
- `tight_broken_rev` (train, other): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 7 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 23 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 2}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 23 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 3}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 23 / -; causes {'slant': 2, 'spawn': 2, 'straight_wall': 3}
- `o_gap_r_18` (train, openings): 100 / 90 / 87 / -; causes {'spawn': 1, 'width_step': 25}
- `o_gap_l_18` (train, openings): 100 / 100 / 73 / -; causes {'spawn': 1, 'width_step': 21}
- `o_gaps_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 1, 'width_step': 29}
- `o_start_r_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 30}
- `o_start_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 30}
- `o_end_18` (train, openings): 0 / 0 / 13 / -; causes {'spawn': 2, 'width_step': 2}
- `o_gap_r_20` (train, openings): 0 / 10 / 30 / -; causes {'width_step': 9}
- `o_gap_l_20` (train, openings): 0 / 10 / 30 / -; causes {'width_step': 9}
- `o_gaps_20` (train, openings): 0 / 27 / 47 / -; causes {'width_step': 14}
- `o_start_r_20` (train, openings): 100 / 97 / 90 / -; causes {'spawn': 6, 'width_step': 21}
- `o_start_l_20` (train, openings): 100 / 93 / 87 / -; causes {'spawn': 7, 'width_step': 19}
- `o_end_20` (train, openings): 0 / 0 / 0 / -
- `c90_l_18` (train, corner 90): 90 / 77 / 77 / -; causes {'curve': 22, 'spawn': 1}
- `c90_r_18` (train, corner 90): 90 / 63 / 70 / -; causes {'curve': 20, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 93 / 93 / -; causes {'curve': 28}
- `c90_r_20` (train, corner 90): 97 / 97 / 93 / -; causes {'curve': 28}
- `m_s90_18` (train, mixed S90): 37 / 73 / 93 / -; causes {'curve': 28}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 30}
- `o_gap_r_18_rev` (train, openings): 100 / 93 / 87 / -; causes {'width_step': 26}
- `o_gap_l_18_rev` (train, openings): 100 / 70 / 63 / -; causes {'width_step': 19}
- `o_gaps_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 30}
- `o_start_r_18_rev` (train, openings): 0 / 0 / 7 / -; causes {'straight_wall': 1, 'width_step': 1}
- `o_start_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_18_rev` (train, openings): 100 / 100 / 90 / -; causes {'spawn': 24, 'width_step': 3}
- `o_gap_r_20_rev` (train, openings): 0 / 27 / 33 / -; causes {'width_step': 10}
- `o_gap_l_20_rev` (train, openings): 0 / 7 / 10 / -; causes {'width_step': 3}
- `o_gaps_20_rev` (train, openings): 0 / 33 / 57 / -; causes {'width_step': 17}
- `o_start_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_20_rev` (train, openings): 100 / 77 / 60 / -; causes {'spawn': 13, 'width_step': 5}
- `c90_l_18_rev` (train, corner 90): 90 / 60 / 60 / -; causes {'curve': 18}
- `c90_r_18_rev` (train, corner 90): 93 / 67 / 73 / -; causes {'curve': 22}
- `c90_l_20_rev` (train, corner 90): 100 / 93 / 93 / -; causes {'curve': 28}
- `c90_r_20_rev` (train, corner 90): 100 / 87 / 97 / -; causes {'curve': 29}
- `m_s90_18_rev` (train, mixed S90): 40 / 83 / 97 / -; causes {'curve': 23, 'spawn': 6}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 30}
- `w20_err_A` (train, other): 0 / 3 / 30 / -; causes {'gap_edge': 1, 'shift_bump': 1, 'slant': 6, 'straight_wall': 1}
- `w20_err_B` (train, other): 0 / 3 / 13 / -; causes {'gap_edge': 2, 'slant': 2}
- `w20_err_C` (train, other): 0 / 3 / 17 / -; causes {'gap_edge': 2, 'slant': 2, 'straight_wall': 1}
- `w20_gaps_A` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B` (train, other): 0 / 0 / 13 / -; causes {'gap_edge': 3, 'straight_wall': 1}
- `w20_bumps` (train, other): 0 / 0 / 7 / -; causes {'slant': 2}
- `w20_bend_l` (train, other): 100 / 97 / 90 / -; causes {'curve': 27}
- `w20_bend_r` (train, other): 93 / 100 / 100 / -; causes {'curve': 30}
- `w20_s` (train, other): 100 / 100 / 100 / -; causes {'curve': 30}
- `w20_err_A_rev` (train, other): 3 / 20 / 37 / -; causes {'spawn': 10, 'straight_wall': 1}
- `w20_err_B_rev` (train, other): 0 / 10 / 17 / -; causes {'gap_edge': 5}
- `w20_err_C_rev` (train, other): 0 / 7 / 30 / -; causes {'gap_edge': 3, 'spawn': 5, 'straight_wall': 1}
- `w20_gaps_A_rev` (train, other): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, other): 100 / 100 / 100 / -; causes {'spawn': 30}
- `w20_bumps_rev` (train, other): 0 / 0 / 3 / -; causes {'spawn': 1}
- `w20_bend_l_rev` (train, other): 100 / 100 / 100 / -; causes {'curve': 30}
- `w20_bend_r_rev` (train, other): 100 / 100 / 93 / -; causes {'curve': 4, 'spawn': 24}
- `w20_s_rev` (train, other): 100 / 100 / 100 / -; causes {'curve': 12, 'spawn': 18}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, other): 0 / 0 / 0 / 0
