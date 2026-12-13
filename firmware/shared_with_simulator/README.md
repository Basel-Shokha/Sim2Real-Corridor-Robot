# shared_with_simulator

Not a firmware, nothing here gets flashed. These are pieces of the robot's code that the simulator compiles too, so
the simulated robot runs the same code as the real one:

| File | Used by |
|---|---|
| `wheel_pid.h` | the wheel speed PID (simulator motor model) |
| `emergency.h` | the emergency stop / back-off |
| `steer_smooth.h` | steering smoothing |
| `reflex.h` | the close-wall reflex |
| `nnmap.h` | the NN-map network |
| `controllers.h` | the equivalence tests (`tools/equiv`) |
| `config.h`, `model_defaults.h`, `nnmap_model.h` | written by the tools (`tools/gen_hardware.py`, `tools/train.py`, `tools/gen_nnmap_header.py`) |

The firmware on the robot is [`../loaded_on_robot`](../loaded_on_robot); it has its own copies of these files.
`sh tools/equiv/run_equiv_startrule.sh` checks that the simulator and that firmware give the same wheel commands.
