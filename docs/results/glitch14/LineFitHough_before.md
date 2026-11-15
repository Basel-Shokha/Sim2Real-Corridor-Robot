# LineFitHough: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 0.0 | 0.0 | 3.3 | 10.8 | 40.5 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 190.6 |
| tight broken | train | 2 | 0.0 | 25.0 | 17.5 | - | 50.4 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 214.1 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 12.5 | - | 20.5 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 28.1 | - | 20.6 |
| 20 cm errors/gaps | train | 18 | 43.6 | 43.6 | 45.8 | - | 23.2 |
| openings | train | 24 | 94.8 | 91.7 | 89.6 | - | 21.5 |
| corner 90 | train | 8 | 100.0 | 100.0 | 98.1 | - | 20.4 |
| mixed S90 | train | 4 | 100.0 | 100.0 | 100.0 | - | - |
| **ALL train** | | 80 | **53.2** | **52.9** | **56.8** | **10.8** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 10
- `n_straight_short2` (train, straight): 0 / 0 / 10 / 20; causes {'spawn': 2}
- `tight_broken` (train, tight broken): 0 / 35 / 25 / -; causes {'curve': 3, 'gap_edge': 2}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'gap_edge': 1, 'slant': 1, 'straight_wall': 2}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 25 / -; causes {'gap_edge': 1, 'slant': 1, 'straight_wall': 3}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'gap_edge': 1, 'slant': 1, 'straight_wall': 2}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'gap_edge': 1, 'slant': 1, 'straight_wall': 2}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 10
- `n_straight_short2_rev` (train, straight): 0 / 0 / 10 / 25; causes {'spawn': 2}
- `tight_broken_rev` (train, tight broken): 0 / 15 / 10 / -; causes {'gap_edge': 2}
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 45 / -; causes {'slant': 1, 'spawn': 5, 'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'slant': 1, 'spawn': 2, 'straight_wall': 3}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 30 / -; causes {'slant': 1, 'spawn': 3, 'straight_wall': 2}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 35 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 2}
- `o_gap_r_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 1, 'width_step': 19}
- `o_gap_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 2, 'width_step': 18}
- `o_gaps_18` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_r_18` (train, openings): 100 / 85 / 90 / -; causes {'spawn': 5, 'width_step': 13}
- `o_start_l_18` (train, openings): 85 / 75 / 55 / -; causes {'spawn': 5, 'width_step': 6}
- `o_end_18` (train, openings): 100 / 100 / 95 / -; causes {'spawn': 2, 'width_step': 17}
- `o_gap_r_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_r_20` (train, openings): 100 / 95 / 90 / -; causes {'width_step': 18}
- `o_start_l_20` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_end_20` (train, openings): 100 / 95 / 80 / -; causes {'width_step': 16}
- `c90_l_18` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_18` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 19, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 19, 'spawn': 1}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `o_gap_r_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 20}
- `o_start_r_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_l_18_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_end_18_rev` (train, openings): 90 / 50 / 50 / -; causes {'spawn': 10}
- `o_gap_r_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gap_l_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_gaps_20_rev` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 18, 'width_step': 2}
- `o_start_r_20_rev` (train, openings): 100 / 100 / 95 / -; causes {'width_step': 19}
- `o_start_l_20_rev` (train, openings): 100 / 95 / 85 / -; causes {'width_step': 17}
- `o_end_20_rev` (train, openings): 0 / 5 / 10 / -; causes {'spawn': 2}
- `c90_l_18_rev` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 18}
- `c90_r_18_rev` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 19}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_err_A` (train, 20 cm errors/gaps): 0 / 5 / 25 / -; causes {'shift_bump': 1, 'slant': 4}
- `w20_err_B` (train, 20 cm errors/gaps): 0 / 10 / 15 / -; causes {'gap_edge': 2, 'slant': 1}
- `w20_err_C` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'gap_edge': 1}
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'slant': 1}
- `w20_bend_l` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 85 / 70 / 65 / -; causes {'slant': 2, 'spawn': 10, 'straight_wall': 1}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'slant': 1}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 1, 'spawn': 19}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 1, 'spawn': 19}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
