# LineFitHough: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 0.8 | 0.0 | 1.7 | 6.7 | 40.7 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 190.7 |
| tight broken | train | 2 | 0.0 | 2.5 | 5.0 | - | 51.3 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 223.9 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 12.5 | - | 20.6 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 11.9 | - | 20.6 |
| 20 cm errors/gaps | train | 18 | 44.2 | 43.6 | 43.6 | - | 23.3 |
| openings | train | 24 | 28.5 | 20.8 | 37.7 | - | 26.4 |
| corner 90 | train | 8 | 100.0 | 100.0 | 98.1 | - | 20.0 |
| mixed S90 | train | 4 | 100.0 | 100.0 | 100.0 | - | - |
| **ALL train** | | 80 | **33.6** | **31.1** | **38.6** | **6.7** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 25
- `n_straight_short2` (train, straight): 0 / 0 / 5 / 5; causes {'spawn': 1}
- `tight_broken` (train, tight broken): 0 / 5 / 10 / -; causes {'curve': 2}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 2}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 5 / -; causes {'straight_wall': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'straight_wall': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 5 / 0 / 0 / 5
- `n_straight_short2_rev` (train, straight): 0 / 0 / 5 / 5; causes {'spawn': 1}
- `tight_broken_rev` (train, tight broken): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 15 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'straight_wall': 2}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'straight_wall': 2}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'straight_wall': 2}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'straight_wall': 2}
- `o_gap_r_18` (train, openings): 60 / 5 / 30 / -; causes {'spawn': 1, 'width_step': 5}
- `o_gap_l_18` (train, openings): 65 / 50 / 55 / -; causes {'spawn': 2, 'width_step': 9}
- `o_gaps_18` (train, openings): 80 / 75 / 95 / -; causes {'width_step': 19}
- `o_start_r_18` (train, openings): 10 / 35 / 45 / -; causes {'spawn': 1, 'width_step': 8}
- `o_start_l_18` (train, openings): 5 / 15 / 40 / -; causes {'width_step': 8}
- `o_end_18` (train, openings): 55 / 15 / 45 / -; causes {'spawn': 2, 'width_step': 7}
- `o_gap_r_20` (train, openings): 5 / 0 / 35 / -; causes {'width_step': 7}
- `o_gap_l_20` (train, openings): 0 / 15 / 30 / -; causes {'width_step': 6}
- `o_gaps_20` (train, openings): 5 / 5 / 30 / -; causes {'width_step': 6}
- `o_start_r_20` (train, openings): 35 / 40 / 30 / -; causes {'width_step': 6}
- `o_start_l_20` (train, openings): 15 / 30 / 55 / -; causes {'width_step': 11}
- `o_end_20` (train, openings): 5 / 0 / 5 / -; causes {'width_step': 1}
- `c90_l_18` (train, corner 90): 100 / 100 / 90 / -; causes {'curve': 17, 'spawn': 1}
- `c90_r_18` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 19, 'spawn': 1}
- `c90_l_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 19, 'spawn': 1}
- `m_s90_20` (train, mixed S90): 100 / 100 / 100 / -; causes {'curve': 20}
- `o_gap_r_18_rev` (train, openings): 55 / 55 / 80 / -; causes {'width_step': 16}
- `o_gap_l_18_rev` (train, openings): 60 / 15 / 30 / -; causes {'width_step': 6}
- `o_gaps_18_rev` (train, openings): 100 / 85 / 90 / -; causes {'spawn': 2, 'width_step': 16}
- `o_start_r_18_rev` (train, openings): 55 / 40 / 45 / -; causes {'width_step': 9}
- `o_start_l_18_rev` (train, openings): 55 / 5 / 20 / -; causes {'width_step': 4}
- `o_end_18_rev` (train, openings): 5 / 5 / 25 / -; causes {'width_step': 5}
- `o_gap_r_20_rev` (train, openings): 0 / 5 / 40 / -; causes {'width_step': 8}
- `o_gap_l_20_rev` (train, openings): 5 / 0 / 20 / -; causes {'width_step': 4}
- `o_gaps_20_rev` (train, openings): 5 / 5 / 40 / -; causes {'width_step': 8}
- `o_start_r_20_rev` (train, openings): 0 / 0 / 15 / -; causes {'width_step': 3}
- `o_start_l_20_rev` (train, openings): 5 / 0 / 5 / -; causes {'width_step': 1}
- `o_end_20_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_18_rev` (train, corner 90): 100 / 100 / 95 / -; causes {'curve': 19}
- `c90_r_18_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_l_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `c90_r_20_rev` (train, corner 90): 100 / 100 / 100 / -; causes {'curve': 20}
- `m_s90_18_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 19, 'straight_wall': 1}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_err_A` (train, 20 cm errors/gaps): 0 / 5 / 20 / -; causes {'shift_bump': 1, 'slant': 3}
- `w20_err_B` (train, 20 cm errors/gaps): 0 / 5 / 10 / -; causes {'gap_edge': 2}
- `w20_err_C` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 90 / 75 / 45 / -; causes {'spawn': 9}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'shift_bump': 1}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 5 / 0 / 0 / -
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'spawn': 19, 'straight_wall': 1}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 1, 'spawn': 19}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
