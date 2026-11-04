#!/usr/bin/env python3
"""tune.py - crash-rate experiments on the real-robot simulation (Nov 2026 batch).

Every experiment builds tools/tune/evalrun.cpp for the controller folder it needs, prepares a work directory per
variant (the folder's config files + tracks, with key overrides and a model file), runs evalrun there and writes
CSV (+ PNG plots) to docs/results/.

  python tools/tune/tune.py breakdown            # 1: per-track crash % and crash causes, all three controllers
  python tools/tune/tune.py pid-grid             # 2: PID grid search, selected by crash rate (1x and 2x)
  python tools/tune/tune.py pid-ga               # 2: GA from the best grid point, every checkpoint scored by crash rate
  python tools/tune/tune.py lf-grid              # 2: LineFit k_heading x k_center x window_m grid
  python tools/tune/tune.py lf-ga                # 2: LineFit GA from the best grid point
  python tools/tune/tune.py window-sweep         # 3: LineFit crash rate vs window (metres of wall)
  python tools/tune/tune.py fallback             # 4: LineFit with / without the PID fallback
  python tools/tune/tune.py speed-sweep          # 5: crash rate vs cruise speed, all three

Selection score (items 2): crash % at 1x + crash % at 2x, over training + held-out tracks together (ties: 1x).
"""
import itertools
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(ROOT, "docs", "results")
WORK = os.environ.get("TUNE_WORK") or os.path.join(tempfile.gettempdir(), "tune_work")
DEF = {"NN": "CTRL_NN", "PID": "CTRL_PID", "LineFit": "CTRL_LINEFIT"}
MODEL = {"NN": "best_robot_model.txt", "PID": "best_pid_model.txt", "LineFit": "best_linefit_model.txt"}
THREADS = os.environ.get("OMP_NUM_THREADS", str(os.cpu_count() or 4))


def build(folder):
    exe = os.path.join(WORK, "bin", f"evalrun_{folder}")
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    src = os.path.join(ROOT, "tools", "tune", "evalrun.cpp")
    deps = [src] + [os.path.join(ROOT, folder, f) for f in os.listdir(os.path.join(ROOT, folder)) if f.endswith(".hpp")]
    if not os.path.exists(exe) or any(os.path.getmtime(d) > os.path.getmtime(exe) for d in deps):
        subprocess.run(["g++", "-std=c++17", "-O3", "-fopenmp", f"-D{DEF[folder]}", "-I.", src, "-o", exe],
                       cwd=os.path.join(ROOT, folder), check=True)
    return exe


def set_key(path, key, value):
    """Replaces 'key ...' in a key/value text file (or appends it). Comments after the value are dropped."""
    lines = open(path, encoding="utf-8-sig").read().splitlines() if os.path.exists(path) else []
    out, done = [], False
    for ln in lines:
        t = ln.split()
        if t and t[0] == key and not done:
            out.append(f"{key} {value}")
            done = True
        else:
            out.append(ln)
    if not done:
        out.append(f"{key} {value}")
    open(path, "w", encoding="utf-8").write("\n".join(out) + "\n")


def workdir(folder, name, overrides=None, model_text=None):
    """overrides: {file: {key: value}}. Returns the prepared directory."""
    d = os.path.join(WORK, folder, name)
    if os.path.exists(d):
        shutil.rmtree(d)
    os.makedirs(d)
    src = os.path.join(ROOT, folder)
    for f in os.listdir(src):
        if f.endswith(".txt"):
            shutil.copy(os.path.join(src, f), d)
    os.symlink(os.path.join(src, "tracks"), os.path.join(d, "tracks"))
    for f, kv in (overrides or {}).items():
        for k, v in kv.items():
            set_key(os.path.join(d, f), k, v)
    if model_text is not None:
        open(os.path.join(d, MODEL[folder]), "w").write(model_text)
    return d


def run(folder, d, tracks="all", trials=20, mults=(1, 2), breakdown=False):
    """Returns (rows, causes): rows {(track, mult): (trials, crashes, finishes, mean_t)}, causes {(track, mult, cause): n}."""
    cmd = [build(folder), "--tracks", tracks, "--trials", str(trials), "--mults", ",".join(str(m) for m in mults),
           "--model", MODEL[folder]] + (["--breakdown"] if breakdown else [])
    p = subprocess.run(cmd, cwd=d, capture_output=True, text=True, env=dict(os.environ, OMP_NUM_THREADS=THREADS))
    if p.returncode:
        raise SystemExit(f"evalrun failed in {d}: {p.stderr}")
    rows, causes = {}, {}
    for ln in p.stdout.splitlines():
        t = ln.split(",")
        if t[0] == "R":
            rows[(t[1], float(t[2]))] = (int(t[3]), int(t[4]), int(t[5]), float(t[6]))
        elif t[0] == "C":
            causes[(t[1], float(t[2]), t[3])] = int(t[4])
    return rows, causes


def crash_pct(rows, mult, tracks=None):
    n = c = 0
    for (tr, m), (k, cr, _, _) in rows.items():
        if m == mult and (tracks is None or tr in tracks):
            n += k; c += cr
    return 100.0 * c / n if n else float("nan")


def score(rows):
    """Selection score: crash % at 1x + crash % at 2x (all tracks in rows)."""
    return crash_pct(rows, 1.0) + crash_pct(rows, 2.0)


def track_sets(folder):
    cfg = {}
    for ln in open(os.path.join(ROOT, folder, "sim_config.txt")):
        t = ln.split(None, 1)
        if len(t) == 2:
            cfg[t[0]] = [x.strip() for x in t[1].split("#")[0].split(",") if x.strip()]
    return cfg["train_tracks"], cfg["heldout_tracks"]


def write_csv(name, header, rows):
    os.makedirs(OUT, exist_ok=True)
    p = os.path.join(OUT, name)
    with open(p, "w") as f:
        f.write(",".join(header) + "\n")
        for r in rows:
            f.write(",".join(str(x) for x in r) + "\n")
    print("wrote", os.path.relpath(p, ROOT))
    return p


# ------------------------------------------------------------------------------------------------- 1 breakdown
CAUSES = ["spawn", "scan", "width_step", "slant", "shift_bump", "gap_edge", "straight_wall"]


def cmd_breakdown(trials=50):
    mults = (0.0, 0.5, 1.0, 2.0)
    out = []
    for folder in ("NN", "PID", "LineFit"):
        d = workdir(folder, "breakdown")
        rows, causes = run(folder, d, "all", trials, mults, breakdown=True)
        train, held = track_sets(folder)
        for tr in train + held:
            for m in mults:
                k, c, f, t = rows[(tr, m)]
                out.append([folder, tr, "train" if tr in train else "heldout", m, k, c, round(100.0 * c / k, 1), f,
                            t] + [causes.get((tr, m, x), 0) for x in CAUSES])
        print(f"{folder}: train 1x {crash_pct(rows, 1.0, train):.1f} %, held-out 1x {crash_pct(rows, 1.0, held):.1f} %")
    write_csv("breakdown.csv", ["controller", "track", "set", "mult", "trials", "crashes", "crash_pct", "finishes",
                                "mean_finish_s"] + CAUSES, out)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    fn = globals().get("cmd_" + sys.argv[1].replace("-", "_"))
    if not fn:
        sys.exit(f"unknown command {sys.argv[1]}\n{__doc__}")
    fn(*[float(x) if re.match(r"^[\d.]+$", x) else x for x in sys.argv[2:]])
