#!/usr/bin/env python3
"""typical36.py - every controller's TYPICAL crash on its WORST section type at 1x, at the 36 ms tick, re-recorded with
record.cpp to check that it replays exactly. -> docs/results/at36/typical_crashes.{json,md} + replays/*.html

    python tools/exp/typical36.py

Data: the 36 ms section-track runs (failure_analysis.py eval, 59 tracks x 3 seeds x 20 runs at 1x):
docs/results/classic_36ms/failure/<label>/ for PID, LineFit, LineFit-Hough, LineFit-RANSAC (the 36 ms retrained model),
NN 5-8-2, and docs/results/nnmap_36ms/failure/ (label "new 36ms") for NN-map.
Worst type = highest 1x crash % (failure_analysis.TYPES). Worst track = that type's track with the highest 1x crash %.
Typical crash = the crash whose position is closest to the median crash position on that track (as cmd_replays).
Replay seed = 2000 + S x 100003 + k (evalrun --fixed-spawn --seed0 S, trial k, 1x).
"""
import csv
import json
import math
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import failure_analysis as FA  # noqa: E402
from nnmap_36ms import T36  # noqa: E402

R = C.RESULTS
OUT = os.path.join(R, "at36")
P = lambda *a: os.path.join(C.ROOT, *a)  # noqa: E731
# controller -> (results folder, label in it, sim folder, model file, compile defines)
CTRL = {
    "PID": (os.path.join(R, "classic_36ms", "failure", "PID_36ms"), "PID @36ms", "PID", P("PID", "best_pid_model_constspeed.txt"), {}),
    "LineFit": (os.path.join(R, "classic_36ms", "failure", "LineFit_36ms"), "LineFit @36ms", "LineFit", P("LineFit", "best_linefit_model_constspeed.txt"), {}),
    "LineFit-Hough": (os.path.join(R, "classic_36ms", "failure", "LineFit_Hough_36ms"), "LineFit-Hough @36ms", "LineFitHough",
                      P("LineFitHough", "best_linefit_model_constspeed.txt"), {}),
    "LineFit-RANSAC": (os.path.join(R, "classic_36ms", "failure", "LineFit_RANSAC_36ms_retrained"), "LineFit-RANSAC @36ms retrained", "LineFit",
                       P("LineFit", "best_linefit_model_ransac_constspeed.txt"), {}),
    "NN 5-8-2": (os.path.join(R, "classic_36ms", "failure", "NN_5_8_2_36ms"), "NN 5-8-2 @36ms", "NN", P("NN", "best_robot_model.txt"), {}),
    "NN-map": (os.path.join(R, "nnmap_36ms", "failure"), "new 36ms", "NNMap", P("NNMap", "best_nnmap_model.txt"), {}),
}


def spawn(track):
    for ln in open(P("tracks", "failure", track + ".track")):
        t = ln.split()
        if t and t[0] == "spawn":
            return [float(v) for v in t[1:4]]


def main():
    os.makedirs(os.path.join(OUT, "replays"), exist_ok=True)
    res = {}
    for name, (d, lab, folder, model, defs) in CTRL.items():
        FA.OUT = d
        agg = FA.load_per_track()
        pt = FA.per_type(agg)
        rate = lambda k: pt[(lab, k, 1.0)][1] / max(1, pt[(lab, k, 1.0)][0])  # noqa: E731
        types = [k for k, _, _ in FA.TYPES if (lab, k, 1.0) in pt]
        wt = max(types, key=rate)
        rx = dict((k, rx) for k, _, rx in FA.TYPES)[wt]
        tr = [t for (c, t, m) in agg if c == lab and m == 1.0 and re.search(rx, t)]
        t = max(sorted(tr), key=lambda t: agg[(lab, t, 1.0)][1] / max(1, agg[(lab, t, 1.0)][0]))
        X = [r for r in csv.DictReader(open(os.path.join(d, "crashes.csv")))
             if r["controller"] == lab and r["track"] == t and float(r["mult"]) == 1.0 and float(r["time_s"]) > FA.T0]
        mx = sorted(float(r["x"]) for r in X)[len(X) // 2]
        my = sorted(float(r["y"]) for r in X)[len(X) // 2]
        c = min(X, key=lambda r: math.hypot(float(r["x"]) - mx, float(r["y"]) - my))
        seed = 2000 + int(c["seed"]) * 100003 + int(c["trial"])
        # replay check: the same work folder setup as the evaluation (T36 overrides, this model)
        FA.CTRL = {name: (folder, model, defs)}
        FA.OVR = {name: T36}
        wd = FA.workdir(name, None, "_typ36")
        exe = FA.record_exe(name)
        html = os.path.join(OUT, "replays", f"{re.sub(r'[^A-Za-z0-9]+', '_', name)}__{t}_36ms.html")
        mfile = os.path.basename(FA.tune.MODEL[folder])
        subprocess.run([exe, "--track", "failure/" + t, "--seed", str(seed), "--perturb", "--model", mfile, "--out", html],
                       cwd=wd, capture_output=True, text=True, check=True)
        D = FA.replay_data(html)
        rec_t = D["ticks"][-1][0] + D["meta"]["dt"]
        res[name] = dict(worst_type=dict((k, n) for k, n, _ in FA.TYPES)[wt], type_crash_1x=round(100 * rate(wt), 1),
                         track=t, track_crash_1x=f"{agg[(lab, t, 1.0)][1]}/{agg[(lab, t, 1.0)][0]}", eval_seed=int(c["seed"]),
                         trial=int(c["trial"]), record_seed=seed, start_pose=spawn(t), crash_t=float(c["time_s"]),
                         crash_xy=[float(c["x"]), float(c["y"])], cause=c["cause"], model=os.path.relpath(model, C.ROOT),
                         folder=folder, model_name_in_folder=mfile, replay=os.path.relpath(html, C.ROOT),
                         replay_outcome=D["meta"]["outcome"], replay_crash_t=round(rec_t, 3),
                         reproduced=D["meta"]["outcome"] == "CRASHED" and abs(rec_t - float(c["time_s"])) < 0.04)
        print(name, res[name], flush=True)
    json.dump(res, open(os.path.join(OUT, "typical_crashes.json"), "w"), indent=1)


if __name__ == "__main__":
    main()
