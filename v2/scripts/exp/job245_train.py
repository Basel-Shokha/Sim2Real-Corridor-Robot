#!/usr/bin/env python3
"""job245_train.py - training comparisons on the real-width tracks, the same budget for every method.

    python tools/exp/job245_train.py fit      # JOB 2: LineFit line fit = TLS / Hough / RANSAC  -> docs/results/linefit_fit_methods/
    python tools/exp/job245_train.py hpid     # JOB 4: LineFit turn = k * e  vs  full PID on e   -> docs/results/linefit_heading_pid/
    python tools/exp/job245_train.py pso      # JOB 5: GA vs PSO for PID and LineFit, 3 seeds    -> docs/results/pso_vs_ga/

Budget (identical within a comparison):
  * grid: k_heading {0.32, 0.56, 1.0, 1.8} x k_center {2, 3.5, 6, 10} x window_m {0.2, 0.3, 0.45} = 48 points, each scored
    on the 72 real-width tracks at 1x, 5 runs per track, selection seed 7 (17 280 episodes);
  * GA: train.cpp from the grid winner, --gens GENS (64 candidates x 72 tracks x 4 episodes + 288 re-test episodes per
    generation = 18 720 episodes), checkpoint = fewest crashes on the training tracks (train.cpp's own rule);
  * final pick between the grid winner and the GA checkpoint: crash % at 1x on the training tracks, seed 7;
  * report: tools/exp/common.py (seeds 0/1/2, 0x/1x/2x, every track) - never the selection seed.
JOB 5 has no grid: both optimisers start from the SAME random population (--resume none, same seed), GENS each.
"""
import argparse
import csv
import itertools
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402

KH = [0.32, 0.56, 1.0, 1.8]
KC = [2.0, 3.5, 6.0, 10.0]
WM = [0.2, 0.3, 0.45]
OV = {"sim_config.txt": {"train_tracks": ", ".join(C.RW)}}


def lf(kh, kc, wm, extra=""):
    return tune.lf_model(kh, kc, wm) + extra


def score_sel(folder, label, text):
    r = C.evaluate(folder, label, text, OV, trials=5, mults=(1.0,), seeds=(7,))
    return r[1.0]["crash"]


def grid(folder, tag, extra):
    rows = []
    for i, (kh, kc, wm) in enumerate(itertools.product(KH, KC, WM)):
        c = score_sel(folder, f"g_{tag}_{i}", lf(kh, kc, wm, extra))
        rows.append((c, kh, kc, wm))
    rows.sort()
    return rows


def ga(folder, tag, start_text, gens, seed=1, pso=False, resume=True):
    exe = tune.build_train(folder)
    d = tune.workdir(folder, f"ga_{tag}", OV, start_text)
    curve = os.path.join(d, "curve.csv")
    args = [exe, "--gens", str(gens), "--out", "ga.txt", "--quiet", "--seed", str(seed), "--curve", curve,
            "--resume", tune.MODEL[folder] if resume else "none"] + (["--pso"] if pso else [])
    t0 = time.time()
    p = subprocess.run(args, cwd=d, capture_output=True, text=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    if not os.path.exists(os.path.join(d, "ga.txt")):
        print(p.stdout[-1500:], p.stderr[-1500:])
        raise SystemExit("training wrote no model")
    rows = list(csv.DictReader(open(curve))) if os.path.exists(curve) else []  # NN/train.cpp writes no curve
    return open(os.path.join(d, "ga.txt")).read(), rows, time.time() - t0


def train_method(folder, tag, extra, gens):
    t0 = time.time()
    g = grid(folder, tag, extra)
    c0, kh, kc, wm = g[0]
    start = lf(kh, kc, wm, extra)
    print(f"  {tag}: grid best k_heading {kh} k_center {kc} window {wm} m: {c0:.1f} % (1x, train, seed 7)", flush=True)
    text, curve, _ = ga(folder, tag, start, gens)
    c1 = score_sel(folder, f"sel_{tag}", text)
    print(f"  {tag}: GA checkpoint {c1:.1f} %", flush=True)
    win = text if c1 <= c0 else start
    return win, dict(grid_best=c0, ga=c1, chose="GA" if c1 <= c0 else "grid", minutes=round((time.time() - t0) / 60, 1),
                     model=" ".join(win.split()[2:]))


def bench_us(folder, model_text):
    exe = os.path.join(tune.WORK, "bin", f"fit_bench_{folder}")
    src = os.path.join(C.ROOT, "scripts", "exp", "fit_bench.cpp")
    tune._build_if_changed(exe, tune._deps(folder, src), ["g++", "-std=c++17", "-O2", "-I.", "-I" + os.path.join(C.ROOT, "sim", "firmware", "robot_fw"), src, "-o", exe],
                           os.path.join(C.ROOT, "sim", folder))
    d = tune.workdir(folder, "bench", None, model_text)
    p = subprocess.run([exe, tune.MODEL[folder]], cwd=d, capture_output=True, text=True)
    m = re.search(r"median ([\d.]+) us, mean ([\d.]+) us, p99 ([\d.]+) us", p.stdout)
    return float(m.group(1)), float(m.group(3))


def report(out, name, R, info, extra_cols=None):
    rows = []
    for k, r in R.items():
        x = r[1.0]
        rows.append(C.result_row(k, r) + [round(x["he_std"], 2), round(x["lat_std"], 2)] + [info[k].get(c, "") for c in (extra_cols or [])])
    C.write_csv(os.path.join(out, name), C.result_header() + ["heading_err_std_deg_1x", "lateral_std_mm_1x"] + (extra_cols or []), rows)


def cmd_fit(a):
    out = os.path.join(C.RESULTS, "linefit_fit_methods")
    os.makedirs(out, exist_ok=True)
    M = [("TLS (least squares)", "LineFit", ""),
         ("Hough", "LineFitHough", "hough_band_m 0.012\nhough_search_deg 45\n"),
         ("RANSAC", "LineFit", "fit_method 2\nransac_thr_m 0.01\n")]
    R, info = {}, {}
    for label, folder, extra in M:
        tag = re.sub(r"\W+", "", label.split()[0]).lower()
        win, inf = train_method(folder, tag, extra, a.gens)
        R[label] = C.evaluate(folder, f"fin_{tag}", win, trials=a.trials)
        inf["host_us_median"], inf["host_us_p99"] = bench_us(folder, win)
        info[label] = inf
        open(os.path.join(out, f"model_{tag}.txt"), "w").write(win)
        print(C.summary_line(label, R[label]), inf, flush=True)
        report(out, "fit_methods.csv", R, info, ["grid_best", "ga", "chose", "minutes", "host_us_median", "host_us_p99", "model"])


def cmd_hpid(a):
    out = os.path.join(C.RESULTS, "linefit_heading_pid")
    os.makedirs(out, exist_ok=True)
    M = [("turn = k_heading * e (current)", ""), ("turn = PID(e)", "ki_heading 0.1\nkd_heading 0.02\n")]
    R, info = {}, {}
    for label, extra in M:
        tag = "p" if not extra else "pid"
        win, inf = train_method("LineFit", f"h{tag}", extra, a.gens)
        R[label] = C.evaluate("LineFit", f"fin_h{tag}", win, trials=a.trials)
        info[label] = inf
        open(os.path.join(out, f"model_{tag}.txt"), "w").write(win)
        print(C.summary_line(label, R[label]), inf, flush=True)
        report(out, "heading_pid.csv", R, info, ["grid_best", "ga", "chose", "minutes", "model"])


def cmd_pso(a):
    out = os.path.join(C.RESULTS, "pso_vs_ga")
    os.makedirs(out, exist_ok=True)
    R, info, curves = {}, {}, []
    for folder in a.ctrl.split(","):
        for opt in ("GA", "PSO"):
            for seed in (1, 2, 3):
                key = f"{folder} {opt} seed {seed}"
                text, curve, sec = ga(folder, f"{folder}_{opt}_{seed}", None, a.gens, seed=seed, pso=opt == "PSO", resume=False)
                for c in curve:
                    curves.append([folder, opt, seed, c["gen"], c["episodes"], c["uniform_fitness"], c["crashes"], c["saved_crashes"]])
                R[key] = C.evaluate(folder, f"fin_{folder}_{opt}_{seed}", text, trials=a.trials)
                info[key] = dict(minutes=round(sec / 60, 1), model=" ".join(text.split()[2:]))
                print(C.summary_line(key, R[key]), info[key], flush=True)
                C.write_csv(os.path.join(out, "curves.csv"), ["controller", "optimizer", "seed", "gen", "episodes", "champion_fitness",
                                                              "champion_crashes", "best_saved_crashes"], curves)
                report(out, "final.csv", R, info, ["minutes", "model"])


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["fit", "hpid", "pso"])
    ap.add_argument("--gens", type=int, default=15)
    ap.add_argument("--trials", type=int, default=10)
    ap.add_argument("--ctrl", default="PID,LineFit")
    a = ap.parse_args()
    globals()["cmd_" + a.cmd](a)
