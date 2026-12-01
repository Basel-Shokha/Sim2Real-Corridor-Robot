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
OUT = os.path.join(ROOT, "results")
WORK = os.environ.get("TUNE_WORK") or os.path.join(tempfile.gettempdir(), "v2_tune_work")  # v2: its own builds and work folders
DEF = {"NN": "CTRL_NN", "PID": "CTRL_PID", "LineFit": "CTRL_LINEFIT", "NNMap": "CTRL_NNMAP", "LineFitHough": "CTRL_LINEFIT"}
MODEL = {"NN": "best_robot_model.txt", "PID": "best_pid_model.txt", "LineFit": "best_linefit_model.txt",
         "NNMap": "best_nnmap_model.txt", "LineFitHough": "best_linefit_model.txt"}
EXE = ".exe" if os.name == "nt" else ""  # g++ on Windows appends .exe; the up-to-date check needs the real name
THREADS = os.environ.get("OMP_NUM_THREADS", str(os.cpu_count() or 4))


def _src_hash(paths, extra=""):
    """Content hash of the sources (not modification times: OneDrive / git checkouts change those freely)."""
    import hashlib
    h = hashlib.sha1(extra.encode())
    for p in sorted(paths):
        h.update(p.encode()); h.update(open(p, "rb").read())
    return h.hexdigest()


def _build_if_changed(exe, srcs, cmd, cwd):
    stamp = exe + ".srchash"
    want = _src_hash(srcs, " ".join(cmd))
    if os.path.exists(exe) and os.path.exists(stamp) and open(stamp).read() == want:
        return exe
    subprocess.run(cmd, cwd=cwd, check=True)
    open(stamp, "w").write(want)
    return exe


def _deps(folder, main_src):
    fw = os.path.join(ROOT, "sim", "firmware", "robot_fw")
    return [main_src] + [os.path.join(ROOT, "sim", folder, f) for f in os.listdir(os.path.join(ROOT, "sim", folder)) if f.endswith(".hpp")] \
        + [os.path.join(fw, f) for f in os.listdir(fw) if f.endswith(".h")]


def build(folder):
    """evalrun for this controller folder, rebuilt whenever any source CONTENT changed (built once per run otherwise)."""
    exe = os.path.join(WORK, "bin", f"evalrun_{folder}" + EXE)
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    src = os.path.join(ROOT, "scripts", "tune", "evalrun.cpp")
    return _build_if_changed(exe, _deps(folder, src), ["g++", "-std=c++17", "-O3", "-fopenmp", f"-D{DEF[folder]}", "-I.", src, "-o", exe],
                             os.path.join(ROOT, "sim", folder))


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
        shutil.rmtree(d, ignore_errors=True)  # Windows: antivirus / indexer may hold a file open for a moment
    k = 1
    while os.path.exists(d):  # could not be removed: use a fresh directory instead of failing
        d = os.path.join(WORK, folder, f"{name}_{k}")
        k += 1
    os.makedirs(d)
    src = os.path.join(ROOT, "sim", folder)
    for f in os.listdir(src):
        if f.endswith(".txt"):
            shutil.copy(os.path.join(src, f), d)
    try:
        os.symlink(os.path.join(ROOT, "tracks"), os.path.join(d, "tracks"))
    except OSError:  # Windows without admin / developer mode: symlinks need a privilege, copy instead
        shutil.copytree(os.path.join(ROOT, "tracks"), os.path.join(d, "tracks"))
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
            if len(t) >= 9:
                QUALITY[(d, t[1], float(t[2]))] = (float(t[7]), float(t[8]), float(t[9]) if len(t) >= 10 else 0.0)
        elif t[0] == "C":
            causes[(t[1], float(t[2]), t[3])] = int(t[4])
    return rows, causes


def crash_pct(rows, mult, tracks=None):
    n = c = 0
    for (tr, m), (k, cr, _, _) in rows.items():
        if m == mult and (tracks is None or tr in tracks):
            n += k; c += cr
    return 100.0 * c / n if n else float("nan")


QUALITY = {}  # (workdir, track, mult) -> (mean |centre error| mm, mean |d turn/dt| m/s per s, mean |heading err| deg)
# v2 (Dec 2026): centring and being parallel weigh more. W_CENTRE 0.5 -> 1.0 per mm, and the new W_HEADING per degree of
# mean |heading error| against the track's centre line (v1 had no heading term).
W_CENTRE = 1.0   # score points per mm of mean distance from the corridor centre (1x noise)
W_HEADING = 1.0  # score points per degree of mean |heading error| (1x noise)
W_JERK = 20.0    # score points per m/s per s of mean steering-rate change (1x noise)
W_TIME = 1.0     # score points per second of mean finish time (1x noise): faster is better, but 1 % more crashes
                 # costs as much as 1 s slower; the controllers may still slow down where they need to


def quality(d, mult=1.0):
    q = [v for (dd, _, m), v in QUALITY.items() if dd == d and m == mult]
    if not q:
        return 0.0, 0.0, 0.0
    return sum(x[0] for x in q) / len(q), sum(x[1] for x in q) / len(q), sum(x[2] for x in q) / len(q)


def score(rows, d=None):
    """Selection score: crash % at 1x + crash % at 2x (all tracks in rows), plus centring and smoothness at 1x:
    W_CENTRE x mean |centre error| (mm) + W_HEADING x mean |heading error| (deg, v2) + W_JERK x mean |d turn/dt|
    (m/s per s), plus speed: W_TIME x mean finish time (s, 1x). Lower is better."""
    c2 = crash_pct(rows, 2.0)
    s = crash_pct(rows, 1.0) + (0.0 if c2 != c2 else c2)  # nan: no track runs at 2x
    tt = [t for (tr, m), (k, c, f, t) in rows.items() if float(m) == 1.0 and f]
    if tt:
        s += W_TIME * sum(tt) / len(tt)
    if d is not None:
        cm, jk, hd = quality(d)
        s += W_CENTRE * cm + W_HEADING * hd + W_JERK * jk
    return s


def track_sets(folder):
    cfg = {}
    for ln in open(os.path.join(ROOT, "sim", folder, "sim_config.txt")):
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
CAUSES = ["spawn", "emergency", "curve", "width_step", "slant", "shift_bump", "gap_edge", "straight_wall"]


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


# ------------------------------------------------------------------------------------------------- models
def pid_model(kp, ki, kd, base=1.0, clip=None):
    c = f"error_clip_m {clip:.6g}\n" if clip is not None else ""
    return f"controller pid\nkp {kp:.6g}\nki {ki:.6g}\nkd {kd:.6g}\nbase_speed_frac {base:.6g}\n{c}track_width 0.1242\n"


def lf_model(kh, kc, wm):
    return f"controller linefit\nk_heading {kh:.6g}\nk_center {kc:.6g}\nwindow_m {wm:.6g}\ntrack_width 0.1242\n"


def evaluate(folder, name, model_text=None, overrides=None, trials=10, mults=(1, 2)):
    d = workdir(folder, name, overrides, model_text)
    rows, _ = run(folder, d, "all", trials, mults)
    train, held = track_sets(folder)
    res = {"score": score(rows, d)}  # crash 1x (+ 2x where run) + centring + smoothness + finish time
    res["centre_mm"], res["jerk"], res["head_deg"] = quality(d)
    for m in mults:
        res[f"all_{m}"] = crash_pct(rows, float(m))
        res[f"train_{m}"] = crash_pct(rows, float(m), train)
        res[f"held_{m}"] = crash_pct(rows, float(m), held)
    tt = [t for (tr, m), (k, c, f, t) in rows.items() if float(m) == 1.0 and f]
    res["finish_s"] = sum(tt) / len(tt) if tt else 0
    return res


def grid_then_refine(folder, label, points, make_model, overrides=None, coarse=10, fine=50, top=12):
    """Evaluates every point with `coarse` trials, re-evaluates the best `top` with `fine` trials."""
    out = []
    for i, p in enumerate(points):
        r = evaluate(folder, f"{label}_g{i}", make_model(*p), overrides, coarse)
        out.append((r["score"], p, r))
        if i % 20 == 0:
            print(f"  {label} grid {i + 1}/{len(points)}: {p} -> 1x {r['all_1']:.1f} % 2x {r['all_2']:.1f} %", flush=True)
    out.sort(key=lambda x: (x[0], x[2]["all_1"]))
    fine_res = []
    for j, (_, p, _) in enumerate(out[:top]):
        r = evaluate(folder, f"{label}_f{j}", make_model(*p), overrides, fine)
        fine_res.append((r["score"], r["all_1"], p, r))
    fine_res.sort(key=lambda x: (x[0], x[1]))
    return out, fine_res


def cmd_pid_grid():
    KP = [0.1, 0.16, 0.25, 0.4, 0.63, 1.0, 1.6, 2.5, 4.0]
    KI = [0.0, 0.003, 0.01, 0.03, 0.1, 0.3]
    KD = [0.0, 0.003, 0.01, 0.03, 0.1]
    pts = list(itertools.product(KP, KI, KD))
    out, fine = grid_then_refine("PID", "pidgrid", pts, pid_model)
    write_csv("pid_grid.csv", ["kp", "ki", "kd", "score_coarse", "crash_1x", "crash_2x"],
              [(p[0], p[1], p[2], round(s, 2), round(r["all_1"], 2), round(r["all_2"], 2)) for s, p, r in out])
    write_csv("pid_grid_top.csv", ["kp", "ki", "kd", "score", "train_1x", "held_1x", "train_2x", "held_2x"],
              [(p[0], p[1], p[2], round(s, 2), round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2),
                round(r["held_2"], 2)) for s, _, p, r in fine])
    _, _, p, r = fine[0]
    print(f"PID grid best: kp {p[0]} ki {p[1]} kd {p[2]}: 1x {r['all_1']:.2f} % 2x {r['all_2']:.2f} %")
    plot_heat("pid_grid.png", out, KP, KI, "Kp", "Ki", "PID grid: crash % at 1x + 2x (best Kd per cell, 10 trials)")


def plot_heat(name, out, X, Y, xl, yl, title, xi=0, yi=1):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return
    Z = [[min((s for s, p, _ in out if p[xi] == x and p[yi] == y), default=float("nan")) for x in X] for y in Y]
    fig, ax = plt.subplots(figsize=(7, 4.5))
    im = ax.imshow(Z, origin="lower", aspect="auto", cmap="viridis_r")
    ax.set_xticks(range(len(X))); ax.set_xticklabels([f"{x:g}" for x in X])
    ax.set_yticks(range(len(Y))); ax.set_yticklabels([f"{y:g}" for y in Y])
    for i, row in enumerate(Z):
        for j, z in enumerate(row):
            ax.text(j, i, f"{z:.0f}", ha="center", va="center", fontsize=7, color="w")
    ax.set_xlabel(xl); ax.set_ylabel(yl); ax.set_title(title, fontsize=9); fig.colorbar(im)
    fig.tight_layout(); fig.savefig(os.path.join(OUT, name), dpi=110); plt.close(fig)
    print("plot:", os.path.relpath(os.path.join(OUT, name), ROOT))


# ------------------------------------------------------------------------------------------------- GA
def build_train(folder):
    exe = os.path.join(WORK, "bin", f"train_{folder}" + EXE)
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    src = os.path.join(ROOT, "sim", folder, "train.cpp")
    return _build_if_changed(exe, _deps(folder, src), ["g++", "-std=c++17", "-O3", "-fopenmp", "-I.", "-I" + os.path.join(ROOT, "scripts", "tune", "xlsx_stub"),
                             "train.cpp", "-o", exe], os.path.join(ROOT, "sim", folder))


def ga(folder, label, start_model, chunk=20, max_gens=200, patience=3, trials=50, overrides=None, score_patience=None, prior=None):
    """GA (train.cpp, fitness on the training tracks) from start_model, in chunks; after every chunk the current
    best is scored by CRASH RATE (1x + 2x, training + held-out). Stops when the fitness has not improved for
    `patience` chunks or after max_gens. Returns all checkpoints and the best by crash rate.
    score_patience=N (default off): also stop after N checkpoints in a row that do not beat the best selection score so
    far (ga.stop_reason says which rule stopped it).
    prior=[(gens, fitness, model_text), ...] (default none): resume a killed run - the checkpoints already made (gen 0
    first) are re-scored (same seeds, same scores) and the GA continues from the last one."""
    exe = build_train(folder)
    d = workdir(folder, label, overrides, start_model)
    cur = MODEL[folder]
    hist, gens, best_fit, stale = [], 0, -1e18, 0
    r = evaluate(folder, label + "_c0", start_model, overrides, trials)
    hist.append((0, None, start_model, r))
    print(f"  {label} gen 0: 1x {r['all_1']:.2f} % 2x {r['all_2']:.2f} %", flush=True)
    best_sc, sc_stale = (r["score"], r["all_1"]), 0
    for g, fit, text in (prior or [])[1:]:
        r = evaluate(folder, f"{label}_c{g}", text, overrides, trials)
        hist.append((g, fit, text, r))
        stale = stale + 1 if fit <= best_fit * 1.002 else 0
        best_fit = max(best_fit, fit)
        if (r["score"], r["all_1"]) < best_sc:
            best_sc, sc_stale = (r["score"], r["all_1"]), 0
        else:
            sc_stale += 1
        gens = g
        open(os.path.join(d, cur), "w").write(text)
        print(f"  {label} gen {g} (resumed): fitness {fit:.1f}, 1x {r['all_1']:.2f} % 2x {r['all_2']:.2f} %", flush=True)
    ga.stop_reason = f"max {max_gens} generations"
    while gens < max_gens and stale < patience:
        if score_patience and sc_stale >= score_patience:
            ga.stop_reason = (f"early stop: {score_patience} checkpoints in a row ({score_patience * chunk} generations) "
                              "did not beat the best selection score so far")
            break
        p = subprocess.run([exe, "--gens", str(chunk), "--resume", cur, "--out", "ga.txt", "--quiet", "--seed", str(gens + 1)],
                           cwd=d, capture_output=True, text=True, env=dict(os.environ, OMP_NUM_THREADS=THREADS))
        gens += chunk
        m = re.search(r"uniform fitness ([-\d.]+)", p.stdout)
        fit = float(m.group(1)) if m else float("nan")
        text = open(os.path.join(d, "ga.txt")).read()
        shutil.copy(os.path.join(d, "ga.txt"), os.path.join(d, cur))
        r = evaluate(folder, f"{label}_c{gens}", text, overrides, trials)
        hist.append((gens, fit, text, r))
        stale = stale + 1 if fit <= best_fit * 1.002 else 0
        best_fit = max(best_fit, fit)
        if (r["score"], r["all_1"]) < best_sc:
            best_sc, sc_stale = (r["score"], r["all_1"]), 0
        else:
            sc_stale += 1
        if stale >= patience:
            ga.stop_reason = f"GA fitness did not improve for {patience} chunks"
        print(f"  {label} gen {gens}: fitness {fit:.1f}, 1x {r['all_1']:.2f} % 2x {r['all_2']:.2f} %", flush=True)
    best = min(hist, key=lambda h: (h[3]["score"], h[3]["all_1"]))
    return hist, best


def cmd_pid_ga():
    import csv
    top = list(csv.DictReader(open(os.path.join(OUT, "pid_grid_top.csv"))))[0]
    start = pid_model(float(top["kp"]), float(top["ki"]), float(top["kd"]))
    hist, best = ga("PID", "pidga", start)
    write_csv("pid_ga.csv", ["gens", "fitness", "train_1x", "held_1x", "train_2x", "held_2x", "model"],
              [(g, f, round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2), round(r["held_2"], 2),
                " ".join(t.split()[2:8])) for g, f, t, r in hist])
    open(os.path.join(OUT, "pid_best_by_crash.txt"), "w").write(best[2])
    print("PID best by crash rate (gen %d):\n%s" % (best[0], best[2]))


def cmd_lf_grid():
    KH = [0.1, 0.18, 0.32, 0.56, 1.0, 1.8]
    KC = [1.0, 2.0, 3.5, 6.0, 10.0, 18.0]
    WM = [0.2, 0.3, 0.45, 0.6, 0.8, 1.1]
    pts = list(itertools.product(KH, KC, WM))
    out, fine = grid_then_refine("LineFit", "lfgrid", pts, lf_model, coarse=8, top=10)
    write_csv("lf_grid.csv", ["k_heading", "k_center", "window_m", "score_coarse", "crash_1x", "crash_2x"],
              [(p[0], p[1], p[2], round(s, 2), round(r["all_1"], 2), round(r["all_2"], 2)) for s, p, r in out])
    write_csv("lf_grid_top.csv", ["k_heading", "k_center", "window_m", "score", "train_1x", "held_1x", "train_2x", "held_2x"],
              [(p[0], p[1], p[2], round(s, 2), round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2),
                round(r["held_2"], 2)) for s, _, p, r in fine])
    _, _, p, r = fine[0]
    print(f"LineFit grid best: k_heading {p[0]} k_center {p[1]} window_m {p[2]}: 1x {r['all_1']:.2f} % 2x {r['all_2']:.2f} %")
    plot_heat("lf_grid.png", out, KH, KC, "k_heading", "k_center", "LineFit grid: crash % 1x + 2x (best window per cell, 8 trials)")


def cmd_lf_ga():
    import csv
    top = list(csv.DictReader(open(os.path.join(OUT, "lf_grid_top.csv"))))[0]
    start = lf_model(float(top["k_heading"]), float(top["k_center"]), float(top["window_m"]))
    hist, best = ga("LineFit", "lfga", start, chunk=10, max_gens=100)
    write_csv("lf_ga.csv", ["gens", "fitness", "train_1x", "held_1x", "train_2x", "held_2x", "model"],
              [(g, f, round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2), round(r["held_2"], 2),
                " ".join(t.split()[2:8])) for g, f, t, r in hist])
    open(os.path.join(OUT, "lf_best_by_crash.txt"), "w").write(best[2])
    print("LineFit best by crash rate (gen %d):\n%s" % (best[0], best[2]))


def lf_best():
    p = os.path.join(OUT, "lf_best_by_crash.txt")
    kv = dict(ln.split()[:2] for ln in open(p) if len(ln.split()) >= 2)
    return float(kv["k_heading"]), float(kv["k_center"]), float(kv["window_m"])


def cmd_window_sweep():
    kh, kc, _ = lf_best()
    W = [0.1, 0.15, 0.2, 0.3, 0.4, 0.5, 0.6, 0.8, 1.0, 1.3, 1.6, 2.0]
    rows = []
    for w in W:
        r = evaluate("LineFit", f"win_{w}", lf_model(kh, kc, w), trials=50, mults=(1, 2))
        rows.append((w, round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2), round(r["held_2"], 2)))
        print(f"  window {w} m: train 1x {r['train_1']:.1f} held 1x {r['held_1']:.1f} train 2x {r['train_2']:.1f} held 2x {r['held_2']:.1f}", flush=True)
    write_csv("lf_window_sweep.csv", ["window_m", "train_1x", "held_1x", "train_2x", "held_2x"], rows)
    plot_lines("lf_window_sweep.png", [r[0] for r in rows], {"train 1x": [r[1] for r in rows], "held-out 1x": [r[2] for r in rows],
               "train 2x": [r[3] for r in rows], "held-out 2x": [r[4] for r in rows]}, "LineFit window (metres of wall driven)",
               f"LineFit crash % vs window (k_heading {kh:g}, k_center {kc:g}, 50 trials/track)", logx=True)


def plot_lines(name, X, series, xl, title, logx=False, yl="crash %"):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return
    fig, ax = plt.subplots(figsize=(7, 4.2))
    for k, Y in series.items():
        ax.plot(X, Y, "o-", label=k, ms=4)
    if logx:
        ax.set_xscale("log"); ax.set_xticks(X); ax.set_xticklabels([f"{x:g}" for x in X])
    ax.set_xlabel(xl); ax.set_ylabel(yl); ax.set_title(title, fontsize=9); ax.grid(alpha=0.3); ax.legend(fontsize=8)
    fig.tight_layout(); fig.savefig(os.path.join(OUT, name), dpi=110); plt.close(fig)
    print("plot:", os.path.relpath(os.path.join(OUT, name), ROOT))


def cmd_fallback():
    kh, kc, wm = lf_best()
    rows = []
    for label, ov in [("off", {"lf_fallback": 0}), ("on q 0.2/0.4", {"lf_fallback": 1, "lf_fb_q_low": 0.2, "lf_fb_q_high": 0.4}),
                      ("on q 0.3/0.5", {"lf_fallback": 1, "lf_fb_q_low": 0.3, "lf_fb_q_high": 0.5}),
                      ("on q 0.5/0.7", {"lf_fallback": 1, "lf_fb_q_low": 0.5, "lf_fb_q_high": 0.7})]:
        r = evaluate("LineFit", "fb_" + label.replace(" ", "_").replace("/", "_"), lf_model(kh, kc, wm),
                     {"linefit_params.txt": ov}, trials=50, mults=(0, 1, 2))
        rows.append((label, round(r["train_0"], 2), round(r["held_0"], 2), round(r["train_1"], 2), round(r["held_1"], 2),
                     round(r["train_2"], 2), round(r["held_2"], 2), round(r["finish_s"], 1)))
        print("  fallback", rows[-1], flush=True)
    write_csv("lf_fallback.csv", ["variant", "train_0x", "held_0x", "train_1x", "held_1x", "train_2x", "held_2x", "finish_s_1x"], rows)


def cmd_speed_sweep(models_dir=None):
    V = [0.04, 0.06, 0.08, 0.10, 0.12, 0.14, 0.156]
    rows = []
    series = {}
    for folder in ("NN", "PID", "LineFit"):
        for v in V:
            r = evaluate(folder, f"spd_{v}", None, {"error_params.txt": {"speed_scale": round(v / 0.156, 4)}}, trials=50, mults=(0, 1, 2))
            rows.append((folder, v, round(r["all_0"], 2), round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2),
                         round(r["held_2"], 2), round(r["finish_s"], 1)))
            series.setdefault(f"{folder} 1x", []).append(r["all_1"])
            series.setdefault(f"{folder} 2x", []).append(r["all_2"])
            print("  speed", rows[-1], flush=True)
    write_csv("speed_sweep.csv", ["controller", "max_wheel_mps", "all_0x", "train_1x", "held_1x", "train_2x", "held_2x", "finish_s_1x"], rows)
    plot_lines("speed_sweep.png", V, series, "maximum wheel speed (m/s) = speed_scale x 0.156",
               "Crash % vs speed (training + held-out tracks, 50 trials/track)")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    fn = globals().get("cmd_" + sys.argv[1].replace("-", "_"))
    if not fn:
        sys.exit(f"unknown command {sys.argv[1]}\n{__doc__}")
    fn(*[float(x) if re.match(r"^[\d.]+$", x) else x for x in sys.argv[2:]])
