# NN: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 5.8 | 5.8 | 7.5 | 15.0 | 40.3 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 193.8 |
| tight broken | train | 2 | 22.5 | 20.0 | 25.0 | - | 49.7 |
| tight broken | held-out | 2 | 100.0 | 100.0 | 97.5 | 97.5 | 200.0 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 20.9 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 10.6 | - | 20.8 |
| 20 cm errors/gaps | train | 18 | 34.2 | 33.9 | 41.1 | - | 23.4 |
| openings | train | 24 | 29.8 | 32.3 | 41.2 | - | 21.2 |
| corner 90 | train | 8 | 100.0 | 96.9 | 92.5 | - | 18.7 |
| mixed S90 | train | 4 | 100.0 | 100.0 | 100.0 | - | - |
| **ALL train** | | 80 | **32.6** | **32.9** | **38.6** | **15.0** | |
| **ALL held-out** | | 2 | **100.0** | **100.0** | **97.5** | **97.5** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 20 / 20 / 20 / 20; causes {'spawn': 4}
- `n_straight_short2` (train, straight): 15 / 15 / 20 / 30; causes {'spawn': 4}
- `tight_broken` (train, tight broken): 35 / 30 / 30 / -; causes {'spawn': 6}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'straight_wall': 1, 'width_step': 1}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 20
- `n_straight_short2_rev` (train, straight): 0 / 0 / 5 / 20; causes {'curve': 1}
- `tight_broken_rev` (train, tight broken): 10 / 10 / 20 / -; causes {'curve': 4}
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'straight_wall': 1}
- `o_gap_r_18` (train, openings): 95 / 85 / 85 / -; causes {'width_step': 17}
- `o_gap_l_18` (train, openings): 100 / 95 / 70 / -; causes {'spawn': 1, 'width_step': 13}
- `o_gaps_18` (train, openings): 100 / 100 / 95 / -; causes {'width_step': 19}
- `o_start_r_18` (train, openings): 35 / 55 / 70 / -; causes {'spawn': 12, 'width_step': 2}
- `o_start_l_18` (train, openings): 100 / 75 / 65 / -; causes {'spawn': 13}
- `o_end_18` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 1, 'width_step': 1}
- `o_gap_r_20` (train, openings): 0 / 15 / 45 / -; causes {'width_step': 9}
- `o_gap_l_20` (train, openings): 0 / 5 / 15 / -; causes {'width_step': 3}
- `o_gaps_20` (train, openings): 0 / 5 / 65 / -; causes {'width_step': 13}
- `o_start_r_20` (train, openings): 0 / 25 / 45 / -; causes {'spawn': 9}
- `o_start_l_20` (train, openings): 0 / 0 / 15 / -; causes {'spawn': 3}
- `o_end_20` (train, openings): 0 / 0 / 0 / -
- `c90_l_18` (train, corner 90): 100 / 90 / 80 / -; causes {'curve': 15, 'spawn': 1}
- `c90_r_18` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 18, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `o_gap_r_18_rev` (train, openings): 100 / 90 / 85 / -; causes {'width_step': 17}
- `o_gap_l_18_rev` (train, openings): 80 / 85 / 75 / -; causes {'width_step': 15}
- `o_gaps_18_rev` (train, openings): 100 / 95 / 95 / -; causes {'spawn': 1, 'width_step': 18}
- `o_start_r_18_rev` (train, openings): 0 / 0 / 15 / -; causes {'width_step': 3}
- `o_start_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_18_rev` (train, openings): 0 / 15 / 20 / -; causes {'spawn': 4}
- `o_gap_r_20_rev` (train, openings): 0 / 5 / 20 / -; causes {'width_step': 4}
- `o_gap_l_20_rev` (train, openings): 0 / 10 / 35 / -; causes {'width_step': 7}
- `o_gaps_20_rev` (train, openings): 5 / 15 / 45 / -; causes {'width_step': 9}
- `o_start_r_20_rev` (train, openings): 0 / 0 / 10 / -; causes {'straight_wall': 1, 'width_step': 1}
- `o_start_l_20_rev` (train, openings): 0 / 0 / 10 / -; causes {'straight_wall': 1, 'width_step': 1}
- `o_end_20_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_18_rev` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 18}
- `c90_r_18_rev` (train, corner 90): 100 / 85 / 75 / -; causes {'curve': 15}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 16, 'spawn': 4}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'shift_bump': 2}
- `w20_err_B` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'slant': 1}
- `w20_err_C` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A` (train, 20 cm errors/gaps): 10 / 5 / 15 / -; causes {'gap_edge': 1, 'slant': 1, 'straight_wall': 1}
- `w20_gaps_B` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 2}
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l` (train, 20 cm errors/gaps): 90 / 80 / 85 / -; causes {'curve': 15, 'straight_wall': 1, 'width_step': 1}
- `w20_bend_r` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 25 / -; causes {'shift_bump': 2, 'slant': 1, 'spawn': 1, 'straight_wall': 1}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 15 / -; causes {'gap_edge': 3}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'gap_edge': 1}
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 0 / 15 / 40 / -; causes {'gap_edge': 8}
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 15 / 10 / 20 / -; causes {'spawn': 4}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'shift_bump': 1}
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 18, 'spawn': 2}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `tight_broken1` (held-out, tight broken): 100 / 100 / 100 / 100; causes {'curve': 1, 'slant': 10, 'spawn': 3, 'straight_wall': 6}
- `tight_broken1_rev` (held-out, tight broken): 100 / 100 / 95 / 95; causes {'curve': 6, 'slant': 1, 'spawn': 8, 'straight_wall': 2, 'width_step': 2}
