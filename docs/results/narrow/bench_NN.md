# NN: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 0.0 | 0.0 | 0.0 | 6.7 | 27.6 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 130.0 |
| tight broken | train | 2 | 0.0 | 0.0 | 0.0 | - | 33.8 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 137.7 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 7.5 | - | 14.1 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 11.9 | - | 14.1 |
| 20 cm errors/gaps | train | 18 | 33.3 | 34.4 | 38.6 | - | 15.2 |
| openings | train | 24 | 38.1 | 41.9 | 45.6 | - | 14.3 |
| corner 90 | train | 8 | 28.8 | 24.4 | 42.5 | - | 11.7 |
| mixed S90 | train | 4 | 50.0 | 83.8 | 95.0 | - | 18.2 |
| **ALL train** | | 80 | **24.3** | **26.9** | **33.3** | **6.7** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 20
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 5
- `tight_broken` (train, tight broken): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 5
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 10
- `tight_broken_rev` (train, tight broken): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 10 / -; causes {'spawn': 1, 'straight_wall': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'straight_wall': 2}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'straight_wall': 2}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'straight_wall': 2}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'straight_wall': 2}
- `o_gap_r_18` (train, openings): 0 / 50 / 55 / -; causes {'width_step': 11}
- `o_gap_l_18` (train, openings): 100 / 100 / 90 / -; causes {'spawn': 1, 'width_step': 17}
- `o_gaps_18` (train, openings): 100 / 100 / 100 / -; causes {'width_step': 20}
- `o_start_r_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 20}
- `o_start_l_18` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 20}
- `o_end_18` (train, openings): 0 / 0 / 5 / -; causes {'spawn': 1}
- `o_gap_r_20` (train, openings): 0 / 0 / 10 / -; causes {'width_step': 2}
- `o_gap_l_20` (train, openings): 0 / 0 / 25 / -; causes {'width_step': 5}
- `o_gaps_20` (train, openings): 0 / 5 / 30 / -; causes {'width_step': 6}
- `o_start_r_20` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 20}
- `o_start_l_20` (train, openings): 100 / 100 / 100 / -; causes {'spawn': 15, 'width_step': 5}
- `o_end_20` (train, openings): 0 / 0 / 0 / -
- `c90_l_18` (train, corner 90): 100 / 55 / 55 / -; causes {'curve': 10, 'spawn': 1}
- `c90_r_18` (train, corner 90): 0 / 20 / 50 / -; causes {'curve': 9, 'spawn': 1}
- `c90_l_20` (train, corner 90): 0 / 15 / 55 / -; causes {'curve': 11}
- `c90_r_20` (train, corner 90): 5 / 10 / 30 / -; causes {'curve': 6}
- `m_s90_18` (train, mixed S90): 0 / 65 / 95 / -; causes {'curve': 18, 'spawn': 1}
- `m_s90_20` (train, mixed S90): 100 / 90 / 85 / -; causes {'curve': 17}
- `o_gap_r_18_rev` (train, openings): 100 / 95 / 90 / -; causes {'width_step': 18}
- `o_gap_l_18_rev` (train, openings): 0 / 20 / 30 / -; causes {'width_step': 6}
- `o_gaps_18_rev` (train, openings): 100 / 95 / 95 / -; causes {'width_step': 19}
- `o_start_r_18_rev` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_start_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_18_rev` (train, openings): 100 / 90 / 60 / -; causes {'spawn': 12}
- `o_gap_r_20_rev` (train, openings): 0 / 15 / 35 / -; causes {'width_step': 7}
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 5 / 20 / -; causes {'width_step': 4}
- `o_start_r_20_rev` (train, openings): 0 / 10 / 15 / -; causes {'width_step': 3}
- `o_start_l_20_rev` (train, openings): 0 / 5 / 10 / -; causes {'width_step': 2}
- `o_end_20_rev` (train, openings): 15 / 15 / 20 / -; causes {'spawn': 4}
- `c90_l_18_rev` (train, corner 90): 0 / 10 / 30 / -; causes {'curve': 6}
- `c90_r_18_rev` (train, corner 90): 100 / 55 / 60 / -; causes {'curve': 12}
- `c90_l_20_rev` (train, corner 90): 25 / 25 / 30 / -; causes {'curve': 6}
- `c90_r_20_rev` (train, corner 90): 0 / 5 / 30 / -; causes {'curve': 6}
- `m_s90_18_rev` (train, mixed S90): 0 / 80 / 100 / -; causes {'curve': 16, 'spawn': 4}
- `m_s90_20_rev` (train, mixed S90): 100 / 100 / 100 / -; causes {'spawn': 20}
- `w20_err_A` (train, 20 cm errors/gaps): 0 / 0 / 15 / -; causes {'gap_edge': 1, 'shift_bump': 1, 'slant': 1}
- `w20_err_B` (train, 20 cm errors/gaps): 0 / 5 / 5 / -; causes {'gap_edge': 1}
- `w20_err_C` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'straight_wall': 1}
- `w20_gaps_A` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'gap_edge': 1}
- `w20_gaps_B` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l` (train, 20 cm errors/gaps): 25 / 60 / 75 / -; causes {'curve': 15}
- `w20_bend_r` (train, 20 cm errors/gaps): 5 / 15 / 45 / -; causes {'curve': 8, 'width_step': 1}
- `w20_s` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'curve': 20}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'straight_wall': 1}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 2}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 100 / 100 / 100 / -; causes {'gap_edge': 7, 'straight_wall': 13}
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 85 / 75 / 75 / -; causes {'spawn': 15}
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 100 / 75 / 60 / -; causes {'curve': 12}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 85 / 95 / 95 / -; causes {'curve': 2, 'spawn': 17}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 95 / 100 / -; causes {'curve': 7, 'spawn': 12, 'width_step': 1}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
