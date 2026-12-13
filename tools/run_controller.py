#!/usr/bin/env python3
"""Run one of the 7 final controllers in the simulator.

  python tools/run_controller.py list
  python tools/run_controller.py watch NN-map long_track
  python tools/run_controller.py score PID long_track,smooth_loop --runs 20 --noise 1

watch: one run, saved as an HTML replay in replays/ (open it in any browser).
score: N runs per track, prints crashes and finishes.
Tracks are the names of the files in tracks/ (without .track). Noise: 0 = none, 1 = the measured noise, 2 = double.
Same models, robot values and 36 ms tick as the report.
"""
import argparse
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "exp"))
import common as C  # noqa: E402,F401
import tune  # noqa: E402
import startrule as SR  # noqa: E402
import failure_analysis as FA  # noqa: E402

SR.install_into_classic()

CONTROLLERS = {
    "PID": "PID @new",
    "LineFit": "LineFit @new",
    "LineFit-Hough": "LineFit-Hough @new",
    "LineFit-RANSAC": "LineFit-RANSAC @new",
    "NN-LineFit": "NN-LineFit @new",
    "NN-5-8-2": "NN 5-8-2 @baseline",
    "NN-map": "NN-map @baseline",
}


def setup(name):
    folder, defs_list, model, overrides, _ = SR.MODELS[CONTROLLERS[name]]
    defs = {d[2:].split("=")[0]: d.split("=")[1] for d in defs_list}
    FA.CTRL = {name: (folder, model, defs)}
    FA.OVR = {name: overrides}
    return folder


def check_tracks(tracks):
    for t in tracks:
        if not os.path.exists(os.path.join(ROOT, "tracks", t + ".track")):
            sys.exit(f"no such track: {t} (see the tracks/ folder)")


def watch(name, track, seed):
    check_tracks([track])
    folder = setup(name)
    exe = FA.record_exe(name)
    out_dir = os.path.join(ROOT, "replays")
    os.makedirs(out_dir, exist_ok=True)
    html = os.path.join(out_dir, f"{name}_{track}_seed{seed}.html")
    subprocess.run([exe, "--track", track, "--seed", str(seed), "--perturb",
                    "--model", os.path.basename(tune.MODEL[folder]), "--out", html],
                   cwd=FA.workdir(name, None, "_watch"), check=True, capture_output=True)
    d = FA.replay_data(html)
    print(f"{name} on {track}: {d['meta']['outcome'].lower()} after {d['ticks'][-1][0]:.1f} s")
    print("replay:", html)


def score(name, tracks, runs, noise):
    check_tracks(tracks)
    folder = setup(name)
    exe = FA.evalrun_exe(name)
    p = subprocess.run([exe, "--tracks", ",".join(tracks), "--trials", str(runs), "--mults", str(noise),
                        "--model", tune.MODEL[folder], "--nocap", "--seed0", "0"],
                       cwd=FA.workdir(name, None, "_score"), capture_output=True, text=True)
    if p.returncode:
        sys.exit(p.stderr[-2000:])
    print(f"{name}, noise {noise}x, {runs} runs per track")
    print(f"{'track':24} {'crashes':>8} {'finishes':>9}")
    for line in p.stdout.splitlines():
        f = line.split(",")
        if f[0] == "R":
            print(f"{f[1]:24} {f[4]:>8} {f[5]:>9}")


def main():
    ap = argparse.ArgumentParser(description="Run a final controller in the simulator.")
    ap.add_argument("what", choices=["list", "watch", "score"])
    ap.add_argument("controller", nargs="?")
    ap.add_argument("tracks", nargs="?", help="track name, or a comma-separated list for score")
    ap.add_argument("--seed", type=int, default=1, help="watch: which start position and noise")
    ap.add_argument("--runs", type=int, default=20, help="score: runs per track")
    ap.add_argument("--noise", default="1", help="score: 0, 1 or 2")
    a = ap.parse_args()
    if a.what == "list":
        print("controllers:", ", ".join(CONTROLLERS))
        names = sorted(f[:-6] for f in os.listdir(os.path.join(ROOT, "tracks")) if f.endswith(".track"))
        print(f"tracks ({len(names)}):", ", ".join(names))
        return
    if a.controller not in CONTROLLERS or not a.tracks:
        ap.error("give a controller (" + ", ".join(CONTROLLERS) + ") and a track")
    if a.what == "watch":
        watch(a.controller, a.tracks, a.seed)
    else:
        score(a.controller, [t for t in re.split(r"[,\s]+", a.tracks) if t], a.runs, a.noise)


if __name__ == "__main__":
    main()
