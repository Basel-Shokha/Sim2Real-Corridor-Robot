# NN-map centring: xi_scratch

Fine-tuned from best_nnmap_model_run25.txt at the run25 clocks; 3053 s.
All tracks (training + held-out), 20 runs per track, measured noise (1x). CENTRE = mean / rms |centre error| while parallel to the track.

| model | noise | crash % | mean finish s | centre mean mm | centre rms mm |
|---|---|---|---|---|---|
| baseline run25 | 1x | 12.3 | 32.95 | 20.39 | 53.29 |
| xi_scratch (checkpoint) | 1x | 11.8 | 33.00 | 24.45 | 60.68 |
