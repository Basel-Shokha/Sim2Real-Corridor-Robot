#!/usr/bin/env python3
"""v2_train.py - train one controller for the v2 round (opening = a jump, centring/heading fitness, + snake tracks).

    python v2/scripts/v2_train.py PID | LineFit | LineFitHough | LineFitRANSAC | NNLineFit | NN582 | NNMap

Writes v2/models/<name>.txt and v2/results/training/<name>/ (logs, grids, GA curves, train_time.txt). Everything is
built and run from v2/ only (v2/sim, v2/tracks, v2/scripts); a step whose output exists is skipped (resume).

Setup of every work folder (as the v1 start-rule round, startrule.SETUP): 36 ms control tick and ToF period, reading
age 13-41 ms, smoothing 0.0159 per tick, track 118 mm, 8340.4 ticks/rev, wheel FF 2.7 / 15, constant-speed
v_min 0.0115 m/s; the model file's track_width line is set to 0.118 (startrule.fix_track).

Training set (v2/sim/*/sim_config.txt train_tracks): the 72 real-width v1 tracks + the 15 snake training tracks
(gen_snake_tracks.py). The held-out snake tracks are never used here.

Recipes = the v1 Kaggle retrains, with the v2 changes:
  PID            constspeed_train (grid KP x KI x KD x CLIP, best 10 re-scored, GA in chunks scored by tune.score), gap
                 rule on, + bs_jump_m in the grid (JUMPS)                                     (v1: str-sr-pid)
  LineFit        same pipeline, grid KH x KC x WM x JUMPS, start rule on, min_fit_spread_m fixed at v1's choice
  LineFitHough   as LineFit, --coarse 3 --gens 40                                               (v1: str-sr-hough)
  LineFitRANSAC  as LineFit, --coarse 3 --gens 30                                               (v1: str-sr-ransac)
  NNLineFit      DAgger 6 x 8 (planning teacher) + ES (ES_SECONDS, default 4800) from the v1 model + jump rule; then
                 the jump threshold chosen over JUMPS by crash % at 1x on the training tracks (seed 7, 5 runs)
  NN582          job10 'nn base' (imitation of the PID on the training tracks, 3 DAgger rounds, then the GA, --gens)
                 AND the GA from the v1 model; the best of the three by crash % at 1x on the training tracks (seed 7)
  NNMap          nnmap_36ms (DAgger 6 x 8 + ES ES_SECONDS, default 7200, training tracks + the sharp-turn set),
                 started from the v1 model; dagger vs es by crash % at 1x on the training tracks (seed 7)
v2 fitness: error_params.txt parallel_weight 10, center_weight 20, crash_penalty 413 (GA / ES reward); ES --crash-extra
6200 (v1 3000, scaled by the same 2.07); tune.score W_CENTRE 1.0 per mm, W_HEADING 1.0 per degree (grid / GA selection).
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "exp"))
sys.path.insert(0, os.path.join(HERE, "tune"))
import common as C  # noqa: E402
import tune  # noqa: E402
import startrule as SR  # noqa: E402
from nnmap_36ms import merge, TEACH  # noqa: E402

V2 = C.ROOT
MODELS = os.path.join(V2, "models")
OLD = os.path.join(MODELS, "old")
TRAIN = os.path.join(V2, "results", "training")
SETUP = SR.SETUP
JUMPS = [0.05, 0.08, 0.12]           # opening threshold (m), searched by training; 0.08 = the starting value
SPREAD = {"LineFit": 0.12, "LineFitHough": 0.05, "LineFitRANSAC": 0.12, "NNLineFit": 0.12}  # v1's trained choice
CRASH_EXTRA = "6200"                 # ES: v1 3000 x 2.07 (the fitness scale-up of error_params.txt)
BS = SR.BS                           # blind_start 1, bs_width_m 0.2, bs_margin_m 0.1, bs_speed_frac 0.25
GAP = SR.GAP                         # gap_aware 1, bs_width_m 0.2, bs_margin_m 0.1
FOLDER = {"PID": "PID", "LineFit": "LineFit", "LineFitHough": "LineFitHough", "LineFitRANSAC": "LineFit",
          "NNLineFit": "NNMap", "NN582": "NN", "NNMap": "NNMap"}
OLD_MODEL = {k: os.path.join(OLD, f"{k}.txt") for k in FOLDER}


def train_tracks():
    tr, _ = tune.track_sets("LineFit")
    return tr


# Every work folder gets SETUP (the script's own overrides win) and the robot's track_width in its model file, as
# tools/exp/at118.py did for the v1 experiments.
_wd = tune.workdir


def _workdir(folder, name, overrides=None, model_text=None):
    d = _wd(folder, name, merge(SETUP, overrides or {}), model_text)
    m = os.path.join(d, tune.MODEL[folder])
    if os.path.exists(m):
        t = SR.fix_track(open(m).read())
        open(m, "w").write(t)
    return d


tune.workdir = _workdir


def note(name, text):
    os.makedirs(os.path.join(TRAIN, name), exist_ok=True)
    open(os.path.join(TRAIN, name, "train_time.txt"), "a").write(text)
    print(text, end="", flush=True)


# ------------------------------------------------------------------ PID and the LineFit family (grid + GA)
def train_classic(name, a):
    import constspeed_train as T
    T.CS = merge(T.CS, SETUP)
    T.TR = os.path.join(TRAIN, name)
    T.MODELS = MODELS
    os.makedirs(T.TR, exist_ok=True)
    if name == "PID":
        mk0 = T.model_maker("PID")
        T.model_maker = lambda c: (lambda kp, ki, kd, clip, j: SR.fix_track(mk0(kp, ki, kd, clip)) + GAP + f"bs_jump_m {j:g}\n")
        pts0 = T.points

        def points(c):
            pts, names = pts0("PID")
            return [p + (j,) for p in pts for j in JUMPS], names + ["bs_jump_m"]
    else:
        mk0 = T.model_maker(name)
        sp = SPREAD[name]
        T.model_maker = lambda c: (lambda kh, kc, wm, j: SR.fix_track(mk0(kh, kc, wm)) + BS + f"min_fit_spread_m {sp:g}\nbs_jump_m {j:g}\n")
        pts0 = T.points

        def points(c):
            pts, names = pts0(name)
            return [p + (j,) for p in pts for j in JUMPS], names + ["bs_jump_m"]
    T.points = points
    if os.path.exists(os.path.join(MODELS, f"{name}.txt")):
        return
    T.train(name, a)
    shutil.copy(os.path.join(T.TR, f"train_time_{name}.txt"), os.path.join(T.TR, "train_time.txt"))


# ------------------------------------------------------------------ NN-LineFit (DAgger + ES, then the jump threshold)
def train_nnlf(a):
    os.environ["NLF_VARIANT"] = "nnlf"
    import nnlf_full as F
    F.OUT = os.path.join(TRAIN, "NNLineFit")
    os.makedirs(F.OUT, exist_ok=True)
    if os.path.exists(os.path.join(MODELS, "NNLineFit.txt")):
        return
    start = os.path.join(F.OUT, "start.txt")
    base = re.sub(r"^bs_jump_m .*\n", "", open(OLD_MODEL["NNLineFit"]).read(), flags=re.M)
    open(start, "w").write(base.rstrip("\n") + "\nbs_jump_m 0.08\n")
    F.OLD = start
    F.T36 = SETUP
    F.t_ref = lambda: str(json.load(open(os.path.join(OLD, "nnmap_teacher.json")))["best"])
    tracks = train_tracks()
    F.train_dir = lambda nm: tune.workdir("NNMap", "v2_" + nm, {"sim_config.txt": {"train_tracks": ", ".join(tracks)}})
    real_run = F.run
    F.run = lambda args, d, log: real_run([CRASH_EXTRA if x == "3000" and args[i - 1] == "--crash-extra" else x
                                          for i, x in enumerate(args)], d, log)
    t0 = time.time()
    F.cmd_dagger()
    F.cmd_es()
    sel = {}
    for cand in ("dagger", "es"):
        f = os.path.join(F.OUT, cand + ".txt")
        if not os.path.exists(f):
            continue
        b = re.sub(r"^(min_fit_spread_m|bs_jump_m) .*\n", "", open(f).read(), flags=re.M)
        if "blind_start" not in b:
            b = b.rstrip("\n") + "\n" + BS
        for j in JUMPS:
            text = b + f"min_fit_spread_m {SPREAD['NNLineFit']:g}\nbs_jump_m {j:g}\n"
            r = F.evaluate(f"v2_nlf_sel_{cand}_{j:g}", text, SETUP, trials=5, mults=(1.0,), seeds=(7,), tracks=tracks)
            sel[f"{cand} {j:g}"] = (r[1.0]["crash"], text)
            print(cand, j, "selection crash 1x", r[1.0]["crash"], flush=True)
    best = min(sel, key=lambda k: sel[k][0])
    open(os.path.join(MODELS, "NNLineFit.txt"), "w").write(sel[best][1])
    json.dump({"selection_crash_1x": {k: v[0] for k, v in sel.items()}, "chosen": best}, open(os.path.join(F.OUT, "select.json"), "w"), indent=1)
    note("NNLineFit", f"NNLineFit: wall time {(time.time() - t0) / 60:.1f} min on {os.cpu_count()} CPU threads (DAgger + ES "
                      f"{os.environ.get('ES_SECONDS', '7200')} s + selection of {len(sel)} candidates); chosen: {best} "
                      f"({sel[best][0]:.1f} % at 1x on the selection run)\n")


# ------------------------------------------------------------------ NN 5-8-2 (imitation + GA, and GA from v1)
def train_nn(a):
    import job245_train as J
    import job10 as J10
    out = os.path.join(TRAIN, "NN582")
    os.makedirs(out, exist_ok=True)
    if os.path.exists(os.path.join(MODELS, "NN582.txt")):
        return
    tracks = train_tracks()
    J.OV = {"sim_config.txt": {"train_tracks": ", ".join(tracks)}}
    J10.J = J
    t0 = time.time()
    env = dict(os.environ, OMP_NUM_THREADS=tune.THREADS)
    dp = tune.workdir("PID", "v2_nn_collect", J.OV)
    data = os.path.join(dp, "imitate_data.csv")
    subprocess.run([J10._imit_exe("collect", "PID"), data, str(a.episodes)], cwd=dp, check=True, env=env)
    d = tune.workdir("NN", "v2_nn_imit", J.OV)
    im_out = os.path.join(d, "imit.txt")
    subprocess.run([J10._imit_exe("fit", "NN"), data, im_out, "3", "0", "0"], cwd=d, check=True,
                   env=dict(env, IMITATE_PID_DIR=os.path.join(C.ROOT, "sim", "PID")))
    cands = {"imitation": open(im_out).read()}
    cands["GA from imitation"], _, s1 = J.ga("NN", "v2_nn_ga_imit", cands["imitation"], a.gens)
    cands["GA from v1 model"], _, s2 = J.ga("NN", "v2_nn_ga_old", open(OLD_MODEL["NN582"]).read(), a.gens)
    sel = {k: J.score_sel("NN", "v2_nn_sel_" + k.replace(" ", "_"), v) for k, v in cands.items()}
    best = min(sel, key=sel.get)
    open(os.path.join(MODELS, "NN582.txt"), "w").write(cands[best])
    for k, v in cands.items():
        open(os.path.join(out, k.replace(" ", "_") + ".txt"), "w").write(v)
    json.dump({"selection_crash_1x": sel, "chosen": best, "gens": a.gens}, open(os.path.join(out, "select.json"), "w"), indent=1)
    note("NN582", f"NN582: wall time {(time.time() - t0) / 60:.1f} min on {os.cpu_count()} CPU threads (imitation + 2 GA runs of "
                  f"{a.gens} generations, {s1 / 60:.0f} + {s2 / 60:.0f} min); chosen: {best} ({sel[best]:.1f} % at 1x on the selection run)\n")


# ------------------------------------------------------------------ NN-map (DAgger + ES from the v1 model)
def train_nnmap(a):
    import nnmap_36ms as M
    M.OUT = out = os.path.join(TRAIN, "NNMap")
    os.makedirs(out, exist_ok=True)
    if os.path.exists(os.path.join(MODELS, "NNMap.txt")):
        return
    t0 = time.time()
    tr, _ = M.tracks()  # the v2 training tracks + the sharp-turn set (made into v2/tracks by nnmap_sharp.make_tracks)
    ov = {"sim_config.txt": {"train_tracks": ", ".join(tr)}}
    exe = tune.build_train("NNMap")
    tref = str(json.load(open(os.path.join(OLD, "nnmap_teacher.json")))["best"])
    if not os.path.exists(os.path.join(out, "dagger.txt")):
        d = tune.workdir("NNMap", "v2_nnmap_dagger", ov)
        shutil.copy(OLD_MODEL["NNMap"], os.path.join(d, "start.txt"))
        # NNMAP_DAGGER_ITERS (default 6 = v1): one round on the 167 v2 + sharp tracks takes ~88 min on Kaggle, so 6 rounds
        # + 2 h ES exceed the 12 h session; the v2 run used 3 (round 3 was the best of the 5 that finished in the first try).
        M.run(exe, d, ["--phase", "dagger", "--resume", "start.txt", "--iters", os.environ.get("NNMAP_DAGGER_ITERS", "6"), "--episodes", "8", "--rec-every", "1",
                       "--cap", "700000", "--seed", "21", "--out", "out.txt", "--t-ref", tref] + TEACH, "dagger.log")
        shutil.copy(os.path.join(d, "out.txt"), os.path.join(out, "dagger.txt"))
    if not os.path.exists(os.path.join(out, "es.txt")):
        d = tune.workdir("NNMap", "v2_nnmap_es", ov)
        shutil.copy(os.path.join(out, "dagger.txt"), os.path.join(d, "start.txt"))
        M.run(exe, d, ["--phase", "es", "--resume", "start.txt", "--gens", "1000000", "--seconds", os.environ.get("ES_SECONDS", "7200"),
                       "--crash-extra", CRASH_EXTRA, "--eval-every", "10", "--eval-trials", "4", "--seed", "22", "--out", "out.txt"], "es.log")
        if os.path.exists(os.path.join(d, "out.txt")):
            shutil.copy(os.path.join(d, "out.txt"), os.path.join(out, "es.txt"))
    tracks = train_tracks()
    sel = {}
    for c in ("dagger", "es"):
        f = os.path.join(out, c + ".txt")
        if os.path.exists(f):
            r = C.evaluate("NNMap", f"v2_nnmap_sel_{c}", open(f).read(), SETUP, trials=5, mults=(1.0,), seeds=(7,), tracks=tracks)
            sel[c] = r[1.0]["crash"]
            print(c, "selection crash 1x", sel[c], flush=True)
    best = min(sel, key=sel.get)
    shutil.copy(os.path.join(out, best + ".txt"), os.path.join(MODELS, "NNMap.txt"))
    json.dump(dict(selection_crash_1x=sel, chosen=best, t_ref=tref), open(os.path.join(out, "select.json"), "w"), indent=1)
    note("NNMap", f"NNMap: wall time {(time.time() - t0) / 60:.1f} min on {os.cpu_count()} CPU threads (DAgger + ES "
                  f"{os.environ.get('ES_SECONDS', '7200')} s); chosen: {best} ({sel[best]:.1f} % at 1x on the selection run)\n")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("name", choices=list(FOLDER))
    ap.add_argument("--coarse", type=int, default=6)
    ap.add_argument("--fine", type=int, default=30)
    ap.add_argument("--gens", type=int, default=120)
    ap.add_argument("--episodes", type=int, default=20)
    ap.add_argument("--resume", default="")
    a = ap.parse_args()
    os.makedirs(MODELS, exist_ok=True)
    {"NNLineFit": train_nnlf, "NN582": train_nn, "NNMap": train_nnmap}.get(a.name, lambda a_: train_classic(a.name, a_))(a)
