#!/usr/bin/env python3
"""fit_motor.py - fit the DC-motor model (k, static_pwm, tau per wheel) to real calibration logs, write it into
robot_hardware.txt (tag MEASURED) and rerun the generators.

  python tools/fit_motor.py cal_maxspeed.csv cal_ff.csv cal_step.csv              # fit, plot, write
  python tools/fit_motor.py logs/*.csv --dry-run                                  # fit and plot only
  python tools/fit_motor.py --set wheel_kp=0.5 pwm_limit=200 --tag DERIVED --note "why"   # set values

Record the logs with robot_link.py while running the calibrations, e.g.
  python tools/robot_link.py --host 192.168.4.1 --log cal_ff.csv --cmd "CAL FF" --duration 12
Any telemetry log works (CAL MAXSPEED / CAL FF use raw PWM, CAL STEP the wheel PID); every row with a
non-zero PWM, plus the coast-down after it, is used.

Model (same as NN/MotorModel.hpp): steady speed ss = sign(pwm) * k * (|pwm| - static) * V/V_nom, 0 if
|pwm| <= static; first order with time constant tau. A telemetry row holds the encoder speed AVERAGED over the
last 50 ms tick and the PWM applied during it, so the fit predicts exactly that average:
    mean = ss + (w0 - ss) * tau/dt * (1 - exp(-dt/tau)),   end = ss + (w0 - ss) * exp(-dt/tau)
For fixed (static, tau) the whole predicted sequence is linear in k, so k is solved by least squares and
(static, tau) by grid search (an output-error fit: the model is simulated from the PWM alone, it never sees
the measured speed, so it cannot cheat by copying the last sample).
"""
import argparse
import csv
import datetime
import math
import os
import re
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
HW = os.path.join(ROOT, "robot_hardware.txt")


def load(path):
    with open(path, newline="") as f:
        rows = list(csv.DictReader(f))
    t = [float(r["t_ms"]) / 1000 for r in rows]
    out = {"name": os.path.basename(path), "t": t, "bat": [float(r.get("bat") or 0) for r in rows]}
    for w, s in (("l", "left"), ("r", "right")):
        out[s] = ([int(float(r[f"pwm_{w}"])) for r in rows], [float(r[f"vel_{w}"]) for r in rows])
    return out


def simulate(pwm, bat, vnom, dts, static, tau, k=1.0):
    """Predicted per-row mean speed for the PWM sequence (open loop, starting at rest)."""
    w, pred = 0.0, []
    for u, v, dt in zip(pwm, bat, dts):
        g = (v / vnom) if v > 1.0 else 1.0
        ss = math.copysign(k * (abs(u) - static) * g, u) if abs(u) > static else 0.0
        e = math.exp(-dt / tau)
        pred.append(ss + (w - ss) * tau / dt * (1 - e))
        w = ss + (w - ss) * e
    return pred


def fit_wheel(logs, side, vnom):
    seqs = []
    for L in logs:
        pwm, vel = L[side]
        t = L["t"]
        steps = [max(0.001, b - a) for a, b in zip(t, t[1:])]
        dts = [sorted(steps)[len(steps) // 2] if steps else 0.02] + steps  # first row: the log's median period
        if not any(pwm):
            continue
        seqs.append((pwm, vel, L["bat"], dts, L["name"]))
    if not seqs:
        raise SystemExit(f"no rows with PWM for the {side} wheel")
    max_pwm = max(abs(u) for s in seqs for u in s[0])
    best = None
    statics = [x * 0.5 for x in range(0, int(min(max_pwm, 200) * 2))]
    taus = [0.005 * (1.03 ** i) for i in range(156)]  # 5 ms .. ~0.5 s, 3 % steps
    for st in statics:
        for tau in taus:
            num = den = 0.0
            preds = []
            for pwm, vel, bat, dts, _ in seqs:
                p = simulate(pwm, bat, vnom, dts, st, tau)
                preds.append(p)
                num += sum(a * b for a, b in zip(p, vel))
                den += sum(a * a for a in p)
            if den <= 0:
                continue
            k = num / den
            sse = sum((k * a - b) ** 2 for p, s in zip(preds, seqs) for a, b in zip(p, s[1]))
            if best is None or sse < best[0]:
                best = (sse, st, tau, k)
    sse, st, tau, k = best
    n = sum(len(s[0]) for s in seqs)
    return {"k": k, "static": st, "tau": tau, "rms": math.sqrt(sse / n), "n": n, "seqs": seqs}


def plot(fits, vnom, outdir):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        print("(matplotlib not installed: no plots; pip install matplotlib)")
        return
    for side, f in fits.items():
        n = len(f["seqs"])
        fig, ax = plt.subplots(n + 1, 1, figsize=(10, 2.6 * (n + 1)), squeeze=False)
        for i, (pwm, vel, bat, dts, name) in enumerate(f["seqs"]):
            pred = simulate(pwm, bat, vnom, dts, f["static"], f["tau"], f["k"])
            t = [sum(dts[:j + 1]) for j in range(len(dts))]
            a = ax[i][0]
            a.plot(t, vel, ".", ms=3, label="measured (encoder, 50 ms mean)")
            a.plot(t, pred, "-", label="model")
            a.plot(t, [p - v for p, v in zip(pred, vel)], "-", lw=0.8, color="tab:red", label="residual")
            a2 = a.twinx(); a2.plot(t, pwm, color="gray", lw=0.6); a2.set_ylabel("PWM", color="gray")
            a.set_title(f"{side} wheel - {name}"); a.set_ylabel("m/s"); a.legend(fontsize=7, loc="upper left")
        # steady state: last row of each constant-PWM block
        a = ax[n][0]
        xs, ys = [], []
        for pwm, vel, *_ in f["seqs"]:
            for j in range(1, len(pwm)):
                if pwm[j] == pwm[j - 1] and (j + 1 == len(pwm) or pwm[j + 1] != pwm[j]):
                    xs.append(pwm[j]); ys.append(vel[j])
        a.plot(xs, ys, "o", ms=4, label="end of each constant-PWM block")
        xx = list(range(0, int(max([abs(x) for x in xs] + [1])) + 1))
        a.plot(xx, [f["k"] * max(0, x - f["static"]) for x in xx], "-", label=f"k={f['k']:.5f}, static={f['static']:.1f}")
        a.set_xlabel("PWM"); a.set_ylabel("m/s"); a.legend(fontsize=7); a.set_title(f"{side}: steady state")
        fig.tight_layout()
        p = os.path.join(outdir, f"fit_motor_{side}.png")
        fig.savefig(p, dpi=110); plt.close(fig)
        print("plot:", p)


def set_values(values, tag, note):
    """Rewrites 'key value  # TAG comment' lines in robot_hardware.txt, keeping their comments."""
    lines = open(HW, encoding="utf-8").read().splitlines()
    done = set()
    for i, ln in enumerate(lines):
        m = re.match(r"^(\S+)(\s+)(\S+)(\s*)(#\s*(?:MEASURED|DATASHEET|DERIVED|PLACEHOLDER|ASSUMED)?\s*(.*))?$", ln)
        if m and m.group(1) in values:
            key = m.group(1)
            val = values[key]
            old_comment = (m.group(6) or "").split(" | ")[0]
            new = f"{key}{m.group(2)}{val}"
            new = new.ljust(len(m.group(1)) + len(m.group(2)) + max(len(m.group(3)), len(str(val)))) + "   "
            lines[i] = f"{new}# {tag:<10} {old_comment} | {note}".rstrip()
            done.add(key)
    missing = set(values) - done
    if missing:
        raise SystemExit(f"keys not found in robot_hardware.txt: {sorted(missing)}")
    open(HW, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
    print("updated robot_hardware.txt:", ", ".join(f"{k}={v}" for k, v in values.items()))
    for script in ("gen_hardware.py", "gen_fw_models.py"):
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", script)], check=True)


# ------------------------------------------------------------------------------------- terminal output
def parse_terminal(path):
    """Parses robot_link / serial-monitor output of CAL FF sweeps and CAL STEP 'S,t,l,r' lines.
    Returns (sweeps, steps): sweeps = [[(pwm, t50_l, t50_r), ...], ...], steps = [[(t, t50_l, t50_r), ...], ...]."""
    sweeps, steps, cur_ff, cur_s = [], [], None, None
    ff_re = re.compile(r"CAL FF: pwm\s+(\d+)\s+left\s+([-\d.]+)\s+right\s+([-\d.]+)")
    for ln in open(path, encoding="utf-8", errors="replace"):
        m = ff_re.search(ln)
        if m:
            p, l, r = int(m.group(1)), float(m.group(2)), float(m.group(3))
            if p == 0 or cur_ff is None:
                cur_ff = []
                sweeps.append(cur_ff)
            cur_ff.append((p, l, r))
            continue
        if ln.startswith("S,"):
            t, l, r = (float(x) for x in ln.strip().split(",")[1:4])
            if cur_s is None or (cur_s and t <= cur_s[-1][0]):
                cur_s = []
                steps.append(cur_s)
            cur_s.append((t, l, r))
            continue
        if ln.startswith("CAL") and not ln.startswith("CAL FF:"):
            cur_s = None
    # A sweep printed twice (the terminal repeats blocks) is kept once.
    uniq = []
    for sw in sweeps:
        if sw not in uniq:
            uniq.append(sw)
    us = []
    for st in steps:
        if st not in us:
            us.append(st)
    return [s for s in uniq if len(s) > 5], [s for s in us if len(s) > 5]


def fit_terminal(path, m_per_tick, step_pwm, outdir):
    """Motor model per wheel from the terminal output:
       - steady state from the FF sweeps (each printed value = the 50 ms speed after 300 ms at that PWM):
         v = k * (pwm - static) by least squares on the moving points, robust (2 passes, 3-sigma rejection);
       - breakaway = median over sweeps of the first PWM that moved the wheel from rest;
       - tau (+ the step's start offset inside the first 50 ms window) from the S lines of a step at constant
         PWM step_pwm (a CAL STEP whose target is above what the clamp allows runs open loop at the clamp)."""
    sweeps, steps = parse_terminal(path)
    print(f"{path}: {len(sweeps)} distinct FF sweeps, {len(steps)} step captures")
    t50 = lambda v: v * m_per_tick / 0.05  # ticks/50ms -> m/s
    res = {}
    for wi, side in ((1, "left"), (2, "right")):
        pts = [(p, t50(row[wi])) for sw in sweeps for row in sw for p in [row[0]] if row[wi] > 0 and p >= 25]
        keep = pts
        for _ in range(2):
            n = len(keep); sx = sum(p for p, _ in keep); sy = sum(v for _, v in keep)
            sxx = sum(p * p for p, _ in keep); sxy = sum(p * v for p, v in keep)
            a = (n * sxy - sx * sy) / (n * sxx - sx * sx); b = (sy - a * sx) / n
            res_sd = math.sqrt(sum((v - a * p - b) ** 2 for p, v in keep) / max(1, n - 2))
            keep = [(p, v) for p, v in pts if abs(v - a * p - b) <= 3 * res_sd]
        k, static = a, -b / a
        firsts = []
        for sw in sweeps:
            for row in sw:
                if row[wi] > 0:
                    firsts.append(row[0]); break
        firsts.sort()
        breakaway = firsts[len(firsts) // 2] if firsts else static
        # tau: first-order mean over each 50 ms window, step at an unknown offset d into the first window
        tau_best = None
        for st in steps:
            ss = sum(r[wi] for r in st[-len(st) // 3:]) / (len(st) // 3)
            for d in [x * 0.001 for x in range(0, 101)]:
                for tau in [0.005 * 1.02 ** i for i in range(200)]:
                    sse = 0.0
                    for (t, *v) in st:
                        a0, a1 = max(0.0, t - 0.05 - d), max(0.0, t - d)  # time since the step at both ends of the window
                        if a1 <= 0:
                            pred = 0.0
                        else:  # mean of ss*(1-exp(-x/tau)) over x in [a0, a1], scaled to the 50 ms window
                            integ = (a1 - a0) - tau * (math.exp(-a0 / tau) - math.exp(-a1 / tau))
                            pred = ss * integ / 0.05
                        sse += (pred - v[wi - 1]) ** 2
                    if tau_best is None or sse < tau_best[0]:
                        tau_best = (sse, tau, d, ss, len(st))
        tau = tau_best[1] if tau_best else 0.08
        ss_step = t50(tau_best[3]) if tau_best else None
        res[side] = {"k": k, "static": static, "breakaway": breakaway, "tau": tau, "delay": tau_best[2] if tau_best else 0,
                     "rms": res_sd, "n": len(keep), "pts": pts, "ss_step": ss_step,
                     "step_rms": t50(math.sqrt(tau_best[0] / tau_best[4])) if tau_best else None}
        f = res[side]
        print(f"{side:5s}: k {k:.6f} (m/s)/PWM, static {static:.1f}, breakaway {breakaway}, steady rms {res_sd*1000:.2f} mm/s "
              f"over {len(keep)}/{len(pts)} points -> {k*(255-static):.3f} m/s at PWM 255; "
              f"tau {tau*1000:.0f} ms (step start {f['delay']*1000:.0f} ms into the first window, rms {f['step_rms']*1000:.1f} mm/s); "
              f"step steady {ss_step:.4f} m/s vs line at PWM {step_pwm}: {k*(step_pwm-static):.4f}")
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        fig, ax = plt.subplots(1, 2, figsize=(11, 4))
        for side, c in (("left", "tab:blue"), ("right", "tab:red")):
            f = res[side]
            ax[0].plot([p for p, _ in f["pts"]], [v for _, v in f["pts"]], ".", color=c, label=f"{side} FF points")
            xx = list(range(0, 256, 5))
            ax[0].plot(xx, [max(0, f["k"] * (x - f["static"])) for x in xx], "-", color=c, lw=0.8)
            ax[0].plot([p for p, _ in f["pts"]], [v - f["k"] * (p - f["static"]) for p, v in f["pts"]], "x", color=c, ms=3)
        ax[0].set_xlabel("PWM"); ax[0].set_ylabel("m/s (x = residual)"); ax[0].legend(); ax[0].set_title("steady state (CAL FF, wheels up)")
        for st in steps:
            for wi, side, c in ((1, "left", "tab:blue"), (2, "right", "tab:red")):
                f = res[side]
                ax[1].plot([r[0] for r in st], [t50(r[wi]) for r in st], "o", color=c, ms=3)
                tt = [i * 0.002 for i in range(int(st[-1][0] / 0.002))]
                ax[1].plot(tt, [0 if x < f["delay"] else f["ss_step"] * (1 - math.exp(-(x - f["delay"]) / f["tau"])) for x in tt], "-", color=c, lw=0.8)
        ax[1].set_xlabel("s"); ax[1].set_title(f"step at PWM {step_pwm} (o = 50 ms means, line = model)")
        fig.tight_layout(); pth = os.path.join(outdir, "fit_motor_terminal.png"); fig.savefig(pth, dpi=110); print("plot:", pth)
    except ImportError:
        print("(matplotlib not installed: no plot)")
    return res


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("logs", nargs="*")
    ap.add_argument("--dry-run", action="store_true", help="fit and plot, do not write robot_hardware.txt")
    ap.add_argument("--plots", default=None, help="directory for the PNG plots (default: next to the first log)")
    ap.add_argument("--set", nargs="+", help="KEY=VALUE pairs to write instead of fitting")
    ap.add_argument("--tag", default="MEASURED")
    ap.add_argument("--terminal", help="fit from CAL FF sweeps + CAL STEP 'S,' lines in a terminal output file")
    ap.add_argument("--step-pwm", type=float, default=120, help="PWM the CAL STEP ran at (the clamp when saturated)")
    ap.add_argument("--ticks-rev", type=float, default=None, help="encoder ticks/rev (default: robot_hardware.txt)")
    ap.add_argument("--battery", type=float, default=None, help="battery voltage during the calibration (motor_nominal_v)")
    ap.add_argument("--note", default="")
    a = ap.parse_args()
    if a.set:
        set_values(dict(kv.split("=", 1) for kv in a.set), a.tag, a.note or "set by fit_motor.py --set")
        return
    if a.terminal:
        hw = {}
        for ln in open(HW, encoding="utf-8"):
            t = ln.split("#")[0].split()
            if len(t) >= 2: hw[t[0]] = t[1]
        tpr = a.ticks_rev or float(hw["enc_ticks_per_rev"])
        mpt = math.pi * float(hw["wheel_diameter_mm"]) / 1000 / tpr
        r = fit_terminal(a.terminal, mpt, a.step_pwm, a.plots or os.path.dirname(os.path.abspath(a.terminal)))
        if a.dry_run:
            return
        note = f"fit_motor.py --terminal {os.path.basename(a.terminal)} {datetime.date.today().isoformat()}"
        vals = {}
        for side in ("left", "right"):
            vals[f"motor_k_{side}"] = f"{r[side]['k']:.6f}"
            vals[f"motor_static_{side}"] = f"{r[side]['static']:.1f}"
            vals[f"motor_breakaway_{side}"] = f"{r[side]['breakaway']:.0f}"
            vals[f"motor_tau_{side}_s"] = f"{r[side]['tau']:.4f}"
        if a.battery:
            vals["motor_nominal_v"] = f"{a.battery:.2f}"
        set_values(vals, "MEASURED", note)
        return
    if not a.logs:
        ap.error("give telemetry logs (or --set / --terminal)")
    logs = [load(p) for p in a.logs]
    bats = [b for L in logs for b, u in zip(L["bat"], L["left"][0]) if b > 1.0 and u != 0]
    vnom = sum(bats) / len(bats) if bats else 7.4
    print(f"{len(logs)} logs; mean battery during PWM rows: {vnom:.2f} V (becomes motor_nominal_v)"
          + ("" if bats else " - no battery reading, assuming 7.4 V"))
    fits = {}
    for side in ("left", "right"):
        f = fit_wheel(logs, side, vnom)
        fits[side] = f
        print(f"{side:5s}: k {f['k']:.5f} (m/s)/PWM  static {f['static']:.1f}  tau {f['tau'] * 1000:.1f} ms  "
              f"rms residual {f['rms']:.4f} m/s over {f['n']} rows  -> {f['k'] * (255 - f['static']):.3f} m/s at PWM 255")
    plot(fits, vnom, a.plots or os.path.dirname(os.path.abspath(a.logs[0])))
    if a.dry_run:
        return
    date = datetime.date.today().isoformat()
    note = f"fit_motor.py {date}, rms {fits['left']['rms']:.3f}/{fits['right']['rms']:.3f} m/s"
    set_values({
        "motor_k_left": f"{fits['left']['k']:.5f}", "motor_k_right": f"{fits['right']['k']:.5f}",
        "motor_static_left": f"{fits['left']['static']:.1f}", "motor_static_right": f"{fits['right']['static']:.1f}",
        "motor_tau_left_s": f"{fits['left']['tau']:.4f}", "motor_tau_right_s": f"{fits['right']['tau']:.4f}",
        "motor_nominal_v": f"{vnom:.2f}",
    }, "MEASURED", note)
    print("Next: sh tools/wheelsim/run.sh tune   (wheel PID gains + pwm_limit check for this motor)")


if __name__ == "__main__":
    main()
