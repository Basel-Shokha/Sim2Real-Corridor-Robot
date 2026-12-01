#!/usr/bin/env python3
"""failure_analysis.py - where does each controller crash? Crash % per SECTION TYPE, worst-case set, crash replays.

    python tools/gen_failure_tracks.py             # the section tracks (tracks/failure/sec_*.track)
    python tools/exp/failure_analysis.py eval      # crash % per section track, 0x/1x/2x, 3 seeds x 20 runs, all 6 controllers
    python tools/exp/failure_analysis.py replays   # one typical 1x crash replay per controller x worst section + signal digest
    python tools/exp/failure_analysis.py print     # printable layouts (SVG + wall tables in cm) of the worst-case tracks
    python tools/exp/failure_analysis.py report    # docs/results/failure_analysis/README.md tables

Evaluation: C++ evalrun (tools/tune), --fixed-spawn (every run starts at the track file's pose: centred and straight,
except the crooked-start tracks), --nocap, seeds 0/1/2 x 20 trials = 60 runs per track per noise level; the noise (sensor,
wheel, hardware bias, wall jitter) differs per run. Simulator only, committed models; nothing in firmware/ or the models
is changed. NN-map wide = docs/results/nnmap_models/wide.txt built with NNMAP_H1/H2 = 32 (JOB 9).
"""
import json
import math
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402

OUT = os.path.join(C.RESULTS, "failure_analysis")
TRK = os.path.join(C.ROOT, "tracks", "failure")
TRIALS, SEEDS, MULTS = 20, (0, 1, 2), (0.0, 1.0, 2.0)

# label -> (folder, model text file or None = committed, compile defines)
CTRL = {
    "PID": ("PID", None, {}),
    "LineFit": ("LineFit", None, {}),
    "LineFit-Hough": ("LineFitHough", None, {}),
    "NN 5-8-2": ("NN", None, {}),
    "NN-map": ("NNMap", None, {}),
    "NN-map wide": ("NNMap", os.path.join(C.RESULTS, "nnmap_models", "wide.txt"), {"NNMAP_H1": 32, "NNMAP_H2": 32}),
}

TYPES = [  # (key, label, regex on the track name)
    ("c90_l", "90-deg corner L", r"sec_c90_l$"), ("c90_r", "90-deg corner R", r"sec_c90_r$"),
    ("sbend", "S-bend (90/90)", r"sec_sbend_"), ("t105", "105-deg turn", r"sec_t105_"),
    ("t135", "135-deg turn", r"sec_t135_"), ("t180", "180-deg turn", r"sec_t180_"),
    ("gap5", "wall gap 5 cm", r"sec_gap5_"), ("gap8", "wall gap 8 cm", r"sec_gap8_"), ("gap12", "wall gap 12 cm", r"sec_gap12_"),
    ("step", "width step 2 cm", r"sec_step_"), ("bump", "bump 2 cm", r"sec_bump_"),
    ("tilt", "tilted wall piece", r"sec_tilt"),
    ("start0", "crooked start 0-4 deg", r"sec_start_a00_"), ("start4", "crooked start 4-8 deg", r"sec_start_a04_"),
    ("start8", "crooked start 8-11 deg", r"sec_start_a08_"), ("start11", "crooked start 11-14 deg", r"sec_start_a11_"),
    ("startopen", "start beside an open side", r"sec_startopen_"),
    ("jitter", "straight, 1 cm jitter", r"sec_jitter_"),
]


def section_tracks():
    return sorted(f[:-6] for f in os.listdir(TRK) if f.startswith("sec_") and f.endswith(".track"))


def type_of(track):
    for k, _, rx in TYPES:
        if re.search(rx, track):
            return k
    return None


def evalrun_exe(label):
    folder, _, defs = CTRL[label]
    if not defs:
        return tune.build(folder)
    tag = "_".join(f"{k}{v}" for k, v in sorted(defs.items()))
    exe = os.path.join(tune.WORK, "bin", f"evalrun_{folder}_{tag}")
    src = os.path.join(C.ROOT, "scripts", "tune", "evalrun.cpp")
    cmd = ["g++", "-std=c++17", "-O3", "-fopenmp", f"-D{tune.DEF[folder]}"] + [f"-D{k}={v}" for k, v in sorted(defs.items())] + ["-I.", src, "-o", exe]
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    return tune._build_if_changed(exe, tune._deps(folder, src), cmd, os.path.join(C.ROOT, "sim", folder))


OVR = {}  # label -> config overrides for that controller (e.g. the 36 ms timing, tools/exp/nnmap_36ms.py)


def workdir(label, overrides=None, tag=""):
    folder, model, _ = CTRL[label]
    if label in OVR:
        overrides = {f: {**OVR[label].get(f, {}), **(overrides or {}).get(f, {})} for f in set(OVR[label]) | set(overrides or {})}
    return tune.workdir(folder, "fa_" + re.sub(r"\W", "_", label) + tag, overrides, open(model).read() if model else None)


OTHER_NOISE = ("tof_noise_std_m", "tof_noise_pct_of_range", "tof_dropout_rate", "wheel_slip_coefficient", "encoder_noise_base",
               "encoder_noise_speed_coeff", "sensor_angle_bias_std_deg", "wheel_scale_bias_std", "max_speed_bias_std")
DECOMP = {"nowall": {"wall_noise_std_m": 0}, "wallonly": {k: 0 for k in OTHER_NOISE},
          "hold015": {"tof_glitch_max_hold_s": 0.15}}  # diagnostic: glitch hold 2.0 -> 0.15 s (models not retrained)


def cmd_decomp():
    """1x noise split in two: 'nowall' = every 1x noise except the wall jitter; 'wallonly' = only the wall jitter (the
    sensor, wheel, encoder and hardware-bias noise set to 0). The same 3 seeds x 20 runs on every section track."""
    tracks = ["failure/" + t for t in section_tracks()]
    rows = []
    for label, (folder, _, _) in CTRL.items():
        exe = evalrun_exe(label)
        for v, ov in DECOMP.items():
            d = workdir(label, {"error_params.txt": ov}, "_" + v)
            for s in SEEDS:
                p = subprocess.run([exe, "--tracks", ",".join(tracks), "--trials", str(TRIALS), "--mults", "1", "--model",
                                    tune.MODEL[folder], "--nocap", "--seed0", str(s), "--fixed-spawn", "--crashlog"],
                                   cwd=d, capture_output=True, text=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
                if p.returncode:
                    raise SystemExit(p.stderr)
                t0 = {}
                for ln in p.stdout.splitlines():
                    t = ln.split(",")
                    if t[0] == "X" and float(t[4]) <= T0:
                        t0[t[1]] = t0.get(t[1], 0) + 1
                for ln in p.stdout.splitlines():
                    t = ln.split(",")
                    if t[0] == "R":
                        k = t0.get(t[1], 0)
                        rows.append([label, v, t[1].split("/")[-1], s, int(t[3]) - k, int(t[4]) - k])
        print(label, "done")
    C.write_csv(os.path.join(OUT, "decomp.csv"), ["controller", "variant", "track", "seed", "valid_runs", "crashes"], rows)


def cmd_eval():
    tracks = ["failure/" + t for t in section_tracks()]
    rows, xrows = [], []
    for label, (folder, _, _) in CTRL.items():
        exe, d = evalrun_exe(label), workdir(label)
        for s in SEEDS:
            cmd = [exe, "--tracks", ",".join(tracks), "--trials", str(TRIALS), "--mults", ",".join(f"{m:g}" for m in MULTS),
                   "--model", tune.MODEL[folder], "--nocap", "--seed0", str(s), "--breakdown", "--fixed-spawn", "--crashlog"]
            p = subprocess.run(cmd, cwd=d, capture_output=True, text=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
            if p.returncode:
                raise SystemExit(p.stderr)
            causes = {}
            for ln in p.stdout.splitlines():
                t = ln.split(",")
                if t[0] == "X":
                    xrows.append([label, t[1].split("/")[-1], s, float(t[2])] + t[3:])
                if t[0] == "C":
                    causes.setdefault((t[1], t[2]), []).append(f"{t[3]}:{t[4]}")
            for ln in p.stdout.splitlines():
                t = ln.split(",")
                if t[0] == "R":
                    rows.append([label, t[1].split("/")[-1], s, float(t[2]), int(t[3]), int(t[4]), int(t[5]), float(t[6]),
                                 ";".join(causes.get((t[1], t[2]), []))])
        print(label, "done")
    C.write_csv(os.path.join(OUT, "per_track.csv"),
                ["controller", "track", "seed", "mult", "runs", "crashes", "finishes", "mean_finish_s", "causes"], rows)
    C.write_csv(os.path.join(OUT, "crashes.csv"), ["controller", "track", "seed", "mult", "trial", "time_s", "x", "y", "theta_deg", "cause"], xrows)


T0 = 0.06  # a crash at or before this time (2 ticks) = the body already touched the noise-jittered walls at the start:
           # no controller has acted yet. Those runs are left out (not counted as runs or crashes) and reported separately.


def load_per_track(with_t0=False):
    """{(controller, track, mult): [valid runs, crashes]} over the 3 seeds (start-overlap runs removed)."""
    import csv
    agg, t0 = {}, {}
    for r in csv.DictReader(open(os.path.join(OUT, "per_track.csv"))):
        k = (r["controller"], r["track"], float(r["mult"]))
        a = agg.setdefault(k, [0, 0])
        a[0] += int(r["runs"]); a[1] += int(r["crashes"])
    for r in csv.DictReader(open(os.path.join(OUT, "crashes.csv"))):
        if float(r["time_s"]) <= T0:
            k = (r["controller"], r["track"], float(r["mult"]))
            agg[k][0] -= 1; agg[k][1] -= 1
            t0[k] = t0.get(k, 0) + 1
    return (agg, t0) if with_t0 else agg


def per_type(agg):
    out = {}
    for (c, t, m), (n, k) in agg.items():
        ty = type_of(t)
        a = out.setdefault((c, ty, m), [0, 0])
        a[0] += n; a[1] += k
    return out


CURVES = ("c90", "sbend", "t105", "t135", "t180")


def worst(agg, label, n=5):
    """The worst-case set: the n-1 section tracks with the highest 1x crash % from n-1 DIFFERENT section types (90-deg L and
    R count as one type), plus the worst track of a non-curve type (so the set is not only curves). Ties: 2x, then 0x.
    A track with no crash at 1x is never listed."""
    key = lambda t: (-agg[(label, t, 1.0)][1] / max(1, agg[(label, t, 1.0)][0]), -agg[(label, t, 2.0)][1], -agg[(label, t, 0.0)][1], t)
    cand = sorted({t for (c, t, m) in agg if c == label and agg[(label, t, 1.0)][1] > 0}, key=key)
    grp = lambda t: type_of(t)[:3] if type_of(t).startswith("c90") else type_of(t)
    out, seen = [], set()
    for t in cand:
        if grp(t) not in seen and len(out) < n - 1:
            seen.add(grp(t)); out.append(t)
    rest = [t for t in cand if grp(t) not in CURVES and grp(t) not in seen]
    if rest and not any(grp(t) not in CURVES for t in out):
        out.append(rest[0])
    else:
        out += [t for t in cand if grp(t) not in seen][:n - len(out)]
    return sorted(out, key=key)


# ----------------------------------------------------------------------------------------- replays
def record_exe(label):
    folder, _, defs = CTRL[label]
    tag = "_".join(f"{k}{v}" for k, v in sorted(defs.items())) or "default"
    exe = os.path.join(tune.WORK, "bin", f"record_{folder}_{tag}")
    src = os.path.join(C.ROOT, "sim", folder, "record.cpp")
    cmd = ["g++", "-std=c++17", "-O2"] + [f"-D{k}={v}" for k, v in sorted(defs.items())] + \
          ["-I.", "-I" + os.path.join(C.ROOT, "sim", "firmware", "robot_fw"), src, "-o", exe]
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    return tune._build_if_changed(exe, tune._deps(folder, src), cmd, os.path.join(C.ROOT, "sim", folder))


def replay_data(path):
    html = open(path, encoding="utf-8").read()
    m = re.search(r'\{"meta":\{"track".*?"ticks":\[.*\]\]\}', html, re.S)
    return json.loads(m.group(0))


def digest(D, cfg_vmax=0.156):
    """Signals around the crash: per tick t, sensors R/F/L (m), commanded and effective wheel speeds, exact heading /
    centre error vs the local corridor, clearance, and LineFit's lines (ok + rms) when present."""
    T = D["ticks"]
    out = []
    for r in T[-int(1.2 / D["meta"]["dt"]):]:
        e = dict(t=r[0], x=r[1], y=r[2], th=math.degrees(r[3]), vl=r[4], vr=r[5], state=r[6], R=r[7], F=r[8], L=r[9],
                 eff_l=r[18], eff_r=r[19], head=r[20], centre=r[21], clr=r[22])
        if D["meta"]["has_lines"] and len(r) > 30:
            e["line_L"] = r[23] is not None
            e["line_R"] = r[27] is not None
            e["rms_L"], e["rms_R"] = r[33], r[34]
            e["n_L"], e["n_R"] = len(r[31]) // 2, len(r[32]) // 2
        e["sat"] = max(abs(r[4]), abs(r[5])) >= 0.99 * cfg_vmax
        out.append(e)
    return out


def metrics(D, track):
    """Measured facts at the crash: which wall (left / right of the robot) it touched, the exact heading error and offset
    vs the local corridor 0.5 s before and at contact, the commanded wheel speeds, how long each side reading had been
    frozen by the glitch hold, wheel saturation, distance along x past the section start (x 0.8 m on curve tracks)."""
    T, dt = D["ticks"], D["meta"]["dt"]
    last = T[-1]
    x, y, th = last[1], last[2], last[3]
    best, side = 1e9, ""
    for w in D["walls"]:
        ax, ay, bx, by = w
        vx, vy = bx - ax, by - ay
        L2 = vx * vx + vy * vy or 1e-12
        u = max(0.0, min(1.0, ((x - ax) * vx + (y - ay) * vy) / L2))
        px, py = ax + u * vx, ay + u * vy
        dd = math.hypot(px - x, py - y)
        if dd < best:
            best = dd
            side = "left" if math.cos(th) * (py - y) - math.sin(th) * (px - x) > 0 else "right"
    def frozen(i):
        n, v = 0, T[-1][7 + i]
        for r in reversed(T):
            if abs(r[7 + i] - v) > 1e-6:
                break
            n += 1
        return n * dt
    k5 = max(0, len(T) - 1 - int(0.5 / dt))
    last1 = T[-int(1.0 / dt):]
    sat = sum(1 for r in last1 if max(abs(r[4]), abs(r[5])) >= 0.99 * 0.156) / max(1, len(last1))
    vfwd = [0.5 * (r[18] + r[19]) for r in last1]
    return dict(t=round(last[0] + dt, 3), wall=side, x=round(x, 3), y=round(y, 3), heading_deg=round(math.degrees(th), 1),
                he_05=round(T[k5][20], 1), ce_05_mm=None if T[k5][21] is None else round(1000 * T[k5][21], 1),
                he_crash=round(T[-2][20], 1), ce_crash_mm=None if T[-2][21] is None else round(1000 * T[-2][21], 1),
                cmd_l=round(last[4], 3), cmd_r=round(last[5], 3), frozen_R_s=round(frozen(0), 3), frozen_F_s=round(frozen(1), 3),
                frozen_L_s=round(frozen(2), 3), sat_frac_1s=round(sat, 2), mean_v_1s=round(sum(vfwd) / len(vfwd), 3),
                R=round(last[7], 3), F=round(last[8], 3), L=round(last[9], 3))


def cmd_metrics():
    """Recompute the metrics of the recorded replays (no re-recording)."""
    p = os.path.join(OUT, "replays.json")
    rep = json.load(open(p))
    for k, v in rep.items():
        v["metrics"] = metrics(replay_data(os.path.join(OUT, v["file"])), k.split("|")[1])
        print(k, v["metrics"])
    json.dump(rep, open(p, "w"), indent=0)


def cmd_replays():
    """For every controller x worst-case track: the TYPICAL 1x crash of the evaluation (the crash whose position is closest
    to the median crash position of that cell) re-recorded EXACTLY (record --perturb --seed 2000 + S*100003 + k, the same
    rng stream as evalrun trial k of seed S) as an interactive replay, plus a signal digest of its last 1.2 s."""
    import csv
    agg = load_per_track()
    X = [r for r in csv.DictReader(open(os.path.join(OUT, "crashes.csv"))) if float(r["mult"]) == 1.0 and float(r["time_s"]) > T0]
    rep = {}
    rdir = os.path.join(OUT, "replays")
    shutil.rmtree(rdir, ignore_errors=True)
    os.makedirs(rdir)
    for label in CTRL:
        exe, d = record_exe(label), workdir(label)
        folder = CTRL[label][0]
        for t in worst(agg, label):
            cr = [r for r in X if r["controller"] == label and r["track"] == t]
            mx = sorted(float(r["x"]) for r in cr)[len(cr) // 2]
            my = sorted(float(r["y"]) for r in cr)[len(cr) // 2]
            c = min(cr, key=lambda r: math.hypot(float(r["x"]) - mx, float(r["y"]) - my))
            seed = 2000 + int(c["seed"]) * 100003 + int(c["trial"])
            name = f"{re.sub(r'[^A-Za-z0-9]+', '_', label)}__{t}.html"
            p = subprocess.run([exe, "--track", "failure/" + t, "--seed", str(seed), "--perturb", "--model", tune.MODEL[folder],
                                "--out", os.path.join(rdir, name)], cwd=d, capture_output=True, text=True, check=True)
            D = replay_data(os.path.join(rdir, name))
            same = D["meta"]["outcome"] == "CRASHED" and abs(D["ticks"][-1][0] + D["meta"]["dt"] - float(c["time_s"])) < 0.03
            rep[f"{label}|{t}"] = dict(seed=seed, eval_seed=int(c["seed"]), trial=int(c["trial"]), file=f"replays/{name}",
                                       crash_t=float(c["time_s"]), cause=c["cause"], reproduced=same, n_crashes=len(cr),
                                       crash_times=sorted(float(r["time_s"]) for r in cr), metrics=metrics(D, t), digest=digest(D))
            print(label, t, "seed", seed, "crash", c["time_s"], "replay", D["meta"]["outcome"], D["ticks"][-1][0], "same" if same else "DIFFERENT")
    json.dump(rep, open(os.path.join(OUT, "replays.json"), "w"), indent=0)


# ----------------------------------------------------------------------------------------- printable layouts
def read_track(name):
    walls, spawn, fin = [], None, None
    for ln in open(os.path.join(TRK, name + ".track")):
        t = ln.split()
        if not t:
            continue
        if t[0] == "wall":
            walls.append(tuple(float(v) for v in t[1:5]))
        elif t[0] == "spawn":
            spawn = tuple(float(v) for v in t[1:4])
        elif t[0] == "finish":
            fin = tuple(float(v) for v in t[1:5])
    return walls, spawn, fin


def svg_layout(name, note):
    walls, spawn, fin = read_track(name)
    xs = [w[0] for w in walls] + [w[2] for w in walls]
    ys = [w[1] for w in walls] + [w[3] for w in walls]
    x0, x1, y0, y1 = min(xs) - 0.1, max(xs) + 0.1, min(ys) - 0.1, max(ys) + 0.1
    S = 1000.0 / max(x1 - x0, (y1 - y0) * 1.414)  # px per m, fits a landscape A4-ish canvas of 1000 px
    Wpx, Hpx = (x1 - x0) * S + 40, (y1 - y0) * S + 90
    X = lambda x: 20 + (x - x0) * S
    Y = lambda y: 70 + (y1 - y) * S  # y up
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{Wpx:.0f}" height="{Hpx:.0f}" viewBox="0 0 {Wpx:.0f} {Hpx:.0f}" '
         f'font-family="Helvetica,Arial,sans-serif">', '<rect width="100%" height="100%" fill="white"/>',
         f'<text x="20" y="24" font-size="18" font-weight="bold">{name}</text>',
         f'<text x="20" y="46" font-size="12">{note} - grid 10 cm, origin (0,0) = corridor centre line at the back wall, x forward, y left. '
         'Coordinates in cm.</text>']
    gx = math.floor(x0 * 10) / 10
    while gx <= x1:
        o.append(f'<line x1="{X(gx):.1f}" y1="{Y(y0):.1f}" x2="{X(gx):.1f}" y2="{Y(y1):.1f}" stroke="#ddd" stroke-width="0.6"/>')
        o.append(f'<text x="{X(gx) + 2:.1f}" y="{Y(y0) - 2:.1f}" font-size="8" fill="#999">{round(gx * 100) + 0:.0f}</text>')
        gx += 0.1
    gy = math.floor(y0 * 10) / 10
    while gy <= y1:
        o.append(f'<line x1="{X(x0):.1f}" y1="{Y(gy):.1f}" x2="{X(x1):.1f}" y2="{Y(gy):.1f}" stroke="#ddd" stroke-width="0.6"/>')
        o.append(f'<text x="{X(x0) + 2:.1f}" y="{Y(gy) - 2:.1f}" font-size="8" fill="#999">{round(gy * 100) + 0:.0f}</text>')
        gy += 0.1
    for w in walls:
        o.append(f'<line x1="{X(w[0]):.1f}" y1="{Y(w[1]):.1f}" x2="{X(w[2]):.1f}" y2="{Y(w[3]):.1f}" stroke="black" stroke-width="3" stroke-linecap="round"/>')
    pts = {}
    for w in walls:
        for x, y in ((w[0], w[1]), (w[2], w[3])):
            pts[(round(x, 3), round(y, 3))] = 1
    for (x, y) in pts:
        o.append(f'<circle cx="{X(x):.1f}" cy="{Y(y):.1f}" r="2.2" fill="#c00"/>')
    if len(pts) <= 40:  # label the corners (curves have many: see the table)
        for (x, y) in pts:
            o.append(f'<text x="{X(x) + 3:.1f}" y="{Y(y) + 10:.1f}" font-size="8" fill="#c00">({x * 100:.1f}, {y * 100:.1f})</text>')
    if fin:
        o.append(f'<line x1="{X(fin[0]):.1f}" y1="{Y(fin[1]):.1f}" x2="{X(fin[2]):.1f}" y2="{Y(fin[3]):.1f}" stroke="#2a7" stroke-width="2" stroke-dasharray="6 4"/>')
        o.append(f'<text x="{X(fin[2]) + 4:.1f}" y="{Y(fin[3]):.1f}" font-size="10" fill="#2a7">finish</text>')
    if spawn:
        sx, sy, sh = spawn
        a = math.radians(sh)
        o.append(f'<circle cx="{X(sx):.1f}" cy="{Y(sy):.1f}" r="4" fill="#26c"/>')
        o.append(f'<line x1="{X(sx):.1f}" y1="{Y(sy):.1f}" x2="{X(sx + 0.12 * math.cos(a)):.1f}" y2="{Y(sy + 0.12 * math.sin(a)):.1f}" stroke="#26c" stroke-width="2"/>')
        o.append(f'<text x="{X(sx) + 6:.1f}" y="{Y(sy) - 6:.1f}" font-size="10" fill="#26c">start: axle ({sx * 100:.1f}, {sy * 100:.1f}) cm, heading {sh:+.1f} deg</text>')
    # scale bar
    o.append(f'<line x1="20" y1="{Hpx - 12:.0f}" x2="{20 + 0.5 * S:.1f}" y2="{Hpx - 12:.0f}" stroke="black" stroke-width="2"/>'
             f'<text x="{24 + 0.5 * S:.1f}" y="{Hpx - 8:.0f}" font-size="10">50 cm</text>')
    o.append("</svg>")
    return "\n".join(o), walls, spawn, fin


def arcs_for(name):
    """Arc centres / radii of the curve sections (tools/gen_failure_tracks.py: lead-in to x 0.80, centreline radius 0.22 m,
    corridor 0.20 m -> inner wall radius 0.12 m, outer 0.32 m)."""
    m = re.match(r"sec_(c90|t105|t135|t180|sbend)_([lr])", name)
    if not m:
        return []
    s = 1 if m.group(2) == "l" else -1
    deg = {"c90": 90, "t105": 105, "t135": 135, "t180": 180, "sbend": 90}[m.group(1)]
    out = [(0.80, s * 0.22, s * deg, "first" if m.group(1) == "sbend" else "")]
    if m.group(1) == "sbend":  # after +-90: at (1.02, +-0.22) heading +-90, 0.10 m straight, then the opposite 90
        out.append((1.24, s * 0.32, -s * 90, "second"))
    return out


def cmd_print():
    agg = load_per_track()
    sel = sorted({t for label in CTRL for t in worst(agg, label)})
    pdir = os.path.join(TRK, "print")
    os.makedirs(pdir, exist_ok=True)
    notes = {ln.split(":", 1)[0][2:]: ln.split(":", 1)[1].split(";")[0].strip()
             for t in sel for ln in open(os.path.join(TRK, t + ".track")) if ln.startswith("# sec_") and ":" in ln}
    md = ["# Worst-case section tracks: build sheet", "",
          "Printable layouts of the sections on which the controllers crash most (docs/results/failure_analysis). Each",
          "SVG prints on one landscape page (use 'fit to page'); the 10 cm grid and the 50 cm scale bar let you check the",
          "print scale (the sheets are NOT 1:1; build from the numbers). Coordinates: cm, origin = corridor centre line at the",
          "back wall, x = forward along the lead-in, y = to the LEFT.",
          "Corridor 20 cm between the inner wall faces. Walls are straight pieces from point to point; a curve is a chain",
          "of short pieces (bend a flexible strip through the listed points). Every track has a back wall at x = 0 and",
          "an end wall; the finish line is 15 cm before the end wall.", ""]
    for t in sel:
        svg, walls, spawn, fin = svg_layout(t, notes.get(t, ""))
        open(os.path.join(pdir, t + ".svg"), "w").write(svg)
        md += [f"## {t}", "", notes.get(t, ""), "", f"![{t}](print/{t}.svg)", "",
               f"Start (axle centre): x {spawn[0] * 100:.1f}, y {spawn[1] * 100:.1f} cm, heading {spawn[2]:+.1f} deg. "
               f"Finish line: ({fin[0] * 100:.1f}, {fin[1] * 100:.1f}) - ({fin[2] * 100:.1f}, {fin[3] * 100:.1f}) cm.", "",
               ]
        for cx, cy, deg, which in arcs_for(t):
            md.append(f"Curve{' (' + which + ')' if which else ''}: {abs(deg)} deg to the {'left' if deg > 0 else 'right'}, centre "
                      f"at ({cx * 100:.0f}, {cy * 100:.0f}) cm; inner wall = arc of radius 12 cm, outer wall = radius 32 cm "
                      f"(centre line 22 cm) around that centre. The points below are 5 cm pieces of those arcs.")
            md.append("")
        md += ["| # | from x | from y | to x | to y | length cm |", "|---|---|---|---|---|---|"]
        for i, w in enumerate(walls):
            md.append(f"| {i + 1} | {w[0] * 100:.1f} | {w[1] * 100:.1f} | {w[2] * 100:.1f} | {w[3] * 100:.1f} | "
                      f"{math.dist(w[:2], w[2:]) * 100:.1f} |")
        md.append("")
    open(os.path.join(TRK, "BUILD.md"), "w").write("\n".join(md) + "\n")
    lines = ["# worst-case section tracks per controller (docs/results/failure_analysis): highest crash % at 1x first"]
    for label in CTRL:
        lines.append(f"{label}: " + ", ".join(worst(agg, label)))
    open(os.path.join(TRK, "worst_cases.txt"), "w").write("\n".join(lines) + "\n")
    print("wrote", len(sel), "layouts")


# ----------------------------------------------------------------------------------------- existing benchmark logs
EXIST_FILES = {"PID": "PID", "LineFit": "LineFit", "LineFit-Hough": "LineFitHough", "NN 5-8-2": "NN", "NN-map": "NNMap"}


def existing_causes():
    """Crash causes at 1x summed over the 80 training tracks, from docs/results/narrow/bench_<controller>.md (9 Nov)."""
    out = {}
    for label, f in EXIST_FILES.items():
        tot = {}
        for ln in open(os.path.join(C.RESULTS, "narrow", f"bench_{f}.md")):
            m = re.search(r"causes (\{.*\})", ln)
            if m:
                for k, v in eval(m.group(1)).items():  # noqa: S307 - our own generated file
                    tot[k] = tot.get(k, 0) + v
        out[label] = tot
    return out


def cmd_report():
    agg = load_per_track()
    pt = per_type(agg)
    tab = {"types": [[k, lab] for k, lab, _ in TYPES], "controllers": list(CTRL),
           "crash": {f"{c}|{k}|{m:g}": [pt[(c, k, m)][1], pt[(c, k, m)][0]] for (c, k, m) in pt},
           "worst": {c: [[t, agg[(c, t, 1.0)][1], agg[(c, t, 1.0)][0], agg[(c, t, 2.0)][1], agg[(c, t, 0.0)][1]] for t in worst(agg, c)] for c in CTRL},
           "existing": existing_causes()}
    json.dump(tab, open(os.path.join(OUT, "tables.json"), "w"), indent=1)
    rows = []
    for k, lab, _ in TYPES:
        for m in MULTS:
            rows.append([lab, f"{m:g}x"] + [round(100.0 * pt[(c, k, m)][1] / pt[(c, k, m)][0], 1) for c in CTRL] + [pt[(next(iter(CTRL)), k, m)][0]])
    C.write_csv(os.path.join(OUT, "crash_by_section.csv"), ["section", "noise"] + list(CTRL) + ["runs_per_cell"], rows)
    md = tables_md(agg, pt)
    open(os.path.join(OUT, "tables.md"), "w").write(md)
    print("wrote docs/results/failure_analysis/tables.md")


def pct(a):
    return 100.0 * a[1] / a[0] if a[0] else float("nan")


def tables_md(agg, pt):
    import csv
    C_ = list(CTRL)
    o = ["### Crash % per section type: 1x noise (0x / 2x in brackets)", "",
         "| section type | runs / cell (1x) | " + " | ".join(C_) + " |", "|---|---|" + "---|" * len(C_)]
    for k, lab, _ in TYPES:
        o.append(f"| {lab} | {pt[(C_[0], k, 1.0)][0]} | " + " | ".join(
            f"**{pct(pt[(c, k, 1.0)]):.0f}** ({pct(pt[(c, k, 0.0)]):.0f} / {pct(pt[(c, k, 2.0)]):.0f})" for c in C_) + " |")
    dc = {}
    for r in csv.DictReader(open(os.path.join(OUT, "decomp.csv"))):
        a = dc.setdefault((r["controller"], r["variant"], type_of(r["track"])), [0, 0])
        a[0] += int(r["valid_runs"]); a[1] += int(r["crashes"])
    o += ["", "### What in the 1x noise causes it (crash % at 1x)", "",
          "full = all 1x noise; no wall = 1x without the wall jitter; wall only = only the wall jitter; hold 0.15 s = full 1x "
          "with the ToF glitch hold cut from 2.0 to 0.15 s (diagnostic; models not retrained).", "",
          "| section type | " + " | ".join(C_) + " |", "|---|" + "---|" * len(C_),
          "| *(full / no wall / wall only / hold 0.15 s)* |" + " |" * len(C_)]
    for k, lab, _ in TYPES:
        o.append(f"| {lab} | " + " | ".join(
            f"{pct(pt[(c, k, 1.0)]):.0f} / {pct(dc[(c, 'nowall', k)]):.0f} / {pct(dc[(c, 'wallonly', k)]):.0f} / {pct(dc[(c, 'hold015', k)]):.0f}"
            for c in C_) + " |")
    ex = existing_causes()
    o += ["", "### Existing benchmark logs (9 Nov, `docs/results/narrow/bench_*.md`): crashes at 1x by cause, 80 training tracks x 20 runs", "",
          "| cause (evalrun) | ~ section type | " + " | ".join(EXIST_FILES) + " |", "|---|---|" + "---|" * len(EXIST_FILES)]
    for cz, lab in (("curve", "corners / turns / S-bends"), ("spawn", "start (mostly o_start_*: open side; 18 cm tracks)"),
                    ("width_step", "width step / alcove opening edge"), ("gap_edge", "wall gap edge"), ("slant", "tilted piece"),
                    ("shift_bump", "bump"), ("straight_wall", "straight wall"), ("emergency", "emergency manoeuvre")):
        o.append(f"| {cz} | {lab} | " + " | ".join(str(ex[c].get(cz, 0)) for c in EXIST_FILES) + " |")
    return "\n".join(o) + "\n"


if __name__ == "__main__":
    {"eval": cmd_eval, "decomp": cmd_decomp, "metrics": cmd_metrics, "replays": cmd_replays, "print": cmd_print, "report": cmd_report}[sys.argv[1]]()
