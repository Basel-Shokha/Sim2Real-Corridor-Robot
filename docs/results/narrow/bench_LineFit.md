# LineFit: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 0.0 | 0.0 | 3.3 | 28.3 | 33.1 |
| loop | train | 1 | 0.0 | 0.0 | 0.0 | 100.0 | 162.8 |
| **ALL train** | | 5 | **2.7** | **4.0** | **6.7** | **34.0** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 3 / 20; causes {'spawn': 1}
- `n_straight_short2` (train, straight): 0 / 0 / 3 / 37; causes {'spawn': 1}
- `tight_broken` (train, other): 13 / 20 / 27 / 13; causes {'curve': 3, 'spawn': 5}
- `smooth_loop` (train, loop): 0 / 0 / 0 / 100
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
