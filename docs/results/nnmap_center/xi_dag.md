# NN-map centring: xi_dag

Fine-tuned from best_nnmap_model_run25.txt at the run25 clocks; 3048 s.
All tracks (training + held-out), 20 runs per track, measured noise (1x). CENTRE = mean / rms |centre error| while parallel to the track.

| model | noise | crash % | mean finish s | centre mean mm | centre rms mm |
|---|---|---|---|---|---|
| baseline run25 | 1x | 12.3 | 32.95 | 20.39 | 53.29 |
| xi_dag (checkpoint) | 1x | 11.1 | 33.43 | 24.89 | 60.99 |
