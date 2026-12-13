#!/usr/bin/env python3
"""analyze_run.py - why did the real run fail? One command on a firmware run log (LOG GET in FINAL -> runlog_*.csv).

    python tools/analyze_run.py          # no argument: the newest robot_run*.csv the web page saved in ~/Downloads

    python tools/analyze_run.py runlog_20261104_201500.csv [--width 0.22] [--run N] [--noise 1]

For every run in the log (or --run N) it writes <log>_analysis/run<N>.md + run<N>.png and prints a summary:

 1. WHAT IT SAW AND DID: duration, mode, emergencies, how it ended (front / side reading at the end -> crash?),
    the closest each side came, how jerky the steering was.
 2. TIMING vs THE SIM: measured control period and reading age (+ budget/2) against sim_config / error_params
    (control_period_s, tof_latency_s + jitter); measured top wheel speed against max_linear_speed_mps;
    speed_scale; wheel target vs measured (tracking error and lag of the wheel loop).
 3. REACTION DELAY: lag (cross-correlation) from the side error the ToF saw (L - R) to the commanded turn
    (controller + smoothing), and from the commanded turn to the measured turn (wheel loop + motors).
 4. FIRMWARE vs SIM DECISIONS: the logged inputs (exact floats) are replayed through the controller logic built
    from THIS repository's model and config files (tools/equiv/equiv_test.cpp --replay, which is proven identical
    to the simulator). 0 differences = the robot ran the sim's controller with the sim's parameters. Differences
    = the robot used other parameters (NVS values overriding the defaults, an old flash, speed_scale, a model not
    exported) or a port bug; the first difference is shown.
 5. SIM TWIN: the same controller in the simulator on a straight corridor of --width with the start pose estimated
    from the first readings; plotted side by side with the real run (turn, ToF, wheel speeds, path).

Telemetry CSVs from robot_link.py --log (T, lines) work for 1-3 and 5, not for the bit-exact replay (their ToF
values are rounded to mm and the encoder speeds to 0.1 mm/s).
"""
import argparse
import csv
import math
import os
import shutil
import statistics as st
import subprocess
import sys
import tempfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
def tune_exe():
    return ".exe" if os.name == "nt" else ""


MODES = {1: "NN", 2: "PID", 3: "LineFit", 6: "NNMap"}
DEF = {"NN": "CTRL_NN", "PID": "CTRL_PID", "LineFit": "CTRL_LINEFIT"}
STATE = {0: "navigating", 1: "emergency stop", 2: "emergency reverse"}


def kv(path):
    out = {}
    for ln in open(path, encoding="utf-8-sig"):
        t = ln.split("#")[0].split()
        if len(t) >= 2:
            out[t[0]] = " ".join(t[1:])
    return out


def load(path):
    rows = list(csv.DictReader(open(path, encoding="utf-8-sig")))
    if not rows:
        sys.exit(f"{path}: empty")
    if "in_r_m" not in rows[0]:  # telemetry (robot_link.py --log): map to run-log names
        for r in rows:
            r.setdefault("run", "1")
            r["in_r_m"], r["in_f_m"], r["in_l_m"] = (str(float(r[k]) / 1000) for k in ("filt_r_mm", "filt_f_mm", "filt_l_mm"))
            r["out_l"], r["out_r"] = r["cmd_l"], r["cmd_r"]
            r["dt_s"] = str(float(r.get("period_us", 38000)) / 1e6)
            r["mode"] = str({"NN": 1, "PID": 2, "LF": 3, "MAP": 6}.get(r["mode"], 0))
        rows = [r for r in rows if r.get("run") in ("1", 1) or True]
    return rows


def f(r, k, d=0.0):
    try:
        return float(r[k])
    except (KeyError, ValueError, TypeError):
        return d


def xcorr_lag(a, b, dt, max_lag_s=0.6):
    """Lag (s) at which b best follows a (b(t) ~ a(t - lag)), by normalised cross-correlation (means removed).
    Only meaningful when the run has real steering events (|corr| >= 0.3); otherwise use REACT on the robot."""
    da, db = list(a), list(b)
    if len(da) < 20:
        return float("nan"), 0.0
    ma, mb = st.mean(da), st.mean(db)
    sa = math.sqrt(sum((x - ma) ** 2 for x in da)) or 1e-12
    sb = math.sqrt(sum((x - mb) ** 2 for x in db)) or 1e-12
    best, best_k = 0.0, 0
    for k in range(0, int(max_lag_s / dt) + 1):
        c = sum((da[i] - ma) * (db[i + k] - mb) for i in range(len(da) - k)) / (sa * sb)
        if abs(c) > abs(best):
            best, best_k = c, k
    return best_k * dt, best


def build(folder, src, out):
    subprocess.run(["g++", "-std=c++17", "-O2", f"-D{DEF[folder]}", "-I.", "-I" + os.path.join(ROOT, "firmware", "shared_with_simulator"),
                    src, "-o", out], cwd=os.path.join(ROOT, folder), check=True)


def start_pose(r0, W, cfg):
    """Heading (deg) and lateral offset (m) in a straight corridor of width W that best explain the first readings
    (sensor poses from sim_config.txt). The two side readings alone are ambiguous (heading and offset trade off), so
    the front reading is used too, modelled as the nearest wall hit inside its +-9.6 deg cone (capped at 1.3 m).
    Brute force over a grid; good to ~1 deg / 3 mm when the readings are clean."""
    poses = [tuple(map(float, cfg[f"sensor_{i}_pose"].split()[:3])) for i in range(3)]
    meas = [f(r0, "in_r_m"), f(r0, "in_f_m"), f(r0, "in_l_m")]

    def ray(py, a):
        s_ = math.sin(a)
        if abs(s_) < 1e-4:
            return 1.3
        d = ((W / 2 if s_ > 0 else -W / 2) - py) / s_
        return min(1.3, d) if d > 0 else 0.0

    best = (1e9, 0, 0)
    for hd in [x * 0.5 for x in range(-90, 91)]:
        h = math.radians(hd)
        for oi in range(-60, 61):
            y0 = oi * 0.001
            err = 0.0
            for i, (sx, sy, sa) in enumerate(poses):
                py = y0 + sx * math.sin(h) + sy * math.cos(h)
                a = h + math.radians(sa)
                if i == 1:
                    pred = min(ray(py, a + math.radians(k)) for k in (-9.6, -4.8, 0, 4.8, 9.6))
                    err += 0.3 * (pred - meas[i]) ** 2
                else:
                    err += (ray(py, a) - meas[i]) ** 2
            if err < best[0]:
                best = (err, hd, y0)
    return best[1], best[2]


def analyse(rows, run, args, sim_cfg, err_cfg, outdir, tools):
    R = [r for r in rows if r.get("run", "1") == run]
    mode = MODES.get(int(f(R[0], "mode")), "?")
    dt = [f(r, "dt_s") for r in R]
    t = [f(r, "t_ms") / 1000 for r in R]
    T = t[-1] - t[0] if len(t) > 1 else 0
    L, F, Rr = ([f(r, k) for r in R] for k in ("in_l_m", "in_f_m", "in_r_m"))
    turn_cmd = [0.5 * (f(r, "out_r") - f(r, "out_l")) for r in R]
    turn_meas = [0.5 * (f(r, "vel_r") - f(r, "vel_l")) for r in R]
    err = [l - rr for l, rr in zip(L, Rr)]
    sc = f(R[0], "speed_scale", 1.0)
    rep = [f"# Run {run} ({mode}), {len(R)} ticks, {T:.1f} s", ""]
    warn = []

    # ---- 1. what it saw / did
    emerg = sum(1 for i in range(1, len(R)) if f(R[i], "state") > 0 and f(R[i - 1], "state") == 0)
    last = R[-1]
    end = "front %.0f mm, left %.0f mm, right %.0f mm" % (f(last, "in_f_m") * 1000, f(last, "in_l_m") * 1000, f(last, "in_r_m") * 1000)
    side_min = min(min(L), min(Rr))
    likely_crash = f(last, "in_f_m") < 0.07 or min(f(last, "in_l_m"), f(last, "in_r_m")) < 0.07
    jerk = [abs(turn_cmd[i + 1] - turn_cmd[i]) / max(1e-3, dt[i + 1]) for i in range(len(R) - 1)]
    rep += ["## 1. What it saw and did", "",
            f"- emergencies: {emerg}; end of log: {end} -> {'**probably touching a wall**' if likely_crash else 'no wall contact visible'}",
            f"- closest side reading {side_min * 1000:.0f} mm (centred in 20 cm ~127 mm, body touching ~85 mm)",
            f"- steering rate |d turn/dt|: median {st.median(jerk) if jerk else 0:.2f}, p95 "
            f"{sorted(jerk)[int(0.95 * len(jerk))] if jerk else 0:.2f} m/s per s (smoothing limit steer_turn_accel "
            f"{err_cfg.get('steer_turn_accel', '?')})", ""]

    # ---- 2. timing vs the sim
    per = sorted(dt[1:]) or [0]
    sim_per = float(sim_cfg.get("control_period_s", 0.038))
    ages = [f(r, k) for r in R for k in ("age_r_ms", "age_f_ms", "age_l_ms") if k in r]
    budget_ms = float(sim_cfg.get("tof_timing_budget_s", 0.02)) * 1000
    lat_sim = float(err_cfg.get("tof_latency_s", 0)) * 1000
    jit_sim = float(err_cfg.get("tof_latency_jitter_s", 0)) * 1000
    vmax_meas = max(max(abs(f(r, "vel_l")), abs(f(r, "vel_r"))) for r in R)
    vmax_sim = float(sim_cfg.get("max_linear_speed_mps", 0.156))
    trk = [abs(f(r, "cmd_l") - f(r, "vel_l")) + abs(f(r, "cmd_r") - f(r, "vel_r")) for r in R]
    wheel_lag, wheel_c = xcorr_lag([f(r, "cmd_l") + f(r, "cmd_r") for r in R], [f(r, "vel_l") + f(r, "vel_r") for r in R], st.mean(per))
    rep += ["## 2. Timing and speed: robot vs simulator settings", "", "| | robot | sim | |", "|---|---|---|---|"]

    def row(name, robot, sim, bad):
        rep.append(f"| {name} | {robot} | {sim} | {'**CHECK**' if bad else 'ok'} |")
        if bad:
            warn.append(f"{name}: robot {robot}, sim {sim}")
    row("control period (median / p95)", f"{st.median(per) * 1000:.1f} / {per[int(0.95 * (len(per) - 1))] * 1000:.1f} ms",
        f"{sim_per * 1000:.1f} ms", abs(st.median(per) - sim_per) > 0.25 * sim_per)
    if ages:
        a = sorted(ages)
        rob = f"{a[len(a) // 20] + budget_ms / 2:.1f} .. {a[int(0.95 * (len(a) - 1))] + budget_ms / 2:.1f} ms"
        row("reading delay p5..p95 (age + budget/2)", rob, f"{lat_sim:.1f} .. {lat_sim + jit_sim:.1f} ms",
            abs(a[len(a) // 20] + budget_ms / 2 - lat_sim) > 8 or a[int(0.95 * (len(a) - 1))] + budget_ms / 2 > lat_sim + jit_sim + 10)
    row("top measured wheel speed", f"{vmax_meas:.3f} m/s", f"{vmax_sim:.3f} m/s (max)", vmax_meas > vmax_sim * 1.1)
    row("speed_scale", f"{sc:g}", f"{sim_cfg.get('speed_scale', err_cfg.get('speed_scale', '1'))}", abs(sc - 1.0) > 1e-3)
    row("wheel tracking |target - measured| (mean)", f"{st.mean(trk) / 2:.3f} m/s", "-", st.mean(trk) / 2 > 0.03)
    rep += ["", f"Wheel loop lag (commanded speed -> measured speed): {wheel_lag * 1000:.0f} ms (corr {wheel_c:.2f}).", ""]

    # ---- 2b. where the response time goes: controller -> smoothing -> wheel targets -> wheels (new logs only)
    if "ctrl_raw_l" in R[0]:
        raw_t = [0.5 * (f(r, "ctrl_raw_r") - f(r, "ctrl_raw_l")) for r in R]
        out_t = [0.5 * (f(r, "out_r") - f(r, "out_l")) for r in R]
        meas_t = [0.5 * (f(r, "vel_r") - f(r, "vel_l")) for r in R]
        gap = [abs(a_ - b_) for a_, b_ in zip(raw_t, out_t)]
        held = sum(1 for g_ in gap if g_ > 0.01) / len(gap)
        lag_s, c_s = xcorr_lag(raw_t, out_t, st.mean(per))
        lag_w, c_w = xcorr_lag(out_t, meas_t, st.mean(per))
        worst = max(range(len(gap)), key=lambda i: gap[i])
        rep += ["## 2b. Steering response, stage by stage", "",
                "Turn = (right - left) / 2 wheel speed, m/s. 'wants' = the controller's own output, 'gets' = after the",
                "output smoothing (steer_smooth.h), 'does' = measured by the encoders.", "",
                f"- smoothing delay (wants -> gets): **{lag_s * 1000:.0f} ms** (corr {c_s:+.2f}); the smoothing held the turn "
                f"more than 0.01 m/s away from what the controller wanted in **{held * 100:.0f} %** of the ticks; worst "
                f"{gap[worst]:.3f} m/s at t = {(f(R[worst], 't_ms') - f(R[0], 't_ms')) / 1000:.2f} s",
                f"- wheels (gets -> does): **{lag_w * 1000:.0f} ms** (corr {c_w:+.2f})",
                f"- smoothing settings: steer_tau_s {err_cfg.get('steer_tau_s', '?')}, steer_turn_accel "
                f"{err_cfg.get('steer_turn_accel', '?')} m/s per s, steer_max_step {err_cfg.get('steer_max_step', '?')} m/s per "
                "tick (full left -> full right turn needs 2 x 0.156 / max_step ticks)", ""]
        if held > 0.3:
            warn.append(f"steering smoothing held the controller back in {held * 100:.0f} % of the ticks "
                        f"(delay {lag_s * 1000:.0f} ms): the robot reacts late. Try SET steer_step 0.03 and SET steer_turn_acc 1.5 (or steer_on 0) and compare")
        # per-tick table of the biggest disagreements, for the md report
        top = sorted(range(len(gap)), key=lambda i: -gap[i])[:8]
        rep += ["| t s | ToF R / F / L mm | wants turn | gets turn | does turn |", "|---|---|---|---|---|"]
        for i in sorted(top):
            r = R[i]
            rep.append(f"| {(f(r, 't_ms') - f(R[0], 't_ms')) / 1000:.2f} | {f(r, 'in_r_m') * 1000:.0f} / {f(r, 'in_f_m') * 1000:.0f} / "
                       f"{f(r, 'in_l_m') * 1000:.0f} | {raw_t[i]:+.3f} | {out_t[i]:+.3f} | {meas_t[i]:+.3f} |")
        rep.append("")

    # ---- 3. reaction delay
    lag1, c1 = xcorr_lag(err, turn_cmd, st.mean(per))
    lag2, c2 = xcorr_lag(turn_cmd, turn_meas, st.mean(per))
    rep += ["## 3. Reaction delay (cross-correlation of changes)", "",
            f"- side error seen by the ToF (L - R) -> commanded turn: **{lag1 * 1000:.0f} ms** (corr {c1:+.2f}"
            f"{', UNRELIABLE' if abs(c1) < 0.3 else ''}); controller + "
            f"smoothing (+ the ToF reading age {lat_sim:.0f}-{lat_sim + jit_sim:.0f} ms before that, not visible in the log)",
            f"- commanded turn -> measured turn of the wheels: **{lag2 * 1000:.0f} ms** (corr {c2:+.2f}"
            f"{', UNRELIABLE' if abs(c2) < 0.3 else ''}; resolution = one control period)",
            f"- total, ToF exposure to the wheels turning: ~{lag1 * 1000 + lag2 * 1000 + lat_sim + jit_sim / 2:.0f} ms. At "
            f"{st.mean([abs(f(r, 'vel_l') + f(r, 'vel_r')) / 2 for r in R]):.3f} m/s that is "
            f"{(lag1 + lag2 + (lat_sim + jit_sim / 2) / 1000) * st.mean([abs(f(r, 'vel_l') + f(r, 'vel_r')) / 2 for r in R]) * 1000:.0f} mm "
            "of travel before any correction; for REACT on the robot see firmware/README.md", ""]

    # ---- 4. replay through the sim's logic
    rep += ["## 4. Firmware decisions vs the simulator's (same inputs)", ""]
    replay_note = "not run (telemetry log: inputs are rounded)"
    sim_turn = None
    if "enc_l_in" in R[0] and mode in DEF:
        sub = os.path.join(outdir, f"run{run}_in.csv")
        with open(sub, "w", newline="") as fo:
            w = csv.DictWriter(fo, fieldnames=list(R[0].keys()))
            w.writeheader()
            w.writerows(R)
        repcsv = os.path.join(outdir, f"run{run}_simdecisions.csv")
        p = subprocess.run([tools[f"eq_{mode}"], "--replay", sub, repcsv], cwd=os.path.join(ROOT, mode), capture_output=True, text=True)
        replay_note = (p.stdout.strip() or p.stderr.strip())
        D = list(csv.DictReader(open(repcsv)))
        sim_turn = [0.5 * (f(d, "sim_r") - f(d, "sim_l")) for d in D]
        bad = [d for d in D if d["match"] == "0"]
        rep.append(f"`{replay_note}`")
        rep.append("")
        if bad:
            d = bad[0]
            rep.append(f"First difference at tick {d['i']}: robot commanded ({float(d['robot_l']):.4f}, {float(d['robot_r']):.4f}) m/s "
                       f"state {d['robot_state']}, the sim would command ({float(d['sim_l']):.4f}, {float(d['sim_r']):.4f}) state "
                       f"{d['sim_state']}. If this is at tick 0 or 1, the robot ran with OTHER PARAMETERS than "
                       f"{mode}/ (send DEFAULTS after flashing, check GET against `python tools/train.py export`); later = state drift "
                       "(e.g. a different glitch / emergency / smoothing setting).")
            warn.append(f"{len(bad)} of {len(D)} ticks: the robot's decision differs from the sim's for the same inputs")
        else:
            rep.append("The robot made exactly the simulator's decisions: the controller and its parameters match the repository.")
    else:
        rep.append(replay_note)
    rep.append("")

    # ---- 5. sim twin
    W = args.width
    hd, y0 = start_pose(R[0], W, sim_cfg)
    twin_csv = os.path.join(outdir, f"run{run}_twin.csv")
    length = max(1.5, 0.2 + sum(abs(f(r, "vel_l") + f(r, "vel_r")) / 2 * f(r, "dt_s") for r in R) + 0.4)
    p = subprocess.run([tools[f"twin_{mode}"], "--width", str(W), "--heading-deg", f"{hd:.2f}", "--offset-m", f"{y0:.4f}",
                        "--length", f"{length:.2f}", "--noise", str(args.noise), "--seed", str(args.seed), "--out", twin_csv],
                       cwd=os.path.join(ROOT, mode), capture_output=True, text=True)
    twin_line = p.stdout.strip()
    rep += ["## 5. Simulated twin", "", f"Start pose estimated from the first side readings in a {W * 100:.0f} cm corridor: heading "
            f"{hd:+.1f} deg, offset {y0 * 1000:+.0f} mm.", f"`{twin_line}`", ""]
    Tw = list(csv.DictReader(open(twin_csv)))
    png = plot(run, mode, R, Tw, sim_turn, os.path.join(outdir, f"run{run}.png"))
    if png:
        rep.append(f"![real vs sim](run{run}.png)")
    rep += ["", "## Warnings", ""] + ([f"- {x}" for x in warn] or ["- none"])
    open(os.path.join(outdir, f"run{run}.md"), "w").write("\n".join(rep) + "\n")
    return mode, T, emerg, likely_crash, lag1, lag2, replay_note, twin_line, warn


def plot(run, mode, R, Tw, sim_turn, path):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return None
    tr = [f(r, "t_ms") / 1000 - f(R[0], "t_ms") / 1000 for r in R]
    tt = [f(r, "t_ms") / 1000 for r in Tw]
    fig, ax = plt.subplots(5, 2, figsize=(13, 12), sharex="col")
    for col, (rows, ts, name) in enumerate(((R, tr, "REAL robot"), (Tw, tt, "SIM twin"))):
        a = ax[0][col]
        a.plot(ts, [1000 * f(r, "in_l_m") for r in rows], label="left")
        a.plot(ts, [1000 * f(r, "in_r_m") for r in rows], label="right")
        a.plot(ts, [1000 * f(r, "in_f_m") for r in rows], label="front", alpha=0.5)
        a.set_ylim(0, 500); a.set_ylabel("ToF mm"); a.set_title(f"{name} ({mode})"); a.legend(fontsize=7)
        a = ax[1][col]
        a.plot(ts, [0.5 * (f(r, "out_r") - f(r, "out_l")) for r in rows], label="commanded turn")
        a.plot(ts, [0.5 * (f(r, "vel_r") - f(r, "vel_l")) for r in rows], label="measured turn")
        if col == 0 and sim_turn:
            a.plot(ts[:len(sim_turn)], sim_turn, "--", label="sim decision, same inputs", alpha=0.8)
        a.set_ylabel("turn m/s"); a.legend(fontsize=7)
        a = ax[2][col]
        for k, lab in (("cmd_l", "target L"), ("vel_l", "meas L"), ("cmd_r", "target R"), ("vel_r", "meas R")):
            a.plot(ts, [f(r, k) for r in rows], label=lab, lw=1)
        a.set_ylabel("wheel m/s"); a.legend(fontsize=7)
        a = ax[3][col]
        a.plot(ts, [f(r, "state") for r in rows], drawstyle="steps-post")
        a.set_ylabel("state"); a.set_yticks([0, 1, 2]); a.set_yticklabels(["nav", "stop", "rev"])
        a = ax[4][col]
        if col == 0:
            a.plot([f(r, "odo_x") for r in rows], [f(r, "odo_y") for r in rows])
            a.set_xlabel("odometry x m (real)")
        else:
            a.plot([f(r, "true_x") for r in rows], [f(r, "true_y") for r in rows])
            a.set_xlabel("x m (sim, true)")
        a.set_ylabel("y m"); a.set_aspect("auto"); a.grid(alpha=0.3)
    for a in ax[:4].flat:
        a.grid(alpha=0.3)
    fig.tight_layout()
    fig.savefig(path, dpi=90)
    plt.close(fig)
    return path


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("log", nargs="?", help="run log CSV (default: the newest robot_run*.csv / runlog*.csv in ~/Downloads)")
    ap.add_argument("--width", type=float, default=0.22, help="corridor width of the real run, m (for the sim twin)")
    ap.add_argument("--run", default=None)
    ap.add_argument("--noise", type=float, default=1.0)
    ap.add_argument("--seed", type=int, default=1)
    a = ap.parse_args()
    if not a.log:  # newest log the web page downloaded
        import glob
        dl = os.path.join(os.path.expanduser("~"), "Downloads")
        cands = glob.glob(os.path.join(dl, "robot_run*.csv")) + glob.glob(os.path.join(dl, "runlog*.csv"))
        if not cands:
            sys.exit(f"no robot_run*.csv in {dl}: give the log file as an argument")
        a.log = max(cands, key=os.path.getmtime)
        print("newest log:", a.log)
    a.log = os.path.abspath(a.log)  # the replay runs inside the controller folder: relative paths would break
    rows = load(a.log)
    outdir = os.path.splitext(a.log)[0] + "_analysis"
    os.makedirs(outdir, exist_ok=True)
    runs = sorted({r.get("run", "1") for r in rows}, key=lambda x: int(float(x)))
    if a.run:
        runs = [a.run]
    tmp = tempfile.mkdtemp(prefix="analyze_run_")
    tools = {}
    for mode in sorted({MODES.get(int(f(r, "mode")), "?") for r in rows if r.get("run", "1") in runs}):
        if mode not in DEF:
            continue
        tools[f"eq_{mode}"] = os.path.join(tmp, f"eq_{mode}" + tune_exe())
        tools[f"twin_{mode}"] = os.path.join(tmp, f"twin_{mode}" + tune_exe())
        build(mode, os.path.join(ROOT, "tools", "equiv", "equiv_test.cpp"), tools[f"eq_{mode}"])
        build(mode, os.path.join(ROOT, "tools", "replay", "twin.cpp"), tools[f"twin_{mode}"])
    sim_cfg = kv(os.path.join(ROOT, "PID", "sim_config.txt"))
    err_cfg = kv(os.path.join(ROOT, "PID", "error_params.txt"))
    print(f"{a.log}: {len(rows)} ticks, runs {', '.join(runs)} -> {outdir}/")
    for run in runs:
        R = [r for r in rows if r.get("run", "1") == run]
        if len(R) < 10 or MODES.get(int(f(R[0], "mode"))) not in DEF:
            continue
        mode, T, em, crash, l1, l2, rep, twin, warn = analyse(rows, run, a, sim_cfg, err_cfg, outdir, tools)
        print(f"run {run} {mode}: {T:.1f} s, {em} emergencies, {'ENDED AT A WALL' if crash else 'no wall contact at the end'}; "
              f"ToF->command {l1 * 1000:.0f} ms, command->wheels {l2 * 1000:.0f} ms")
        print(f"   {rep}\n   {twin}")
        for w in warn:
            print(f"   ! {w}")
    shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
