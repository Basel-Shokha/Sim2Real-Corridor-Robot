# NN-map centring experiments (15 Nov 2026, Kaggle account 2)

All start from the run25 NN-map (firmware model) at the run25 clocks (68 ms); evaluated on all 82 tracks x 20 runs,
measured noise. CENTRE = mean |centre error| while parallel to the track (includes openings and gaps, so it is
noisy; the run25 model scores 20 mm).

| variant | crash % | centre mean mm |
|---|---|---|
| baseline run25 | 12.3 | 20.4 |
| es_c12: ES, centring reward 12 / sigma 0.20, 7 h | 12.4 | 20.3 |
| dag_ref08: DAgger, teacher aims 8 cm ahead | 12.3 | 20.4 (no better model found: start kept) |
| xi_dag: extra head inputs (side balance + both-walls flag), DAgger | **11.1** | 24.9 |
| xi_dag_es: same + ES centring | 11.4 | 23.8 |
| xi_scratch: same, from scratch | 11.8 | 24.5 |

None centres better (gate: crash not worse AND centre clearly smaller). The extra inputs give slightly FEWER crashes
(11.1 vs 12.3 %, ~20 runs of 1640) but centre worse. es_c24 was not run (account 1 suspended).
Model of the best crash rate: xi_dag.txt (needs NNMAP_XI=2 in the firmware's nnmap.h; not done).
