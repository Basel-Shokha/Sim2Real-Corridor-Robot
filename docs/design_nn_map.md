# Design: "NN-map" controller - a network that sees the track drawn by its own sensors

Status: **planned** (6 Nov 2026). Idea by Nicole: instead of only the three current readings, give the network the
last ~20 readings of each sensor as points on a map whose origin (0,0) is the car, so it "sees" the track.

## Today's network (for comparison)

`NN/Brain.hpp`, `firmware/robot_fw/controllers.h` `NeuralNet`: **5 -> 8 -> 2**, one hidden layer, tanh, 66 weights.

| Layer | Size | Content |
|---|---|---|
| input | 5 | right / front / left ToF (divided by `input_range`), left / right wheel speed (encoders) |
| hidden | 8 | tanh |
| output | 2 | left / right wheel target = tanh x top speed |

It sees one instant only. It learned to turn properly in one direction only (see the journal: the right-turn find,
guessed by Nicole), and it has no memory of a wall that just ended or a corner that is coming.

## Input: a robot-centric point map

* Every control tick the three sensors give three hit points (sensor pose + reading along its axis). Each point is
  stored in world coordinates from wheel odometry (the same integration LineFit uses).
* Each tick the last **K = 20 ticks x 3 sensors = 60 points** are transformed into the **current robot frame**:
  origin = drive-axle midpoint, x forward, y left. Old points slide backwards as the car drives.
* Per point: `x, y` (metres / input_range), `age` (ticks / K), `valid` (0 = no wall within range: the point is put
  at the range limit and flagged, so "open here" is information, not missing data).
* Plus the two wheel speeds.
* Odometry drift: 20 ticks is 0.5 s at 25 ms (1.4 s at 70 ms); training includes wheel slip, wheel-scale bias and
  encoder noise, so the network learns to live with the drift.

## Architecture: PointNet-style, not plain fully connected

A plain fully connected net would treat "point #17 of the buffer" as a fixed slot and would have to learn every wall
shape separately for each slot. PointNet (Qi et al. 2017) instead runs **one small shared network on every point**
and pools over all points, so the result does not depend on the order of the points:

```
per point  (x, y, age, valid)  -> 16 -> 16          (shared weights, tanh)
pool over the 60 points         -> max (16) + mean (16) = 32 features
head  (32 + 2 wheel speeds)     -> 24 -> 16 -> 2     (tanh)
```

~1 200 weights, ~20 000 multiply-adds per tick: ~1-2 ms on the ESP32 (240 MHz, float), far below the 25 ms tick.
Fallback if PointNet underperforms: rasterise the points into a small robot-centric grid (e.g. 12 x 16 cells of
2.5 cm) and use a tiny CNN, as in egocentric grid-map navigation work.

## Output: speed + turn rate, not raw wheels

* `v = top_speed * sigmoid(out0)` (0 .. top speed: it cannot drive backwards by construction),
  `omega = omega_max * tanh(out1)`; the firmware turns them into wheel targets `v -/+ omega * track/2`.
* "Go fast, slow down only to turn sharply" becomes two separate decisions instead of a balance of two wheel
  numbers; the smoothness penalties can target turning and speed separately.
* The output smoothing (`steer_smooth.h`) and NoReverse stay in place, exactly as for the other controllers.

## Training

1. **Imitation first (DAgger):** a teacher that sees the true pose and track (`tools/oracle`) labels what to do;
   the network drives, the teacher relabels the states it reached, repeat (Ross et al. 2011). A random 1 200-weight
   network does not drive at all, so pure evolution from scratch would have nothing to climb.
2. **Then evolution strategies** (population of weight perturbations, batched on the GPU simulator) on the whole
   training set: straight, narrow 18/19 cm, gaps / alcoves / open ends, 90-degree corners, S-turns, every track in both
   directions, with sensor noise, battery / motor strength variation, control-period variation and spawn variation.
   Reward as for the other controllers: progress, crash penalty, speed bonus, smoothness and wobble penalties.
3. **Gate:** must beat NN / PID / LineFit on the C++ benchmark (`tools/train.py bench`), and the firmware port must
   pass the tick-by-tick equivalence test (`tools/equiv`) before it goes on the robot (mode `NNMAP`).

## References

* PointNet: Qi, Su, Mo, Guibas, "PointNet: Deep Learning on Point Sets", CVPR 2017 (cited from memory); the
  shared-MLP + max-pool idea is described e.g. in https://arxiv.org/html/2507.04633v1
* Egocentric local grid map + learned policy transferred to a real robot (SN Computer Science 2021):
  https://springerlink.bibliotecabuap.elogim.com/content/pdf/10.1007/s42979-021-00817-z.pdf
* Point-cloud input -> lateral offset -> steering: https://doi.org/10.1007/978-3-031-09037-0_39
* DAgger: Ross, Gordon, Bagnell, AISTATS 2011 (from memory); learning from intervention on a mobile robot:
  https://arxiv.org/pdf/1811.00506v1.pdf ; DAgger for continuous steering/throttle: https://par.nsf.gov//servlets/purl/10090226
* Small indoor robot lap learning: https://par.nsf.gov/servlets/purl/10654525
* Evolution strategies: Salimans et al., "Evolution Strategies as a Scalable Alternative to RL", 2017 (from memory).
