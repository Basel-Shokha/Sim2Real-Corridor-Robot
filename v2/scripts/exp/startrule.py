#!/usr/bin/env python3
"""startrule.py - the blind-start rule for the LineFit family + gap-aware PID (docs/results/startrule/).

    python tools/exp/startrule.py run   [LABEL...]   # main, hidden, straight B, section tracks -> docs/results/startrule/
    python tools/exp/startrule.py train CTRL         # PID | PIDnogap | LineFit | LineFitHough | LineFitRANSAC | NNLineFit
    python tools/exp/startrule.py table              # -> docs/results/startrule/tables.md

Setup of EVERY number (SETUP): the 36 ms timing (nnmap_36ms.T36) + the robot values of robot_hardware.txt of 2026-11-28
(track 118 mm, 8340.4 ticks/rev, wheel FF 2.7 / 15, constant-speed v_min 0.0115 m/s), set explicitly in every work
folder (NNMap/ and LineFitHough/ sim_config.txt still hold 124.2 mm). The model files' own "track_width" line (LineFit's
odometry reads it; 0.1242 in the committed models) is set to 0.118 too, as the firmware uses the robot's value.
"@124.9" labels: the same models with the previous calibration (124.9 mm, 8291.5, FF 2.785 / 4, v_min 0.013).

Start rule (BlindStart.hpp): while there is no axis, gap-aware PID (a side reading >= bs_width_m + bs_margin_m is a gap
-> follow the other wall at bs_width_m / 2; both far -> straight) at speed_frac 0.25; min_fit_spread_m in the grid.
Benchmarks = tools/exp/classic_36ms.py (the report's): main 72 tracks 3 seeds x 10 0x/1x/2x; hidden hr_* 3 x 30; straight
corridors mode B; 59 section tracks 3 x 20.
"""
import argparse
import json
import os
import re
import shutil
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402
import constspeed_bench as CS  # noqa: E402
import classic_36ms as K  # noqa: E402
from nnmap_36ms import T36, merge  # noqa: E402

OUT = os.path.join(C.RESULTS, "startrule")
TRW = 0.118
HW118 = {"sim_config.txt": {"track_width_m": 0.118, "enc_ticks_per_rev": 8340.4, "wheel_ff_gain": 2.7, "wheel_ff_static": 15},
         "error_params.txt": {"cs_v_min_mps": 0.0115}}
HW124 = {"sim_config.txt": {"track_width_m": 0.1249, "enc_ticks_per_rev": 8291.5, "wheel_ff_gain": 2.785, "wheel_ff_static": 4},
         "error_params.txt": {"cs_v_min_mps": 0.013}}
SETUP = merge(T36, HW118)
OLD = merge(T36, HW124)
# Start-rule defaults: expected width 0.20 m = the widest of the 72 real-width training tracks (18-20 cm, common.RW);
# margin 0.10 m: far = a side reading >= 0.30 m. A centred robot reads ~0.13 m per side in 20 cm, ~0.28 m in 40 cm.
BS = "blind_start 1\nbs_width_m 0.2\nbs_margin_m 0.1\nbs_speed_frac 0.25\n"
GAP = "gap_aware 1\nbs_width_m 0.2\nbs_margin_m 0.1\n"
SPREADS = [0.03, 0.05, 0.08, 0.12]
P = lambda *a: os.path.join(C.ROOT, "sim", *a)  # noqa: E731
MD = os.path.join(OUT, "training", "models")
# name -> (folder, defines, current model, straight_cs METHODS key)
CUR = {
    "PID": ("PID", [], P("PID", "best_pid_model_constspeed.txt")),
    "LineFit": ("LineFit", [], P("LineFit", "best_linefit_model_constspeed.txt")),
    "LineFit-Hough": ("LineFitHough", [], P("LineFitHough", "best_linefit_model_constspeed.txt")),
    "LineFit-RANSAC": ("LineFit", [], P("LineFit", "best_linefit_model_ransac_constspeed.txt")),
    "NN-LineFit": ("NNMap", ["-DNNLF=1"], os.path.join(C.RESULTS, "nnmap_models", "nnlf.txt")),
    "NN 5-8-2": ("NN", [], P("NN", "best_robot_model.txt")),
    "NN-map": ("NNMap", [], P("NNMap", "best_nnmap_model.txt")),
}
TRAINED = {"PID": "PID", "LineFit": "LineFit", "LineFit-Hough": "LineFitHough", "LineFit-RANSAC": "LineFitRANSAC",
           "NN-LineFit": "NNLineFit"}
MODELS = {}  # label -> (folder, defines, model file, overrides, CS.ALL key)


def reg(lab, folder, defs, model, ov):
    MODELS[lab] = (folder, defs, model, ov, "sr " + lab)
    CS.ALL["sr " + lab] = (folder, defs, model)


for n, (f, d, m) in CUR.items():
    reg(f"{n} @baseline", f, d, m, SETUP)
for n in ("NN 5-8-2", "NN-map", "NN-LineFit"):
    reg(f"{n} @124.9", *CUR[n], OLD)
for n, c in TRAINED.items():
    reg(f"{n} @new", CUR[n][0], CUR[n][1], os.path.join(MD, f"{c}.txt"), SETUP)
reg("PID @retrained no gap", "PID", [], os.path.join(MD, "PIDnogap.txt"), SETUP)
reg("PID @baseline + gap rule", "PID", [], os.path.join(OUT, "models_rule_only", "PID.txt"), SETUP)
for n in ("LineFit", "LineFit-Hough", "LineFit-RANSAC", "NN-LineFit"):
    reg(f"{n} @baseline + start rule", *CUR[n][:2], os.path.join(OUT, "models_rule_only", n + ".txt"), SETUP)


def fix_track(text):
    """The model file's track_width (LineFit odometry) = the robot's, as in the firmware."""
    return re.sub(r"^track_width .*$", f"track_width {TRW}", text, flags=re.M)


def rule_only_models():
    """Current gains + the rule, untrained (spread stays 0.12): shows the rule's own effect."""
    d = os.path.join(OUT, "models_rule_only")
    os.makedirs(d, exist_ok=True)
    open(os.path.join(d, "PID.txt"), "w").write(open(CUR["PID"][2]).read() + GAP)
    for n in ("LineFit", "LineFit-Hough", "LineFit-RANSAC", "NN-LineFit"):
        open(os.path.join(d, n + ".txt"), "w").write(open(CUR[n][2]).read().rstrip("\n") + "\n" + BS)


def install_into_classic():
    """classic_36ms.run / straight / failure use their module globals: point them at this registry and folder."""
    K.OUT = OUT
    K.MODELS = MODELS
    real = C.evaluate

    def ev(folder, name, model_text=None, overrides=None, **kw):
        return real(folder, name, fix_track(model_text) if model_text else model_text, overrides, **kw)
    C.evaluate = ev
    real_wd = tune.workdir

    def wd(folder, name, overrides=None, model_text=None):
        d = real_wd(folder, name, overrides, model_text)
        m = os.path.join(d, tune.MODEL[folder])
        if os.path.exists(m):
            t = fix_track(open(m).read())
            open(m, "w").write(t)
        return d
    tune.workdir = wd


def run(labels):
    rule_only_models()
    install_into_classic()
    import failure_analysis as FA
    sys.path.insert(0, os.path.join(C.ROOT, "scripts", "straight"))
    import straight_cs as S
    for lab in labels:
        folder, defs, model, ov, cs = MODELS[lab]
        if not os.path.exists(model):
            print("skip (no model yet):", lab, flush=True)
            continue
        S.METHODS[lab.split(" @")[0]] = (folder, ["-D" + tune.DEF[folder]] + defs, model)
        FA.CTRL = {}
        K.run(lab)


def table():
    install_into_classic()
    K.BASE = {n: n for n in CUR}
    K.table()


# ---------------------------------------------------------------- training
def train(ctrl, a):
    if ctrl == "NNLineFit":
        return train_nnlf(a)
    import constspeed_train as T
    T.CS = merge(T.CS, SETUP)
    T.TR = os.path.join(OUT, "training")
    T.MODELS = MD
    os.makedirs(MD, exist_ok=True)
    base_ctrl = "PID" if ctrl.startswith("PID") else ctrl
    tag_extra = GAP if ctrl == "PID" else ""
    if base_ctrl == "PID":
        mk0 = T.model_maker("PID")
        T.model_maker = lambda c: (lambda *p: fix_track(mk0(*p)) + tag_extra)
        pts_pid = T.points
        T.points = lambda c: pts_pid("PID")
    else:
        mk0 = T.model_maker(ctrl)
        T.model_maker = lambda c: (lambda kh, kc, wm, sp: fix_track(mk0(kh, kc, wm)) + BS + f"min_fit_spread_m {sp:g}\n")
        pts0 = T.points

        def points(c):
            pts, names = pts0(c)
            return [p + (s,) for p in pts for s in SPREADS], names + ["min_fit_spread_m"]
        T.points = points
    T.FOLDER["PIDnogap"] = "PID"
    if not os.path.exists(os.path.join(MD, f"{ctrl}.txt")):
        T.train(ctrl, a)


def train_nnlf(a):
    """tools/exp/nnlf_full.py recipe (DAgger 6 x 8, ES) at SETUP, started from the current model + the start rule; then the
    min spread chosen by a selection run (training tracks, 1x, seed 7, 5 runs) over SPREADS; kept only if better than the
    current model + start rule (same selection run)."""
    os.environ["NLF_VARIANT"] = "nnlf"
    import nnlf_full as F
    F.OUT = os.path.join(OUT, "training", "nnlf")
    os.makedirs(F.OUT, exist_ok=True)
    start = os.path.join(F.OUT, "start.txt")
    open(start, "w").write(open(CUR["NN-LineFit"][2]).read().rstrip("\n") + "\n" + BS)
    F.OLD = start
    F.T36 = SETUP
    real_td = F.train_dir
    F.train_dir = lambda name: tune.workdir("NNMap", "sr_" + name, merge(SETUP, {"sim_config.txt": {"train_tracks": ", ".join(C.RW)}}))
    t0 = time.time()
    F.cmd_dagger()
    F.cmd_es()
    sel = {}
    for cand in ("old", "dagger", "es"):
        f = start if cand == "old" else os.path.join(F.OUT, cand + ".txt")
        if not os.path.exists(f):
            continue
        base = re.sub(r"^min_fit_spread_m .*\n", "", open(f).read(), flags=re.M)
        if "blind_start" not in base:
            base = base.rstrip("\n") + "\n" + BS
        for sp in SPREADS:
            text = base + f"min_fit_spread_m {sp:g}\n"
            r = F.evaluate(f"sr_nlf_sel_{cand}_{sp:g}", text, SETUP, trials=5, mults=(1.0,), seeds=(7,), tracks=C.RW)
            sel[f"{cand} {sp:g}"] = (r[1.0]["crash"], text)
            print(cand, sp, "selection crash 1x", r[1.0]["crash"], flush=True)
    best = min(sel, key=lambda k: sel[k][0])
    os.makedirs(MD, exist_ok=True)
    open(os.path.join(MD, "NNLineFit.txt"), "w").write(sel[best][1])
    json.dump({"selection_crash_1x": {k: v[0] for k, v in sel.items()}, "chosen": best}, open(os.path.join(F.OUT, "select.json"), "w"), indent=1)
    open(os.path.join(OUT, "training", "train_time_NNLineFit.txt"), "w").write(
        f"NNLineFit: wall time {(time.time() - t0) / 60:.1f} min on {os.cpu_count()} CPU threads (DAgger + ES {os.environ.get('ES_SECONDS', '7200')} s + "
        f"selection of {len(sel)} candidates); chosen: {best} ({sel[best][0]:.1f} % at 1x on the selection run)\n")
    F.train_dir = real_td


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("what", choices=["run", "train", "table"])
    ap.add_argument("args", nargs="*")
    ap.add_argument("--coarse", type=int, default=6)
    ap.add_argument("--fine", type=int, default=30)
    ap.add_argument("--gens", type=int, default=120)
    ap.add_argument("--resume", default="")
    a = ap.parse_args()
    if a.what == "run":
        run(a.args or list(MODELS))
    elif a.what == "train":
        train(a.args[0], a)
    else:
        table()
