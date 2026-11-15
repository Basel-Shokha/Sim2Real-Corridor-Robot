# LineFit: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 0.0 | 0.0 | 0.8 | 8.3 | 40.6 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 191.0 |
| tight broken | train | 2 | 42.5 | 35.0 | 37.5 | - | 50.7 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 218.7 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 12.5 | - | 20.6 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 30.6 | - | 20.6 |
| 20 cm errors/gaps | train | 18 | 42.2 | 43.6 | 45.8 | - | 23.3 |
| openings | train | 24 | 96.2 | 94.8 | 92.3 | - | 22.6 |
| corner 90 | train | 8 | 100.0 | 91.2 | 88.1 | - | 20.9 |
| mixed S90 | train | 4 | 100.0 | 100.0 | 100.0 | - | - |
| **ALL train** | | 80 | **54.4** | **53.2** | **57.1** | **8.3** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 10
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 25
- `tight_broken` (train, tight broken): 85 / 70 / 65 / -; causes {'curve': 11, 'gap_edge': 2}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 25 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 2, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 25 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 2, 'width_step': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'gap_edge': 1, 'slant': 1, 'spawn': 1, 'straight_wall': 2, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1, 'width_step': 1}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 10
- `n_straight_short2_rev` (train, straight): 0 / 0 / 5 / 5; causes {'spawn': 1}
- `tight_broken_rev` (train, tight broken): 0 / 0 / 10 / -; causes {'curve': 1, 'straight_wall': 1}
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 2}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'slant': 1, 'spawn': 5, 'straight_wall': 2}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 2}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 2}
- `o_gap_r_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 1, 'width_step': 19}
- `o_gap_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 2, 'width_step': 18}
- `o_gaps_18` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_r_18` (train, openings): 100 / 100 / 95 / -; causes {'spawn': 2, 'width_step': 17}
- `o_start_l_18` (train, openings): 95 / 100 / 95 / -; causes {'spawn': 2, 'width_step': 17}
- `o_end_18` (train, openings): 100 / 100 / 95 / -; causes {'spawn': 2, 'width_step': 17}
- `o_gap_r_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_r_20` (train, openings): 90 / 80 / 90 / -; causes {'width_step': 18}
- `o_start_l_20` (train, openings): 100 / 100 / 80 / -; causes {'width_step': 16}
- `o_end_20` (train, openings): 100 / 100 / 90 / -; causes {'width_step': 18}
- `c90_l_18` (train, corner 90): 100 / 90 / 85 / -; causes {'curve': 17}
- `c90_r_18` (train, corner 90): 100 / 80 / 75 / -; causes {'curve': 14, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 19, 'spawn': 1}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `o_gap_r_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 20}
- `o_start_r_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_l_18_rev` (train, openings): 100 / 100 / 95 / -; causes {'width_step': 19}
- `o_end_18_rev` (train, openings): 90 / 70 / 60 / -; causes {'spawn': 9, 'width_step': 3}
- `o_gap_r_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_20_rev` (train, openings): 100 / 100 / 95 / -; causes {'width_step': 19}
- `o_gaps_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 19, 'width_step': 1}
- `o_start_r_20_rev` (train, openings): 100 / 100 / 95 / -; causes {'width_step': 19}
- `o_start_l_20_rev` (train, openings): 100 / 100 / 85 / -; causes {'width_step': 17}
- `o_end_20_rev` (train, openings): 35 / 25 / 40 / -; causes {'spawn': 5, 'width_step': 3}
- `c90_l_18_rev` (train, corner 90): 100 / 70 / 65 / -; causes {'curve': 13}
- `c90_r_18_rev` (train, corner 90): 100 / 90 / 80 / -; causes {'curve': 16}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_err_A` (train, 20 cm errors/gaps): 0 / 5 / 20 / -; causes {'shift_bump': 1, 'slant': 3}
- `w20_err_B` (train, 20 cm errors/gaps): 0 / 5 / 15 / -; causes {'gap_edge': 2, 'slant': 1}
- `w20_err_C` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'gap_edge': 1}
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'slant': 2}
- `w20_bend_l` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 60 / 75 / 65 / -; causes {'slant': 1, 'spawn': 12}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'slant': 1}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 1, 'spawn': 19}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 20}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
