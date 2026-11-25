#!/usr/bin/env python3
"""straight_report.py - tables (markdown) + plots for docs/results/straight/ from runs_<tick>ms.csv / traj_<tick>ms.csv.

    python tools/straight/straight_report.py      # writes tables_25ms.md, tables_68ms.md (if run), the PNG plots

Definitions (per method x width x walls x noise; 60 runs = 3 seeds x 10 runs x 2 tracks: forward + reversed):
  crash %          crashed runs / all runs
  centring         mean |distance of the axle from the nominal centre line| and its RMS, mm, pooled over every
                   navigating tick of the NON-crashed runs
  heading RMS      RMS of (heading - corridor direction), deg, same ticks
  speed            mean over non-crashed runs of (distance along the centre line / run time), m/s
  settle           median over non-crashed runs of the first time from which |lat| <= 10 mm holds for 1 s;
                   a run that never settles counts as infinitely long (median 'never' if more than half never settle)
"""
import csv
import math
import os
import statistics
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import straight_bench as B  # noqa: E402

OUT = B.OUT
METHODS = list(B.METHODS)
WIDTHS = B.WIDTHS
COLORS = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17", "#6a4ce2"]  # dataviz default, validated
MARKERS = ["o", "s", "^", "D", "v", "P", "X"]


def load(tick):
    p = os.path.join(OUT, f"runs_{tick}ms.csv")
    if not os.path.exists(p):
        return None
    cells = defaultdict(list)
    for r in csv.DictReader(open(p)):
        cells[(r["method"], int(r["width_cm"]), r["walls"], float(r["mult"]))].append(r)
    return cells


def stats(rows):
    n = len(rows)
    ok = [r for r in rows if r["crash"] == "0"]
    per_seed = defaultdict(lambda: [0, 0])
    for r in rows:
        per_seed[r["seed"]][0] += int(r["crash"]); per_seed[r["seed"]][1] += 1
    seed_pct = [100.0 * c / k for c, k in per_seed.values()]
    ticks = sum(float(r["nav_ticks"]) for r in ok)
    st = sorted(float(r["settle_s"]) if float(r["settle_s"]) >= 0 else math.inf for r in ok)
    return dict(
        n=n, ok=len(ok),
        crash=100.0 * (n - len(ok)) / n if n else math.nan,
        crash_sd=statistics.pstdev(seed_pct) if len(seed_pct) > 1 else 0.0,
        cmean=sum(float(r["sum_abs_lat_mm"]) for r in ok) / ticks if ticks else math.nan,
        crms=math.sqrt(sum(float(r["sum_lat2"]) for r in ok) / ticks) if ticks else math.nan,
        hrms=math.sqrt(sum(float(r["sum_he2"]) for r in ok) / ticks) if ticks else math.nan,
        speed=statistics.mean(float(r["progress_m"]) / float(r["time_s"]) for r in ok) if ok else math.nan,
        settle=statistics.median(st) if st else math.nan,
        settled=100.0 * sum(1 for x in st if x < math.inf) / len(st) if st else math.nan,
        timeout=sum(1 for r in ok if r["finish"] == "0"),
    )


def table(cells, key, fmt, mults=B.MULTS, walls=("perfect", "errors")):
    h = "| method | walls | noise | " + " | ".join(f"{w} cm" for w in WIDTHS) + " |\n"
    h += "|---" * (3 + len(WIDTHS)) + "|\n"
    for wl in walls:
        for m in mults:
            for me in METHODS:
                vals = []
                for w in WIDTHS:
                    rows = cells.get((me, w, wl, m))
                    vals.append(fmt(stats(rows)) if rows else "-")
                h += f"| {me} | {wl} | {m:g}x | " + " | ".join(vals) + " |\n"
    return h


def f1(k):
    return lambda s: "-" if s["ok"] == 0 and k != "crash" else (f"{s[k]:.1f}" if not math.isnan(s[k]) else "-")


def fset(s):
    if s["ok"] == 0:
        return "-"
    v = "never" if s["settle"] == math.inf else f"{s['settle']:.1f}"
    return f"{v} ({s['settled']:.0f} %)"


def main_table(cells, m=1.0, wl="errors"):
    h = "| method | " + " | ".join(f"{w} cm" for w in WIDTHS) + " |\n" + "|---" * (1 + len(WIDTHS)) + "|\n"
    for me in METHODS:
        h += f"| {me} | " + " | ".join(f"{stats(cells[(me, w, wl, m)])['crash']:.1f} ± {stats(cells[(me, w, wl, m)])['crash_sd']:.1f}"
                                      for w in WIDTHS) + " |\n"
    return h


def all_crash(tick):
    """Runs (seed, track, noise, trial) in which EVERY method crashed (a draw no controller gets through)."""
    p = os.path.join(OUT, f"runs_{tick}ms.csv")
    d = defaultdict(list)
    for r in csv.DictReader(open(p)):
        d[(r["seed"], r["track"], r["mult"], r["trial"])].append(r["crash"] == "1")
    tot = defaultdict(lambda: [0, 0])
    for (s, tr, m, k), v in d.items():
        tot[(tr, m)][1] += 1
        if len(v) == len(METHODS) and all(v):
            tot[(tr, m)][0] += 1
    return {k: v for k, v in tot.items() if v[0]}


def causes(cells, m=1.0):
    out = {}
    for me in METHODS:
        c = defaultdict(int)
        for w in WIDTHS:
            for wl in ("perfect", "errors"):
                for r in cells[(me, w, wl, m)]:
                    if r["crash"] == "1":
                        c[(w, wl, r["cause"])] += 1
        out[me] = c
    return out


def tables_md(tick, cells):
    s = f"# Straight corridors: full tables, {tick} ms control tick\n\n"
    s += ("Every cell: 3 seeds x 10 runs x 2 tracks (forward + reversed) = 60 runs. Centring, heading, speed and settle "
          "use only the runs that did NOT crash. Definitions: `tools/straight/straight_report.py` and the README.\n\n")
    s += "## 1. Crash % (± std between the 3 seeds)\n\n" + table(cells, "crash", lambda x: f"{x['crash']:.1f} ± {x['crash_sd']:.1f}")
    s += "\n## 2a. Centring: mean |distance from the centre line|, mm (non-crashed runs)\n\n" + table(cells, "cmean", f1("cmean"))
    s += "\n## 2b. Centring: RMS distance from the centre line, mm (non-crashed runs)\n\n" + table(cells, "crms", f1("crms"))
    s += "\n## 3. Heading wobble: RMS heading error vs the corridor direction, deg (non-crashed runs)\n\n" + table(cells, "hrms", f1("hrms"))
    s += "\n## 4. Mean forward speed, m/s (distance along the corridor / time, non-crashed runs)\n\n" + \
         table(cells, "speed", lambda x: "-" if x["ok"] == 0 else f"{x['speed']:.3f}")
    s += ("\n## 5. Time to settle, s: median (in brackets: % of non-crashed runs that settled at all)\n\n"
          "Settled = |distance from centre| <= 10 mm, held for 1 s. 'never' = more than half of the runs never settled.\n\n"
          + table(cells, "settle", fset))
    s += "\n## Runs that did not crash and did not finish within 240 s (count)\n\n" + \
         table(cells, "timeout", lambda x: str(x["timeout"]))
    return s


def plots(cells25):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    plt.rcParams.update({"font.size": 10, "axes.spines.top": False, "axes.spines.right": False, "axes.edgecolor": "#666666",
                         "axes.labelcolor": "#191919", "xtick.color": "#666666", "ytick.color": "#666666"})

    def line_plot(key, ylabel, title, fname):
        fig, axs = plt.subplots(1, 2, figsize=(11, 4.2), sharey=True)
        for ax, wl in zip(axs, ("perfect", "errors")):
            for i, me in enumerate(METHODS):
                ys = [stats(cells25[(me, w, wl, 1.0)])[key] for w in WIDTHS]
                ax.plot(WIDTHS, ys, color=COLORS[i], marker=MARKERS[i], lw=2, ms=7, label=me)
            ax.set_title(("perfect walls" if wl == "perfect" else "walls with errors") + ", 1x noise", fontsize=10, color="#191919")
            ax.set_xlabel("corridor width (cm)")
            ax.set_xticks(WIDTHS)
            ax.grid(axis="y", color="#e6e6e6", lw=0.8)
        axs[0].set_ylabel(ylabel)
        axs[1].legend(frameon=False, fontsize=9, loc="upper left", bbox_to_anchor=(1.0, 1.0))
        fig.suptitle(title, fontsize=11, color="#191919")
        fig.tight_layout()
        fig.savefig(os.path.join(OUT, fname), dpi=150)
        plt.close(fig)

    line_plot("crash", "crash % (60 runs per point)", "Straight corridors, 25 ms tick: crash % vs width", "crash_vs_width.png")
    line_plot("cmean", "mean |distance from centre| (mm)", "Straight corridors, 25 ms tick: centring error vs width "
              "(non-crashed runs)", "centring_vs_width.png")

    # Example trajectories: one run per method on the 20 cm track with errors (1x noise, the same start for all).
    tp = os.path.join(OUT, "traj_25ms.csv")
    if not os.path.exists(tp):
        return
    tr, walls, crash = defaultdict(list), defaultdict(list), {}
    for r in csv.DictReader(open(tp)):
        if r["kind"] == "X":
            tr[r["method"]].append((float(r["b"]), float(r["c"]), float(r["e"])))
        else:
            walls[r["method"]].append(tuple(float(r[k]) for k in "abcd"))
        crash[r["method"]] = r["crash"] == "1"
    import matplotlib.patches as mp
    fig, axs = plt.subplots(len(METHODS), 1, figsize=(11, 1.25 * len(METHODS) + 0.6), sharex=True)
    for i, (ax, me) in enumerate(zip(axs, METHODS)):
        for x1, y1, x2, y2 in walls[me]:
            ax.plot([x1, x2], [100 * y1, 100 * y2], color="#666666", lw=1.2)
        ax.axhline(0, color="#cccccc", lw=0.8, ls="--")
        xs, ys, th = zip(*tr[me])
        ax.plot(xs, [100 * y for y in ys], color=COLORS[i], lw=2)
        if crash[me]:  # the body (180 x 140 mm, axle 40 mm from the rear) where it touched the wall
            c, s_ = math.cos(th[-1]), math.sin(th[-1])
            pts = [(xs[-1] + c * a - s_ * b, 100 * (ys[-1] + s_ * a + c * b)) for a, b in ((0.14, -0.07), (0.14, 0.07), (-0.04, 0.07), (-0.04, -0.07))]
            ax.add_patch(mp.Polygon(pts, closed=True, fill=False, ec="#191919", lw=1.5))
        ax.set_ylim(-13, 13)
        ax.set_yticks([-10, 0, 10])
        ax.text(1.005, 0.5, me + ("  (crash)" if crash[me] else ""), transform=ax.transAxes, va="center", fontsize=9, color="#191919")
    axs[-1].set_xlabel("distance along the corridor (m)")
    axs[len(METHODS) // 2].set_ylabel("sideways (cm)")
    tk, m, s, k = B.TRAJ
    fig.suptitle(f"One run per method: 20 cm corridor with wall errors, 1x noise, the same crooked start "
                 f"(seed {s}, run {k}); sideways scale exaggerated;\n"
                 f"walls as jittered in this run (1x wall noise); black box = the robot body where it touched a wall", fontsize=10, color="#191919")
    fig.tight_layout(rect=(0, 0, 0.88, 1))
    fig.savefig(os.path.join(OUT, "trajectories_20cm_errors.png"), dpi=150)
    plt.close(fig)


def main():
    c25 = load(25)
    open(os.path.join(OUT, "tables_25ms.md"), "w").write(tables_md(25, c25))
    print("== main table 25 ms (crash % at 1x, errors)\n" + main_table(c25))
    c68 = load(68)
    if c68:
        open(os.path.join(OUT, "tables_68ms.md"), "w").write(tables_md(68, c68))
        print("== main table 68 ms (crash % at 1x, errors)\n" + main_table(c68))
        print("== 68 ms perfect 1x\n" + main_table(c68, wl="perfect"))
    print("== 25 ms perfect 1x\n" + main_table(c25, wl="perfect"))
    print("== 25 ms errors 0x\n" + main_table(c25, m=0.0))
    print("== 25 ms errors 2x\n" + main_table(c25, m=2.0))
    for tick in (25, 68):
        if os.path.exists(os.path.join(OUT, f"runs_{tick}ms.csv")):
            print(f"== runs where every method crashed ({tick} ms): (track, noise) -> [all crashed, runs]")
            for k, v in sorted(all_crash(tick).items()):
                print("  ", k, v)
    print("== crash causes 1x, 25 ms")
    for me, c in causes(c25).items():
        print(" ", me, dict(sorted(c.items())))
    plots(c25)


if __name__ == "__main__":
    main()
