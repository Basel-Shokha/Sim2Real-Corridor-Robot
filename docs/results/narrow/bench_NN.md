# NN: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 5.0 | 5.0 | 3.3 | 15.0 | 29.3 |
| loop | train | 1 | 0.0 | 0.0 | 0.0 | 100.0 | 166.7 |
| **ALL train** | | 5 | **2.0** | **2.0** | **1.3** | **26.7** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 10 / 10 / 7 / 27; causes {'spawn': 2}
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 3
- `tight_broken` (train, other): 0 / 0 / 0 / 3
- `smooth_loop` (train, loop): 0 / 0 / 0 / 100
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
