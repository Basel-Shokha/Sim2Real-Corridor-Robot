#!/usr/bin/env python3
"""nnmap_run25.py - NN-map trained and benchmarked at the CLOCKS of firmware/robot_fw_run25 (the firmware of the
perfect real runs 25/28/29/72-75), not at the 25 ms of firmware/robot_fw.

    python tools/nnmap_run25.py teacher          # teacher crash rate at run25 timing
    python tools/nnmap_run25.py train [--seed N] # imitation (DAgger, 6 rounds, 8 episodes/track) -> NNMap/best_nnmap_model_run25.txt
    python tools/nnmap_run25.py eval  [--model F]
    python tools/nnmap_run25.py bench            # all four controllers at run25 timing (evalrun, 20 runs, 0x / 1x)

Run25 clocks, measured in the real run logs (runs 25-29, 72-75 and the 6 Nov night runs: median 68 ms per tick):
  control_period_s 0.068     the control tick waits until all three ToF have a new reading (~70 ms per reading)
  steer_max_step 0.03        robot_fw_run25 model_defaults.h DEF_STEER_MAX_STEP (per control tick)
  tof_latency_jitter_s 0.044 the oldest of the three readings in a tick is up to ~44 ms older than the newest
Everything else (noise, tracks, top speed 0.156, smoothing tau 0.1 / turn 1.5 / speed 0.5, glitch filter 0.12 m /
2 s, emergency off) is already the same as in NNMap/.
"""
import argparse
import os
import shutil
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "scripts", "tune"))
import tune  # noqa: E402

OVERRIDES = {"sim_config.txt": {"control_period_s": "0.068"},
             "error_params.txt": {"steer_max_step": "0.03", "tof_latency_jitter_s": "0.044"}}
OUT = os.path.join(ROOT, "sim", "NNMap", "best_nnmap_model_run25.txt")
# Teacher at the 68 ms tick: steer a point 11 cm ahead of the axle (5-8 cm at 25 ms). Grid at run25 timing, 20 runs
# per track: 0.05 m -> 14.7 %, 0.08 -> ~12 %, 0.11 -> 8.5 %, 0.14 -> 17 %, 0.17+ -> 24 % crashes.
TEACHER = ["--t-ref", "0.11", "--t-look", "0.04"]


def workdir(name, model=None):
    d = tune.workdir("NNMap", name, OVERRIDES)
    if model:
        shutil.copy(model, os.path.join(d, "best_nnmap_model.txt"))
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("what", choices=["teacher", "train", "eval", "bench"])
    ap.add_argument("--seed", type=int, default=51)
    ap.add_argument("--model", default=OUT)
    ap.add_argument("--trials", type=int, default=20)
    a = ap.parse_args()
    exe = tune.build_train("NNMap")
    env = dict(os.environ, OMP_NUM_THREADS=tune.THREADS)
    if a.what == "teacher":
        d = workdir("r25_teacher")
        subprocess.run([exe, "--phase", "teacher", "--trials", str(a.trials)] + TEACHER, cwd=d, env=env)
    elif a.what == "train":
        d = workdir("r25_train")
        subprocess.run([exe, "--phase", "dagger", "--resume", "none", "--iters", "6", "--episodes", "8", "--rec-every", "1",
                        "--cap", "600000", "--seed", str(a.seed), "--out", "run25.txt"] + TEACHER, cwd=d, env=env, check=True)
        shutil.copy(os.path.join(d, "run25.txt"), OUT)
        print("wrote", os.path.relpath(OUT, ROOT))
    elif a.what == "eval":
        d = workdir("r25_eval", a.model)
        subprocess.run([exe, "--phase", "eval", "--trials", str(a.trials), "--model", "best_nnmap_model.txt"], cwd=d, env=env)
    else:
        W = sorted({t for t in tune.track_sets("NN")[0] if t.startswith("w20_")})
        for f in ("NNMap", "NN", "PID", "LineFit"):
            d = tune.workdir(f, "r25_bench_" + f, OVERRIDES)
            if f == "NNMap":
                shutil.copy(a.model, os.path.join(d, "best_nnmap_model.txt"))
            rows, _ = tune.run(f, d, "all", a.trials, (0.0, 1.0))
            w, _ = tune.run(f, d, ",".join(W), a.trials, (0.0, 1.0))
            print(f"{f:8} all tracks: 0x {tune.crash_pct(rows, 0.0):5.1f} %  1x {tune.crash_pct(rows, 1.0):5.1f} %   |   "
                  f"20 cm errors/gaps: 0x {tune.crash_pct(w, 0.0):5.1f} %  1x {tune.crash_pct(w, 1.0):5.1f} %", flush=True)


if __name__ == "__main__":
    main()
