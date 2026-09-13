# Simulation-To-Real-Life

Sim-to-Real Autonomous 3-ToF Differential Drive Suite.

## Architectural Highlights

*   **3-mount ToF raycasting** with conical SPAD approximation.
*   **Asymmetric glitch rejection filter** (dropout suppression without masking collisions).
*   **12-bit magnetic encoder jitter** & acceleration-dependent dynamic wheel slip.
*   **Genetic algorithm trainer** with exploration breadcrumb grid hashing & `training_log.csv` logging.
*   **Expanding time-window Raylib telemetry oscilloscope** (commanded vs. effective velocity, raw vs. filtered ToF).
*   **Standalone 4-tier noise sensitivity benchmark** (0x, 0.5x, 1.0x, 2.0x).
*   **Zero-allocation pure C99 firmware exporter** (`weights.h`) with <65mm hardware cutoff and scan recovery state machine.

## Build Targets

*   `make all`: Build all targets.
*   `make train`: Build and run genetic trainer.
*   `make visual`: Build and run visualizer.
*   `make benchmark`: Build and run sensitivity benchmark.
*   `make export`: Build and run firmware weights exporter.
*   `make clean`: Clean all build artifacts.

## Visualizer Controls

| Key | Action |
| :--- | :--- |
| SPACE | Toggle Simulation |
| R | Reset Robot |
| [ | Previous Track |
| ] | Next Track |
| - | Decrease Speed |
| = | Increase Speed |
