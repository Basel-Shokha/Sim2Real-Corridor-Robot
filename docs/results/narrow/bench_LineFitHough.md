# LineFitHough: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 3.3 | 1.7 | 5.0 | 15.0 | 28.6 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 129.4 |
| tight broken | train | 2 | 0.0 | 27.5 | 22.5 | - | 36.8 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | - |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 14.0 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 29.4 | - | 14.3 |
| 20 cm errors/gaps | train | 18 | 40.6 | 41.1 | 42.5 | - | 15.8 |
| openings | train | 24 | 20.0 | 17.1 | 20.6 | - | 15.0 |
| corner 90 | train | 8 | 91.9 | 86.9 | 89.4 | - | 12.6 |
| mixed S90 | train | 4 | 57.5 | 95.0 | 100.0 | - | - |
| **ALL train** | | 80 | **27.4** | **28.6** | **34.1** | **15.0** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 5 / 0 / 10 / 20; causes {'spawn': 2}
- `n_straight_short2` (train, straight): 10 / 5 / 10 / 40; causes {'spawn': 2}
- `tight_broken` (train, tight broken): 0 / 40 / 30 / -; causes {'curve': 3, 'gap_edge': 3}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 1, 'spawn': 1, 'straight_wall': 1, 'width_step': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'slant': 2, 'spawn': 1, 'straight_wall': 1}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 5 / 5 / 10; causes {'spawn': 1}
- `n_straight_short2_rev` (train, straight): 5 / 0 / 5 / 20; causes {'spawn': 1}
- `tight_broken_rev` (train, tight broken): 0 / 15 / 15 / -; causes {'gap_edge': 3}
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 45 / -; causes {'slant': 1, 'spawn': 5, 'straight_wall': 3}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 3}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 40 / -; causes {'slant': 1, 'spawn': 4, 'straight_wall': 3}
- `o_gap_r_18` (train, openings): 0 / 0 / 15 / -; causes {'width_step': 3}
- `o_gap_l_18` (train, openings): 0 / 0 / 15 / -; causes {'spawn': 1, 'width_step': 2}
- `o_gaps_18` (train, openings): 0 / 5 / 15 / -; causes {'width_step': 3}
- `o_start_r_18` (train, openings): 90 / 85 / 80 / -; causes {'shift_bump': 2, 'spawn': 9, 'width_step': 5}
- `o_start_l_18` (train, openings): 85 / 65 / 65 / -; causes {'spawn': 9, 'width_step': 4}
- `o_end_18` (train, openings): 0 / 5 / 10 / -; causes {'spawn': 1, 'width_step': 1}
- `o_gap_r_20` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_start_r_20` (train, openings): 95 / 95 / 80 / -; causes {'width_step': 16}
- `o_start_l_20` (train, openings): 95 / 95 / 75 / -; causes {'spawn': 1, 'width_step': 14}
- `o_end_20` (train, openings): 5 / 5 / 5 / -; causes {'width_step': 1}
- `c90_l_18` (train, corner 90): 90 / 80 / 80 / -; causes {'curve': 15, 'spawn': 1}
- `c90_r_18` (train, corner 90): 80 / 85 / 90 / -; causes {'curve': 17, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 19}
- `m_s90_18` (train, mixed S90): 30 / 95 / 100 / -; causes {'curve': 20}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `o_gap_r_18_rev` (train, openings): 0 / 5 / 30 / -; causes {'width_step': 6}
- `o_gap_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_18_rev` (train, openings): 0 / 0 / 20 / -; causes {'width_step': 4}
- `o_start_r_18_rev` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_start_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_18_rev` (train, openings): 90 / 40 / 45 / -; causes {'spawn': 8, 'width_step': 1}
- `o_gap_r_20_rev` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_20_rev` (train, openings): 20 / 10 / 25 / -; causes {'spawn': 3, 'width_step': 2}
- `c90_l_18_rev` (train, corner 90): 75 / 65 / 75 / -; causes {'curve': 15}
- `c90_r_18_rev` (train, corner 90): 90 / 65 / 80 / -; causes {'curve': 16}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 19}
- `c90_r_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18_rev` (train, mixed S90): 0 / 85 / 100 / -; causes {'curve': 18, 'spawn': 2}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_err_A` (train, 20 cm errors/gaps): 0 / 5 / 15 / -; causes {'shift_bump': 1, 'slant': 2}
- `w20_err_B` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 2}
- `w20_err_C` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B` (train, 20 cm errors/gaps): 0 / 5 / 0 / -
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'slant': 1}
- `w20_bend_l` (train, 20 cm errors/gaps): 100 / 100 / 95 / -; causes {'curve': 19}
- `w20_bend_r` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 30 / 30 / 35 / -; causes {'gap_edge': 2, 'shift_bump': 1, 'spawn': 3, 'straight_wall': 1}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'shift_bump': 1, 'straight_wall': 1}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'gap_edge': 1}
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 100 / 100 / 95 / -; causes {'curve': 19}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 100 / 100 / 95 / -; causes {'curve': 2, 'spawn': 17}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 8, 'spawn': 12}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
