#!/usr/bin/env python3
"""at118.py - rerun any experiment script at the 36 ms tick AND the robot values of 2026-11-28 (track 118 mm, 8340.4
ticks/rev, wheel FF 2.7 / 15, v_min 0.0115; tools/exp/startrule.py SETUP), as at36.py does for the 36 ms tick alone.

    python tools/exp/at118.py tools/exp/job1_linefit.py window
    python tools/exp/at118.py tools/exp/nnmap_variants.py both base

Every work folder made through tune.workdir gets SETUP merged in (the script's own overrides win), model files get the
robot's track_width line (startrule.fix_track), and common.RESULTS points to docs/results/at118/.
"""
import os
import runpy
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common as C  # noqa: E402
import tune  # noqa: E402
from nnmap_36ms import merge  # noqa: E402
import startrule as SR  # noqa: E402

C.RESULTS = os.path.join(C.ROOT, "docs", "results", "at118")
os.makedirs(C.RESULTS, exist_ok=True)
_wd = tune.workdir


def workdir(folder, name, overrides=None, model_text=None):
    d = _wd(folder, name + "_t118", merge(SR.SETUP, overrides or {}), model_text)
    m = os.path.join(d, tune.MODEL[folder])
    if os.path.exists(m):
        t = SR.fix_track(open(m).read())
        open(m, "w").write(t)
    return d


tune.workdir = workdir

if __name__ == "__main__":
    script = sys.argv[1]
    sys.argv = sys.argv[1:]
    sys.path.insert(0, os.path.dirname(os.path.abspath(script)))
    runpy.run_path(script, run_name="__main__")
