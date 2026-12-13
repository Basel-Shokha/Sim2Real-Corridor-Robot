#!/usr/bin/env python3
"""train.py - ONE command per controller to (re)train, benchmark and export, on the 20-25 cm tracks.

    python tools/train.py PID                # grid search Kp/Ki/Kd (+ cruise speed), then GA; select by crash rate
    python tools/train.py LineFit            # grid k_heading/k_center/window_m (metres), then GA; select by crash rate
    python tools/train.py NN [--minutes 40]  # imitation warm start (copies the PID), then GA; select by crash rate
    python tools/train.py NNMap [--minutes 40] [--scratch]  # NN-map: imitation (DAgger) if no model, then evolution strategies
    python tools/train.py bench PID|LineFit|NN|NNMap|all [--trials 50]   # crash % per track type, 0x/0.5x/1x/2x noise
    python tools/train.py export             # trained models -> firmware defaults (firmware/shared_with_simulator/model_defaults.h)
    python tools/train.py PID --resume       # CONTINUE from the committed model (also LineFit / NN); kept only if better
    python tools/train.py wheel              # tune the WHEEL speed PID by the controllers' crash/centring/smoothness score
    python tools/train.py loop [--git]       # PID, LineFit, NN in turn, resumed, forever (Ctrl+C to stop)

Selection (all three): every candidate / GA checkpoint is scored by crash % at 1x + crash % at 2x noise over the
training AND held-out tracks, plus 0.5 per mm of mean distance from the centre and 20 per m/s/s of mean steering-rate
change (tools/tune/tune.py W_CENTRE / W_JERK), so smooth, centred driving wins among equally safe candidates (as requested; note this means the held-out tracks influence WHICH checkpoint is kept,
although no controller is ever trained on them). Ties: crash % at 1x. Fitness is only used inside the GA.

Training and evaluation use the real robot model from robot_hardware.txt / error_params.txt: 0.156 m/s, fitted DC
motors + the firmware's 10 ms wheel PID (wheel_model pid), ToF short mode at ~26 Hz (control 38 ms), reading
delay 13.2 ms + 0-24.6 ms jitter, ToF noise 2 mm, per-run wall jitter, random start pose (Spawn.hpp) and the new
emergency manoeuvre (firmware/shared_with_simulator/emergency.h). Evaluation trial 0 uses the track file's spawn, trials 1..N
a random feasible pose (the same poses for every model).

Writes: <folder>/<model file> (the winner), docs/results/narrow/<ctrl>_*.csv, train_time_<ctrl>.txt, bench_<ctrl>.md.
"""
import argparse
import itertools
import os
import shutil
import subprocess
import sys
import time

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "tune"))
import tune  # noqa: E402  (workdir / evaluate / grid_then_refine / ga / build helpers)

OUT = os.path.join(ROOT, "docs", "results", "narrow")
tune.OUT = OUT
FOLDER = {"pid": "PID", "linefit": "LineFit", "lf": "LineFit", "nn": "NN", "nnmap": "NNMap", "linefithough": "LineFitHough"}
TYPES = {"w20_": "20 cm errors/gaps", "tight_broken": "tight broken", "long_track": "straight", "m_s90": "mixed S90", "c90_": "corner 90", "o_": "openings", "t18_": "narrow 18 cm", "t19_": "tiles 19 cm", "straight": "straight", "scurve": "curve", "hairpin": "curve", "chicane": "curve", "winding": "curve",
         "loop": "loop"}


def track_type(name):
    for k, v in TYPES.items():
        if k in name:
            return v
    return "other"


def save_winner(folder, text, label):
    dst = os.path.join(ROOT, folder, tune.MODEL[folder])
    if os.path.exists(dst):
        shutil.copy(dst, dst.replace(".txt", "_pre_narrow.txt")) if not os.path.exists(dst.replace(".txt", "_pre_narrow.txt")) else None
    open(dst, "w").write(text)
    print(f"{label}: wrote {os.path.relpath(dst, ROOT)}")


def log_time(ctrl, t0, extra=""):
    os.makedirs(OUT, exist_ok=True)
    dt = time.time() - t0
    msg = f"{ctrl}: training wall time {dt / 60:.1f} min on {os.cpu_count()} CPU threads{extra}\n"
    open(os.path.join(OUT, f"train_time_{ctrl}.txt"), "w").write(msg)
    print(msg, end="")


def summary(r):
    return (f"1x {r['all_1']:.1f} % 2x {r['all_2']:.1f} % (train 1x {r['train_1']:.1f}, held-out 1x {r['held_1']:.1f}), "
            f"centre {r.get('centre_mm', 0):.1f} mm, steering change {r.get('jerk', 0):.3f} m/s/s")


# --------------------------------------------------------------------------------------------- resume
def current(folder, trials):
    """The committed model and its crash score (same evaluation as during training)."""
    path = os.path.join(ROOT, folder, tune.MODEL[folder])
    text = open(path).read()
    return text, tune.evaluate(folder, f"cur_{folder}", text, trials=trials)


def keep_if_better(folder, cur_r, text, r, label):
    """Writes the new model only if it crashes less (1x + 2x, ties: 1x) than the current one."""
    if (r["score"], r["all_1"]) < (cur_r["score"], cur_r["all_1"]):
        open(os.path.join(ROOT, folder, tune.MODEL[folder]), "w").write(text)
        print(f"{label}: IMPROVED {summary(cur_r)} -> {summary(r)}; model updated")
        return True
    print(f"{label}: no improvement ({summary(r)} vs current {summary(cur_r)}); model kept")
    return False


def resume_ga(folder, a, chunk):
    t0 = time.time()
    text, cur_r = current(folder, a.fine)
    print(f"{folder} resume from the current model: {summary(cur_r)}")
    hist, best = tune.ga(folder, f"r_{folder}", text, chunk=chunk, max_gens=a.gens, patience=3, trials=a.fine)
    keep_if_better(folder, cur_r, best[2], best[3], folder)
    log_time(folder + "_resume", t0)


# --------------------------------------------------------------------------------------------- PID
def train_pid(a):
    t0 = time.time()
    KP = [0.5, 1.0, 1.6, 2.5, 4.0, 6.0, 9.0, 14.0]
    KI = [0.0, 0.03, 0.1, 0.3]
    KD = [0.0, 0.02, 0.06, 0.2]
    BASE = [0.4, 0.6, 0.8, 1.0]       # cruise speed, fraction of 0.156 m/s
    CLIP = [0.02, 0.04, 0.08]         # |left - right| clip (m): a gap or an opening must not command a full turn
    pts = list(itertools.product(KP, KI, KD, BASE, CLIP))
    print(f"PID grid: {len(pts)} points x {a.coarse} trials (16 tracks, 1x and 2x)")
    out, fine = tune.grid_then_refine("PID", "n_pidgrid", pts, tune.pid_model, coarse=a.coarse, fine=a.fine, top=10)
    tune.write_csv("pid_grid.csv", ["kp", "ki", "kd", "base", "clip", "score", "crash_1x", "crash_2x"],
                   [(*p, round(s, 2), round(r["all_1"], 2), round(r["all_2"], 2)) for s, p, r in out])
    _, _, p, r = fine[0]
    print(f"PID grid best: kp {p[0]} ki {p[1]} kd {p[2]} base {p[3]} clip {p[4]}: {summary(r)}")
    t_grid = time.time() - t0
    hist, best = tune.ga("PID", "n_pidga", tune.pid_model(*p), chunk=20, max_gens=a.gens, patience=3, trials=a.fine)
    tune.write_csv("pid_ga.csv", ["gens", "fitness", "train_1x", "held_1x", "train_2x", "held_2x"],
                   [(g, f, round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2), round(r["held_2"], 2))
                    for g, f, t, r in hist])
    # Keep the grid winner if no GA checkpoint beats it on crash rate.
    win_text, win_r = (best[2], best[3]) if (best[3]["score"], best[3]["all_1"]) < (fine[0][0], fine[0][1]) else \
        (tune.pid_model(*p), r)
    save_winner("PID", win_text, f"PID winner {summary(win_r)}")
    log_time("PID", t0, f" (grid {t_grid / 60:.1f} min, GA {len(hist) - 1} checkpoints)")


# --------------------------------------------------------------------------------------------- LineFit
def train_linefit(a):
    t0 = time.time()
    KH = [0.18, 0.32, 0.56, 1.0, 1.8, 3.2]
    KC = [2.0, 3.5, 6.0, 10.0, 18.0, 30.0]
    WM = [0.10, 0.15, 0.2, 0.3, 0.45, 0.6]  # window in METRES of wall driven
    pts = list(itertools.product(KH, KC, WM))
    print(f"LineFit grid: {len(pts)} points x {a.coarse} trials")
    out, fine = tune.grid_then_refine("LineFit", "n_lfgrid", pts, tune.lf_model, coarse=a.coarse, fine=a.fine, top=10)
    tune.write_csv("lf_grid.csv", ["k_heading", "k_center", "window_m", "score", "crash_1x", "crash_2x"],
                   [(*p, round(s, 2), round(r["all_1"], 2), round(r["all_2"], 2)) for s, p, r in out])
    _, _, p, r = fine[0]
    print(f"LineFit grid best: k_heading {p[0]} k_center {p[1]} window_m {p[2]}: {summary(r)}")
    t_grid = time.time() - t0
    hist, best = tune.ga("LineFit", "n_lfga", tune.lf_model(*p), chunk=10, max_gens=a.gens, patience=3, trials=a.fine)
    tune.write_csv("lf_ga.csv", ["gens", "fitness", "train_1x", "held_1x", "train_2x", "held_2x"],
                   [(g, f, round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2), round(r["held_2"], 2))
                    for g, f, t, r in hist])
    win_text, win_r = (best[2], best[3]) if (best[3]["score"], best[3]["all_1"]) < (fine[0][0], fine[0][1]) else \
        (tune.lf_model(*p), r)
    save_winner("LineFit", win_text, f"LineFit winner {summary(win_r)}")
    log_time("LineFit", t0, f" (grid {t_grid / 60:.1f} min, GA {len(hist) - 1} checkpoints)")


def train_linefit_hough(a):
    """LineFitHough (LineFit with Hough wall finding): the same pipeline as LineFit - grid over k_heading x k_center x
    window_m (at the best Hough setting of the first test), the best re-scored with more runs, then the GA, which also
    mutates the Hough band and search window. Selection by crash rate (training + held-out)."""
    t0 = time.time()
    KH = [0.18, 0.32, 0.56, 1.0, 1.8, 3.2]
    KC = [2.0, 3.5, 6.0, 10.0, 18.0, 30.0]
    WM = [0.10, 0.15, 0.2, 0.3, 0.45, 0.6]
    mk = lambda kh, kc, wm, band=0.012, srch=45.0: tune.lf_model(kh, kc, wm) + f"hough_band_m {band:.6g}\nhough_search_deg {srch:.6g}\n"
    pts = list(itertools.product(KH, KC, WM))
    print(f"LineFitHough grid: {len(pts)} points x {a.coarse} trials")
    out, fine = tune.grid_then_refine("LineFitHough", "n_lhgrid", pts, mk, coarse=a.coarse, fine=a.fine, top=10)
    tune.write_csv("lfh_grid.csv", ["k_heading", "k_center", "window_m", "score", "crash_1x", "crash_2x"],
                   [(*p, round(s, 2), round(r["all_1"], 2), round(r["all_2"], 2)) for s, p, r in out])
    _, _, p, r = fine[0]
    print(f"LineFitHough grid best: k_heading {p[0]} k_center {p[1]} window_m {p[2]}: {summary(r)}", flush=True)
    t_grid = time.time() - t0
    hist, best = tune.ga("LineFitHough", "n_lhga", mk(*p), chunk=10, max_gens=a.gens, patience=3, trials=a.fine)
    tune.write_csv("lfh_ga.csv", ["gens", "fitness", "train_1x", "held_1x", "train_2x", "held_2x"],
                   [(g, f, round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2), round(r["held_2"], 2))
                    for g, f, t, r in hist])
    win_text, win_r = (best[2], best[3]) if (best[3]["score"], best[3]["all_1"]) < (fine[0][0], fine[0][1]) else (mk(*p), r)
    save_winner("LineFitHough", win_text, f"LineFitHough winner {summary(win_r)}")
    log_time("LineFitHough", t0, f" (grid {t_grid / 60:.1f} min, GA {len(hist) - 1} checkpoints)")


# --------------------------------------------------------------------------------------------- NN
def imitation_start(d, a):
    """Warm start (tools/imitate/imitate.cpp): the PID drives the training tracks, the 5-8-2 network is fitted to its
    commands, then DAgger rounds (the network drives, the PID labels). Writes the model into work dir d and returns
    its crash score. A random network almost never drives in a 20-30 cm corridor, so the GA had nothing to climb."""
    src = os.path.join(ROOT, "tools", "imitate", "imitate.cpp")
    fw = os.path.join(ROOT, "firmware", "shared_with_simulator")
    col = tune._build_if_changed(os.path.join(tune.WORK, "bin", "imitate_collect" + tune.EXE), tune._deps("PID", src),
                                 ["g++", "-O2", "-std=c++17", "-fopenmp", "-DIMITATE_COLLECT", "-I.", "-I" + fw, src, "-o",
                                  os.path.join(tune.WORK, "bin", "imitate_collect" + tune.EXE)], os.path.join(ROOT, "PID"))
    fit = tune._build_if_changed(os.path.join(tune.WORK, "bin", "imitate_fit" + tune.EXE), tune._deps("NN", src),
                                 ["g++", "-O2", "-std=c++17", "-fopenmp", "-DIMITATE_FIT", "-I.", "-I" + fw, src, "-o",
                                  os.path.join(tune.WORK, "bin", "imitate_fit" + tune.EXE)], os.path.join(ROOT, "NN"))
    data = os.path.join(d, "imitate_data.csv")
    subprocess.run([col, data, "40"], cwd=os.path.join(ROOT, "PID"), check=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    out = os.path.join(d, tune.MODEL["NN"])
    subprocess.run([fit, data, out, "3"], cwd=os.path.join(ROOT, "NN"), check=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    text = open(out).read()
    r = tune.evaluate("NN", "n_nn_imitate", text, trials=a.fine)
    print(f"  NN imitation of the PID: {summary(r)}", flush=True)
    return text, r


def train_nn(a):
    """Default: imitation warm start (copy the PID), then GA chunks resumed from it. --resume: GA chunks from the
    committed model. --scratch: the old random start. Every checkpoint (and the warm start) is scored by crash rate
    and the best one is kept."""
    t0 = time.time()
    exe = tune.build_train("NN")
    d = tune.workdir("NN", "n_nn")
    cur = tune.MODEL["NN"]
    chunk_s = max(60, int(a.minutes * 60 / a.chunks))
    hist = []
    resume = "none"
    cur_r = None
    # The committed model is the bar to beat in every mode: a training run never makes the NN worse.
    _, cur_r = current("NN", a.fine)
    print(f"NN committed model: {summary(cur_r)}")
    if a.resume:  # GA chunks continue from the committed model
        shutil.copy(os.path.join(ROOT, "NN", cur), os.path.join(d, cur))
        resume = cur
    elif not a.scratch:  # default: imitation warm start, GA chunks continue from it
        text0, r0 = imitation_start(d, a)  # writes d/<model file>
        resume = cur
        hist.append((-1, text0, r0))  # the warm start itself competes for the final choice
    run_seed = int(time.time()) % 100000  # new GA seeds every run: a resumed loop repeated the identical work on Kaggle
    for k in range(a.chunks):
        p = subprocess.run([exe, "--seconds", str(chunk_s), "--resume", resume, "--out", "ga.txt", "--quiet",
                            "--seed", str(11 + k + 1000 * run_seed)], cwd=d, capture_output=True, text=True,
                           env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
        if not os.path.exists(os.path.join(d, "ga.txt")):
            print(p.stdout[-2000:], p.stderr[-2000:])
            raise SystemExit("NN training wrote no checkpoint")
        shutil.copy(os.path.join(d, "ga.txt"), os.path.join(d, cur))
        resume = cur
        text = open(os.path.join(d, "ga.txt")).read()
        r = tune.evaluate("NN", f"n_nn_c{k}", text, trials=a.fine)
        hist.append((k, text, r))
        print(f"  NN chunk {k + 1}/{a.chunks} ({(time.time() - t0) / 60:.1f} min): {summary(r)}", flush=True)
    tune.write_csv("nn_chunks.csv", ["chunk", "train_1x", "held_1x", "train_2x", "held_2x"],
                   [(k, round(r["train_1"], 2), round(r["held_1"], 2), round(r["train_2"], 2), round(r["held_2"], 2))
                    for k, t, r in hist])
    k, text, r = min(hist, key=lambda h: (h[2]["score"], h[2]["all_1"]))
    label = "NN imitation warm start" if k < 0 else f"NN (chunk {k + 1})"
    keep_if_better("NN", cur_r, text, r, label)
    log_time("NN", t0, f" ({a.chunks} chunks of {chunk_s} s)")


def train_nnmap(a):
    """NN-map (docs/design_nn_map.md, NNMap/train.cpp). No model yet or --scratch: imitation (DAgger, the teacher sees
    the true pose and track) first. Then evolution strategies on the NN reward for the rest of --minutes, resumed from
    the imitation result or the committed model. Every candidate is scored like the other controllers (crash rate,
    training + held-out tracks, --fine runs per track) and the model file is only replaced if it improves."""
    t0 = time.time()
    exe = tune.build_train("NNMap")
    d = tune.workdir("NNMap", "n_nnmap")
    cur = tune.MODEL["NNMap"]
    have = os.path.exists(os.path.join(ROOT, "NNMap", cur))
    cur_r = current("NNMap", a.fine)[1] if have else None
    if cur_r:
        print(f"NNMap committed model: {summary(cur_r)}")
    run_seed = int(time.time()) % 100000
    env = dict(os.environ, OMP_NUM_THREADS=tune.THREADS)
    hist = []

    def run(args, out):
        p = subprocess.run([exe] + args + ["--seed", str(run_seed), "--out", out], cwd=d, capture_output=True, text=True, env=env)
        print("\n".join(ln for ln in p.stdout.splitlines() if ln.startswith(("[DAgger", "[ES"))), flush=True)
        if not os.path.exists(os.path.join(d, out)):
            print(p.stdout[-2000:], p.stderr[-2000:])
            raise SystemExit("NNMap training wrote no model")
        text = open(os.path.join(d, out)).read()
        r = tune.evaluate("NNMap", f"n_nnmap_{out[:-4]}", text, trials=a.fine)
        hist.append((out, text, r))
        print(f"  NNMap {out} ({(time.time() - t0) / 60:.1f} min): {summary(r)}", flush=True)

    if a.scratch or not have:
        run(["--phase", "dagger", "--resume", "none"], "dagger.txt")
        start = "dagger.txt"
    else:  # a FRESH imitation run with twice the data and new seeds; it competes with the committed model.
        # (Continuing DAgger from the committed model without its original teacher data made it worse: 12 -> 20-23
        # crashes / 320.) ES then starts from the committed model.
        run(["--phase", "dagger", "--resume", "none", "--iters", "6", "--episodes", "8", "--cap", "500000"], "dagger_fresh.txt")
        shutil.copy(os.path.join(ROOT, "NNMap", cur), os.path.join(d, "start.txt"))
        start = "start.txt"
    left = int(a.minutes * 60 - (time.time() - t0))
    if left > 600:
        run(["--phase", "es", "--resume", start, "--gens", "100000", "--seconds", str(left)], "es.txt")
    out, text, r = min(hist, key=lambda h: (h[2]["score"], h[2]["all_1"]))
    if cur_r is None:
        open(os.path.join(ROOT, "NNMap", cur), "w").write(text)
        print(f"NNMap ({out}): first model {summary(r)}; written")
    else:
        keep_if_better("NNMap", cur_r, text, r, f"NNMap ({out})")
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "gen_nnmap_header.py")], check=False)
    log_time("NNMap", t0)


# --------------------------------------------------------------------------------------------- wheel PID
def train_wheel(a):
    """Tunes the per-wheel speed PID (firmware wheel_pid.h, simulated with the fitted motor model) by what matters:
    the crash / centring / smoothness score of the three trained controllers driving with it. Writes the winner to
    robot_hardware.txt (*_50ms values, tagged TUNED) and regenerates sim_config.txt + firmware/shared_with_simulator/config.h, so
    sim and robot use the same gains. Check it on the robot with CAL STEP before trusting it."""
    t0 = time.time()
    KP = [1.0, 2.0, 4.0, 7.0, 10.0]          # per 10 ms PID period (Tom's 0.4 per 50 ms = 2.0)
    KD = [0.0, 1.25, 3.0, 5.0]
    FFS = [4.0, 10.0, 20.0]                  # feedforward start PWM (moving wheel needs ~4, breakaway 20)
    KI = 0.001
    pts = list(itertools.product(KP, KD, FFS))
    models = {f: open(os.path.join(ROOT, f, tune.MODEL[f])).read() for f in ("PID", "LineFit", "NN")}
    out = []
    for i, (kp, kd, ffs) in enumerate(pts):
        ov = {"sim_config.txt": {"wheel_kp": kp, "wheel_ki": KI, "wheel_kd": kd, "wheel_ff_static": ffs}}
        tot, parts = 0.0, []
        for f, m in models.items():
            r = tune.evaluate(f, f"w_{f}_{i}", m, ov, trials=a.coarse)
            tot += r["score"]; parts.append(f"{f} {r['all_1']:.0f}%")
        out.append((tot, (kp, kd, ffs)))
        print(f"  wheel {i + 1}/{len(pts)} kp {kp} kd {kd} ff_static {ffs}: score {tot:.1f} ({', '.join(parts)})", flush=True)
    out.sort()
    tune.write_csv("wheel_grid.csv", ["kp_10ms", "kd_10ms", "ff_static", "score"], [(*p, round(sc, 2)) for sc, p in out])
    kp, kd, ffs = out[0][1]
    print(f"wheel PID winner: Kp {kp} Kd {kd} (per 10 ms), Ki {KI}, ff_static {ffs}: score {out[0][0]:.1f}")
    hw = os.path.join(ROOT, "robot_hardware.txt")
    lines = open(hw, encoding="utf-8").read().splitlines()
    new = {"wheel_kp_50ms": kp * 0.2, "wheel_ki_50ms": KI, "wheel_kd_50ms": kd * 0.04, "wheel_ff_static": ffs}
    for j, ln in enumerate(lines):
        t = ln.split()
        if t and t[0] in new:
            lines[j] = f"{t[0]:<22}{new[t[0]]:>8.4g}   # TUNED  tools/train.py wheel (crash/centre/smooth score of NN+PID+LineFit); was: {ln.split('#')[0].split()[1]}"
    open(hw, "w", encoding="utf-8").write("\n".join(lines) + "\n")
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "gen_hardware.py")], check=True)
    log_time("wheel", t0)
    print("Retrain the controllers on the new wheel loop (they were trained on the old one), then CAL STEP on the robot.")


# --------------------------------------------------------------------------------------------- benchmark
def bench(ctrl, trials):
    folder = FOLDER[ctrl.lower()]
    d = tune.workdir(folder, "n_bench")
    mults = (0.0, 0.5, 1.0, 2.0)
    rows, causes = tune.run(folder, d, "all", trials, mults, breakdown=True)
    train, held = tune.track_sets(folder)
    lines = [f"# {folder}: crash % per track type ({trials} runs per track per noise level; trial 0 = file spawn, "
             f"others random feasible start poses; '-' = not run: max_noise_mult in sim_config.txt)", "",
             "| Track type | Set | Tracks | 0x | 0.5x | 1x | 2x | mean finish s (1x) |", "|---|---|---|---|---|---|---|---|"]
    for ty in ("straight", "curve", "loop", "tight broken", "narrow 18 cm", "tiles 19 cm", "20 cm errors/gaps", "openings",
               "corner 90", "mixed S90", "other"):
        for label, names in (("train", train), ("held-out", held)):
            ts = [t for t in names if track_type(t) == ty]
            if not ts:
                continue
            cells = [f"{tune.crash_pct(rows, m, ts):.1f}".replace("nan", "-") for m in mults]
            fin = [rows[(t, 1.0)][3] for t in ts if rows[(t, 1.0)][2]]
            lines.append(f"| {ty} | {label} | {len(ts)} | " + " | ".join(cells) +
                         f" | {sum(fin) / len(fin):.1f} |" if fin else f"| {ty} | {label} | {len(ts)} | " + " | ".join(cells) + " | - |")
    for label, names in (("ALL train", train), ("ALL held-out", held)):
        lines.append(f"| **{label}** | | {len(names)} | " + " | ".join(f"**{tune.crash_pct(rows, m, names):.1f}**".replace("nan", "-") for m in mults) + " | |")
    lines += ["", "Per track (crash % at 0x / 0.5x / 1x / 2x) and crash causes at 1x:", ""]
    for t in train + held:
        c = {k[2]: v for k, v in causes.items() if k[0] == t and k[1] == 1.0}
        lines.append(f"- `{t}` ({'train' if t in train else 'held-out'}, {track_type(t)}): " +
                     " / ".join(f"{100.0 * rows[(t, m)][1] / rows[(t, m)][0]:.0f}" if (t, m) in rows else "-" for m in mults) +
                     (f"; causes {c}" if c else ""))
    os.makedirs(OUT, exist_ok=True)
    p = os.path.join(OUT, f"bench_{folder}.md")
    open(p, "w").write("\n".join(lines) + "\n")
    print("\n".join(lines[:14]))
    print("wrote", os.path.relpath(p, ROOT))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", help="PID | LineFit | NN | NNMap | loop | bench | export")
    ap.add_argument("ctrl", nargs="?", default="all")
    ap.add_argument("--trials", type=int, default=50, help="bench: runs per track per noise level")
    ap.add_argument("--coarse", type=int, default=6, help="grid: trials per track per candidate")
    ap.add_argument("--fine", type=int, default=30, help="refine / GA checkpoints: trials per track")
    ap.add_argument("--gens", type=int, default=120, help="GA: max generations (PID, LineFit)")
    ap.add_argument("--minutes", type=float, default=40, help="NN: training budget")
    ap.add_argument("--chunks", type=int, default=10, help="NN: checkpoints scored by crash rate")
    ap.add_argument("--git", action="store_true", help="loop: commit and push after every controller")
    ap.add_argument("--scratch", action="store_true", help="NN: start the GA from random weights (no imitation warm start)")
    ap.add_argument("--only", default="PID,LineFit,NN", help="loop: controllers to train, comma separated")
    ap.add_argument("--hours", type=float, default=0, help="loop: stop after this many hours (0 = until Ctrl+C)")
    ap.add_argument("--stop-below", type=float, default=0, help="loop: stop once every trained controller's crash %% at 1x "
                    "noise (training + held-out, --fine runs per track) is below this; 0 = off")
    ap.add_argument("--resume", action="store_true", help="continue from the committed model (no grid, no fresh start); "
                    "the model file is only replaced if the crash rate improves")
    a = ap.parse_args()
    w = a.what.lower()
    if w == "pid":
        resume_ga("PID", a, 20) if a.resume else train_pid(a)
    elif w in ("linefithough", "lfh"):
        resume_ga("LineFitHough", a, 10) if a.resume else train_linefit_hough(a)
    elif w in ("linefit", "lf"):
        resume_ga("LineFit", a, 10) if a.resume else train_linefit(a)
    elif w == "loop":  # until Ctrl+C / kill: PID, LineFit, NN in turn, each resumed from the current best
        a.resume = True
        t_end = time.time() + a.hours * 3600 if a.hours > 0 else float("inf")
        ctrls = [c.strip() for c in a.only.split(",") if c.strip()]
        done = False
        while time.time() < t_end and not done:
            for c in ctrls:
                if time.time() >= t_end:  # --hours: do not start another controller after the deadline
                    break
                print(f"===== loop: {c} ({(t_end - time.time()) / 3600:.1f} h left) =====" if a.hours > 0
                      else f"===== loop: {c} =====", flush=True)
                if c == "NN":
                    train_nn(a)
                elif c == "NNMap":
                    train_nnmap(a)
                else:
                    resume_ga(c, a, 20 if c == "PID" else 10)
                if a.git:
                    subprocess.run(["git", "add", os.path.join(ROOT, c), os.path.join(ROOT, "docs", "results", "narrow"),
                                    os.path.join(ROOT, "firmware", "shared_with_simulator", "nnmap_model.h")], cwd=ROOT)
                    subprocess.run(["git", "commit", "-qm", f"train loop: {c} checkpoint (kept only if the crash rate improved)"], cwd=ROOT)
                    subprocess.run(["git", "push", "-q"], cwd=ROOT)
            if a.stop_below > 0:  # good enough? (re-measured on the saved models, the numbers used everywhere else)
                crash = {c: current(c, a.fine)[1]["all_1"] for c in ctrls}
                print("crash % at 1x: " + ", ".join(f"{c} {v:.1f}" for c, v in crash.items()), flush=True)
                if all(v < a.stop_below for v in crash.values()):
                    print(f"all below {a.stop_below} %: stopping", flush=True)
                    done = True
    elif w == "wheel":
        train_wheel(a)
    elif w == "nn":
        train_nn(a)
    elif w == "nnmap":
        train_nnmap(a)
    elif w == "bench":
        allc = ("PID", "LineFit", "NN") + (("NNMap",) if os.path.exists(os.path.join(ROOT, "NNMap", tune.MODEL["NNMap"])) else ())
        for c in (allc if a.ctrl == "all" else (a.ctrl,)):
            bench(c, a.trials)
    elif w == "export":
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", "gen_fw_models.py")], check=True)
        print("Now re-upload firmware/shared_with_simulator; on the robot send DEFAULTS once (NVS overrides compiled defaults).")
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
