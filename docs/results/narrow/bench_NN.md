# NN: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 3.3 | 1.7 | 3.3 | 16.7 | 29.2 |
| loop | train | 1 | 0.0 | 0.0 | 0.0 | - | 167.1 |
| narrow 18 cm | train | 4 | 0.0 | 0.0 | 3.3 | - | 18.6 |
| tiles 19 cm | train | 4 | 0.0 | 0.0 | 15.0 | - | 18.4 |
| **ALL train** | | 13 | **0.5** | **0.3** | **6.2** | **11.1** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 7 / 3 / 7 / 27; causes {'spawn': 2}
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 7
- `tight_broken` (train, other): 0 / 0 / 0 / -
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'gap_edge': 2, 'spawn': 2, 'width_step': 1}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'gap_edge': 2, 'spawn': 2}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 17 / -; causes {'gap_edge': 2, 'spawn': 2, 'width_step': 1}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 13 / -; causes {'gap_edge': 2, 'spawn': 2}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
