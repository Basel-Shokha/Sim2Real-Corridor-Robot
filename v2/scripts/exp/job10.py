#!/usr/bin/env python3
"""job10.py - JOB 10: steering output + controller-chosen speed (simulator only), and the NN input ablation (B2).

    python tools/exp/job10.py nn VARIANT [...]   # old NN variants: base | b1 | tof | prevtof | prevcmd
    python tools/exp/job10.py speed PID|LineFit  # speed law vs none, the same GA budget
Results: docs/results/steer_speed/<name>.json + model files. NN-map's [v_min, top] variants: nnmap_variants.py vmin03/06/09.

NN variants (NN/Brain.hpp in_mode / out_mode):
  base    3 ToF + 2 encoders -> 2 wheel speeds (today's network, retrained the same way)
  b1      3 ToF + 2 encoders -> speed = v_min + (top - v_min) sigmoid, turn = omega_max tanh (B1; v_min mutated by the GA)
  tof     3 ToF only -> wheels                    prevtof  + the previous tick's 3 ToF -> wheels
  prevcmd + the previous wheel command -> wheels
Training (same for all): imitation of the trained PID (tools/imitate: PID drives the 72 real-width tracks, 20 episodes
each, then 3 DAgger rounds where the network drives and the PID labels), then the GA (NN/train.cpp) for --gens
generations; the better of the two by crash % on the training tracks (1x, seed 7) is kept; report seeds 0/1/2.
Speed law: from the committed model, GA --gens generations with and without the speed law (k_slow, k_slow_d, v_min start
at 0.5 / 0.05 / 0.06 m/s for PID, 0.15 / 0.02 / 0.06 for LineFit).
"""
import argparse
import json
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402
import job245_train as J  # noqa: E402

OUT = os.path.join(C.RESULTS, "steer_speed")
NNV = {"base": (0, 0), "b1": (0, 1), "tof": (1, 0), "prevtof": (2, 0), "prevcmd": (3, 0)}
FW = os.path.join(C.ROOT, "sim", "firmware", "robot_fw")


def _imit_exe(kind, folder):
    src = os.path.join(C.ROOT, "scripts", "imitate", "imitate.cpp")
    exe = os.path.join(tune.WORK, "bin", f"imitate_{kind}")
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    flag = "-DIMITATE_COLLECT" if kind == "collect" else "-DIMITATE_FIT"
    return tune._build_if_changed(exe, tune._deps(folder, src), ["g++", "-O2", "-std=c++17", "-fopenmp", flag, "-I.", "-I" + FW, src, "-o", exe],
                                  os.path.join(C.ROOT, "sim", folder))


def save(name, res, model, info):
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, f"model_{name}.txt"), "w").write(model)
    keys = ("crash", "std", "ci", "n", "finish_s", "speed", "he_std", "lat_std", "seeds")
    json.dump({"res": {f"{m:g}": {k: res[m][k] for k in keys} for m in C.MULTS}, "info": info},
              open(os.path.join(OUT, f"{name}.json"), "w"), indent=1)
    print(C.summary_line(name, res) + f" | speed {res[1.0]['speed']:.3f} m/s", info, flush=True)


def cmd_nn(names, a):
    env = dict(os.environ, OMP_NUM_THREADS=tune.THREADS)
    dp = tune.workdir("PID", "j10_collect", J.OV)
    data = os.path.join(dp, "imitate_data.csv")
    if not os.path.exists(data):
        subprocess.run([_imit_exe("collect", "PID"), data, str(a.episodes)], cwd=dp, check=True, env=env)
    for n in names:
        t0 = time.time()
        im, om = NNV[n]
        d = tune.workdir("NN", f"j10_{n}", J.OV)
        out = os.path.join(d, "imit.txt")
        subprocess.run([_imit_exe("fit", "NN"), data, out, "3", str(im), str(om)], cwd=d, check=True,
                       env=dict(env, IMITATE_PID_DIR=os.path.join(C.ROOT, "sim", "PID")))
        imit = open(out).read()
        c0 = J.score_sel("NN", f"j10sel_{n}_im", imit)
        ga_text, curve, _ = J.ga("NN", f"j10_{n}", imit, a.gens)
        c1 = J.score_sel("NN", f"j10sel_{n}_ga", ga_text)
        win = ga_text if c1 <= c0 else imit
        res = C.evaluate("NN", f"j10fin_{n}", win, trials=a.trials)
        save(f"nn_{n}", res, win, dict(in_mode=im, out_mode=om, imitation_sel=c0, ga_sel=c1, chose="GA" if c1 <= c0 else "imitation",
                                       minutes=round((time.time() - t0) / 60, 1)))


def cmd_speed(names, a):
    for folder in names:
        cur = open(os.path.join(C.ROOT, "sim", folder, tune.MODEL[folder])).read()
        law = "k_slow 0.5\nk_slow_d 0.05\nv_min 0.06\n" if folder == "PID" else "k_slow 0.15\nk_slow_d 0.02\nv_min 0.06\n"
        for tag, start in (("fixed", cur), ("law", cur.replace("track_width", law + "track_width"))):
            t0 = time.time()
            text, curve, _ = J.ga(folder, f"j10s_{folder}_{tag}", start, a.gens)
            c0, c1 = J.score_sel(folder, f"j10ss_{folder}_{tag}_0", start), J.score_sel(folder, f"j10ss_{folder}_{tag}_1", text)
            win = text if c1 <= c0 else start
            res = C.evaluate(folder, f"j10sf_{folder}_{tag}", win, trials=a.trials)
            save(f"{folder.lower()}_{tag}", res, win, dict(start_sel=c0, ga_sel=c1, chose="GA" if c1 <= c0 else "start",
                                                          minutes=round((time.time() - t0) / 60, 1), model=" ".join(win.split()[2:])))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["nn", "speed"])
    ap.add_argument("names", nargs="+")
    ap.add_argument("--gens", type=int, default=15)
    ap.add_argument("--episodes", type=int, default=20)
    ap.add_argument("--trials", type=int, default=10)
    a = ap.parse_args()
    globals()["cmd_" + a.cmd](a.names, a)
