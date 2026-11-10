# NN-slot: one own small layer per reading, no pooling

**Status: training on Kaggle (`str-exp-nv-slot1`, `str-exp-nv-slot4`). Results will be added here.**

## The idea in one sentence

Instead of mixing all readings together from the first layer on, first give **each reading its own node(s)**, connected
to that reading only, and only after that use a **fully connected** network over all of them.

## What every network gets as input

The robot keeps the last 20 sets of its 3 ToF readings (one set stored per cm driven), so **60 readings**. A reading
alone (say "14 cm") means little: it matters *where* it was taken and in which direction. So each reading is turned into
**the point where it hit the wall**, using the robot's position at that moment (odometry), where the sensor sits on the
robot and which way it points:

```
hit point = robot position + sensor position + distance x sensor direction     (then moved into today's robot frame)
```

That is exact geometry, no learning needed. Each of the 60 readings becomes 4 numbers:

| input | meaning |
|---|---|
| x | how far ahead of the robot the wall was hit (negative = behind) |
| y | how far left (negative = right) |
| age | 0 = this tick, 1 = the oldest stored set (~19 cm ago) |
| valid | 1 = a wall was seen, 0 = nothing within 1 m ("open here") |

So "the reading and its location" are already one thing here: the point (x, y). All networks below get exactly these
60 x 4 numbers (+ the 2 wheel speeds), except the old NN.

## The four wirings

**1. Old NN** (`NN/Brain.hpp`): only this instant, everything connected to everything.

```
ToF R, ToF F, ToF L, enc L, enc R  ──all to all──►  8 nodes  ──all to all──►  wheel L, wheel R
```

**2. NN-map** (committed, `firmware/robot_fw/nnmap.h`): every point goes through **the same** small net, then pooling.

```
point 1  (x,y,age,valid) ──► [ small net 4→16→16 ] ──► 16 numbers ┐
point 2  (x,y,age,valid) ──► [ the SAME small net ] ──► 16 numbers ├─► max and mean over all 60 points ─► 32 numbers
 ...                                                               │        (+ 2 wheel speeds)
point 60 (x,y,age,valid) ──► [ the SAME small net ] ──► 16 numbers ┘                 │
                                                                                     ▼
                                                     fully connected head 34 → 24 → 16 → speed, turn
```

* "The same" = one set of weights used 60 times. A wall piece is judged the same way whichever sensor saw it and
  whenever.
* Pooling (max and mean over the points) throws away **which** point a number came from: the head only learns things
  like "somewhere in the map there is a wall close on the left".

**3. NN-slot A** (new, `NNMap/SlotNet.hpp`, U = 1): your design, exactly.

```
point 1  (x,y,age,valid) ──► node 1   (its own 4 weights + bias) ┐
point 2  (x,y,age,valid) ──► node 2   (its own 4 weights + bias) ├─► 60 numbers (+ 2 wheel speeds)
 ...                                                             │            │
point 60 (x,y,age,valid) ──► node 60  (its own 4 weights + bias) ┘            ▼
                                                     fully connected head 62 → 24 → 16 → speed, turn
```

**4. NN-slot B** (new, U = 4): the same, but 4 nodes per point instead of 1, so each point is described by 4 numbers.

```
point p (x,y,age,valid) ──► 4 own nodes ──► ... 240 numbers (+2) ──► fully connected head 242 → 24 → 16 → speed, turn
```

"Slot" = a fixed place in the input list. Slot 1-3 are always *this tick's* right / front / left hit, slot 4-6 the set
from ~1 cm ago, ..., slot 58-60 the oldest. Because nothing is pooled, the head **knows which slot** each number came
from ("the front sensor right now", "the left sensor 10 cm ago").

## Side by side

| | NN-map (committed) | NN-slot A (U = 1) | NN-slot B (U = 4) |
|---|---|---|---|
| first stage sees | one point | one point | one point |
| first stage weights | **shared** by all 60 points | **own** for each of the 60 slots | **own** for each slot |
| first stage size | 4 → 16 → 16 (2 layers) | 4 → 1 | 4 → 4 |
| then | max + mean pooling (order lost) | nothing pooled (order kept) | nothing pooled |
| head | 34 → 24 → 16 → 2 | 62 → 24 → 16 → 2 | 242 → 24 → 16 → 2 |
| weights | 1 626 | 2 246 | 7 466 |
| multiply-adds per tick | 20 432 | 2 144 | 7 184 |
| ESP32 per tick (estimate) | ~1.4 ms | ~0.09 ms | ~0.28 ms |

What could make NN-slot better: the head knows *which* reading said what (the old NN improved when it got the previous
readings: 42 → 36 % at 1x, `../steer_speed`). What could make it worse: one node per point is a single weighted sum, so
each point is summarised by one number; and with own weights per slot it has to learn the same thing 60 times (once
per slot) instead of once, from the same amount of driving.

## Does this idea exist? (references, details in `../networks/REFERENCES.md`)

* Yes: a **locally connected layer** (each node wired to one part of the input, weights NOT shared between parts),
  e.g. Taigman et al., *DeepFace*, CVPR 2014; LeCun 1989.
* The **PointNet** paper (Qi et al., CVPR 2017, arXiv 1612.00593) compared "a network on the points in a fixed order"
  with "shared net + pooling" for recognising 3D shapes: 45.0 % vs 87.1 % accuracy, pooling won clearly. But there the
  order carried no meaning (sorted points). Here the slot does carry meaning (which sensor, how many cm ago), and that is
  what NN-slot can use and NN-map cannot. So the outcome for our robot is open.

## The code

Everything is in **`NNMap/SlotNet.hpp`** (simulator only, built with `-DNNSLOT=1` or `-DNNSLOT=4`; the firmware and the
default NN-map build are unchanged, equivalence test 0 mismatches). The forward pass, i.e. what the robot would compute
every tick:

```cpp
// layer 1: locally connected. Slot p uses ONLY point p's 4 inputs, with ITS OWN weights a[p] and bias c[p].
for (int p = 0; p < NP; ++p)                  // NP = 60 point slots
    for (int k = 0; k < U; ++k) {             // U = 1 (A) or 4 (B) nodes per slot
        float z = W.c[p][k];
        if (p < in.n) for (int i = 0; i < FI; ++i) z += in.p[p][i] * W.a[p][i][k];   // FI = 4: x, y, age, valid
        x[p * U + k] = tanhf(z);
    }
x[NP * U] = in.wheels[0]; x[NP * U + 1] = in.wheels[1];          // + the two wheel speeds
// head: fully connected, as NN-map's
for (int j = 0; j < G1; ++j) { float z = W.d1[j]; for (int i = 0; i < HI; ++i) z += x[i] * W.g1[i][j]; u1[j] = tanhf(z); }
for (int j = 0; j < G2; ++j) { float z = W.d2[j]; for (int i = 0; i < G1; ++i) z += u1[i] * W.g2[i][j]; u2[j] = tanhf(z); }
for (int k = 0; k < NO; ++k) { float z = W.d3[k]; for (int i = 0; i < G2; ++i) z += u2[i] * W.g3[i][k]; out[k] = z; }
// out[0] -> speed (sigmoid), out[1] -> turn (tanh), exactly as NN-map
```

For comparison, NN-map's first stage (`firmware/robot_fw/nnmap.h`, `Forward`): the same weights `W.a1`, `W.a2` for every
point, and the results are pooled:

```cpp
for (int p = 0; p < in.n; ++p) {                      // every point ...
    for (int j = 0; j < H1; ++j) {                    // ... through the SAME layer (W.a1 has no [p])
        float z = W.c1[j];
        for (int i = 0; i < FI; ++i) z += in.p[p][i] * W.a1[i][j];
        h1[j] = tanhf(z);
    }
    for (int j = 0; j < H2; ++j) {                    // ... and the SAME second layer
        float z = W.c2[j];
        for (int i = 0; i < H1; ++i) z += h1[i] * W.a2[i][j];
        float h = tanhf(z);
        if (h > mx[j]) mx[j] = h;                     // pooling: keep the biggest value over all points
        mean[j] += h;                                 // ... and the sum (-> mean)
    }
}
```

The one-character difference that matters: `W.a[p][i][k]` (NN-slot: weights depend on the slot p) vs `W.a1[i][j]`
(NN-map: no p, one set for all points), plus NN-map's `mx` / `mean` pooling vs NN-slot keeping every slot's output.

Also in `SlotNet.hpp`: the gradient for the imitation stage (`LossGrad`, checked against finite differences:
`train --phase gradcheck`, 0 bad for U = 1 and U = 4) and load / save. Hooked in by `NNMap/MapBrain.hpp` and
`NNMap/MapTrain.hpp` (`#elif defined(NNSLOT)`), variants `slot1` / `slot4` in `tools/exp/nnmap_variants.py`.

## How it is trained and tested (identical to the other NN-map variants)

Imitation of the same teacher (DAgger, 6 rounds x 4 episodes per track) on the 72 real-width tracks, then evolution
strategies 30 generations; the better of the two models (crash % on the training tracks, seed 7) is kept. Reported: crash
% at 0x / 1x / 2x noise on the 72 training tracks (3 seeds x 10 runs per track) and on the 12 held-out tracks never
trained on. Command: `python3 tools/exp/nnmap_variants.py both slot1 --es-gens 30` (and `slot4`).
