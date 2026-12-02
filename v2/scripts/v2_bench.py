#!/usr/bin/env python3
"""v2_bench.py - v1 models vs v2 models, the same benchmarks and the same seeds.

    python v2/scripts/v2_bench.py run [LABEL...]     # default: every label whose model file exists
    python v2/scripts/v2_bench.py table               # -> v2/results/tables.md (+ tables.json)

Labels: "<controller> @v1" = v2/models/old/<key>.txt (the installed v1 model, copied), "<controller> @v2" =
v2/models/<key>.txt. All runs use the v1 start-rule setup (startrule.SETUP: 36 ms tick, track 118 mm, 8340.4 ticks/rev,
wheel FF 2.7 / 15, v_min 0.0115) and the v2 simulator; the v1 models have no bs_jump_m, so they run exactly as in v1.

Benchmarks (results in v2/results/bench/), the v1 report's (classic_36ms.run) plus two:
  main      the 72 real-width tracks, 3 seeds x 10 runs, 0x / 1x / 2x            main/eval_<label>.json
  hidden    the 12 hr_* tracks, 3 seeds x 30, 0x / 1x / 2x                         hidden/eval_<label>.json
  straight  straight corridors 18-40 cm (mode B), 3 seeds x 10, 0x / 1x / 2x        straight/runs_B_<label>.csv
  section   the 59 section tracks, 3 seeds x 20, 0x / 1x / 2x                       failure/<label>/per_track.csv
  snake     v2: snake training and held-out tracks per width, 3 seeds x 10, 0x/1x/2x snake/eval_<label>.json
Centring on straight corridors: mean |off-centre| (mm) and mean |heading error| (deg) over every navigating tick of every
run, 1x noise, both wall kinds, per width (from the straight runs).
"""
import collections
import csv
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "exp"))
sys.path.insert(0, os.path.join(HERE, "tune"))
sys.path.insert(0, os.path.join(HERE, "straight"))
import common as C  # noqa: E402
import tune  # noqa: E402
import startrule as SR  # noqa: E402
import classic_36ms as K  # noqa: E402
import constspeed_bench as CS  # noqa: E402

V2 = C.ROOT
OUT = os.path.join(V2, "results", "bench")
# display name -> (model key, folder, extra compile defines)
CTRL = {
    "PID": ("PID", "PID", []),
    "LineFit": ("LineFit", "LineFit", []),
    "LineFit-Hough": ("LineFitHough", "LineFitHough", []),
    "LineFit-RANSAC": ("LineFitRANSAC", "LineFit", []),
    "NN-LineFit": ("NNLineFit", "NNMap", ["-DNNLF=1"]),
    "NN 5-8-2": ("NN582", "NN", []),
    "NN-map": ("NNMap", "NNMap", []),
}
WIDTHS = (20, 25, 30, 35, 40)
RULED = ("PID", "LineFit", "LineFit-Hough", "LineFit-RANSAC", "NN-LineFit")  # controllers that have the opening / start rule
NORULE = os.path.join(OUT, "models_no_rule")  # the same models with the rule lines removed (made by no_rule_models())
VERS = ("v1", "v1 no rule", "v2", "v2 no rule")
MODELS = {}
for name, (key, folder, defs) in CTRL.items():
    for ver in VERS:
        if "no rule" in ver and name not in RULED:
            continue
        path = {"v1": os.path.join(V2, "models", "old", key + ".txt"), "v2": os.path.join(V2, "models", key + ".txt")}.get(
            ver, os.path.join(NORULE, f"{key}_{ver[:2]}.txt"))
        lab = f"{name} @{ver}"
        MODELS[lab] = (folder, defs, path, SR.SETUP, "v2b " + lab)
        CS.ALL["v2b " + lab] = (folder, defs, path)


def no_rule_models():
    """Ablation: each model WITHOUT the mechanism that ignores a side reading (PID gap rule, LineFit-family / NN-LineFit
    start rule, v1 far-reading or v2 jump version): the gap_aware / blind_start / bs_* lines are dropped, nothing else."""
    os.makedirs(NORULE, exist_ok=True)
    for name in RULED:
        key = CTRL[name][0]
        for ver in ("v1", "v2"):
            src = MODELS[f"{name} @{ver}"][2]
            if os.path.exists(src):
                keep = [ln for ln in open(src).read().splitlines() if not ln.split() or ln.split()[0] not in ("gap_aware", "blind_start")
                        and not ln.split()[0].startswith("bs_")]
                open(os.path.join(NORULE, f"{key}_{ver}.txt"), "w").write("\n".join(keep) + "\n")


def snake_sets():
    tr, _ = tune.track_sets("LineFit")
    train = [t for t in tr if t.startswith("snake_")]
    held = sorted(f[:-6] for f in os.listdir(os.path.join(V2, "tracks")) if f.startswith("snake_ho_") and f.endswith(".track"))
    return {"train": train, "held-out": held}


def width_of(track):
    return int(track.split("_w")[1].split("_")[0])


def setup():
    no_rule_models()
    SR.install_into_classic()  # model track_width = 0.118 in every work folder (as v1)
    K.OUT = OUT
    K.MODELS = MODELS
    import straight_cs as S
    for name, (key, folder, defs) in CTRL.items():
        S.METHODS[name] = (folder, ["-D" + tune.DEF[folder]] + defs, MODELS[f"{name} @v1"][2])


def snake(lab):
    p = os.path.join(OUT, "snake", f"eval_{K.slug(lab)}.json")
    if os.path.exists(p):
        return
    os.makedirs(os.path.dirname(p), exist_ok=True)
    res = {}
    for set_name, tracks in snake_sets().items():
        for w in WIDTHS:
            ts = [t for t in tracks if width_of(t) == w]
            r = K.evaluate(lab, f"v2b_snake_{K.slug(lab)}_{set_name}_{w}", trials=10, tracks=ts)
            res.setdefault(set_name, {})[str(w)] = {str(m): {k: r[m][k] for k in ("crash", "std", "n", "c", "centre_mm", "head_deg", "speed")}
                                                    for m in C.MULTS}
            print(lab, "snake", set_name, w, "cm: 1x", f"{r[1.0]['crash']:.1f} %", flush=True)
    json.dump(res, open(p, "w"), indent=1)


def run(labels):
    setup()
    import failure_analysis as FA
    for lab in labels:
        if not os.path.exists(MODELS[lab][2]):
            print("skip (no model yet):", lab, flush=True)
            continue
        FA.CTRL = {}
        K.run(lab)
        snake(lab)


# ------------------------------------------------------------------------------------------------ tables
def straight_quality(path):
    """Per width: crash % (1x, errors walls, mean of seeds), and over 1x runs of both wall kinds: mean |off-centre| mm,
    mean |heading error| deg (navigating ticks)."""
    crash = collections.defaultdict(lambda: collections.defaultdict(list))
    allc = collections.defaultdict(list)
    q = collections.defaultdict(lambda: [0.0, 0.0, 0])
    for x in csv.DictReader(open(path)):
        if x["mult"] not in ("1", "1.0"):
            continue
        w = int(x["width_cm"])
        allc[w].append(int(x["crash"]))
        if x["walls"] == "errors":
            crash[w][x["seed"]].append(int(x["crash"]))
        q[w][0] += float(x["sum_abs_lat_mm"]); q[w][1] += float(x["sum_abs_he_deg"]); q[w][2] += int(x["nav_ticks"])
    out = {}
    for w in sorted(q):
        v = [100 * sum(a) / len(a) for a in crash[w].values()]
        out[w] = dict(crash_all=100 * sum(allc[w]) / len(allc[w]), crash=sum(v) / len(v) if v else float("nan"), centre_mm=q[w][0] / max(1, q[w][2]), head_deg=q[w][1] / max(1, q[w][2]))
    return out


def section(lab):
    import failure_analysis as FA
    FA.OUT = os.path.join(OUT, "failure", K.slug(lab))
    pt = FA.per_type(FA.load_per_track())
    tot = {mu: [0, 0] for mu in C.MULTS}
    for (_, _, mu), v in pt.items():
        tot[mu][0] += v[0]; tot[mu][1] += v[1]
    return {str(mu): 100 * tot[mu][1] / tot[mu][0] for mu in C.MULTS}


def collect():
    data = {}
    for lab in MODELS:
        s = K.slug(lab)
        f = {k: os.path.join(OUT, *p) for k, p in (("main", ("main", f"eval_{s}.json")), ("hidden", ("hidden", f"eval_{s}.json")),
                                                     ("straight", ("straight", f"runs_B_{s}.csv")), ("snake", ("snake", f"eval_{s}.json")),
                                                     ("section", ("failure", s, "per_track.csv")))}
        if not all(os.path.exists(p) for p in f.values()):
            continue
        data[lab] = dict(main=json.load(open(f["main"])), hidden=json.load(open(f["hidden"])), straight=straight_quality(f["straight"]),
                         snake=json.load(open(f["snake"])), section=section(lab))
    return data


def table():
    setup()
    data = collect()
    json.dump(data, open(os.path.join(V2, "results", "tables.json"), "w"), indent=1, default=str)
    f = lambda d, k: f"{d[k]['crash']:.1f} ± {d[k]['std']:.1f}"  # noqa: E731
    out = ["## Crash % (old v1 model vs v2 model, same seeds)", "",
           "| controller | model | main 0x | main 1x | main 2x | hidden hr_* 1x | straight 20 / 25 / 30 / 40 cm (1x, errors) | "
           "59 section tracks 0x / 1x / 2x | snake train 1x | snake held-out 1x |", "|---|---|---|---|---|---|---|---|---|---|"]
    for name in CTRL:
        for ver in VERS:
            lab = f"{name} @{ver}"
            if lab not in data:
                continue
            d = data[lab]
            st = " / ".join(f"{d['straight'][w]['crash']:.0f}" for w in (20, 25, 30, 40))
            sec = " / ".join(f"{d['section'][str(m)]:.1f}" for m in C.MULTS)
            sn = {k: 100 * sum(v[str(w)]["1.0"]["c"] for w in WIDTHS) / max(1, sum(v[str(w)]["1.0"]["n"] for w in WIDTHS))
                  for k, v in d["snake"].items()}
            out.append(f"| {name} | {ver} | {f(d['main'], '0.0')} | {f(d['main'], '1.0')} | {f(d['main'], '2.0')} | {f(d['hidden'], '1.0')} | "
                       f"{st} | {sec} | {sn['train']:.1f} | {sn['held-out']:.1f} |")
    out += ["", "## Snake tracks per width, crash % at 1x (training / held-out)", "",
            "| controller | model | " + " | ".join(f"{w} cm" for w in WIDTHS) + " |", "|---|---|" + "---|" * len(WIDTHS)]
    for name in CTRL:
        for ver in VERS:
            lab = f"{name} @{ver}"
            if lab in data:
                sn = data[lab]["snake"]
                out.append(f"| {name} | {ver} | " + " | ".join(f"{sn['train'][str(w)]['1.0']['crash']:.0f} / {sn['held-out'][str(w)]['1.0']['crash']:.0f}"
                                                              for w in WIDTHS) + " |")
    widths = (18, 20, 25, 30, 40)
    out += ["", "## Straight corridors: mean off-centre (mm) / mean heading error (deg), 1x noise, per width", "",
            "| controller | model | " + " | ".join(f"{w} cm" for w in widths) + " |", "|---|---|" + "---|" * len(widths)]
    for name in CTRL:
        for ver in VERS:
            lab = f"{name} @{ver}"
            if lab in data:
                q = data[lab]["straight"]
                out.append(f"| {name} | {ver} | " + " | ".join(f"{q[w]['centre_mm']:.1f} / {q[w]['head_deg']:.2f}" for w in widths) + " |")
    out += ["", "## Wide corridors only (25-40 cm): crash % at 1x / mean off-centre mm / mean heading error deg",
            "Straight = the straight corridors (both wall kinds); snake = snake training + held-out tracks of that width.", "",
            "| controller | model | straight 25 | straight 30 | straight 40 | snake 25 | snake 30 | snake 35 | snake 40 |",
            "|---|---|---|---|---|---|---|---|---|"]
    for name in CTRL:
        for ver in VERS:
            lab = f"{name} @{ver}"
            if lab not in data:
                continue
            q, sn = data[lab]["straight"], data[lab]["snake"]
            cells = [f"{q[w]['crash_all']:.0f} / {q[w]['centre_mm']:.0f} / {q[w]['head_deg']:.1f}" for w in (25, 30, 40)]
            for w in (25, 30, 35, 40):
                a, b = sn["train"][str(w)]["1.0"], sn["held-out"][str(w)]["1.0"]
                n = a["n"] + b["n"]
                cells.append(f"{100 * (a['c'] + b['c']) / n:.0f} / {(a['centre_mm'] * a['n'] + b['centre_mm'] * b['n']) / n:.0f} / "
                             f"{(a['head_deg'] * a['n'] + b['head_deg'] * b['n']) / n:.1f}")
            out.append(f"| {name} | {ver} | " + " | ".join(cells) + " |")
    open(os.path.join(V2, "results", "tables.md"), "w").write("\n".join(out) + "\n")
    print("\n".join(out))


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    if a[0] == "run":
        run(a[1:] or list(MODELS))
    elif a[0] == "table":
        table()
