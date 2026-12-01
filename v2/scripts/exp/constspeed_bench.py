#!/usr/bin/env python3
"""constspeed_bench.py - benchmarks of the constant-speed models (docs/results/constspeed/).

    python tools/exp/constspeed_bench.py main [LABEL ...]   # main benchmark -> main/eval_<label>.json
    python tools/exp/constspeed_bench.py fa [LABEL...]           # failure analysis on the 59 section tracks -> failure/
    python tools/exp/constspeed_bench.py report             # main/README tables (and failure tables) as markdown

Main benchmark = tools/exp/common.py (as docs/results/SUMMARY_2026-11.md): the 72 real-width tracks, 3 evaluation seeds
x 10 runs per track, noise 0x / 1x / 2x on every track, 25 ms control tick (each folder's sim_config.txt). Every model is
evaluated here with the same seeds, the old "as designed" ones too (so the old / new columns are directly comparable).
Failure analysis = tools/exp/failure_analysis.py eval (59 section tracks, 3 seeds x 20 runs, fixed start, 0x/1x/2x),
for the constant-speed models (+ the as-designed RANSAC model, which the first failure analysis did not have).
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402

ROOT = C.ROOT
OUT = os.path.join(C.RESULTS, "constspeed")
NM = os.path.join(C.RESULTS, "nnmap_models")
P = lambda *a: os.path.join(ROOT, "sim", *a)  # noqa: E731
# label -> (folder, extra compile defines, model file)
OLD = {
    "PID (as designed)": ("PID", [], P("PID", "best_pid_model.txt")),
    "LineFit (as designed)": ("LineFit", [], P("LineFit", "best_linefit_model.txt")),
    "LineFit-Hough (as designed)": ("LineFitHough", [], P("LineFitHough", "best_linefit_model.txt")),
    "LineFit-RANSAC (as designed)": ("LineFit", [], os.path.join(C.RESULTS, "linefit_fit_methods", "model_ransac.txt")),
}
NEW = {
    "PID (constant speed)": ("PID", [], P("PID", "best_pid_model_constspeed.txt")),
    "LineFit (constant speed)": ("LineFit", [], P("LineFit", "best_linefit_model_constspeed.txt")),
    "LineFit-Hough (constant speed)": ("LineFitHough", [], P("LineFitHough", "best_linefit_model_constspeed.txt")),
    "LineFit-RANSAC (constant speed)": ("LineFit", [], P("LineFit", "best_linefit_model_ransac_constspeed.txt")),
}
NNS = {
    "NN 5-8-2": ("NN", [], P("NN", "best_robot_model.txt")),
    "NN-LineFit": ("NNMap", ["-DNNLF=1"], os.path.join(NM, "nnlf.txt")),
    "NN-map": ("NNMap", [], P("NNMap", "best_nnmap_model.txt")),
    "NN-map wide": ("NNMap", ["-DNNMAP_H1=32", "-DNNMAP_H2=32"], os.path.join(NM, "wide.txt")),
}
ALL = {**OLD, **NEW, **NNS}
BUILD = tune.build  # the real builder (cmd_main swaps tune.build while it evaluates)


def slug(label):
    return "".join(c if c.isalnum() else "_" for c in label).strip("_")


def exe(label):
    folder, defs, _ = ALL[label]
    if not defs:
        return BUILD(folder)
    e = os.path.join(tune.WORK, "bin", "evalrun_" + folder + "_" + "_".join(d.lstrip("-D").replace("=", "") for d in defs))
    os.makedirs(os.path.dirname(e), exist_ok=True)
    src = os.path.join(ROOT, "scripts", "tune", "evalrun.cpp")
    return tune._build_if_changed(e, tune._deps(folder, src),
                                  ["g++", "-std=c++17", "-O3", "-fopenmp", f"-D{tune.DEF[folder]}"] + defs + ["-I.", src, "-o", e],
                                  os.path.join(ROOT, "sim", folder))


def cmd_main(labels):
    os.makedirs(os.path.join(OUT, "main"), exist_ok=True)
    for label in labels or ALL:
        folder, _, model = ALL[label]
        if os.path.exists(os.path.join(OUT, "main", f"eval_{slug(label)}.json")) and not os.environ.get("CS_REDO"):
            print(label, "already evaluated (main/eval_*.json; CS_REDO=1 to redo)", flush=True)
            continue
        real_build = tune.build
        tune.build = lambda f, _l=label: exe(_l)  # common.run_raw builds through tune.build
        try:
            r = C.evaluate(folder, "csb_" + slug(label), open(model).read())
        finally:
            tune.build = real_build
        keep = {str(m): {k: v for k, v in r[m].items()} for m in C.MULTS}
        keep["causes_1x"] = {}
        for (tr, m, cause), n in r["causes"].items():
            if m == 1.0:
                keep["causes_1x"][cause] = keep["causes_1x"].get(cause, 0) + n
        json.dump(keep, open(os.path.join(OUT, "main", f"eval_{slug(label)}.json"), "w"), indent=1)
        print(C.summary_line(label, r) + f" | speed 1x {r[1.0]['speed']:.3f} m/s", flush=True)


FA_CTRL = {**{k.replace(" (constant speed)", " (const)"): v for k, v in NEW.items()},
           "LineFit-RANSAC (as designed)": OLD["LineFit-RANSAC (as designed)"]}


def cmd_fa(labels=()):
    """labels: evaluate only these controllers and keep the other controllers' rows of per_track.csv / crashes.csv."""
    import csv
    import failure_analysis as FA
    FA.OUT = os.path.join(OUT, "failure")
    os.makedirs(FA.OUT, exist_ok=True)
    FA.CTRL = {k: (f, m, {}) for k, (f, _, m) in FA_CTRL.items() if not labels or k in labels}
    keep = {}
    for name in ("per_track.csv", "crashes.csv"):
        p = os.path.join(FA.OUT, name)
        if labels and os.path.exists(p):
            keep[name] = [r for r in csv.reader(open(p))][1:]
            keep[name] = [r for r in keep[name] if r[0] not in labels]
    FA.cmd_eval()
    for name, old in keep.items():
        p = os.path.join(FA.OUT, name)
        rows = list(csv.reader(open(p)))
        csv.writer(open(p, "w", newline=""), lineterminator="\n").writerows(rows[:1] + old + rows[1:])


PAIRS = [("PID", "PID"), ("LineFit", "LineFit"), ("LineFit-Hough", "LineFit-Hough"), ("LineFit-RANSAC", "LineFit-RANSAC")]


def plot_main(ld):
    """main/crash_old_vs_new.png: crash % at 0x / 1x / 2x, as designed vs constant speed, per controller."""
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    plt.rcParams.update({"font.size": 10, "axes.spines.top": False, "axes.spines.right": False})
    fig, axs = plt.subplots(1, 3, figsize=(12, 3.8), sharey=True)
    names = [n for n, _ in PAIRS]
    for ax, m in zip(axs, ("0.0", "1.0", "2.0")):
        for j, (ver, col) in enumerate((("as designed", "#2a78d6"), ("constant speed", "#f29a2e"))):
            rs = [ld(f"{n} ({ver})") for n in names]
            ax.bar([i + (j - 0.5) * 0.38 for i in range(len(names))], [r[m]["crash"] for r in rs], 0.36,
                   yerr=[r[m]["std"] for r in rs], color=col, label=ver, capsize=2)
        ax.set_xticks(range(len(names))); ax.set_xticklabels(names, rotation=20, fontsize=9)
        ax.set_title(f"noise {float(m):g}x", fontsize=10); ax.grid(axis="y", color="#e6e6e6")
    axs[0].set_ylabel("crash % (72 tracks, 3 seeds x 10 runs)")
    axs[0].legend(frameon=False, fontsize=9)
    fig.suptitle("Main benchmark: as designed vs constant cruise speed", fontsize=11)
    fig.tight_layout(); fig.savefig(os.path.join(OUT, "main", "crash_old_vs_new.png"), dpi=150); plt.close(fig)


def cmd_report():
    """Markdown tables (stdout): main old vs new + NNs, failure analysis per section type old vs new."""
    def ld(label):
        p = os.path.join(OUT, "main", f"eval_{slug(label)}.json")
        return json.load(open(p)) if os.path.exists(p) else None

    def cell(r, m):
        return f"{r[m]['crash']:.1f} ± {r[m]['std']:.1f}" if r else "–"
    out = ["| Controller | version | crash 0x | crash 1x | crash 2x | finish 1x (s) | speed 1x (m/s) | centre 1x (mm) |",
           "|---|---|---|---|---|---|---|---|"]
    for name, _ in PAIRS:
        for ver in ("as designed", "constant speed"):
            r = ld(f"{name} ({ver})")
            if r:
                out.append(f"| {name} | {ver} | {cell(r, '0.0')} | {cell(r, '1.0')} | {cell(r, '2.0')} | {r['1.0']['finish_s']:.1f} | "
                           f"{r['1.0']['speed']:.3f} | {r['1.0']['centre_mm']:.1f} |")
    for name in NNS:
        r = ld(name)
        if r:
            out.append(f"| {name} | as is | {cell(r, '0.0')} | {cell(r, '1.0')} | {cell(r, '2.0')} | {r['1.0']['finish_s']:.1f} | "
                       f"{r['1.0']['speed']:.3f} | {r['1.0']['centre_mm']:.1f} |")
    print("## main\n" + "\n".join(out))
    plot_main(ld)
    import failure_analysis as FA
    FA.OUT = os.path.join(C.RESULTS, "failure_analysis")
    old = FA.per_type(FA.load_per_track())
    FA.OUT = os.path.join(OUT, "failure")
    if not os.path.exists(os.path.join(FA.OUT, "per_track.csv")):
        return
    new = FA.per_type(FA.load_per_track())
    types = sorted({t for _, t, _ in new})
    cols = [("PID", "PID"), ("LineFit", "LineFit"), ("LineFit-Hough", "LineFit-Hough"), (None, "LineFit-RANSAC")]
    for m in (1.0, 2.0):
        hdr = "| section type | " + " | ".join(f"{n} old | {n} const" for _, n in cols) + " |"
        lines = [hdr, "|---" * (1 + 2 * len(cols)) + "|"]
        for t in types:
            row = [t]
            for o, n in cols:
                a = old.get((o, t, m)) if o else new.get(("LineFit-RANSAC (as designed)", t, m))
                b = new.get((n + " (const)", t, m))
                row += [f"{100 * a[1] / a[0]:.0f}" if a and a[0] else "–", f"{100 * b[1] / b[0]:.0f}" if b and b[0] else "–"]
            lines.append("| " + " | ".join(row) + " |")
        print(f"## failure {m:g}x (crash %)\n" + "\n".join(lines))


if __name__ == "__main__":
    w = sys.argv[1] if len(sys.argv) > 1 else ""
    if w == "main":
        cmd_main(sys.argv[2:])
    elif w == "report":
        cmd_report()
    elif w == "fa":
        cmd_fa(sys.argv[2:])
    else:
        sys.exit(__doc__)
