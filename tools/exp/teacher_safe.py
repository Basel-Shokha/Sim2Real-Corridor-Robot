#!/usr/bin/env python3
"""teacher_safe.py - make the planning teacher crash-free (16 Nov, user: "I wanted a teacher that never bumps").

    python3 tools/exp/teacher_safe.py [TRIALS]

Runs the planning teacher alone (no network) at the robot's clocks on ALL tracks: the usual ones, the sharp turns of
nnmap_sharp.py full (both directions) and the BONUS big tracks, for a grid of safety settings: margin it must keep
from the walls (--t-need), how much clearance is worth (--t-cworth / --t-ccap), look-ahead (--t-horizon).
Prints crash % and mean finish time per setting -> docs/results/teacher_safe/teacher_safe.md.
"""
import os, re, shutil, subprocess, sys, time
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "exp")); sys.path.insert(0, os.path.join(ROOT, "tools", "tune")); sys.path.insert(0, os.path.join(ROOT, "BONUS"))
import nnmap_sharp as S  # noqa: E402
import tune  # noqa: E402

GRID = [("old planning teacher (c3)", []),
        ("fixed: wheel cap 0.11 + robot smoothing", ["--t-halfw", "0.07", "--t-cap", "0.11", "--t-filter", "1"])]


def main():
    trials = sys.argv[1] if len(sys.argv) > 1 else "5"
    out = os.path.join(ROOT, "docs", "results", "teacher_safe"); os.makedirs(out, exist_ok=True)
    st, sh = S.make_tracks(True)
    ut, uh = tune.track_sets("NNMap")
    big = sorted(f[:-6] for f in os.listdir(os.path.join(ROOT, "BONUS", "tracks")) if f.endswith(".track"))
    for f in os.listdir(os.path.join(ROOT, "BONUS", "tracks")):
        shutil.copy(os.path.join(ROOT, "BONUS", "tracks", f), os.path.join(ROOT, "tracks", f))
    sets = {"usual": ut + uh, "sharp": st + sh, "big": big}
    exe = tune.build_train("NNMap")
    L = ["# Planning teacher: safety settings", "", f"Teacher alone, 68 ms tick, measured noise, glitch hold 2 s, {trials} runs per track.", "",
         "| setting | usual crash % | sharp crash % | big crash % | usual finish s | big finish s |", "|---|---|---|---|---|---|"]
    for name, extra in GRID:
        row = {}
        for k, ts in sets.items():
            d = tune.workdir("NNMap", "ts_" + k, S.cfg("2.0"))
            p = subprocess.run([exe, "--phase", "teacher", "--trials", trials, "--tracks", ",".join(ts), "--t-ref", "0.11", "--t-look", "0.04",
                                "--t-plan", "1", "--t-centre", "3.0"] + extra, cwd=d, capture_output=True, text=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
            open(os.path.join(out, "teacher_safe.log"), "a").write(f"\n== {name} / {k}\n" + p.stdout)
            m = re.search(r"TOTAL crash (\d+)/(\d+) = ([\d.]+) %, finished (\d+), mean finish ([\d.]+) s", p.stdout)
            row[k] = (m.group(3), m.group(5)) if m else ("?", "?")
        L.append(f"| {name} | {row['usual'][0]} | {row['sharp'][0]} | {row['big'][0]} | {row['usual'][1]} | {row['big'][1]} |")
        print(L[-1], flush=True)
        open(os.path.join(out, "teacher_safe.md"), "w").write("\n".join(L) + "\n")


if __name__ == "__main__":
    main()
