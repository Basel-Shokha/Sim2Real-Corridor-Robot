#!/usr/bin/env python3
"""nnmap_full0x.py - NN-map on ALL 82 tracks (80 training + 2 held-out of tune.track_sets), no noise (0x), 3 seeds x 20 runs.

    python tools/exp/nnmap_full0x.py run [LABEL...]    # -> docs/results/nnmap_36ms/full0x/{per_track,crashes}_<label>.csv
    python tools/exp/nnmap_full0x.py report            # per-track table + crash places (clustered) -> full0x/README.md

The same run as the earlier "118 crashes out of 4 920 runs (82 tracks)" of the previous main model (reproduced: 118 / 4 920
with that model at the 25 ms default), now with evalrun --crashlog for the crash positions. Labels:
  "new 36ms"  NNMap/best_nnmap_model.txt (the 36 ms model) at its own timing (nnmap_36ms.T36)
  "prev 25ms" the previous main model (git 5efe51b) at the simulator default (25 ms)
"""
import csv
import math
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402
from nnmap_36ms import T36, slug  # noqa: E402

OUT = os.path.join(C.RESULTS, "nnmap_36ms", "full0x")
PREV = os.path.join(OUT, "prev_model_25ms.txt")
MODELS = {"new 36ms": (os.path.join(C.ROOT, "NNMap", "best_nnmap_model.txt"), T36), "prev 25ms": (PREV, {})}
TRIALS = 20


def tracks():
    a, b = tune.track_sets("NNMap")
    return a + b


def cmd_run(labels):
    os.makedirs(OUT, exist_ok=True)
    if not os.path.exists(PREV):
        open(PREV, "w").write(subprocess.check_output(["git", "show", "5efe51b:NNMap/best_nnmap_model.txt"], cwd=C.ROOT, text=True))
    for lab in labels:
        model, ov = MODELS[lab]
        d = tune.workdir("NNMap", "full0x_" + slug(lab), ov, open(model).read())
        rows, xrows = [], []
        for s in C.SEEDS:
            cmd = [tune.build("NNMap"), "--tracks", ",".join(tracks()), "--trials", str(TRIALS), "--mults", "0", "--model",
                   tune.MODEL["NNMap"], "--nocap", "--seed0", str(s), "--breakdown", "--crashlog"]
            p = subprocess.run(cmd, cwd=d, capture_output=True, text=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS), check=True)
            for ln in p.stdout.splitlines():
                t = ln.split(",")
                if t[0] == "R":
                    rows.append([t[1], s, int(t[3]), int(t[4])])
                elif t[0] == "X":
                    xrows.append([t[1], s] + t[2:])
        C.write_csv(os.path.join(OUT, f"per_track_{slug(lab)}.csv"), ["track", "seed", "runs", "crashes"], rows)
        C.write_csv(os.path.join(OUT, f"crashes_{slug(lab)}.csv"), ["track", "seed", "mult", "trial", "time_s", "x", "y", "theta_deg", "cause"], xrows)
        print(lab, sum(r[3] for r in rows), "/", sum(r[2] for r in rows), flush=True)


def places(lab, radius=0.05):
    """Crashes grouped per track into places: a crash joins a place if within `radius` m of its first crash."""
    out = []
    for r in csv.DictReader(open(os.path.join(OUT, f"crashes_{slug(lab)}.csv"))):
        x, y = float(r["x"]), float(r["y"])
        for pl in out:
            if pl["track"] == r["track"] and math.hypot(x - pl["x"], y - pl["y"]) < radius:
                pl["n"] += 1; pl["xs"].append(x); pl["ys"].append(y); pl["causes"].append(r["cause"]); pl["t"].append(float(r["time_s"]))
                break
        else:
            out.append(dict(track=r["track"], x=x, y=y, n=1, xs=[x], ys=[y], causes=[r["cause"]], t=[float(r["time_s"])]))
    for pl in out:
        pl["x"] = sum(pl["xs"]) / pl["n"]; pl["y"] = sum(pl["ys"]) / pl["n"]
    return sorted(out, key=lambda p: -p["n"])


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    if a[0] == "run":
        cmd_run(a[1:] or list(MODELS))
