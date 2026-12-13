#!/usr/bin/env python3
"""job1_linefit.py - JOB 1: LineFit tilt root cause + A1 window sweep + A2 fit-quality fallback + A3 width changes.

    python tools/exp/job1_linefit.py tilt       # docs/results/linefit_tilt/   (tilt per variant, before / after the fix)
    python tools/exp/job1_linefit.py window     # docs/results/linefit_window/ (A1: window 0.1 .. 0.8 m)
    python tools/exp/job1_linefit.py fallback   # docs/results/linefit_fallback/ (A2)
    python tools/exp/job1_linefit.py steps      # docs/results/linefit_width_changes/ (A3)

Evaluation: tools/exp/common.py (72 real-width tracks, 0x/1x/2x on every track, 3 seeds x `--trials` runs per track).
"""
import argparse
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402

T18 = ["t18_straight", "t18_angle_l", "t18_angle_r", "t18_angle_off"]
T18 += [t + "_rev" for t in T18]
T19 = [t.replace("t18", "t19") for t in T18]
TILT_GROUPS = (("t18 (perfect walls)", T18), ("t19 (30 cm tiles, each off by up to 1 cm)", T19))
STEP_TRACKS = ["w20_err_A", "w20_err_B", "w20_err_C", "w20_bumps", "w20_gaps_A", "w20_gaps_B"]
STEP_TRACKS += [t + "_rev" for t in STEP_TRACKS]
A3_TRACKS = ["a3_narrow", "a3_one_side", "a3_jog", "a3_mixed"]  # abrupt steps, tools/gen_step_tracks.py (evaluation only)
A3_TRACKS += [t + "_rev" for t in A3_TRACKS]


def model_kv():
    kv = {}
    for ln in open(os.path.join(C.ROOT, "LineFit", "best_linefit_model.txt")):
        t = ln.split()
        if len(t) == 2 and t[0] != "controller":
            kv[t[0]] = float(t[1])
    return kv


def build_tilt():
    exe = os.path.join(tune.WORK, "bin", "tilt")
    src = os.path.join(C.ROOT, "tools", "linefit_tilt", "tilt.cpp")
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    return tune._build_if_changed(exe, tune._deps("LineFit", src),
                                  ["g++", "-std=c++17", "-O2", "-I.", "-I" + os.path.join(C.ROOT, "firmware", "shared_with_simulator"), src, "-o", exe],
                                  os.path.join(C.ROOT, "LineFit"))


def tilt_run(d, args, trials, tracks):
    exe = build_tilt()
    p = subprocess.run([exe, "--track", ",".join(tracks), "--trials", str(trials), "--skip", "0"] + args,
                       cwd=d, capture_output=True, text=True)
    t = re.search(r"mean ([-+\d.]+) deg, mean \|tilt\| ([\d.]+) deg, rms ([\d.]+) deg, corr\(tilt, heading err\) ([-+\d.]+)", p.stdout)
    w = re.search(r"TILT_VS_LOCAL_WALL: mean \|tilt\| ([\d.]+) deg, rms ([\d.]+) deg", p.stdout)
    pt = re.search(r"own-wall ([\d.]+) mm", p.stdout)
    return dict(mean=float(t.group(1)), abs=float(t.group(2)), rms=float(t.group(3)), corr=float(t.group(4)),
                wabs=float(w.group(1)), wrms=float(w.group(2)), own_wall=float(pt.group(1)))


def cmd_tilt(a):
    out = os.path.join(C.RESULTS, "linefit_tilt")
    old = {"linefit_params.txt": {"lf_cone_from_start": 0}}
    V = [  # label, overrides, tilt args
        ("before fix (cone correction after the first line only)", old, []),
        ("a) tof_rays 1 (no cone), no correction", old, ["--rays", "1", "--cone", "0"]),
        ("a') cone (3 rays), no correction", old, ["--cone", "0"]),
        ("b) true pose instead of odometry", old, ["--truth", "1"]),
        ("b') true pose + no ToF latency", old, ["--truth", "1", "--latency", "0"]),
        ("c) 6 axis iterations (instead of 2)", old, ["--iters", "6"]),
        ("FIX: cone correction from the first point", None, []),
        ("FIX + true pose", None, ["--truth", "1"]),
    ]
    rows = []
    for gname, gtracks in TILT_GROUPS:
        for mult in (0, 1):
            for label, ov, args in V:
                d = tune.workdir("LineFit", "tilt_" + re.sub(r"\W+", "_", label)[:40] + f"_{mult}", ov)
                r = tilt_run(d, args + ["--mult", str(mult)], a.tilt_trials, gtracks)
                rows.append([gname, f"{mult}x", label, r["mean"], r["abs"], r["rms"], r["wabs"], r["wrms"], r["corr"], r["own_wall"]])
                print(f"{gname} {mult}x {label}: |tilt| {r['abs']:.3f} rms {r['rms']:.3f} deg (vs local wall rms {r['wrms']:.3f}), own-wall {r['own_wall']} mm", flush=True)
    C.write_csv(os.path.join(out, "tilt_variants.csv"), ["tracks", "noise", "variant", "mean_tilt_deg", "mean_abs_tilt_deg", "rms_tilt_deg",
                "mean_abs_tilt_vs_local_wall_deg", "rms_tilt_vs_local_wall_deg", "corr_tilt_heading_err", "point_to_wall_mm"], rows)
    # tilt over time, one run, before / after (the picture of the cause)
    import csv
    series = {}
    for label, ov in (("before fix", old), ("after fix", None)):
        d = tune.workdir("LineFit", "tilt_ts_" + label.replace(" ", "_"), ov)
        f = os.path.join(d, "ts.csv")
        subprocess.run([build_tilt(), "--track", "t18_straight", "--trials", "1", "--first", "3", "--skip", "0", "--mult", "0", "--csv", f],
                       cwd=d, capture_output=True)
        series[label] = [(float(r["t"]), float(r["tilt_deg"])) for r in csv.DictReader(open(f)) if r["side"] == "L"]
    # crash % before / after the fix (current model, same seeds)
    res = {}
    for label, ov in (("before fix", old), ("after fix", None)):
        res[label] = C.evaluate("LineFit", "crash_" + label.replace(" ", "_"), overrides=ov, trials=a.trials)
        print(C.summary_line(label, res[label]), flush=True)
    C.write_csv(os.path.join(out, "crash_before_after.csv"), C.result_header(), [C.result_row(k, v) for k, v in res.items()])
    p = C.plt()
    fig, ax = p.subplots(1, 2, figsize=(12, 4.6))
    labels = [r[2].split(" (")[0] for r in rows if r[1] == "0x" and r[0] == TILT_GROUPS[0][0]]
    x = range(len(labels))
    k = 0
    for gname, _ in TILT_GROUPS:
        for m in ("0x", "1x"):
            ax[0].bar([j + 0.2 * k for j in x], [r[5] for r in rows if r[1] == m and r[0] == gname], 0.2, label=f"{gname.split(' ')[0]} {m}")
            k += 1
    ax[0].set_xticks([j + 0.3 for j in x]); ax[0].set_xticklabels(labels, rotation=30, ha="right", fontsize=7)
    ax[0].set_ylabel("rms tilt vs track axis (deg)"); ax[0].set_title("Fitted-line tilt, straight 18/19 cm tracks, start-up included", fontsize=9)
    ax[0].legend(fontsize=8); ax[0].grid(alpha=0.3, axis="y")
    for k, s in series.items():
        ax[1].plot([t for t, _ in s], [v for _, v in s], label=k)
    ax[1].set_xlabel("time (s)"); ax[1].set_ylabel("left line tilt (deg)"); ax[1].set_xlim(0, 6)
    ax[1].set_title("t18_straight, noise off, robot driving straight", fontsize=9); ax[1].legend(fontsize=8); ax[1].grid(alpha=0.3)
    fig.tight_layout(); fig.savefig(os.path.join(out, "tilt.png"), dpi=110)
    print("plot: tilt.png")


def lf_text(kh, kc, wm):
    return tune.lf_model(kh, kc, wm)


def cmd_window(a):
    out = os.path.join(C.RESULTS, "linefit_window")
    kv = model_kv()
    W = [0.1, 0.2, 0.3, 0.5, 0.8]
    rows, R = [], {}
    for w in W:
        R[w] = C.evaluate("LineFit", f"win_{w}", lf_text(kv["k_heading"], kv["k_center"], w), trials=a.trials)
        rows.append(C.result_row(f"{w}", R[w]))
        print(C.summary_line(f"window {w} m", R[w]), flush=True)
    C.write_csv(os.path.join(out, "window_sweep.csv"), C.result_header(), rows)
    p = C.plt()
    fig, ax = p.subplots(figsize=(7, 4.2))
    for m in C.MULTS:
        ax.errorbar(W, [R[w][m]["crash"] for w in W], yerr=[[R[w][m]["crash"] - R[w][m]["ci"][0] for w in W], [R[w][m]["ci"][1] - R[w][m]["crash"] for w in W]],
                    fmt="o-", capsize=3, label=f"{m:g}x noise")
    ax.set_xlabel("LineFit window (metres driven)"); ax.set_ylabel("crash %")
    ax.set_title(f"A1: crash % vs window (k_heading {kv['k_heading']:.3g}, k_center {kv['k_center']:.3g}); 72 real-width tracks, 3x{a.trials} runs, 95 % CI", fontsize=8)
    ax.grid(alpha=0.3); ax.legend(fontsize=8); fig.tight_layout(); fig.savefig(os.path.join(out, "window_sweep.png"), dpi=110)
    _causes(out, "window_causes.csv", {f"{w} m": R[w] for w in W})


def _causes(out, name, R):
    causes = ["spawn", "emergency", "curve", "width_step", "slant", "shift_bump", "gap_edge", "straight_wall"]
    rows = []
    for label, r in R.items():
        for m in C.MULTS:
            rows.append([label, f"{m:g}x"] + [sum(v for (tr, mm, c), v in r["causes"].items() if mm == m and c == x) for x in causes])
    C.write_csv(os.path.join(out, name), ["variant", "noise"] + causes, rows)


def cmd_fallback(a):
    out = os.path.join(C.RESULTS, "linefit_fallback")
    V = [("off", {"lf_fallback": 0})]
    for lo, hi in ((0.2, 0.4), (0.3, 0.5), (0.5, 0.7), (0.7, 0.9)):
        V.append((f"on q<{lo} -> PID, back >{hi}", {"lf_fallback": 1, "lf_fb_q_low": lo, "lf_fb_q_high": hi}))
    R, rows = {}, []
    for label, kv in V:
        R[label] = C.evaluate("LineFit", "fb_" + re.sub(r"\W+", "_", label), overrides={"linefit_params.txt": kv}, trials=a.trials)
        rows.append(C.result_row(label, R[label]))
        print(C.summary_line(label, R[label]), flush=True)
    C.write_csv(os.path.join(out, "fallback.csv"), C.result_header(), rows)
    _causes(out, "fallback_causes.csv", R)
    _bars(out, "fallback.png", R, "A2: LineFit + PID fallback on a poor fit (quality = coverage x straightness)")


def _bars(out, name, R, title):
    p = C.plt()
    fig, ax = p.subplots(figsize=(8, 4.2))
    labels = list(R)
    for i, m in enumerate(C.MULTS):
        y = [R[k][m]["crash"] for k in labels]
        e = [[R[k][m]["crash"] - R[k][m]["ci"][0] for k in labels], [R[k][m]["ci"][1] - R[k][m]["crash"] for k in labels]]
        ax.bar([j + 0.27 * i for j in range(len(labels))], y, 0.27, yerr=e, capsize=2, label=f"{m:g}x noise")
    ax.set_xticks([j + 0.27 for j in range(len(labels))]); ax.set_xticklabels(labels, rotation=20, ha="right", fontsize=7)
    ax.set_ylabel("crash %"); ax.set_title(title, fontsize=9); ax.legend(fontsize=8); ax.grid(alpha=0.3, axis="y")
    fig.tight_layout(); fig.savefig(os.path.join(out, name), dpi=110); print("plot:", name)


def cmd_steps(a):
    out = os.path.join(C.RESULTS, "linefit_width_changes")
    V = [("current: outlier refit + drop moved wall", {}),
         ("no drop-moved-wall", {"lf_drop_moved": 0}),
         ("no outlier refit", {"lf_outlier_m": 5.0}),
         ("neither", {"lf_drop_moved": 0, "lf_outlier_m": 5.0}),
         ("current + PID fallback (0.3/0.5)", {"lf_fallback": 1}),
         ("tighter outlier 1.5 cm", {"lf_outlier_m": 0.015})]
    rows = []
    for gname, gtr in (("abrupt steps (a3_*, 8 tracks)", A3_TRACKS), ("w20 objects/gaps/slants (12 tracks)", STEP_TRACKS)):
        R = {}
        for label, kv in V:
            R[label] = C.evaluate("LineFit", "st_" + re.sub(r"\W+", "_", label)[:40], overrides={"linefit_params.txt": kv},
                                  trials=a.trials * 3, tracks=gtr)
            rows.append([gname] + C.result_row(label, R[label]))
            print(gname, C.summary_line(label, R[label]), flush=True)
        tag = "steps" if gname.startswith("abrupt") else "w20"
        _causes(out, f"causes_{tag}.csv", R)
        _bars(out, f"width_changes_{tag}.png", R, f"A3: {gname}, 3x{a.trials * 3} runs per track, 95 % CI")
    C.write_csv(os.path.join(out, "width_changes.csv"), ["tracks"] + C.result_header(), rows)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["tilt", "window", "fallback", "steps"])
    ap.add_argument("--trials", type=int, default=10)
    ap.add_argument("--tilt-trials", type=int, default=10)
    a = ap.parse_args()
    globals()["cmd_" + a.cmd](a)
