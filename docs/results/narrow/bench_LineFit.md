# LineFit: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 3.3 | 5.0 | 10.0 | 26.7 | 33.5 |
| loop | train | 1 | 0.0 | 0.0 | 0.0 | - | 162.6 |
| narrow 18 cm | train | 4 | 0.0 | 0.0 | 3.3 | - | 17.5 |
| tiles 19 cm | train | 4 | 0.0 | 0.0 | 9.2 | - | 17.9 |
| **ALL train** | | 13 | **0.5** | **0.8** | **5.9** | **17.8** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 7 / 10 / 10 / 23; causes {'spawn': 3}
- `n_straight_short2` (train, straight): 0 / 0 / 10 / 30; causes {'spawn': 3}
- `tight_broken` (train, other): 0 / 0 / 7 / -; causes {'curve': 1, 'straight_wall': 1}
- `smooth_loop` (train, loop): 0 / 0 / 0 / -
- `t18_straight` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_l` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_r` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t18_angle_off` (train, narrow 18 cm): 0 / 0 / 3 / -; causes {'spawn': 1}
- `t19_straight` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'gap_edge': 1, 'spawn': 2}
- `t19_angle_l` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 2, 'straight_wall': 1}
- `t19_angle_r` (train, tiles 19 cm): 0 / 0 / 7 / -; causes {'spawn': 2}
- `t19_angle_off` (train, tiles 19 cm): 0 / 0 / 10 / -; causes {'spawn': 3}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
