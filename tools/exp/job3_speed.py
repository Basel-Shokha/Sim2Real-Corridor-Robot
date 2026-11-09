#!/usr/bin/env python3
"""job3_speed.py - JOB 3: crash %, wobble, speed and steering saturation vs a fixed forward top speed.

    python tools/exp/job3_speed.py [--trials 10] [--ctrl PID,LineFit,NN,NNMap]   # docs/results/speed_sweep/

Speed definitions (all controllers): forward speed = (v_left + v_right) / 2, turn = (v_right - v_left) / 2.
Top speed V (sim key exp_top_speed_mps): PID / LineFit cruise at V (turn law unchanged); NN-map v output = V * sigmoid;
old NN: both wheel outputs scaled by V / 0.156. The wheels stay clamped to the real wheel ceiling 0.156 m/s.
Virtual wheel max (second pass): exp_wheel_max_mps 0.31 and the motors' gain doubled (battery_v 16.1 V), so a wheel
can go faster than the forward top speed + turn; what changes is only the headroom for turning.
Saturation: steering = share of navigating ticks where > 2 mm/s of the requested turn was lost to a wheel clamp
(NN: a wheel output pinned at |tanh| > 0.98); PWM = share where a wheel PID output sat at the PWM limit (255).
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402

OUT = os.path.join(C.RESULTS, "speed_sweep")
SPEEDS = [0.05, 0.07, 0.09, 0.11, 0.13, 0.156]
CAUSES = ["spawn", "emergency", "curve", "width_step", "slant", "shift_bump", "gap_edge", "straight_wall"]
LABEL = {"PID": "PID", "LineFit": "LineFit", "LineFitHough": "LineFit-Hough", "NN": "NN (old, 2 wheel outputs)", "NNMap": "NN-map"}


WHEEL_KD = float([ln.split()[1] for ln in open(os.path.join(C.ROOT, "PID", "sim_config.txt")) if ln.startswith("wheel_kd ")][0])
PASSES = {"real": "0.156 real", "virtual": "0.31 virtual", "fast": "0.31 virtual, no delay"}


def run(ctrl, v, pas, trials):
    ov = {"error_params.txt": {"exp_top_speed_mps": v}}
    if pas in ("virtual", "fast"):
        # Motors twice as strong (battery 2 x 8.05 V): the wheel can reach ~0.31 m/s. The wheel PID's PWM-per-speed gains
        # are halved so the inner loop behaves the same in speed terms (the static-friction PWM offset stays).
        ov["error_params.txt"].update({"exp_wheel_max_mps": 0.31, "battery_v": 16.1})
        ov["sim_config.txt"] = {"wheel_ff_gain": 2.785 / 2, "wheel_kp": 1, "wheel_ki": 0.0005, "wheel_kd": WHEEL_KD / 2}
    if pas == "fast":  # reaction delay removed: no ToF reading age, no output smoothing (rate limits)
        ov["error_params.txt"].update({"tof_latency_s": 0, "tof_latency_jitter_s": 0, "steer_smooth": 0})
    return C.evaluate(ctrl, f"spd_{ctrl}_{v}_{pas}", overrides=ov, trials=trials)


HDR = None


def load_csv(name):
    import csv
    path = os.path.join(OUT, name)
    return list(csv.reader(open(path)))[1:] if os.path.exists(path) else []


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--trials", type=int, default=10)
    ap.add_argument("--ctrl", default="PID,LineFit,NN,NNMap")
    ap.add_argument("--speeds", default=",".join(str(v) for v in SPEEDS))
    ap.add_argument("--passes", default="real,virtual", help="real (wheel ceiling 0.156) and/or virtual (0.31)")
    ap.add_argument("--plot-only", action="store_true")
    a = ap.parse_args()
    if not a.plot_only:
        ctrls = a.ctrl.split(",")
        speeds = [float(v) for v in a.speeds.split(",")]
        rows, crow = load_csv("speed_sweep.csv"), load_csv("speed_causes.csv")
        for pas in a.passes.split(","):
            virtual = pas != "real"
            for ctrl in ctrls:
                for v in speeds:
                    r = run(ctrl, v, pas, a.trials)
                    x = r[1.0]
                    wm = PASSES[pas]
                    rows = [q for q in rows if not (q[0] == ctrl and q[1] == wm and abs(float(q[2]) - v) < 1e-9)]
                    rows.append([ctrl, wm, v] + C.result_row("", r)[1:] +
                                [round(x["he_std"], 3), round(x["lat_std"], 3), round(x["speed"], 4), round(x["sat_cmd"], 2), round(x["sat_pwm"], 2)])
                    crow = [q for q in crow if not (q[0] == ctrl and q[1] == pas and abs(float(q[2]) - v) < 1e-9)]
                    for m in C.MULTS:
                        crow.append([ctrl, pas, v, f"{m:g}x"] +
                                    [sum(n for (tr, mm, c), n in r["causes"].items() if mm == m and c == k) for k in CAUSES])
                    print(f"{ctrl:8} V {v:.3f} {pas}: " + C.summary_line("", r)[2:] +
                          f" | wobble he {x['he_std']:.2f} deg lat {x['lat_std']:.1f} mm | v {x['speed']:.3f} | sat steer {x['sat_cmd']:.1f} % pwm {x['sat_pwm']:.1f} %",
                          flush=True)
                    rows.sort(key=lambda q: (q[0], q[1], float(q[2])))
                    crow.sort(key=lambda q: (q[0], q[1], float(q[2]), q[3]))
                    C.write_csv(os.path.join(OUT, "speed_sweep.csv"), ["controller", "wheel_max", "top_speed"] + C.result_header()[1:] +
                                ["heading_err_std_deg_1x", "lateral_std_mm_1x", "mean_speed_mps_1x", "steer_sat_pct_1x", "pwm_sat_pct_1x"], rows)
                    C.write_csv(os.path.join(OUT, "speed_causes.csv"), ["controller", "wheel_max", "top_speed", "noise"] + CAUSES, crow)
    plot()


def plot():
    import csv
    rows = list(csv.DictReader(open(os.path.join(OUT, "speed_sweep.csv"))))
    ctrls = [c for c in ("PID", "LineFit", "LineFitHough", "NN", "NNMap") if any(r["controller"] == c for r in rows)]
    p = C.plt()
    fig, ax = p.subplots(2, 3, figsize=(15, 8.5))
    col = {c: f"C{i}" for i, c in enumerate(ctrls)}
    for c in ctrls:
        for wm, ls in (("0.156 real", "-"), ("0.31 virtual", ":"), ("0.31 virtual, no delay", "--")):
            R = sorted([r for r in rows if r["controller"] == c and r["wheel_max"] == wm], key=lambda r: float(r["top_speed"]))
            if not R:
                continue
            X = [float(r["top_speed"]) for r in R]
            g = lambda k: [float(r[k]) for r in R]  # noqa: E731
            lab = LABEL[c] + {"0.156 real": "", "0.31 virtual": " (virtual 0.31 wheel max)", "0.31 virtual, no delay": " (virtual max, no reaction delay)"}[wm]
            ax[0, 0].plot(X, g("crash_1x"), ls, marker="o", color=col[c], label=lab, ms=4)
            if wm.endswith("real"):
                ax[0, 1].plot(X, g("crash_0x"), "--", marker="s", color=col[c], ms=3, label=LABEL[c] + " 0x")
                ax[0, 1].plot(X, g("crash_2x"), "-", marker="^", color=col[c], ms=3, label=LABEL[c] + " 2x")
            ax[0, 2].plot(X, g("heading_err_std_deg_1x"), ls, marker="o", color=col[c], ms=4)
            ax[1, 0].plot(X, g("lateral_std_mm_1x"), ls, marker="o", color=col[c], ms=4)
            ax[1, 1].plot(X, g("mean_speed_mps_1x"), ls, marker="o", color=col[c], ms=4)
            ax[1, 2].plot(X, g("steer_sat_pct_1x"), ls, marker="o", color=col[c], ms=4)
            if wm.endswith("real"):
                ax[1, 2].plot(X, g("pwm_sat_pct_1x"), "-.", marker="x", color=col[c], ms=4)
    ax[1, 1].plot([0.05, 0.21], [0.05, 0.21], color="grey", lw=0.8, label="= top speed")
    T = [("crash % at 1x (dotted: virtual wheel max 0.31; dashed: + no ToF latency / smoothing)", "crash %"), ("crash % at 0x (dashed) and 2x (solid), real wheels", "crash %"),
         ("wobble: std of heading error, finished runs, 1x", "deg"), ("wobble: std of lateral offset, finished runs, 1x", "mm"),
         ("mean ground speed while driving, 1x", "m/s"), ("steering saturation % (solid/dotted), PWM at limit % (dash-dot), 1x", "% of ticks")]
    for (t, yl), a in zip(T, ax.flat):
        a.set_title(t, fontsize=8); a.set_xlabel("forward top speed (m/s)"); a.set_ylabel(yl); a.grid(alpha=0.3)
        a.axvline(0.156, color="k", lw=0.6, alpha=0.5)
    ax[0, 0].legend(fontsize=6); ax[0, 1].legend(fontsize=6, ncol=2); ax[1, 1].legend(fontsize=7)
    fig.suptitle("Speed sweep: 72 real-width tracks (18-20 cm), 3 seeds x 10 runs per track per point; vertical line = real max 0.156 m/s", fontsize=10)
    fig.tight_layout(); fig.savefig(os.path.join(OUT, "speed_sweep.png"), dpi=110)
    print("plot: speed_sweep.png")


if __name__ == "__main__":
    main()
