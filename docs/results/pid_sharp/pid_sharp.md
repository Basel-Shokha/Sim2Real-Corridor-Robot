# PID on sharp turns

tools/train.py PID --resume on the usual + 52 sharp tracks at 68 ms, glitch hold 2 s; 1903 s. 20 runs per track, measured noise.
Held out: sx_105_l_20, sx_105_r_20, sx_135_l_20, sx_135_r_20, sx_165_l_20, sx_165_r_20, sx_105_l_22, sx_105_r_22, sx_135_l_22, sx_135_r_22, sx_165_l_22, sx_165_r_22, sx_s90_lr_22, sx_s90_rl_22, sx_105_l_20_rev, sx_105_r_20_rev, sx_135_l_20_rev, sx_135_r_20_rev, sx_165_l_20_rev, sx_165_r_20_rev, sx_105_l_22_rev, sx_105_r_22_rev, sx_135_l_22_rev, sx_135_r_22_rev, sx_165_l_22_rev, sx_165_r_22_rev, sx_s90_lr_22_rev, sx_s90_rl_22_rev

| tracks | n | committed PID crash % | sharp-trained PID crash % |
|---|---|---|---|
| sharp, trained on | 52 | 95.2 | 51.6 |
| sharp, HELD OUT | 28 | 100.0 | 55.0 |
| usual tracks (train + held-out) | 82 | 36.7 | 39.6 |

Models:

```
committed:
controller pid
kp 0.586855
ki 0.0158843
kd 0.384207
base_speed_frac 1
error_clip_m 0.08
track_width 0.1242
sharp-trained:
controller pid
kp 0.904928
ki 0.020728
kd 0.10566
base_speed_frac 1
error_clip_m 0.08
track_width 0.1242
```
