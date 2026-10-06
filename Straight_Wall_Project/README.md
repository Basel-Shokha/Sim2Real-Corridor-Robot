# Straight_Wall_Project

A self-contained copy of the Simulation-To-Real-Life suite, specialised for **straight corridors**:
start rotated up to ±80° and off-centre, then drive the whole track **parallel to the walls and
centred between them**, ignoring wall errors.

The full architecture (programs, simulation step, sensor model, network, genetic algorithm,
track format, config keys) is documented in the main [README](../README.md). This project's
specifics are in **section 10** there. In short:

| | |
|---|---|
| `StraightGuide.hpp` | Ground-truth track axis plus a median-filtered centreline (wall errors barely move it); used by the reward only |
| Reward (`train.cpp` → `EvaluateRobot`) | Every metre along the axis earns `100 × (1 + 4·parallel + 6·centred)`; backwards, crashes and wobbling (turn-direction reversals) are penalised |
| Spawn randomization | Episodes 1–3 per track start within ±80° of the axis and off-centre |
| `train.exe --seconds N` | Timed training run that stops cleanly |
| `tools/gen_straight_tracks.py` | Regenerates the seven long `straight_*` tracks |
| Knobs | `error_params.txt`: `parallel_weight`, `center_weight`, `heading_sigma_deg`, `center_sigma_frac`, `crash_penalty`, `wobble_weight`, `wobble_omega_deadband`, `spawn_heading_random_deg`, `spawn_lateral_random_frac`, `max_episode_steps 2400` |

```powershell
mingw32-make all
.\train.exe --seconds 120     # 2-minute run, resumes from best_robot_model.txt
.\benchmark.exe
viz all                       # watch every track in tracks\ one after another
```
