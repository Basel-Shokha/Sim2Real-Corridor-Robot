#!/usr/bin/env python3
"""nnlf_full.py - NN-LineFit (NNMap/LfNet.hpp, -DNNLF) trained with the FULL budget of the final NN-map recipe.

    python tools/exp/nnlf_full.py dagger      # DAgger 6 x 8 from docs/results/nnmap_models/nnlf.txt -> dagger.txt
    python tools/exp/nnlf_full.py es          # ES from dagger.txt for ES_SECONDS (default 7200) -> es.txt
    python tools/exp/nnlf_full.py select      # old / dagger / es on the 72 training tracks, 1x, seed 7 -> model.txt
    python tools/exp/nnlf_full.py main     [LABEL...]   # main benchmark (72 tracks, 3 seeds x 10, 0x/1x/2x)
    python tools/exp/nnlf_full.py hidden   [LABEL...]   # held-out hr_* tracks (30 x 3 seeds)
    python tools/exp/nnlf_full.py straight [LABEL...]   # straight corridors, mode B (tools/straight/straight_cs.py)
    python tools/exp/nnlf_full.py fa       [LABEL...]   # failure analysis, 59 section tracks
    NLF_VARIANT=nnlf_fb python tools/exp/nnlf_full.py ...  # variant: LineFit's PID drives until LineFit has an axis

Recipe = tools/exp/nnmap_36ms.py (the 36 ms NN-map retrain of this round): planning teacher (t-ref from
docs/results/nnmap_36ms/teacher.json, t-look 0.04, t-plan 1, t-centre 3), DAgger 6 x 8, cap 700000, rec-every 1,
seed 21; ES --crash-extra 3000 --eval-every 10 --eval-trials 4 seed 22 for 2 h; control tick 36 ms (T36). Training set:
the 72 real-width training tracks (common.RW; the sharp-turn set of nnmap_36ms is not used). The new model is kept only
if its 1x crash on the training tracks is below the old model's (same selection run). Outputs: docs/results/nnlf_full/;
a step whose output exists is skipped (resume across Kaggle sessions).
"""
import csv
import json
import os
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402
import nnmap_variants as N  # noqa: E402
from nnmap_36ms import T36, TEACH, merge, slug  # noqa: E402

# NLF_VARIANT=nnlf_fb: the same with LineFit's start-up PID fallback (-DNNLF_FB, NNMap/LfNet.hpp) -> docs/results/nnlf_fb/
VAR = os.environ.get("NLF_VARIANT", "nnlf")
OUT = os.path.join(C.RESULTS, "nnlf_full" if VAR == "nnlf" else VAR)
DEFS = N.V[VAR][0]
OLD = os.path.join(C.RESULTS, "nnmap_models", "nnlf.txt")
NEW = os.path.join(OUT, "model.txt")
# label -> (model file, config overrides). "@25ms" = the report's setup (each folder's sim_config.txt).
MODELS = {
    "old @25ms": (OLD, {}),
    "old @36ms": (OLD, T36),
    "new @36ms": (NEW, T36),
    "new @25ms": (NEW, {}),
}


def t_ref():
    return str(json.load(open(os.path.join(C.RESULTS, "nnmap_36ms", "teacher.json")))["best"])


def train_dir(name):
    return tune.workdir("NNMap", name + ("" if VAR == "nnlf" else "_" + VAR), merge(T36, {"sim_config.txt": {"train_tracks": ", ".join(C.RW)}}))


def run(args, d, logname):
    t0 = time.time()
    p = subprocess.run([N._exe("train", VAR)] + args, cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                       env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    open(os.path.join(OUT, logname), "a").write(p.stdout + f"\n# wall time {time.time() - t0:.0f} s\n")
    print(p.stdout[-1500:], flush=True)


def cmd_dagger():
    if os.path.exists(os.path.join(OUT, "dagger.txt")):
        return
    d = train_dir("nlf_dagger")
    shutil.copy(OLD, os.path.join(d, "start.txt"))
    run(["--phase", "dagger", "--resume", "start.txt", "--iters", "6", "--episodes", "8", "--rec-every", "1", "--cap", "700000",
         "--seed", "21", "--out", "out.txt", "--t-ref", t_ref()] + TEACH, d, "dagger.log")
    shutil.copy(os.path.join(d, "out.txt"), os.path.join(OUT, "dagger.txt"))


def cmd_es():
    if os.path.exists(os.path.join(OUT, "es.txt")):
        return
    d = train_dir("nlf_es")
    shutil.copy(os.path.join(OUT, "dagger.txt"), os.path.join(d, "start.txt"))
    run(["--phase", "es", "--resume", "start.txt", "--gens", "1000000", "--seconds", os.environ.get("ES_SECONDS", "7200"),
         "--crash-extra", "3000", "--eval-every", "10", "--eval-trials", "4", "--seed", "22", "--out", "out.txt"], d, "es.log")
    if os.path.exists(os.path.join(d, "out.txt")):
        shutil.copy(os.path.join(d, "out.txt"), os.path.join(OUT, "es.txt"))


def evaluate(label, text, ov, **kw):
    real = tune.build
    tune.build = lambda folder: N._exe("evalrun", VAR)  # common.run_raw builds through tune.build
    try:
        return C.evaluate("NNMap", label, text, ov, **kw)
    finally:
        tune.build = real


def cmd_select():
    if os.path.exists(os.path.join(OUT, "select.json")):
        return
    sel = {}
    for c, f in (("old", OLD), ("dagger", os.path.join(OUT, "dagger.txt")), ("es", os.path.join(OUT, "es.txt"))):
        if os.path.exists(f):
            r = evaluate(f"{VAR}_sel_{c}", open(f).read(), T36, trials=5, mults=(1.0,), seeds=(7,), tracks=C.RW)
            sel[c] = r[1.0]["crash"]
            print(c, "selection crash 1x", sel[c], flush=True)
    best = min(sel, key=sel.get)
    shutil.copy(OLD if best == "old" else os.path.join(OUT, best + ".txt"), NEW)
    json.dump(dict(selection_crash_1x=sel, chosen=best, improved=best != "old", t_ref=t_ref()),
              open(os.path.join(OUT, "select.json"), "w"), indent=1)


def cmd_main(labels):
    os.makedirs(os.path.join(OUT, "main"), exist_ok=True)
    for lab in labels:
        f = os.path.join(OUT, "main", f"eval_{slug(lab)}.json")
        if os.path.exists(f):
            continue
        model, ov = MODELS[lab]
        r = evaluate(VAR + "_main_" + slug(lab), open(model).read(), ov)
        json.dump({str(m): dict(r[m]) for m in C.MULTS}, open(f, "w"), indent=1, default=str)
        print(C.summary_line(lab, r) + f" | speed 1x {r[1.0]['speed']:.3f} m/s", flush=True)


def cmd_hidden(labels):
    os.makedirs(os.path.join(OUT, "hidden"), exist_ok=True)
    for lab in labels:
        f = os.path.join(OUT, "hidden", f"eval_{slug(lab)}.json")
        if os.path.exists(f):
            continue
        model, ov = MODELS[lab]
        r = evaluate(VAR + "_hid_" + slug(lab), open(model).read(), ov, trials=30, tracks=N.HELD)
        json.dump({str(m): dict(r[m]) for m in C.MULTS}, open(f, "w"), indent=1, default=str)
        print(C.summary_line(f"{lab} hr", r), flush=True)


def cmd_straight(labels):
    """straight_cs.py mode B (20 tracks, 3 seeds x 10, 0x/1x/2x), NN-LineFit only, one CSV per label."""
    sys.path.insert(0, os.path.join(C.ROOT, "scripts", "straight"))
    import straight_bench as B
    import straight_cs as S
    S.setup("B")
    os.makedirs(os.path.join(OUT, "straight"), exist_ok=True)
    real_wd = tune.workdir
    for lab in labels:
        path = os.path.join(OUT, "straight", f"runs_B_{slug(lab)}.csv")
        if os.path.exists(path):
            continue
        rows = []
        model, ov = MODELS[lab]
        B.METHODS = {lab: ("NNMap", ["-DCTRL_NNMAP"] + N.defs(VAR), model)}
        tune.workdir = lambda folder, name, o, text=None, _ov=ov: real_wd(folder, name + "_" + slug(lab), merge(o, _ov), text)
        try:
            for s in B.SEEDS:
                for ln in B.call(lab, 25, ["--tracks", ",".join(B.TRACKS), "--trials", str(B.TRIALS),
                                           "--mults", ",".join(f"{m:g}" for m in B.MULTS), "--seed0", str(s)]):
                    t = ln.split(",")
                    if t[0] == "P":
                        w = int(t[1].split("/s")[1].split("_")[0])
                        rows.append([lab, 36 if ov else 25, s, t[1], w, "errors" if "_err" in t[1] else "perfect"] + t[2:])
        finally:
            tune.workdir = real_wd
        with open(path, "w", newline="") as f:
            wr = csv.writer(f); wr.writerow(B.COLS); wr.writerows(rows)
        print("straight", lab, "done", flush=True)


def cmd_fa(labels):
    import failure_analysis as FA
    for lab in labels:  # one folder per label (separate Kaggle sessions never write the same file)
        FA.OUT = os.path.join(OUT, "failure", slug(lab))
        if os.path.exists(os.path.join(FA.OUT, "per_track.csv")):
            continue
        os.makedirs(FA.OUT, exist_ok=True)
        FA.CTRL = {lab: ("NNMap", MODELS[lab][0], dict(DEFS))}
        FA.OVR = {lab: MODELS[lab][1]}
        FA.cmd_eval()


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    steps = {"dagger": cmd_dagger, "es": cmd_es, "select": cmd_select}
    if a[0] in steps:
        steps[a[0]]()
    else:
        {"main": cmd_main, "hidden": cmd_hidden, "straight": cmd_straight, "fa": cmd_fa}[a[0]](a[1:] or list(MODELS))
