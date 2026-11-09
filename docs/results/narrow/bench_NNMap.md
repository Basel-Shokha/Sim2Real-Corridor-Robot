# NNMap: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 6 | 0.0 | 0.0 | 0.0 | 6.7 | 28.5 |
| loop | train | 2 | 0.0 | 0.0 | 0.0 | - | 132.7 |
| tight broken | train | 2 | 0.0 | 0.0 | 0.0 | - | 36.8 |
| tight broken | held-out | 2 | 0.0 | 0.0 | 0.0 | 0.0 | 146.1 |
| narrow 18 cm | train | 8 | 0.0 | 0.0 | 5.0 | - | 14.1 |
| tiles 19 cm | train | 8 | 0.0 | 0.0 | 15.6 | - | 14.2 |
| 20 cm errors/gaps | train | 18 | 11.7 | 9.2 | 16.7 | - | 16.6 |
| openings | train | 24 | 0.0 | 0.0 | 1.5 | - | 14.0 |
| corner 90 | train | 8 | 0.0 | 3.8 | 21.9 | - | 13.8 |
| mixed S90 | train | 4 | 1.2 | 3.8 | 56.2 | - | 22.4 |
| **ALL train** | | 80 | **2.7** | **2.6** | **11.2** | **6.7** | |
| **ALL held-out** | | 2 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 10
- `tight_broken` (train, tight broken): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'spawn': 1, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'spawn': 1, 'width_step': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'slant': 1, 'spawn': 1, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'slant': 1, 'spawn': 1}
- `long_track_rev` (train, straight): 0 / 0 / 0 / 0
- `n_straight_short_rev` (train, straight): 0 / 0 / 0 / 15
- `n_straight_short2_rev` (train, straight): 0 / 0 / 0 / 15
- `tight_broken_rev` (train, tight broken): 0 / 0 / 0 / -
- `smooth_loop_rev` (train, loop): 0 / 0 / 0 / -
- `t18_straight_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_l_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_r_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t18_angle_off_rev` (train, narrow 18 cm): 0 / 0 / 5 / -; causes {'spawn': 1}
- `t19_straight_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'straight_wall': 3}
- `t19_angle_l_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'straight_wall': 4}
- `t19_angle_r_rev` (train, tiles 19 cm): 0 / 0 / 20 / -; causes {'straight_wall': 4}
- `t19_angle_off_rev` (train, tiles 19 cm): 0 / 0 / 15 / -; causes {'straight_wall': 3}
- `o_gap_r_18` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_18` (train, openings): 0 / 0 / 5 / -; causes {'spawn': 1}
- `o_gaps_18` (train, openings): 0 / 0 / 5 / -; causes {'width_step': 1}
- `o_start_r_18` (train, openings): 0 / 0 / 0 / -
- `o_start_l_18` (train, openings): 0 / 0 / 5 / -; causes {'spawn': 1}
- `o_end_18` (train, openings): 0 / 0 / 10 / -; causes {'spawn': 2}
- `o_gap_r_20` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20` (train, openings): 0 / 0 / 0 / -
- `o_start_l_20` (train, openings): 0 / 0 / 0 / -
- `o_end_20` (train, openings): 0 / 0 / 0 / -
- `c90_l_18` (train, corner 90): 0 / 10 / 15 / -; causes {'curve': 2, 'spawn': 1}
- `c90_r_18` (train, corner 90): 0 / 5 / 50 / -; causes {'curve': 9, 'spawn': 1}
- `c90_l_20` (train, corner 90): 0 / 0 / 10 / -; causes {'curve': 2}
- `c90_r_20` (train, corner 90): 0 / 0 / 25 / -; causes {'curve': 5}
- `m_s90_18` (train, mixed S90): 5 / 15 / 80 / -; causes {'curve': 14, 'gap_edge': 2}
- `m_s90_20` (train, mixed S90): 0 / 0 / 40 / -; causes {'curve': 8}
- `o_gap_r_18_rev` (train, openings): 0 / 0 / 10 / -; causes {'width_step': 2}
- `o_gap_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_18_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gap_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_gaps_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_r_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_start_l_20_rev` (train, openings): 0 / 0 / 0 / -
- `o_end_20_rev` (train, openings): 0 / 0 / 0 / -
- `c90_l_18_rev` (train, corner 90): 0 / 5 / 20 / -; causes {'curve': 4}
- `c90_r_18_rev` (train, corner 90): 0 / 5 / 25 / -; causes {'curve': 5}
- `c90_l_20_rev` (train, corner 90): 0 / 0 / 15 / -; causes {'curve': 3}
- `c90_r_20_rev` (train, corner 90): 0 / 5 / 15 / -; causes {'curve': 3}
- `m_s90_18_rev` (train, mixed S90): 0 / 0 / 75 / -; causes {'curve': 13, 'spawn': 2}
- `m_s90_20_rev` (train, mixed S90): 0 / 0 / 30 / -; causes {'curve': 6}
- `w20_err_A` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'slant': 1}
- `w20_err_B` (train, 20 cm errors/gaps): 0 / 0 / 5 / -; causes {'gap_edge': 1}
- `w20_err_C` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bumps` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l` (train, 20 cm errors/gaps): 10 / 30 / 45 / -; causes {'curve': 9}
- `w20_bend_r` (train, 20 cm errors/gaps): 0 / 0 / 35 / -; causes {'curve': 7}
- `w20_s` (train, 20 cm errors/gaps): 100 / 95 / 90 / -; causes {'curve': 18}
- `w20_err_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 25 / -; causes {'gap_edge': 1, 'slant': 1, 'spawn': 2, 'straight_wall': 1}
- `w20_err_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 10 / -; causes {'gap_edge': 2}
- `w20_err_C_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_A_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_gaps_B_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bumps_rev` (train, 20 cm errors/gaps): 0 / 0 / 0 / -
- `w20_bend_l_rev` (train, 20 cm errors/gaps): 0 / 0 / 20 / -; causes {'curve': 4}
- `w20_bend_r_rev` (train, 20 cm errors/gaps): 0 / 0 / 20 / -; causes {'curve': 3, 'spawn': 1}
- `w20_s_rev` (train, 20 cm errors/gaps): 100 / 40 / 45 / -; causes {'curve': 9}
- `tight_broken1` (held-out, tight broken): 0 / 0 / 0 / 0
- `tight_broken1_rev` (held-out, tight broken): 0 / 0 / 0 / 0
