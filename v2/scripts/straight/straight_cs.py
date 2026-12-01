#!/usr/bin/env python3
"""straight_cs.py - straight-corridor benchmark with the CONSTANT-SPEED models (docs/results/straight_constspeed/).

    python tools/straight/straight_cs.py run  --mode A010 | A014 | B      # runs_<mode>.csv
    python tools/straight/straight_cs.py traj --mode A010 | A014 | B      # one example run per method (20 cm, errors, 1x)
    python tools/straight/straight_cs.py report                           # README tables + plots

Tracks, starts, seeds, budget and metrics = tools/straight/straight_bench.py (docs/results/straight): the 20 tracks of
tracks/straight/ (7 m, 18/20/25/30/40 cm, perfect walls / wall errors, each reversed), starts as far off-centre and as
crooked as fits (10 mm margin, heading cap 30 deg), 3 seeds x 10 runs per track, noise 0x / 1x / 2x, 25 ms control tick.

Modes:
  A010 / A014  "fixed speed": EVERY method drives at the same constant forward speed (0.10 / 0.14 m/s) and only steers.
               PID / LineFit / LineFit-Hough / LineFit-RANSAC: the constant-speed models with cs_base_mps = the speed
               (PID = base +- turn). NN 5-8-2: turn = (v_r - v_l) / 2 of its outputs. NN-map, NN-map wide, NN-LineFit:
               the turn output, the speed output is ignored (fixed_speed_mps, SimConfig.hpp).
  B            "as designed": the constant-speed models at their own speed (0.120 m/s = 0.013 + 0.75 x (0.156 - 0.013)),
               the NNs with their learned speed.
"""
import argparse
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import straight_bench as B  # noqa: E402
import straight_report as R  # noqa: E402

ROOT = B.ROOT
OUT = os.path.join(ROOT, "results", "straight_constspeed")
NM = B.NM
METHODS = {
    "PID": ("PID", ["-DCTRL_PID"], os.path.join(ROOT, "sim", "PID", "best_pid_model_constspeed.txt")),
    "LineFit": ("LineFit", ["-DCTRL_LINEFIT"], os.path.join(ROOT, "sim", "LineFit", "best_linefit_model_constspeed.txt")),
    "LineFit-Hough": ("LineFitHough", ["-DCTRL_LINEFIT"], os.path.join(ROOT, "sim", "LineFitHough", "best_linefit_model_constspeed.txt")),
    "LineFit-RANSAC": ("LineFit", ["-DCTRL_LINEFIT"], os.path.join(ROOT, "sim", "LineFit", "best_linefit_model_ransac_constspeed.txt")),
    "NN 5-8-2": B.METHODS["NN 5-8-2"],
    "NN-LineFit": B.METHODS["NN-LineFit"],
    "NN-map": B.METHODS["NN-map"],
    "NN-map wide": B.METHODS["NN-map wide"],
}
MODES = {"A010": 0.10, "A014": 0.14, "B": None}
COLORS = R.COLORS + ["#ec4647"]  # dataviz default categorical slots 1-8 (validated)
MARKERS = R.MARKERS + ["*"]


def setup(mode):
    """Point straight_bench at these methods, this output folder and this mode's overrides."""
    B.METHODS = METHODS
    B.OUT = OUT
    v = MODES[mode]
    extra = {} if v is None else {"cs_base_mps": f"{v:g}", "fixed_speed_mps": f"{v:g}"}
    base_start = dict(B.START)
    B.START = dict(base_start, **extra)


def run(mode, only=()):
    setup(mode)
    mine = os.path.join(OUT, f"runs_{mode}.csv")
    if only and os.path.exists(mine):  # keep the rows of the methods not re-run now
        os.replace(mine, os.path.join(OUT, "runs_25ms.csv"))
    B.run(25, list(only))
    os.replace(os.path.join(OUT, "runs_25ms.csv"), os.path.join(OUT, f"runs_{mode}.csv"))


def traj(mode):
    setup(mode)
    B.traj(25)
    os.replace(os.path.join(OUT, "traj_25ms.csv"), os.path.join(OUT, f"traj_{mode}.csv"))


# ------------------------------------------------------------------------------------------------ report
TITLE = {"A010": "mode A, everyone at 0.10 m/s", "A014": "mode A, everyone at 0.14 m/s",
         "B": "mode B, as designed (constant-speed models 0.120 m/s, NNs learned speed)"}


def load(mode):
    p = os.path.join(OUT, f"runs_{mode}.csv")
    if not os.path.exists(p):
        return None
    from collections import defaultdict
    cells = defaultdict(list)
    for r in csv.DictReader(open(p)):
        cells[(r["method"], int(r["width_cm"]), r["walls"], float(r["mult"]))].append(r)
    return cells


def plots(mode, cells):
    import math
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    import matplotlib.patches as mp
    from collections import defaultdict
    plt.rcParams.update({"font.size": 10, "axes.spines.top": False, "axes.spines.right": False, "axes.edgecolor": "#666666",
                         "axes.labelcolor": "#191919", "xtick.color": "#666666", "ytick.color": "#666666"})
    W = B.WIDTHS
    for key, ylabel, what, fname in (("crash", "crash % (60 runs per point)", "crash % vs width", "crash_vs_width"),
                                      ("cmean", "mean |distance from centre| (mm)", "centring error vs width (non-crashed runs)",
                                       "centring_vs_width")):
        fig, axs = plt.subplots(1, 2, figsize=(11, 4.2), sharey=True)
        for ax, wl in zip(axs, ("perfect", "errors")):
            for i, me in enumerate(METHODS):
                ys = [R.stats(cells[(me, w, wl, 1.0)])[key] for w in W]
                ax.plot(W, ys, color=COLORS[i], marker=MARKERS[i], lw=2, ms=7, label=me)
            ax.set_title(("perfect walls" if wl == "perfect" else "walls with errors") + ", 1x noise", fontsize=10, color="#191919")
            ax.set_xlabel("corridor width (cm)"); ax.set_xticks(W); ax.grid(axis="y", color="#e6e6e6", lw=0.8)
        axs[0].set_ylabel(ylabel)
        axs[1].legend(frameon=False, fontsize=9, loc="upper left", bbox_to_anchor=(1.0, 1.0))
        fig.suptitle(f"Straight corridors, {TITLE[mode]}: {what}", fontsize=11, color="#191919")
        fig.tight_layout(); fig.savefig(os.path.join(OUT, f"{fname}_{mode}.png"), dpi=150); plt.close(fig)
    tp = os.path.join(OUT, f"traj_{mode}.csv")
    if not os.path.exists(tp):
        return
    tr, walls, crash = defaultdict(list), defaultdict(list), {}
    for r in csv.DictReader(open(tp)):
        if r["kind"] == "X":
            tr[r["method"]].append((float(r["b"]), float(r["c"]), float(r["e"])))
        else:
            walls[r["method"]].append(tuple(float(r[k]) for k in "abcd"))
        crash[r["method"]] = r["crash"] == "1"
    n = len(METHODS)
    fig, axs = plt.subplots(n, 1, figsize=(11, 1.25 * n + 0.6), sharex=True)
    for i, (ax, me) in enumerate(zip(axs, METHODS)):
        for x1, y1, x2, y2 in walls[me]:
            ax.plot([x1, x2], [100 * y1, 100 * y2], color="#666666", lw=1.2)
        ax.axhline(0, color="#cccccc", lw=0.8, ls="--")
        xs, ys, th = zip(*tr[me])
        ax.plot(xs, [100 * y for y in ys], color=COLORS[i], lw=2)
        if crash[me]:
            c, s_ = math.cos(th[-1]), math.sin(th[-1])
            pts = [(xs[-1] + c * a - s_ * b, 100 * (ys[-1] + s_ * a + c * b)) for a, b in ((0.14, -0.07), (0.14, 0.07), (-0.04, 0.07), (-0.04, -0.07))]
            ax.add_patch(mp.Polygon(pts, closed=True, fill=False, ec="#191919", lw=1.5))
        ax.set_ylim(-13, 13); ax.set_yticks([-10, 0, 10])
        ax.text(1.005, 0.5, me + ("  (crash)" if crash[me] else ""), transform=ax.transAxes, va="center", fontsize=9, color="#191919")
    axs[-1].set_xlabel("distance along the corridor (m)")
    axs[n // 2].set_ylabel("sideways (cm)")
    _, _, s, k = B.TRAJ
    fig.suptitle(f"{TITLE[mode]}: one run per method, 20 cm corridor with wall errors, 1x noise, the same crooked start "
                 f"(seed {s}, run {k});\nsideways scale exaggerated; walls as jittered in this run; black box = the body "
                 f"where it touched a wall", fontsize=10, color="#191919")
    fig.tight_layout(rect=(0, 0, 0.88, 1))
    fig.savefig(os.path.join(OUT, f"trajectories_20cm_errors_{mode}.png"), dpi=150); plt.close(fig)


def report():
    R.METHODS = list(METHODS)
    R.OUT = OUT
    for mode in MODES:
        cells = load(mode)
        if not cells:
            continue
        md = R.tables_md(25, cells).replace("# Straight corridors: full tables, 25 ms control tick",
                                            f"# Straight corridors, {TITLE[mode]}: full tables (25 ms control tick)")
        open(os.path.join(OUT, f"tables_{mode}.md"), "w").write(md)
        print(f"== {mode} crash % at 1x, errors\n" + R.main_table(cells))
        print(f"== {mode} crash % at 1x, perfect\n" + R.main_table(cells, wl="perfect"))
        plots(mode, cells)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("what", choices=["run", "traj", "report"])
    ap.add_argument("--mode", choices=list(MODES), default="A010")
    ap.add_argument("--only", default="", help="comma-separated methods (the other methods' rows are kept)")
    a = ap.parse_args()
    {"run": lambda: run(a.mode, [x for x in a.only.split(",") if x]), "traj": lambda: traj(a.mode), "report": report}[a.what]()
