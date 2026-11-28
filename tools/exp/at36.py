#!/usr/bin/env python3
"""at36.py - rerun any experiment script at the robot's real timing (36 ms tick, tools/exp/nnmap_36ms.py T36).

    python tools/exp/at36.py tools/exp/nnmap_variants.py both base     # = the original command, at 36 ms
    python tools/exp/at36.py tools/exp/job10.py nn base b1 tof prevtof

Every work folder made through tune.workdir gets the T36 overrides merged in (ToF period and control tick 36 ms,
reading age 13-41 ms, smoothing 0.0159 per tick), and common.RESULTS points to docs/results/at36/, so each script
writes its usual files there instead of over the 25 ms results. The recipe, tracks, seeds and budgets are the script's own.
"""
import os
import runpy
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common as C  # noqa: E402
import tune  # noqa: E402
from nnmap_36ms import T36, merge  # noqa: E402

C.RESULTS = os.path.join(C.ROOT, "docs", "results", "at36")
os.makedirs(C.RESULTS, exist_ok=True)
_wd = tune.workdir


def workdir(folder, name, overrides=None, model_text=None):
    return _wd(folder, name + "_t36", merge(T36, overrides or {}), model_text)


tune.workdir = workdir

if __name__ == "__main__":
    script = sys.argv[1]
    sys.argv = sys.argv[1:]
    sys.path.insert(0, os.path.dirname(os.path.abspath(script)))
    runpy.run_path(script, run_name="__main__")
