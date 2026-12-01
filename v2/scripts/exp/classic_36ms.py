#!/usr/bin/env python3
"""classic_36ms.py - the classic controllers (PID, LineFit, LineFit-Hough, LineFit-RANSAC: constant-speed models; NN 5-8-2)
at the 36 ms control tick (the robot's tick, nnmap_36ms.T36) vs the 25 ms tick they were trained and benchmarked at.

    python tools/exp/classic_36ms.py run [LABEL...]   # main, hidden, straight B, section tracks at 25 and 36 ms
    python tools/exp/classic_36ms.py train LineFit-RANSAC   # its own recipe at 36 ms -> training/models/
    python tools/exp/classic_36ms.py table            # -> docs/results/classic_36ms/tables.md

Benchmarks as the report: main = constspeed_bench (72 tracks, 3 seeds x 10, 0x/1x/2x); hidden = the 12 hr_* tracks
(3 seeds x 30); straight corridors = straight_cs.py mode B (3 seeds x 10, widths 20/25/30/40 cm reported); section tracks =
failure_analysis.py eval (59 tracks, 3 seeds x 20). Each result file is skipped if it exists. MODELS can be pointed at a
retrained model (label "X @36ms retrained").
"""
import collections
import csv
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402
import constspeed_bench as CS  # noqa: E402
import nnmap_variants as N  # noqa: E402
from nnmap_36ms import T36, merge  # noqa: E402

OUT = os.path.join(C.RESULTS, "classic_36ms")
BASE = {"PID": "PID (constant speed)", "LineFit": "LineFit (constant speed)", "LineFit-Hough": "LineFit-Hough (constant speed)",
        "LineFit-RANSAC": "LineFit-RANSAC (constant speed)", "NN 5-8-2": "NN 5-8-2"}
TICKS = {"25ms": {}, "36ms": T36}
# label -> (folder, defines, model file, overrides)
MODELS = {}
for name, cs in BASE.items():
    f, defs, m = CS.ALL[cs]
    for tk, ov in TICKS.items():
        MODELS[f"{name} @{tk}"] = (f, defs, m, ov, cs)
RETRAINED = {"LineFit-RANSAC": ("LineFitRANSAC", "LineFit")}  # name -> (constspeed_train ctrl, folder)
for name, (ctrl, folder) in RETRAINED.items():
    MODELS[f"{name} @36ms retrained"] = (folder, [], os.path.join(OUT, "training", "models", f"{ctrl}.txt"), T36, BASE[name])
slug = lambda s: re.sub(r"\W+", "_", s).strip("_")  # noqa: E731


def evaluate(lab, name, **kw):
    folder, _, model, ov, cs = MODELS[lab]
    real = tune.build
    CS.ALL.setdefault(cs, MODELS[lab][:3])
    tune.build = lambda f, _c=cs: CS.exe(_c)
    try:
        return C.evaluate(folder, name, open(model).read(), ov, **kw)
    finally:
        tune.build = real


def dump(path, r):
    json.dump({str(m): {k: v for k, v in r[m].items()} for m in C.MULTS if m in r}, open(path, "w"), indent=1, default=str)


def run(lab):
    os.makedirs(os.path.join(OUT, "main"), exist_ok=True)
    os.makedirs(os.path.join(OUT, "hidden"), exist_ok=True)
    os.makedirs(os.path.join(OUT, "straight"), exist_ok=True)
    s = slug(lab)
    p = os.path.join(OUT, "main", f"eval_{s}.json")
    if not os.path.exists(p):
        r = evaluate(lab, "c36_main_" + s); dump(p, r); print(C.summary_line(lab, r), flush=True)
    p = os.path.join(OUT, "hidden", f"eval_{s}.json")
    if not os.path.exists(p):
        r = evaluate(lab, "c36_hid_" + s, trials=30, tracks=N.HELD); dump(p, r); print(C.summary_line(lab + " hr", r), flush=True)
    p = os.path.join(OUT, "straight", f"runs_B_{s}.csv")
    if not os.path.exists(p):
        straight(lab, p)
    fa = os.path.join(OUT, "failure", s)
    if not os.path.exists(os.path.join(fa, "per_track.csv")):
        import failure_analysis as FA
        folder, defs, model, ov, _ = MODELS[lab]
        FA.OUT = fa
        os.makedirs(fa, exist_ok=True)
        FA.CTRL = {lab: (folder, model, {d[2:].split("=")[0]: d.split("=")[1] for d in defs})}
        FA.OVR = {lab: ov}
        FA.cmd_eval()


def straight(lab, path):
    sys.path.insert(0, os.path.join(C.ROOT, "scripts", "straight"))
    import straight_bench as B
    import straight_cs as S
    S.setup("B")
    name = lab.split(" @")[0]
    folder, defs, _ = S.METHODS[name]
    model, ov = MODELS[lab][2], MODELS[lab][3]
    B.METHODS = {lab: (folder, defs, model)}
    real_wd = tune.workdir
    tune.workdir = lambda f, n, o, text=None: real_wd(f, n + "_" + slug(lab), merge(o or {}, ov), text)
    rows = []
    try:
        for sd in B.SEEDS:
            for ln in B.call(lab, 25, ["--tracks", ",".join(B.TRACKS), "--trials", str(B.TRIALS),
                                       "--mults", ",".join(f"{m:g}" for m in B.MULTS), "--seed0", str(sd)]):
                t = ln.split(",")
                if t[0] == "P":
                    w = int(t[1].split("/s")[1].split("_")[0])
                    rows.append([lab, 36 if ov else 25, sd, t[1], w, "errors" if "_err" in t[1] else "perfect"] + t[2:])
    finally:
        tune.workdir = real_wd
    with open(path, "w", newline="") as f:
        wr = csv.writer(f); wr.writerow(B.COLS); wr.writerows(rows)
    print("straight", lab, "done", flush=True)


def straight_cells(path):
    by = collections.defaultdict(lambda: collections.defaultdict(list))
    for x in csv.DictReader(open(path)):
        if x["mult"] in ("1", "1.0") and x["walls"] == "errors":
            by[x["width_cm"]][x["seed"]].append(int(x["crash"]))
    out = []
    for w in ("20", "25", "30", "40"):
        v = [100 * sum(a) / len(a) for a in by[w].values()]
        mu = sum(v) / len(v); sd = (sum((a - mu) ** 2 for a in v) / max(1, len(v) - 1)) ** 0.5
        out.append(f"{mu:.0f} ± {sd:.0f}")
    return out


def table():
    import failure_analysis as FA
    f = lambda d, k: f"{d[k]['crash']:.1f} ± {d[k]['std']:.1f}"  # noqa: E731
    out = []
    for name in BASE:
        labs = [lab for lab in MODELS if lab.startswith(name + " @") and os.path.exists(os.path.join(OUT, "main", f"eval_{slug(lab)}.json"))]
        out += [f"### {name}", "", "| | main 0x | main 1x | main 2x | speed 1x (m/s) | hidden hr_* 1x | straight B 20 / 25 / 30 / 40 cm (1x, errors) | section tracks 0x / 1x / 2x (59) |",
                "|---|---|---|---|---|---|---|---|"]
        for lab in labs:
            s = slug(lab)
            m = json.load(open(os.path.join(OUT, "main", f"eval_{s}.json")))
            h = json.load(open(os.path.join(OUT, "hidden", f"eval_{s}.json")))
            st = " / ".join(straight_cells(os.path.join(OUT, "straight", f"runs_B_{s}.csv")))
            FA.OUT = os.path.join(OUT, "failure", s)
            pt = FA.per_type(FA.load_per_track())
            tot = {mu: [0, 0] for mu in (0.0, 1.0, 2.0)}
            for (_, _, mu), v in pt.items():
                tot[mu][0] += v[0]; tot[mu][1] += v[1]
            sec = " / ".join(f"{100 * tot[mu][1] / tot[mu][0]:.1f}" for mu in (0.0, 1.0, 2.0))
            out.append(f"| {lab.split(' @')[1]} | {f(m, '0.0')} | {f(m, '1.0')} | {f(m, '2.0')} | {m['1.0']['speed']:.3f} | {f(h, '1.0')} | {st} | {sec} |")
        out.append("")
    open(os.path.join(OUT, "tables.md"), "w").write("\n".join(out))
    print("\n".join(out))


def train(name):
    """The controller's own recipe (tools/exp/constspeed_train.py: grid + refine + GA, same budget and selection), every
    evaluation and the GA at the 36 ms timing. Output: docs/results/classic_36ms/training/ (models/<ctrl>.txt)."""
    import argparse
    import constspeed_train as T
    ctrl = RETRAINED[name][0]
    T.CS = merge(T.CS, T36)
    T.TR = os.path.join(OUT, "training")
    T.MODELS = os.path.join(T.TR, "models")
    os.makedirs(T.TR, exist_ok=True)
    if not os.path.exists(os.path.join(T.MODELS, f"{ctrl}.txt")):
        T.train(ctrl, argparse.Namespace(coarse=6, fine=30, gens=120, resume=os.environ.get("RESUME", "")))


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    if a[0] == "run":
        for lab in a[1:] or list(MODELS):
            run(lab)
    elif a[0] == "train":
        train(a[1])
    elif a[0] == "table":
        table()
