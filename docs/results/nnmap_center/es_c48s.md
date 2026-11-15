# NN-map centring: es_c48s

Fine-tuned from best_nnmap_model_run25.txt at the run25 clocks; 25280 s.
All tracks (training + held-out), 20 runs per track, measured noise (1x). CENTRE = mean / rms |centre error| while parallel to the track.

| model | noise | crash % | mean finish s | centre mean mm | centre rms mm |
|---|---|---|---|---|---|
| baseline run25 | 1x | 12.3 | 32.95 | 20.39 | 53.29 |
| es_c48s (checkpoint) | 1x | 12.4 | 33.20 | 20.25 | 52.16 |
| es_c48s (final) | 1x | 14.7 | 32.05 | 22.32 | 57.29 |
