#!/usr/bin/env python3
"""glitch14.py - retrain a controller at the REAL robot's settings (15 Nov 2026):

    68 ms control tick, 0.03 m/s wheel step per tick, 44 ms ToF reading-age spread (firmware robot_fw_run25_nnmap)
    + the new ToF glitch filter: hold a jump for at most 2 readings (tof_glitch_max_hold_s 0.14; was 2.0 = wall gaps,
      which the real tracks do not have: a jump lasting 3+ readings is a real turn or opening)

    python tools/exp/glitch14.py run PID|LineFit|LineFitHough|NN|NNMap

Changes the controller folder's sim_config.txt / error_params.txt IN PLACE (meant for a throw-away checkout on
Kaggle / GitHub Actions), benchmarks the committed model, trains (resumed: a result is kept only if it is better),
benchmarks again. NN-map starts from the run25 model (the one in the firmware) and is refined by DAgger.
Results: docs/results/glitch14/<ctrl>_before.md, <ctrl>_after.md, <ctrl>_model.txt, <ctrl>.log.
TRAIN_GENS / TRAIN_MINUTES (env) bound the GA / NN budgets so a 6 h GitHub Actions job finishes.
"""
import os
import shutil
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "tune"))
import tune  # noqa: E402

OUT = os.path.join(ROOT, "docs", "results", "glitch14")
ROBOT = {"sim_config.txt": {"control_period_s": "0.068"},
         "error_params.txt": {"steer_max_step": "0.03", "tof_latency_jitter_s": "0.044", "tof_glitch_max_hold_s": "0.14"}}
TEACHER = ["--t-ref", "0.11", "--t-look", "0.04"]  # tools/nnmap_run25.py (teacher tuned at 68 ms)


def sh(cmd, log):
    print("+", " ".join(cmd), flush=True)
    with open(log, "a") as f:
        p = subprocess.run(cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        f.write(p.stdout)
    print(p.stdout[-2500:], flush=True)
    return p.returncode


def bench(ctrl, tag, log):
    sh([sys.executable, "tools/train.py", "bench", ctrl, "--trials", os.environ.get("BENCH_TRIALS", "20")], log)
    src = os.path.join(ROOT, "docs", "results", "narrow", f"bench_{ctrl}.md")
    if os.path.exists(src):
        shutil.copy(src, os.path.join(OUT, f"{ctrl}_{tag}.md"))


def main():
    if len(sys.argv) != 3 or sys.argv[1] != "run" or sys.argv[2] not in tune.MODEL:
        sys.exit(__doc__)
    ctrl = sys.argv[2]
    os.makedirs(OUT, exist_ok=True)
    log = os.path.join(OUT, ctrl + ".log")
    for f, kv in ROBOT.items():  # the robot's settings, in this checkout only
        for k, v in kv.items():
            tune.set_key(os.path.join(ROOT, ctrl, f), k, v)
    model = os.path.join(ROOT, ctrl, tune.MODEL[ctrl])
    if ctrl == "NNMap":
        shutil.copy(os.path.join(ROOT, "NNMap", "best_nnmap_model_run25.txt"), model)  # the firmware's NN-map
    bench(ctrl, "before", log)
    if ctrl == "NNMap":
        exe = tune.build_train("NNMap")
        d = tune.workdir("NNMap", "g14_train")
        shutil.copy(model, os.path.join(d, "start.txt"))
        env = dict(os.environ, OMP_NUM_THREADS=tune.THREADS)
        subprocess.run([exe, "--phase", "dagger", "--resume", "start.txt", "--iters", "6", "--episodes", "8", "--rec-every", "1",
                        "--cap", "600000", "--seed", "14", "--out", "out.txt"] + TEACHER, cwd=d, env=env)
        if os.path.exists(os.path.join(d, "out.txt")):
            shutil.copy(os.path.join(d, "out.txt"), model)
    else:
        args = [sys.executable, "tools/train.py", ctrl, "--resume", "--gens", os.environ.get("TRAIN_GENS", "60")]
        if ctrl == "NN":
            args += ["--minutes", os.environ.get("TRAIN_MINUTES", "120")]
        sh(args, log)
    shutil.copy(model, os.path.join(OUT, f"{ctrl}_model.txt"))
    bench(ctrl, "after", log)
    print("results in", os.path.relpath(OUT, ROOT))


if __name__ == "__main__":
    main()
