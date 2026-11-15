# NN-map centring: xi_dag_es

Fine-tuned from best_nnmap_model_run25.txt at the run25 clocks; 25295 s.
All tracks (training + held-out), 20 runs per track, measured noise (1x). CENTRE = mean / rms |centre error| while parallel to the track.

| model | noise | crash % | mean finish s | centre mean mm | centre rms mm |
|---|---|---|---|---|---|
| baseline run25 | 1x | 12.3 | 32.95 | 20.39 | 53.29 |
| xi_dag_es (checkpoint) | 1x | 11.4 | 32.67 | 23.83 | 58.75 |
| xi_dag_es (final) | 1x | 11.6 | 33.05 | 24.36 | 59.40 |
