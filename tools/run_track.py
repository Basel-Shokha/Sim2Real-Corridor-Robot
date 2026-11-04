#!/usr/bin/env python3
"""run_track.py - one command for a real track run: pick a controller, drive, log, make the replay.

  python tools/run_track.py PID                 # drive with PID for 20 s at half speed
  python tools/run_track.py LF --speed 1.0 --time 30
  python tools/run_track.py NN --port COM3      # over USB instead of WiFi

What it does:
  1. connects to the robot (WiFi 192.168.4.1 by default),
  2. sends LOAD FINAL, SET speed_scale, MODE <controller>, START,
  3. logs telemetry to runs/<controller>_<time>.csv,
  4. sends STOP after --time seconds (or press Ctrl+C to stop early),
  5. converts the log to an HTML replay next to it (same viewer as the simulator).
"""
import argparse
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
MODES = {"PID": "PID", "LF": "LF", "LINEFIT": "LF", "NN": "NN"}


def main():
    ap = argparse.ArgumentParser(description="Drive one real track run and make its replay.")
    ap.add_argument("controller", help="PID, LF (LineFit) or NN")
    ap.add_argument("--speed", type=float, default=0.5, help="speed_scale, 0..1 (default 0.5)")
    ap.add_argument("--time", type=float, default=20.0, help="seconds before STOP (default 20)")
    ap.add_argument("--host", default="192.168.4.1", help="robot IP (WiFi)")
    ap.add_argument("--port", help="serial port, e.g. COM3 (instead of WiFi)")
    a = ap.parse_args()

    mode = MODES.get(a.controller.upper())
    if mode is None:
        sys.exit("controller must be PID, LF or NN")

    os.makedirs("runs", exist_ok=True)
    log = os.path.join("runs", f"{mode}_{time.strftime('%Y%m%d_%H%M%S')}.csv")

    link = [sys.executable, os.path.join(HERE, "robot_link.py")]
    link += ["--port", a.port] if a.port else ["--host", a.host]
    link += ["--log", log,
             "--cmd", "LOAD FINAL",
             "--cmd", f"SET speed_scale {a.speed}",
             "--cmd", f"MODE {mode}",
             "--cmd", "START",
             "--duration", str(a.time)]

    print(f"Driving {mode} at speed_scale {a.speed} for {a.time:.0f} s  (Ctrl+C = stop early)")
    try:
        subprocess.run(link, check=False)
    except KeyboardInterrupt:
        print("\nstopped by you")  # robot_link sends STOP on exit

    if os.path.exists(log) and os.path.getsize(log) > 0:
        subprocess.run([sys.executable, os.path.join(HERE, "log_to_replay.py"), log], check=False)
        print(f"log:    {log}")
        print(f"replay: {os.path.splitext(log)[0]}.html  (open it in a browser)")
    else:
        print("no telemetry was logged, so no replay")


if __name__ == "__main__":
    main()
