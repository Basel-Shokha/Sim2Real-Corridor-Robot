#!/usr/bin/env python3
"""typical118.py - every FINAL controller's typical crash at the 118 mm / 36 ms setup (tools/exp/startrule.py SETUP), as
typical36.py, plus the same crash re-recorded "faster x1.5" (battery_v x1.5, exp_wheel_max_mps 0.234, --top-speed 0.234).
-> docs/results/at118/typical_crashes.{json,md} + replays/*.html

    python tools/exp/typical118.py

Data: the section-track runs of docs/results/startrule/failure/<label>/ (59 tracks x 3 seeds x 20 runs, 1x) of the models now
installed (the start-rule retrains, NN 5-8-2 and NN-map unchanged). Worst type / worst track / typical crash / replay seed:
as typical36.py. The x1.5 recording uses the same seed, so it is the same run (spawn, noise) at the faster speed.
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
import startrule as SR  # noqa: E402
import failure_analysis as FA  # noqa: E402
import typical36 as TY  # noqa: E402

R = C.RESULTS
OUT = os.path.join(R, "at118")
FAIL = os.path.join(R, "startrule", "failure")
# name -> (startrule label, failure folder)
FINAL = {"PID": "PID @new", "LineFit": "LineFit @new", "LineFit-Hough": "LineFit-Hough @new",
         "LineFit-RANSAC": "LineFit-RANSAC @new", "NN-LineFit": "NN-LineFit @new",
         "NN 5-8-2": "NN 5-8-2 @baseline", "NN-map": "NN-map @baseline"}
BATT = 8.05  # error_params.txt battery_v
FAST = {"error_params.txt": {"battery_v": round(1.5 * BATT, 4), "exp_wheel_max_mps": 0.234}}
TOP_FAST = 0.234


def merge(a, b):
    return {f: {**a.get(f, {}), **b.get(f, {})} for f in set(a) | set(b)}


def main():
    SR.install_into_classic()  # fix_track (118 mm) in every work folder model
    os.makedirs(os.path.join(OUT, "replays"), exist_ok=True)
    res = {}
    for name, lab in FINAL.items():
        folder, defs_l, model, ov, _ = SR.MODELS[lab]
        defs = {d[2:].split("=")[0]: d.split("=")[1] for d in defs_l}
        d = os.path.join(FAIL, re.sub(r"[^A-Za-z0-9]+", "_", lab).strip("_"))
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
        FA.CTRL = {name: (folder, model, defs)}
        exe = FA.record_exe(name)
        mfile = os.path.basename(FA.tune.MODEL[folder])
        slug = re.sub(r"[^A-Za-z0-9]+", "_", name)
        recs = {}
        for kind, ovr, extra in (("normal", ov, []), ("fast_x1.5", merge(ov, FAST), ["--top-speed", str(TOP_FAST)])):
            FA.OVR = {name: ovr}
            wd = FA.workdir(name, None, "_typ118_" + kind)
            html = os.path.join(OUT, "replays", f"{slug}__{t}_{kind}.html")
            subprocess.run([exe, "--track", "failure/" + t, "--seed", str(seed), "--perturb", "--model", mfile, "--out", html] + extra,
                           cwd=wd, capture_output=True, text=True, check=True)
            D = FA.replay_data(html)
            rec_t = D["ticks"][-1][0] + D["meta"]["dt"]
            recs[kind] = dict(replay=os.path.relpath(html, C.ROOT), outcome=D["meta"]["outcome"], end_t=round(rec_t, 3))
        res[name] = dict(label=lab, worst_type=dict((k, n) for k, n, _ in FA.TYPES)[wt], type_crash_1x=round(100 * rate(wt), 1),
                         track=t, track_crash_1x=f"{agg[(lab, t, 1.0)][1]}/{agg[(lab, t, 1.0)][0]}", eval_seed=int(c["seed"]),
                         trial=int(c["trial"]), record_seed=seed, start_pose=TY.spawn(t), crash_t=float(c["time_s"]),
                         crash_xy=[float(c["x"]), float(c["y"])], cause=c["cause"], model=os.path.relpath(model, C.ROOT),
                         reproduced=recs["normal"]["outcome"] == "CRASHED" and abs(recs["normal"]["end_t"] - float(c["time_s"])) < 0.04,
                         recordings=recs)
        print(name, res[name], flush=True)
    json.dump(res, open(os.path.join(OUT, "typical_crashes.json"), "w"), indent=1)
    L = ["# Typical crash per controller (118 mm, 36 ms, final models)", "",
         "Worst section type at 1x, its worst track, the crash nearest the median crash place; re-recorded normal and "
         "\"faster x1.5\" (battery_v x1.5 = %.3f V, exp_wheel_max_mps 0.234, --top-speed 0.234), same seed." % (1.5 * BATT), "",
         "| controller | worst type (1x crash) | track (crashes) | crash t / cause | normal replay | x1.5 replay |", "|---|---|---|---|---|---|"]
    for n, r in res.items():
        nr, fr = r["recordings"]["normal"], r["recordings"]["fast_x1.5"]
        L.append(f"| {n} | {r['worst_type']} ({r['type_crash_1x']} %) | {r['track']} ({r['track_crash_1x']}) | {r['crash_t']:.2f} s, "
                 f"{r['cause']} | {nr['outcome']} {nr['end_t']:.2f} s{' (reproduced)' if r['reproduced'] else ''} | {fr['outcome']} {fr['end_t']:.2f} s |")
    open(os.path.join(OUT, "typical_crashes.md"), "w").write("\n".join(L) + "\n")


if __name__ == "__main__":
    main()
