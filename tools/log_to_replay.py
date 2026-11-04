#!/usr/bin/env python3
"""log_to_replay.py - turn a real-robot telemetry log (robot_link.py --log) into the same interactive HTML
replay that `make replay` / `viz rep` produces for a simulated run (tasks.txt D4).

  python tools/log_to_replay.py run1.csv                 # -> run1.html next to it
  python tools/log_to_replay.py run1.csv -o videos/real_run1.html --all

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
    a = ap.parse_args()

    hw, _ = gen_hardware.load_hw()
    poses = gen_hardware.derive_tof_poses(hw)  # mm, deg, sim order right/front/left
    mm = lambda k: gen_hardware.num(hw, k) / 1000.0
    max_range = mm("tof_max_range_mm")

    with open(a.log, newline="") as f:
        rows = [r for r in csv.DictReader(f)]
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
        if mode == "LF":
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
                 "has_lines": mode == "LF", "real": True},
        "robot": {"chassis_length": mm("body_front_mm") + mm("body_rear_mm"), "chassis_width": mm("body_width_mm"),
                  "chassis_front": mm("body_front_mm"), "chassis_rear": mm("body_rear_mm"),
                  "caster_x": mm("caster_x_mm"), "caster_d": mm("caster_diameter_mm"),
                  "sensor_pos": [[p[0] / 1000, p[1] / 1000] for p in poses],
                  "track_width": mm("wheel_track_mm"), "wheel_length": mm("wheel_diameter_mm"), "wheel_width": mm("wheel_width_mm"),
                  "wheel_offset": -mm("wheel_x_mm"), "max_range": max_range, "max_speed": gen_hardware.num(hw, "max_speed_mps"),
                  "sensor_angles": [p[2] for p in poses]},
        "walls": [], "finish": None, "ticks": ticks,
    }
    html = player_html().replace("/*__REPLAY_DATA__*/null", json.dumps(data, separators=(",", ":")))
    html = html.replace("__TITLE__", f"{name} - {data['meta']['controller']} - real robot")
    out = a.out or os.path.splitext(a.log)[0] + ".html"
    with open(out, "w", encoding="utf-8") as f:
        f.write(html)
    print(f"wrote {out} ({len(ticks)} ticks, mode {mode})")


if __name__ == "__main__":
    main()
