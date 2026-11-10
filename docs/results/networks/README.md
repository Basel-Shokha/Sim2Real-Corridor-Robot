# Network diagrams (all neural networks trained in this project)

`nn_atlas.html` - open in a browser (no server needed; fonts load from Google Fonts, falls back to system fonts offline).
Also published at https://claude.ai/artifact/LYh6y2zqCUeE4KrzLbEKRb (private to the owner until shared).

* Node-by-node diagram of every network: the old NN (5-8-2) and its JOB 10 variants (B1, B2), NN-map (committed, wide,
  deep head, wide + deep, per-point 24-24-24, 25 readings, wide + 25) and NN-LineFit (10-16-16-2). Inputs, hidden layers,
  activations and outputs as in `NN/Brain.hpp`, `firmware/robot_fw/nnmap.h` and `NNMap/LfNet.hpp`.
* Per network: crash % 0x / 1x / 2x on the 72 real-width tracks, 1x on the 12 held-out tracks, weights, multiply-adds per
  tick, estimated ESP32 time (same estimate as `../nnmap_capacity`: ~20 ns per multiply-add, ~0.5 us per tanh; network
  only). Numbers copied from `../steer_speed`, `../nnmap_history`, `../nnmap_capacity`, `../nnlf`.
* "How NN-map wires a reading in": the per-point net drawn out for 6 of the 60 map points, to show that each reading is
  processed on its own (same weights for every point) and only the head after the pooling is fully connected.
* References: where each design comes from (PointNet, locally connected layers, evolutionary robotics, ...) and how
  ours differs: `REFERENCES.md` (also shown on the page under each network).
