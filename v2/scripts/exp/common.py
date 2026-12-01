#!/usr/bin/env python3
"""common.py - shared evaluation for the Nov 2026 experiment batch (docs/results/<topic>/).

Conventions (one place, so every topic is measured the same way):
  * Tracks: the REAL-WIDTH set = every track of sim_config.txt train_tracks + heldout_tracks whose median corridor width
    (track file 'center' lines) is <= 20.5 cm: the 18-20 cm tracks incl. w20_*, 72 tracks. The wide ones (long_track 25 cm,
    n_straight_short* 27 cm, tight_broken* 30-49 cm) are left out.
  * Noise: 0x / 1x / 2x on EVERY track (evalrun --nocap; the per-track noise cap is ignored).
  * Seeds: 3 independent evaluation seeds (evalrun --seed0 0/1/2), `trials` runs per track per seed.
    Reported: crash % over all runs, the spread between seeds (std of the three per-seed crash %), and a 95 % Wilson
    interval on the pooled rate.
"""
import math
import os
import statistics
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "scripts", "tune"))
import tune  # noqa: E402

RESULTS = os.path.join(ROOT, "results")
SEEDS = (0, 1, 2)
MULTS = (0.0, 1.0, 2.0)


def _width(name):
    hw = [float(l.split()[3]) for l in open(os.path.join(ROOT, "tracks", name + ".track")) if l.startswith("center ")]
    return 2 * statistics.median(hw) if hw else 9.9


def real_width_tracks(folder="LineFit"):
    train, held = tune.track_sets(folder)
    # v2: the snake tracks (gen_snake_tracks.py) are in train_tracks but are not part of the v1 main benchmark set
    return [t for t in train + held if not t.startswith("snake_") and _width(t) <= 0.205]


RW = real_width_tracks()


def wilson(c, n, z=1.96):
    if n == 0:
        return (float("nan"), float("nan"))
    p = c / n
    d = 1 + z * z / n
    m = (p + z * z / (2 * n)) / d
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return (100 * (m - h), 100 * (m + h))


def run_raw(folder, d, tracks, trials, mults, seed0, extra=()):
    """One evalrun call. Returns {(track, mult): dict(trials, crashes, finishes, finish_s, centre_mm, jerk)} + causes."""
    cmd = [tune.build(folder), "--tracks", ",".join(tracks) if isinstance(tracks, (list, tuple)) else tracks,
           "--trials", str(trials), "--mults", ",".join(f"{m:g}" for m in mults), "--model", tune.MODEL[folder],
           "--nocap", "--seed0", str(seed0), "--breakdown"] + list(extra)
    p = subprocess.run(cmd, cwd=d, capture_output=True, text=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    if p.returncode:
        raise SystemExit(f"evalrun failed in {d}: {p.stderr}")
    rows, causes = {}, {}
    for ln in p.stdout.splitlines():
        t = ln.split(",")
        if t[0] == "R":
            rows[(t[1], float(t[2]))] = dict(trials=int(t[3]), crashes=int(t[4]), finishes=int(t[5]), finish_s=float(t[6]),
                                             centre_mm=float(t[7]), jerk=float(t[8]),
                                             head_deg=float(t[9]) if len(t) > 9 else float("nan"))  # v2: mean |heading err|
        elif t[0] == "W":
            k = (t[1], float(t[2]))
            rows.setdefault(k, {})["W"] = [float(x) for x in t[3:12]]
        elif t[0] == "C":
            causes[(t[1], float(t[2]), t[3])] = causes.get((t[1], float(t[2]), t[3]), 0) + int(t[4])
    return rows, causes


def evaluate(folder, name, model_text=None, overrides=None, trials=10, mults=MULTS, seeds=SEEDS, tracks=None, extra=()):
    """Crash statistics over `seeds` x `trials` runs per track per noise level on the real-width tracks (default).
    Returns dict: per mult m -> {'crash': pooled %, 'std': std of per-seed %, 'seeds': [..], 'ci': (lo, hi), 'n': runs,
    'c': crashes, 'finish_s': mean finish time of finished runs, 'speed': mean speed of finished runs (m/s, track length /
    time, if known), 'centre_mm', 'jerk'}; plus 'rows' (per seed) and 'causes' (summed)."""
    tracks = tracks or RW
    d = tune.workdir(folder, name, overrides, model_text)
    res = {"rows": {}, "causes": {}}
    per_seed = {}
    for s in seeds:
        rows, causes = run_raw(folder, d, tracks, trials, mults, s, extra)
        res["rows"][s] = rows
        for k, v in causes.items():
            res["causes"][k] = res["causes"].get(k, 0) + v
        per_seed[s] = rows
    for m in mults:
        cs, ns, seed_pct, ft, fn, cm, jk, nq, hd = 0, 0, [], 0.0, 0, 0.0, 0.0, 0, 0.0
        Wt = [0.0] * 9
        for s in seeds:
            c = sum(r["crashes"] for (tr, mm), r in per_seed[s].items() if mm == m)
            n = sum(r["trials"] for (tr, mm), r in per_seed[s].items() if mm == m)
            cs += c; ns += n
            seed_pct.append(100.0 * c / n if n else float("nan"))
            for (tr, mm), r in per_seed[s].items():
                if mm != m:
                    continue
                ft += r["finish_s"] * r["finishes"]; fn += r["finishes"]
                for q, v in enumerate(r.get("W", [0.0] * 9)):
                    Wt[q] += v
                cm += r["centre_mm"]; jk += r["jerk"]; hd += r.get("head_deg", float("nan")); nq += 1
        res[m] = dict(crash=100.0 * cs / ns if ns else float("nan"), std=statistics.pstdev(seed_pct) if len(seed_pct) > 1 else 0.0,
                      seeds=seed_pct, ci=wilson(cs, ns), n=ns, c=cs, finish_s=ft / fn if fn else float("nan"),
                      centre_mm=cm / nq if nq else 0.0, jerk=jk / nq if nq else 0.0, head_deg=hd / nq if nq else 0.0)
        n = Wt[0]
        sd = lambda s1, s2: math.sqrt(max(0.0, s2 / n - (s1 / n) ** 2)) if n else float("nan")
        res[m].update(he_std=sd(Wt[1], Wt[2]), lat_std=sd(Wt[3], Wt[4]), speed=Wt[5] / n if n else float("nan"),
                      sat_cmd=100.0 * Wt[7] / Wt[6] if Wt[6] else float("nan"), sat_pwm=100.0 * Wt[8] / Wt[6] if Wt[6] else float("nan"))
    return res


def fmt(r, m):
    x = r[m]
    return f"{x['crash']:.1f} ± {x['std']:.1f}"


def summary_line(label, r, mults=MULTS):
    return label + ": " + ", ".join(f"{m:g}x {fmt(r, m)} %" for m in mults) + f" | finish 1x {r[1.0]['finish_s']:.1f} s"


def write_csv(path, header, rows):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    import csv
    with open(path, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(header)
        w.writerows(rows)
    print("wrote", os.path.relpath(path, ROOT))


def result_row(label, r, mults=MULTS):
    out = [label]
    for m in mults:
        x = r[m]
        out += [round(x["crash"], 2), round(x["std"], 2), round(x["ci"][0], 2), round(x["ci"][1], 2), x["n"],
                ";".join(f"{v:.2f}" for v in x["seeds"])]
    out += [round(r[1.0]["finish_s"], 2), round(r[1.0]["centre_mm"], 2), round(r[1.0]["jerk"], 4)]
    return out


def result_header(mults=MULTS):
    h = ["variant"]
    for m in mults:
        h += [f"crash_{m:g}x", f"seed_std_{m:g}x", f"ci95_lo_{m:g}x", f"ci95_hi_{m:g}x", f"runs_{m:g}x", f"per_seed_{m:g}x"]
    return h + ["finish_s_1x", "centre_mm_1x", "jerk_1x"]


def plt():
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as p
    return p
