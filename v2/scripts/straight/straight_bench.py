#!/usr/bin/env python3
"""straight_bench.py - straight-corridor benchmark of every controller AS TRAINED (no retraining).

    python tools/gen_straight_tracks.py                 # the 20 tracks (tracks/straight/)
    python tools/straight/straight_bench.py run  [--tick 25|68] [--only METHOD,...]
    python tools/straight/straight_bench.py traj [--tick 25]   # one example run per method (20 cm, errors, 1x)
    python tools/straight/straight_report.py            # README tables + plots in docs/results/straight/

Budget = the main benchmark (tools/exp/common.py): 3 evaluation seeds (--seed0 0/1/2) x 10 runs per track, noise 0x / 1x
/ 2x on every track; trial 0 of seed 0 uses the track file's start, all other runs a random crooked start (Spawn.hpp,
the same draw for every controller). Raw per-run results: docs/results/straight/runs_<tick>ms.csv.

Ticks: 25 ms = each folder's sim_config.txt (control_period_s 0.025, firmware/robot_fw). 68 ms = the clocks of
firmware/robot_fw_run25_nnmap (tools/nnmap_run25.py OVERRIDES); there NN-map uses its 68 ms model
(NNMap/best_nnmap_model_run25.txt), every other controller its normal model (no 68 ms model exists for them).
"""
import argparse
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "scripts", "tune"))
sys.path.insert(0, os.path.join(ROOT, "scripts"))
import subprocess  # noqa: E402
import tune  # noqa: E402
import nnmap_run25  # noqa: E402

OUT = os.path.join(ROOT, "results", "straight")
NM = os.path.join(ROOT, "results", "nnmap_models")
SEEDS, TRIALS, MULTS = (0, 1, 2), 10, (0.0, 1.0, 2.0)
WIDTHS = (18, 20, 25, 30, 40)
TRACKS = [f"straight/s{w}_{k}{r}" for w in WIDTHS for k in ("perfect", "err") for r in ("", "_rev")]
# label -> (folder, compile defines, model file (None = the folder's committed model))
METHODS = {
    "PID": ("PID", ["-DCTRL_PID"], None),
    "LineFit": ("LineFit", ["-DCTRL_LINEFIT"], None),
    "LineFit-Hough": ("LineFitHough", ["-DCTRL_LINEFIT"], None),
    "NN 5-8-2": ("NN", ["-DCTRL_NN"], None),
    "NN-LineFit": ("NNMap", ["-DCTRL_NNMAP", "-DNNLF=1"], os.path.join(NM, "nnlf.txt")),
    "NN-map": ("NNMap", ["-DCTRL_NNMAP"], None),
    "NN-map wide": ("NNMap", ["-DCTRL_NNMAP", "-DNNMAP_H1=32", "-DNNMAP_H2=32"], os.path.join(NM, "wide.txt")),
}
COLS = ["method", "tick_ms", "seed", "track", "width_cm", "walls", "mult", "trial", "crash", "finish", "cause", "time_s",
        "nav_ticks", "sum_abs_lat_mm", "sum_lat2", "sum_he2", "progress_m", "settle_s", "sum_abs_he_deg"]  # v2: + sum |heading err|


def exe(label):
    folder, defs, _ = METHODS[label]
    tag = label.replace(" ", "_").replace("-", "_")
    e = os.path.join(tune.WORK, "bin", f"straightrun_{tag}")
    os.makedirs(os.path.dirname(e), exist_ok=True)
    src = os.path.join(HERE, "straightrun.cpp")
    return tune._build_if_changed(e, tune._deps(folder, src), ["g++", "-std=c++17", "-O3", "-fopenmp"] + defs + ["-I.", src, "-o", e],
                                  os.path.join(ROOT, "sim", folder))


# Starts: as far off-centre and as crooked as fits (the user's rule), instead of the main benchmark's 20 mm margin and
# half the lateral room (with those, every 18 cm start is straight and centred). Margin 10 mm = the track generator's
# spawn rule (gen_narrow_tracks.SPAWN_MARGIN); heading cap 30 deg and |heading| >= 1/3 of the largest that fits stay.
START = {"spawn_margin_m": "0.010", "spawn_lateral_random_frac": "1.0"}


def workdir(label, tick):
    folder, _, model = METHODS[label]
    ov = {f: dict(kv) for f, kv in (nnmap_run25.OVERRIDES if tick == 68 else {}).items()}
    ov.setdefault("error_params.txt", {}).update(START)
    if tick == 68 and label == "NN-map":
        model = nnmap_run25.OUT
    d = tune.workdir(folder, f"straight_{tick}_{label.replace(' ', '_')}", ov, open(model).read() if model else None)
    return d, tune.MODEL[folder]


def call(label, tick, args):
    d, model = workdir(label, tick)
    p = subprocess.run([exe(label), "--model", model] + args, cwd=d, capture_output=True, text=True,
                       env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    if p.returncode:
        raise SystemExit(f"{label}: {p.stderr}")
    return p.stdout.splitlines()


def run(tick, only):
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, f"runs_{tick}ms.csv")
    old = []
    if os.path.exists(path):  # keep the rows of methods not re-run now
        old = [r for r in csv.DictReader(open(path)) if only and r["method"] not in only]
    rows = [[r[c] for c in COLS] for r in old]
    for label in METHODS:
        if only and label not in only:
            continue
        for s in SEEDS:
            for ln in call(label, tick, ["--tracks", ",".join(TRACKS), "--trials", str(TRIALS),
                                         "--mults", ",".join(f"{m:g}" for m in MULTS), "--seed0", str(s)]):
                t = ln.split(",")
                if t[0] != "P":
                    continue
                name = t[1]
                w = int(name.split("/s")[1].split("_")[0])
                walls = "errors" if "_err" in name else "perfect"
                rows.append([label, tick, s, name, w, walls] + t[2:])
            print(f"{tick} ms {label}: seed {s} done", flush=True)
        with open(path, "w", newline="") as f:  # after every method: partial results survive
            wr = csv.writer(f); wr.writerow(COLS); wr.writerows(rows)
    print("wrote", os.path.relpath(path, ROOT))


# track, noise, seed0, trial: a random crooked start, the same for every method; a typical run (2 of 7 methods crash,
# the 20 cm / errors / 1x average is 1-2 of 7). The FULL track list is passed: the start draw depends on the track's index.
TRAJ = ("straight/s20_err", 1.0, 0, 2)


def traj(tick):
    tr, m, s, k = TRAJ
    path = os.path.join(OUT, f"traj_{tick}ms.csv")
    with open(path, "w", newline="") as f:
        wr = csv.writer(f)
        wr.writerow(["kind", "method", "a", "b", "c", "d", "e", "crash"])  # X: t, x, y, lat_mm, theta | Y: wall x1, y1, x2, y2
        for label in METHODS:
            out = call(label, tick, ["--tracks", ",".join(TRACKS), "--trials", str(k + 1), "--mults", f"{m:g}", "--seed0", str(s),
                                     "--dump", f"{tr},{m:g},{k}"])
            crash = next(ln.split(",")[4] for ln in out if ln.startswith(f"P,{tr},") and ln.split(",")[3] == str(k))
            for ln in out:
                t = ln.split(",")
                if t[0] in ("X", "Y"):
                    wr.writerow([t[0], label] + t[1:] + [""] * (5 - len(t[1:])) + [crash])
    print("wrote", os.path.relpath(path, ROOT))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("what", choices=["run", "traj"])
    ap.add_argument("--tick", type=int, default=25, choices=(25, 68))
    ap.add_argument("--only", default="")
    a = ap.parse_args()
    only = [x for x in a.only.split(",") if x]
    run(a.tick, only) if a.what == "run" else traj(a.tick)
