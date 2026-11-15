# NN-map centring: es_c12

Fine-tuned from best_nnmap_model_run25.txt at the run25 clocks; 25273 s.
All tracks (training + held-out), 20 runs per track, measured noise (1x). CENTRE = mean / rms |centre error| while parallel to the track.

| model | noise | crash % | mean finish s | centre mean mm | centre rms mm |
|---|---|---|---|---|---|
| baseline run25 | 1x | 12.3 | 32.95 | 20.39 | 53.29 |
| es_c12 (checkpoint) | 1x | 12.4 | 33.20 | 20.25 | 52.16 |
| es_c12 (final) | 1x | 12.9 | 33.24 | 22.10 | 54.40 |
