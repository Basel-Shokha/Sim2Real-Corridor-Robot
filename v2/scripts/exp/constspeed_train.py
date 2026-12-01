#!/usr/bin/env python3
"""constspeed_train.py - retrain the non-NN controllers in the CONSTANT CRUISE SPEED mode (docs/results/constspeed).

    python tools/exp/constspeed_train.py PID | LineFit | LineFitHough | LineFitRANSAC
    python tools/exp/constspeed_train.py install      # copy the trained models to <folder>/best_*_constspeed.txt

Same pipeline, budget and selection as tools/train.py (which made the committed models): grid search, the best 10 grid
points re-scored with --fine runs, then the GA (train.cpp) in chunks from the grid winner, every checkpoint scored by
crash rate (1x + 2x, training + held-out tracks of sim_config.txt, + centring / smoothness / finish time, tools/tune
score()), patience 3, max --gens generations, and (new) an early stop after 3 checkpoints in a row (30 generations
for LineFit, 60 for PID) that do not beat the best selection score so far; the grid winner is kept if no checkpoint beats it. Defaults are
train.py's: --coarse 6, --fine 30, --gens 120.

Differences, all forced by the speed mode:
  * every evaluation and the GA run with cs_mode 1 (error_params.txt): base = v_min + speed_frac * (v_max - v_min),
    speed_frac 0.75, v_min 0.013 m/s, v_max 0.156 m/s -> 0.120 m/s, constant; PID = base +- turn; LineFit without
    cos^2 slow-down and brakes (SimConfig.hpp cs_*);
  * PID: no cruise-speed axis in the grid (train.py's BASE = 0.4/0.6/0.8/1.0 has no effect any more) and
    pid_train_base_speed 0, so the GA does not spend mutations on it. The grid is KP x KI x KD x CLIP = 384 points
    (train.py: 1 536 with BASE);
  * LineFit-RANSAC = LineFit with fit_method 2 (JOB 2, docs/results/linefit_fit_methods); grid as LineFit, ransac_thr_m
    starts at 0.01 and is mutated by the GA (as in JOB 2).
Models: docs/results/constspeed/models/<ctrl>.txt (+ 'const_speed 1' in the file); the committed models are not touched.
"""
import argparse
import itertools
import os
import shutil
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402

OUT = os.path.join(C.RESULTS, "constspeed")
TR = os.path.join(OUT, "training")
MODELS = os.path.join(OUT, "models")
CS = {"error_params.txt": {"cs_mode": 1}, "pid_params.txt": {"pid_train_base_speed": 0}}
FOLDER = {"PID": "PID", "LineFit": "LineFit", "LineFitHough": "LineFitHough", "LineFitRANSAC": "LineFit"}
INSTALL = {"PID": "PID/best_pid_model_constspeed.txt", "LineFit": "LineFit/best_linefit_model_constspeed.txt",
           "LineFitHough": "LineFitHough/best_linefit_model_constspeed.txt",
           "LineFitRANSAC": "LineFit/best_linefit_model_ransac_constspeed.txt"}
KH = [0.18, 0.32, 0.56, 1.0, 1.8, 3.2]  # = train.py
KC = [2.0, 3.5, 6.0, 10.0, 18.0, 30.0]
WM = [0.10, 0.15, 0.2, 0.3, 0.45, 0.6]


def model_maker(ctrl):
    if ctrl == "PID":
        return lambda kp, ki, kd, clip: tune.pid_model(kp, ki, kd, 1.0, clip) + "const_speed 1\n"
    extra = {"LineFit": "", "LineFitHough": "hough_band_m 0.012\nhough_search_deg 45\n",
             "LineFitRANSAC": "fit_method 2\nransac_thr_m 0.01\n"}[ctrl]
    return lambda kh, kc, wm: tune.lf_model(kh, kc, wm) + extra + "const_speed 1\n"


def points(ctrl):
    if ctrl == "PID":
        KP = [0.5, 1.0, 1.6, 2.5, 4.0, 6.0, 9.0, 14.0]  # = train.py
        KI = [0.0, 0.03, 0.1, 0.3]
        KD = [0.0, 0.02, 0.06, 0.2]
        CLIP = [0.02, 0.04, 0.08]
        return list(itertools.product(KP, KI, KD, CLIP)), ["kp", "ki", "kd", "clip"]
    return list(itertools.product(KH, KC, WM)), ["k_heading", "k_center", "window_m"]


def summary(r):
    return (f"1x {r['all_1']:.1f} % 2x {r['all_2']:.1f} % (train 1x {r['train_1']:.1f}, held-out 1x {r['held_1']:.1f}), "
            f"centre {r.get('centre_mm', 0):.1f} mm, finish {r.get('finish_s', 0):.1f} s")


def train(ctrl, a):
    folder = FOLDER[ctrl]
    tune.OUT = TR
    os.makedirs(MODELS, exist_ok=True)
    t0 = time.time()
    mk = model_maker(ctrl)
    pts, names = points(ctrl)
    tag = ctrl.lower()
    print(f"{ctrl} (constant speed) grid: {len(pts)} points x {a.coarse} trials", flush=True)
    chunk = 20 if ctrl == "PID" else 10  # = train.py
    if a.resume:  # resume a killed GA: grid done (training/<tag>_grid_top.csv), checkpoints in --resume (JSON list)
        import csv
        import json
        top = next(csv.DictReader(open(os.path.join(TR, f"{tag}_grid_top.csv"))))
        p = tuple(float(top[n]) for n in names)
        prior = [tuple(x) for x in json.load(open(a.resume))]
        t_grid = 0.0
        hist, best = tune.ga(folder, f"cs_{tag}_ga", mk(*p), chunk=chunk, max_gens=a.gens, patience=3, trials=a.fine,
                             overrides=CS, score_patience=3, prior=prior)
        gs, g1, r = hist[0][3]["score"], hist[0][3]["all_1"], hist[0][3]
    else:
        out, fine = tune.grid_then_refine(folder, f"cs_{tag}_grid", pts, mk, overrides=CS, coarse=a.coarse, fine=a.fine, top=10)
        tune.write_csv(f"{tag}_grid.csv", names + ["score", "crash_1x", "crash_2x"],
                       [(*p, round(s, 2), round(r["all_1"], 2), round(r["all_2"], 2)) for s, p, r in out])
        tune.write_csv(f"{tag}_grid_top.csv", names + ["score", "crash_1x", "crash_2x", "train_1x", "held_1x"],
                       [(*p, round(s, 2), round(r["all_1"], 2), round(r["all_2"], 2), round(r["train_1"], 2),
                         round(r["held_1"], 2)) for s, _, p, r in fine])
        gs, g1, p, r = fine[0]
        print(f"{ctrl} grid best {dict(zip(names, p))}: {summary(r)}", flush=True)
        t_grid = time.time() - t0
        hist, best = tune.ga(folder, f"cs_{tag}_ga", mk(*p), chunk=chunk, max_gens=a.gens, patience=3, trials=a.fine,
                             overrides=CS, score_patience=3)
    tune.write_csv(f"{tag}_ga.csv", ["gens", "fitness", "score", "crash_1x", "crash_2x", "train_1x", "held_1x"],
                   [(g, f, round(r_["score"], 2), round(r_["all_1"], 2), round(r_["all_2"], 2), round(r_["train_1"], 2),
                     round(r_["held_1"], 2)) for g, f, t, r_ in hist])
    if (best[3]["score"], best[3]["all_1"]) < (gs, g1):
        text, wr, src = best[2], best[3], f"GA checkpoint gen {best[0]}"
    else:
        text, wr, src = mk(*p), r, "grid winner"
    if "const_speed" not in text:
        text += "const_speed 1\n"
    open(os.path.join(MODELS, f"{ctrl}.txt"), "w").write(text)
    dt = time.time() - t0
    msg = (f"{ctrl}: training wall time {dt / 60:.1f} min on {os.cpu_count()} CPU threads (grid {t_grid / 60:.1f} min, "
           f"{len(pts)} points; GA {hist[-1][0]} generations, {len(hist) - 1} checkpoints, stopped by: {tune.ga.stop_reason}); winner: {src}: {summary(wr)}\n")
    open(os.path.join(TR, f"train_time_{ctrl}.txt"), "w").write(msg)
    print(msg, end="", flush=True)


def install():
    for ctrl, dst in INSTALL.items():
        src = os.path.join(MODELS, f"{ctrl}.txt")
        if os.path.exists(src):
            shutil.copy(src, os.path.join(C.ROOT, dst))
            print("installed", dst)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("what", choices=list(FOLDER) + ["install"])
    ap.add_argument("--coarse", type=int, default=6)
    ap.add_argument("--fine", type=int, default=30)
    ap.add_argument("--gens", type=int, default=120)
    ap.add_argument("--resume", default="", help="JSON [[gens, fitness, model_text], ...] of a killed GA run (gen 0 first)")
    a = ap.parse_args()
    install() if a.what == "install" else train(a.what, a)
