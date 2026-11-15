# NN: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 0.0 | 0.0 | 1.7 | 32.5 | 41.0 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 197.1 |
| tight broken | train | 2 | 2.5 | 12.5 | 32.5 | - | 50.3 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 202.1 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 21.8 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 13.8 | - | 21.6 |
| 20 cm errors/gaps | train | 18 | 86.4 | 86.9 | 87.2 | - | 24.1 |
| openings | train | 24 | 96.7 | 95.2 | 93.3 | - | 21.1 |
| corner 90 | train | 8 | 51.2 | 68.8 | 75.0 | - | 18.4 |
| mixed S90 | train | 4 | 100.0 | 100.0 | 100.0 | - | - |
| **ALL train** | | 80 | **58.6** | **60.3** | **62.9** | **32.5** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 35
- `n_straight_short2` (train, straight): 0 / 0 / 5 / 70; causes {'spawn': 1}
- `tight_broken` (train, tight broken): 0 / 5 / 30 / -; causes {'gap_edge': 6}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 30
- `n_straight_short2_rev` (train, straight): 0 / 0 / 5 / 60; causes {'curve': 1}
- `tight_broken_rev` (train, tight broken): 5 / 20 / 35 / -; causes {'curve': 3, 'gap_edge': 3, 'slant': 1}
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'spawn': 1, 'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'straight_wall': 3}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'straight_wall': 3}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'spawn': 1, 'straight_wall': 3}
- `o_gap_r_18` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 1, 'width_step': 19}
- `o_gaps_18` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_r_18` (train, openings): 100 / 100 / 95 / -; causes {'spawn': 19}
- `o_start_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 20}
- `o_end_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 1, 'width_step': 19}
- `o_gap_r_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_r_20` (train, openings): 100 / 100 / 95 / -; causes {'spawn': 19}
- `o_start_l_20` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 13, 'width_step': 7}
- `o_end_20` (train, openings): 100 / 95 / 90 / -; causes {'width_step': 18}
- `c90_l_18` (train, corner 90): 0 / 20 / 40 / -; causes {'curve': 7, 'spawn': 1}
- `c90_r_18` (train, corner 90): 5 / 55 / 65 / -; causes {'curve': 12, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 19}
- `m_s90_18` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `o_gap_r_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 16, 'width_step': 4}
- `o_start_r_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_l_18_rev` (train, openings): 100 / 100 / 95 / -; causes {'width_step': 19}
- `o_end_18_rev` (train, openings): 100 / 95 / 65 / -; causes {'spawn': 13}
- `o_gap_r_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 8, 'width_step': 12}
- `o_start_r_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_l_20_rev` (train, openings): 100 / 80 / 75 / -; causes {'width_step': 15}
- `o_end_20_rev` (train, openings): 20 / 15 / 25 / -; causes {'spawn': 5}
- `c90_l_18_rev` (train, corner 90): 5 / 50 / 55 / -; causes {'curve': 11}
- `c90_r_18_rev` (train, corner 90): 0 / 25 / 45 / -; causes {'curve': 9}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 14, 'width_step': 6}
- `w20_err_A` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 3, 'straight_wall': 17}
- `w20_err_B` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 4, 'slant': 3, 'straight_wall': 13}
- `w20_err_C` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 4, 'straight_wall': 16}
- `w20_gaps_A` (train, 20 cm errors/gaps): 100 / 100 / 95 / -; causes {'gap_edge': 5, 'straight_wall': 14}
- `w20_gaps_B` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 5, 'shift_bump': 1, 'straight_wall': 14}
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 2, 'spawn': 17, 'straight_wall': 1}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 8, 'slant': 1, 'spawn': 3, 'straight_wall': 8}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 4, 'spawn': 13, 'straight_wall': 3}
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 19, 'slant': 1}
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 55 / 65 / 70 / -; causes {'spawn': 14}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'slant': 1}
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 20}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
