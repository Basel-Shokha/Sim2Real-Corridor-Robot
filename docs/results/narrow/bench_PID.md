# PID: crash % per track type (30 runs per track per noise level; trial 0 = file spawn, others random feasible start poses)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 2 | 0.0 | 0.0 | 0.0 | 6.7 | 29.5 |
| loop | train | 1 | 0.0 | 0.0 | 6.7 | 100.0 | 163.9 |
| **ALL train** | | 5 | **0.0** | **0.0** | **1.3** | **23.3** | |
| **ALL held-out** | | 1 | **0.0** | **0.0** | **0.0** | **0.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `long_track` (train, other): 0 / 0 / 0 / 0
- `n_straight_short` (train, straight): 0 / 0 / 0 / 7
- `n_straight_short2` (train, straight): 0 / 0 / 0 / 7
- `tight_broken` (train, other): 0 / 0 / 0 / 3
- `smooth_loop` (train, loop): 0 / 0 / 7 / 100; causes {'curve': 1, 'spawn': 1}
- `tight_broken1` (held-out, other): 0 / 0 / 0 / 0
