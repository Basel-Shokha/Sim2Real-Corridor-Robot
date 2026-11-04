# PID: crash % per track type (20 runs per track per noise level; trial 0 = file spawn, others random feasible start poses)

| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |
|---|---|---|---|---|---|---|---|
| straight | train | 5 | 60.0 | 62.0 | 61.0 | 72.0 | 27.2 |
| straight | held-out | 1 | 100.0 | 100.0 | 100.0 | 100.0 | - |
| curve | train | 5 | 80.0 | 80.0 | 97.0 | 100.0 | 22.1 |
| curve | held-out | 2 | 100.0 | 100.0 | 100.0 | 100.0 | - |
| loop | train | 2 | 50.0 | 92.5 | 100.0 | 100.0 | - |
| loop | held-out | 1 | 100.0 | 100.0 | 100.0 | 100.0 | - |
| **ALL train** | | 12 | **66.7** | **74.6** | **82.5** | **88.3** | |
| **ALL held-out** | | 4 | **100.0** | **100.0** | **100.0** | **100.0** | |

Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:

- `n_straight_short` (train, straight): 0 / 5 / 0 / 5
- `n_straight_long` (train, straight): 0 / 5 / 10 / 65; causes {'slant': 1, 'spawn': 1}
- `n_straight_errors` (train, straight): 100 / 100 / 100 / 100; causes {'gap_edge': 17, 'slant': 2, 'spawn': 1}
- `n_straight_widths` (train, straight): 100 / 100 / 100 / 100; causes {'gap_edge': 18, 'spawn': 2}
- `n_straight_narrow_err` (train, straight): 100 / 100 / 95 / 90; causes {'gap_edge': 18, 'spawn': 1}
- `n_scurve_gentle` (train, curve): 0 / 0 / 85 / 100; causes {'curve': 16, 'spawn': 1}
- `n_scurve_tight` (train, curve): 100 / 100 / 100 / 100; causes {'spawn': 20}
- `n_hairpin` (train, curve): 100 / 100 / 100 / 100; causes {'spawn': 20}
- `n_chicane` (train, curve): 100 / 100 / 100 / 100; causes {'curve': 14, 'spawn': 6}
- `n_winding` (train, curve): 100 / 100 / 100 / 100; causes {'curve': 15, 'spawn': 5}
- `n_loop_round` (train, loop): 0 / 85 / 100 / 100; causes {'curve': 9, 'spawn': 11}
- `n_loop_tight` (train, loop): 100 / 100 / 100 / 100; causes {'curve': 20}
- `n_ho_straight` (held-out, straight): 100 / 100 / 100 / 100; causes {'emergency': 1, 'gap_edge': 18, 'slant': 1}
- `n_ho_scurve` (held-out, curve): 100 / 100 / 100 / 100; causes {'curve': 3, 'spawn': 17}
- `n_ho_winding` (held-out, curve): 100 / 100 / 100 / 100; causes {'curve': 3, 'spawn': 17}
- `n_ho_loop` (held-out, loop): 100 / 100 / 100 / 100; causes {'spawn': 20}
