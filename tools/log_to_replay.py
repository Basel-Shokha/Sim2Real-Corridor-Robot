#!/usr/bin/env python3
"""log_to_replay.py - turn a real-robot telemetry log (robot_link.py --log) into the same interactive HTML
replay that `make replay` / `viz rep` produces for a simulated run (tasks.txt D4).

  python tools/log_to_replay.py run1.csv                 # -> run1.html next to it
  python tools/log_to_replay.py run1.csv -o videos/real_run1.html --all
  python tools/log_to_replay.py run1.csv --resim-track w20_err_A [--resim-spawn x,y,deg] [--resim auto] [--ramp]
      EXPERIMENTAL "what if faster": re-simulate the run in the SIMULATOR on that track file from the logged start pose
      (default: the track's spawn), with simulator noise, at x1.0, x1.25, ... of the run's top speed (up to 0.156 m/s),
      and optionally a speed ramp. APPROXIMATE: the real walls and noise are not known; the replay says so.

The robot has no ground truth, so the pose is its own wheel odometry (logged as odo_x/y/th, the same
integration LineFit uses), the walls are not drawn (the ToF dots build the map the robot saw), and the
ground-truth graphs (ground speed, heading error, off-centre, clearance) are hidden. LineFit runs show
LineFit's fitted wall lines (they live in the same odometry frame).
"""
import argparse
import csv
import json
import math
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import gen_hardware  # noqa: E402  (sensor poses and outline from robot_hardware.txt)

STATE = {"0": 0, "1": 1, "2": 2, "3": 3}


def player_html():
    src = open(os.path.join(ROOT, "NN", "replay_player.inc"), encoding="utf-8").read()
    m = re.search(r'R"RPLY\((.*)\)RPLY"', src, re.S)
    if not m:
        raise SystemExit("could not find the player HTML in NN/replay_player.inc")
    return m.group(1)


def num(x):
    if x is None or (isinstance(x, float) and (math.isnan(x) or math.isinf(x))):
        return None
    return round(float(x), 5)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("-o", "--out")
    ap.add_argument("--all", action="store_true", help="include ticks where no run was active")
    ap.add_argument("--resim-track", help="re-simulate on this track (experimental, approximate)")
    ap.add_argument("--resim-spawn", help="start pose x,y,deg in the track's frame (default: the track's spawn)")
    ap.add_argument("--resim", default="auto", help="speed multipliers, e.g. 1,1.25,1.5 (default auto)")
    ap.add_argument("--ramp", action="store_true", help="also a ramp from the run's speed to 0.156 m/s")
    ap.add_argument("--resim-top", type=float, help="the run's forward top speed (default: 95th percentile of the logged forward command)")
    a = ap.parse_args()

    hw, _ = gen_hardware.load_hw()
    poses = gen_hardware.derive_tof_poses(hw)  # mm, deg, sim order right/front/left
    mm = lambda k: gen_hardware.num(hw, k) / 1000.0
    max_range = mm("tof_max_range_mm")

    with open(a.log, newline="") as f:
        rows = [r for r in csv.DictReader(f)]
    runlog = "in_r_m" in rows[0] and "filt_r_mm" not in rows[0]  # firmware run log (run_log.h, docs/real_runs/)
    if runlog:  # same signals, other names: readings in m, mode as a number, every row belongs to the run
        NUM = {"1": "NN", "2": "PID", "3": "LF", "6": "MAP"}
        for r in rows:
            r["mode"] = NUM.get(r["mode"], r["mode"])
            r["run"] = "1"
            for k, m in (("filt_r_mm", "in_r_m"), ("filt_f_mm", "in_f_m"), ("filt_l_mm", "in_l_m")):
                r[k] = str(float(r[m]) * 1000.0)
    if not a.all:
        rows = [r for r in rows if r.get("run") == "1"]
    if not rows:
        raise SystemExit("no telemetry rows (was a run active? try --all)")
    mode = rows[0]["mode"]
    t0 = float(rows[0]["t_ms"])
    ticks = []
    for r in rows:
        x, y, th = float(r["odo_x"]), float(r["odo_y"]), float(r["odo_th"])
        d = [float(r[k]) / 1000.0 for k in ("filt_r_mm", "filt_f_mm", "filt_l_mm")]
        row = [num((float(r["t_ms"]) - t0) / 1000.0), num(x), num(y), num(th), num(float(r["cmd_l"])), num(float(r["cmd_r"])),
               STATE.get(r["state"], 0)] + [num(v) for v in d]
        for i, (sx_mm, sy_mm, ang) in enumerate(poses):
            sx = x + math.cos(th) * sx_mm / 1000 - math.sin(th) * sy_mm / 1000
            sy = y + math.sin(th) * sx_mm / 1000 + math.cos(th) * sy_mm / 1000
            a_w = th + math.radians(ang)
            hit = d[i] < max_range - 0.01
            row += [num(sx + math.cos(a_w) * d[i]) if hit else None, num(sy + math.sin(a_w) * d[i]) if hit else None]
        el, er = float(r["vel_l"]), float(r["vel_r"])
        row += [num(el), num(er), num(el), num(er), 0, 0, 0]  # no ground truth on the real robot
        if mode == "LF" and "c15" in r:
            c = [float(r[f"c{i}"]) for i in range(16)]
            for k in range(2):
                ok, cx, cy, dx, dy, spread = c[4 + 6 * k: 10 + 6 * k]
                if ok < 0.5:
                    row += [None] * 4
                    continue
                h = 0.6 * spread + 0.3
                row += [num(cx - dx * h), num(cy - dy * h), num(cx + dx * h), num(cy + dy * h)]
        ticks.append(row)

    dt = (float(rows[-1]["t_ms"]) - t0) / 1000.0 / max(1, len(rows) - 1)
    name = os.path.splitext(os.path.basename(a.log))[0]
    data = {
        "meta": {"track": name + " (real robot)", "model": "on-board", "controller": {"NN": "NN", "PID": "PID", "LF": "LineFit"}.get(mode, mode),
                 "seed": 0, "outcome": "REAL RUN", "steps": len(ticks), "dt": round(dt, 4), "recorded": name,
                 "has_lines": mode == "LF" and "c15" in rows[0], "real": True},
        "robot": {"chassis_length": mm("body_front_mm") + mm("body_rear_mm"), "chassis_width": mm("body_width_mm"),
                  "chassis_front": mm("body_front_mm"), "chassis_rear": mm("body_rear_mm"),
                  "caster_x": mm("caster_x_mm"), "caster_d": mm("caster_diameter_mm"),
                  "sensor_pos": [[p[0] / 1000, p[1] / 1000] for p in poses],
                  "track_width": mm("wheel_track_mm"), "wheel_length": mm("wheel_diameter_mm"), "wheel_width": mm("wheel_width_mm"),
                  "wheel_offset": -mm("wheel_x_mm"), "max_range": max_range, "max_speed": gen_hardware.num(hw, "max_speed_mps"),
                  "sensor_angles": [p[2] for p in poses]},
        "walls": [], "finish": None, "ticks": ticks,
    }
    if a.resim_track:
        resimulate(a, mode, rows, data)
    html = player_html().replace("/*__REPLAY_DATA__*/null", json.dumps(data, separators=(",", ":")))
    html = html.replace("__TITLE__", f"{name} - {data['meta']['controller']} - real robot")
    out = a.out or os.path.splitext(a.log)[0] + ".html"
    with open(out, "w", encoding="utf-8") as f:
        f.write(html)
    print(f"wrote {out} ({len(ticks)} ticks, mode {mode})")


FOLDER = {"NN": "NN", "PID": "PID", "LF": "LineFit", "MAP": "NNMap", "NNMAP": "NNMap"}


def resimulate(a, mode, rows, data):
    """Runs <folder>/record --resim-json from the logged start pose and puts the runs into the replay, in the log's
    odometry frame (its origin is the start pose). Distance sync uses the path length driven (no track guide here)."""
    import subprocess
    import tempfile
    folder = FOLDER.get(mode.upper())
    if not folder:
        raise SystemExit(f"--resim-track: no simulator for mode {mode}")
    d = os.path.join(ROOT, folder)
    exe = os.path.join(tempfile.gettempdir(), f"record_{folder}" + (".exe" if os.name == "nt" else ""))
    subprocess.run(["g++", "-std=c++17", "-O2", "-I.", "-I" + os.path.join(ROOT, "firmware", "shared_with_simulator"), "record.cpp", "-o", exe],
                   cwd=d, check=True)
    fwd = sorted(0.5 * (float(r["cmd_l"]) + float(r["cmd_r"])) for r in rows)
    top = a.resim_top or max(0.02, fwd[int(0.95 * (len(fwd) - 1))])
    js = os.path.join(tempfile.gettempdir(), "resim_real.json")
    cmd = [exe, "--track", a.resim_track, "--top-speed", f"{top:.4f}", "--resim", a.resim, "--resim-json", js]
    if a.ramp:
        cmd.append("--ramp")
    if a.resim_spawn:
        cmd += ["--spawn", a.resim_spawn]
    subprocess.run(cmd, cwd=d, check=True)
    res = json.load(open(js))
    # start pose in the track frame = the first re-sim tick; the log's odometry starts at (0, 0, 0) there
    T = data["ticks"]

    def plen(xy):
        out, s = [], 0.0
        for i, (x, y) in enumerate(xy):
            if i:
                s += math.hypot(x - xy[i - 1][0], y - xy[i - 1][1])
            out.append(round(s, 5))
        return out
    orig_xy = [(t[1], t[2]) for t in T]
    data["orig_s"] = plen(orig_xy)
    for R in res["resims"]:
        x0, y0, th0 = R["ticks"][0][1], R["ticks"][0][2], R["ticks"][0][3]
        c, sn = math.cos(-th0), math.sin(-th0)
        for q in R["ticks"]:
            dx, dy = q[1] - x0, q[2] - y0
            q[1], q[2], q[3] = round(c * dx - sn * dy, 5), round(sn * dx + c * dy, 5), round(q[3] - th0, 5)
        S = plen([(q[1], q[2]) for q in R["ticks"]])
        for q, sv in zip(R["ticks"], S):
            q[4] = sv
        R["split"] = None
        k = 0
        for q in R["ticks"]:  # first point > 2 cm from the real path at the same path length
            while k + 1 < len(T) and data["orig_s"][k] < q[4]:
                k += 1
            if data["orig_s"][k] < q[4] - 0.01:
                break
            if math.hypot(q[1] - orig_xy[k][0], q[2] - orig_xy[k][1]) > 0.02:
                R["split"] = {"t": q[0], "s": q[4], "x": q[1], "y": q[2]}
                break
    data["resims"] = res["resims"]
    data["orig_top"] = top
    data["resim_note"] = (f"APPROXIMATE: the real run re-simulated on {a.resim_track} from its start pose with SIMULATOR noise "
                          f"(real walls and noise unknown); drawn in the robot's odometry frame.")
    print(f"re-simulated {len(res['resims'])} runs on {a.resim_track} (run top speed {top:.3f} m/s)")


if __name__ == "__main__":
    main()
