# BONUS benchmark: NN-map with 5 ToF sensors (+90 deg left / right) vs the firmware's 3-sensor NN-map

68 ms tick, measured noise, glitch hold 2 s, 20 runs per track; 20794 s in total.
5-sensor: deeper (per-point 24-24, head 32-32-16), DAgger from scratch on the usual + sharp-turn tracks, then ES with x4 centring on straight tracks. 3-sensor: NNMap/best_nnmap_model_run25.txt (the firmware's, trained on sharp turns).
Big test tracks (never trained on): bonus_big_1, bonus_big_1_rev, bonus_big_2, bonus_big_2_rev, bonus_big_3, bonus_big_3_rev

| tracks | n | 3-sensor crash % | 5-sensor crash % | 3-sensor mean finish s | 5-sensor mean finish s | 3-sensor centre mm | 5-sensor centre mm |
|---|---|---|---|---|---|---|---|
| usual tracks (train + held-out) | 82 | 11.5 | 11.5 | 33.29 | 32.19 | 23.76 | 19.41 |
| sharp turns, HELD OUT | 28 | 18.4 | 8.6 | 18.00 | 16.48 | 7.82 | 6.91 |
| BIG tracks (all turns 30-180 deg, widths 0.19-0.40 m) | 6 | 20.0 | 20.8 | 138.01 | 124.72 | 13.55 | 9.01 |

Big tracks one by one (crashes / runs):

| track | 3-sensor | 5-sensor |
|---|---|---|
| bonus_big_1 | 5/20 | 4/20 |
| bonus_big_1_rev | 6/20 | 12/20 |
| bonus_big_2 | 12/20 | 3/20 |
| bonus_big_2_rev | 1/20 | 3/20 |
| bonus_big_3 | 0/20 | 1/20 |
| bonus_big_3_rev | 0/20 | 2/20 |
