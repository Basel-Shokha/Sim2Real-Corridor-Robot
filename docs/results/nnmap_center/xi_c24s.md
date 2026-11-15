# NN-map centring: xi_c24s

Fine-tuned from best_nnmap_model_run25.txt at the run25 clocks; 25288 s.
All tracks (training + held-out), 20 runs per track, measured noise (1x). CENTRE = mean / rms |centre error| while parallel to the track.

| model | noise | crash % | mean finish s | centre mean mm | centre rms mm |
|---|---|---|---|---|---|
| baseline run25 | 1x | 12.3 | 32.95 | 20.39 | 53.29 |
| xi_c24s (checkpoint) | 1x | 11.4 | 32.67 | 23.83 | 58.75 |
| xi_c24s (final) | 1x | 11.7 | 32.61 | 23.82 | 59.29 |
