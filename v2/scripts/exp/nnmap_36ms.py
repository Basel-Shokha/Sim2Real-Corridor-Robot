#!/usr/bin/env python3
"""nnmap_36ms.py - NN-map retrained at the 36 ms control tick (a new ToF reading every tick), full budget.

    python tools/exp/nnmap_36ms.py teacher        # planning-teacher look-ahead at 36 ms (0.08 / 0.11) -> teacher.json
    python tools/exp/nnmap_36ms.py dagger         # DAgger 6 x 8 from the run25 model (as nnmap_sharp.py PLAN=1 full) -> dagger.txt
    python tools/exp/nnmap_36ms.py es             # ES from dagger.txt for ES_SECONDS (default 7200) -> es.txt
    python tools/exp/nnmap_36ms.py select         # dagger vs es on the training tracks, 1x, seed 7 -> model.txt
    python tools/exp/nnmap_36ms.py main LABEL...  # main benchmark (constspeed_bench: 72 tracks, 3 seeds x 10, 0x/1x/2x)
    python tools/exp/nnmap_36ms.py hidden LABEL...# held-out hr_* tracks (30 x 3 seeds) + held-out sharp sx_* tracks
    python tools/exp/nnmap_36ms.py fa LABEL...    # failure analysis, 59 section tracks (failure_analysis.py eval)

Recipe = the committed run25 model's (tools/exp/nnmap_sharp.py, PLAN=1, full): planning teacher (t-look 0.04,
t-plan 1, t-centre 3), DAgger 6 iterations x 8 episodes, cap 700000, rec-every 1, seed 21, started from
NNMap/best_nnmap_model_run25.txt, usual training tracks + the sharp-turn set (both directions, horseshoes); then ES
(--crash-extra 3000 --eval-every 10 --eval-trials 4, seed 22) for 2 h; the better of DAgger / ES on the training tracks.
Timing (= nnmap_timing.py variant B): ToF period 36 ms, control tick 36 ms, reading age 13-41 ms
(tof_latency 0.013 + U(0, 0.028)), smoothing 0.0159 per tick (0.44 m/s per s). Every step writes its file into
docs/results/nnmap_36ms/, and a step whose output exists is skipped (resume across Kaggle sessions).
"""
import json
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402

OUT = os.path.join(C.RESULTS, "nnmap_36ms")
ROOT = C.ROOT
T36 = {"sim_config.txt": {"tof_period_s": 0.036, "control_period_s": 0.036},
       "error_params.txt": {"tof_latency_s": 0.013, "tof_latency_jitter_s": 0.028, "steer_max_step": 0.0159}}
T68 = {"sim_config.txt": {"tof_period_s": 0.036, "control_period_s": 0.068},
       "error_params.txt": {"tof_latency_s": 0.013, "tof_latency_jitter_s": 0.028, "steer_max_step": 0.03}}
P = lambda *a: os.path.join(ROOT, "sim", *a)  # noqa: E731
# label -> (model file, overrides); "sim default" = the main benchmark's config (25 ms, as docs/results/constspeed)
MODELS = {
    "new 36ms": (os.path.join(OUT, "model.txt"), T36),
    "current main @default": (P("NNMap", "best_nnmap_model.txt"), {}),
    "current main @36ms": (P("NNMap", "best_nnmap_model.txt"), T36),
    "run25 fw @68ms": (P("NNMap", "best_nnmap_model_run25.txt"), T68),
}
TEACH = ["--t-look", "0.04", "--t-plan", "1", "--t-centre", "3.0"]


def slug(s):
    return re.sub(r"\W+", "_", s).strip("_")


def merge(a, b):
    o = {f: dict(kv) for f, kv in a.items()}
    for f, kv in b.items():
        o.setdefault(f, {}).update(kv)
    return o


def tracks():
    import nnmap_sharp as S
    sharp_train, sharp_held = S.make_tracks(full=True)
    usual_train, _ = tune.track_sets("NNMap")
    return usual_train + sharp_train, sharp_held


def run(exe, d, args, logname):
    p = subprocess.run([exe] + args, cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                       env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    open(os.path.join(OUT, logname), "a").write(p.stdout)
    print(p.stdout[-1500:], flush=True)
    return p.stdout


def t_ref():
    return str(json.load(open(os.path.join(OUT, "teacher.json")))["best"])


def cmd_teacher():
    if os.path.exists(os.path.join(OUT, "teacher.json")):
        return
    train, _ = tracks()
    exe = tune.build_train("NNMap")
    res = {}
    for r in (0.11, 0.08):
        d = tune.workdir("NNMap", f"n36_teach_{r}", merge(T36, {"sim_config.txt": {"train_tracks": ", ".join(train)}}))
        out = run(exe, d, ["--phase", "teacher", "--trials", "5", "--t-ref", str(r)] + TEACH, "teacher.log")
        m = re.search(r"TOTAL crash (\d+)/(\d+) = ([\d.]+) %", out)
        res[str(r)] = float(m.group(3)) if m else 1e9
    res["best"] = min((0.11, 0.08), key=lambda r: res[str(r)])
    json.dump(res, open(os.path.join(OUT, "teacher.json"), "w"), indent=1)


def cmd_dagger():
    if os.path.exists(os.path.join(OUT, "dagger.txt")):
        return
    train, _ = tracks()
    exe = tune.build_train("NNMap")
    d = tune.workdir("NNMap", "n36_dagger", merge(T36, {"sim_config.txt": {"train_tracks": ", ".join(train)}}))
    shutil.copy(P("NNMap", "best_nnmap_model_run25.txt"), os.path.join(d, "start.txt"))
    run(exe, d, ["--phase", "dagger", "--resume", "start.txt", "--iters", "6", "--episodes", "8", "--rec-every", "1",
                 "--cap", "700000", "--seed", "21", "--out", "out.txt", "--t-ref", t_ref()] + TEACH, "dagger.log")
    shutil.copy(os.path.join(d, "out.txt"), os.path.join(OUT, "dagger.txt"))


def cmd_es():
    if os.path.exists(os.path.join(OUT, "es.txt")):
        return
    train, _ = tracks()
    exe = tune.build_train("NNMap")
    d = tune.workdir("NNMap", "n36_es", merge(T36, {"sim_config.txt": {"train_tracks": ", ".join(train)}}))
    shutil.copy(os.path.join(OUT, "dagger.txt"), os.path.join(d, "start.txt"))
    run(exe, d, ["--phase", "es", "--resume", "start.txt", "--gens", "1000000", "--seconds", os.environ.get("ES_SECONDS", "7200"),
                 "--crash-extra", "3000", "--eval-every", "10", "--eval-trials", "4", "--seed", "22", "--out", "out.txt"], "es.log")
    if os.path.exists(os.path.join(d, "out.txt")):
        shutil.copy(os.path.join(d, "out.txt"), os.path.join(OUT, "es.txt"))


def cmd_select():
    train, _ = tracks()
    sel = {}
    for c in ("dagger", "es"):
        f = os.path.join(OUT, c + ".txt")
        if os.path.exists(f):
            r = C.evaluate("NNMap", f"n36_sel_{c}", open(f).read(), T36, trials=5, mults=(1.0,), seeds=(7,), tracks=train)
            sel[c] = r[1.0]["crash"]
            print(c, "selection crash 1x", sel[c], flush=True)
    best = min(sel, key=sel.get)
    shutil.copy(os.path.join(OUT, best + ".txt"), os.path.join(OUT, "model.txt"))
    json.dump(dict(selection_crash_1x=sel, chosen=best, t_ref=t_ref()), open(os.path.join(OUT, "select.json"), "w"), indent=1)


def cmd_main(labels):
    os.makedirs(os.path.join(OUT, "main"), exist_ok=True)
    for lab in labels:
        f = os.path.join(OUT, "main", f"eval_{slug(lab)}.json")
        if os.path.exists(f):
            continue
        model, ov = MODELS[lab]
        r = C.evaluate("NNMap", "n36_main_" + slug(lab), open(model).read(), ov)
        keep = {str(m): dict(r[m]) for m in C.MULTS}
        json.dump(keep, open(f, "w"), indent=1, default=str)
        print(C.summary_line(lab, r) + f" | speed 1x {r[1.0]['speed']:.3f} m/s", flush=True)


def cmd_hidden(labels):
    import nnmap_variants as N
    _, sharp_held = tracks()
    os.makedirs(os.path.join(OUT, "hidden"), exist_ok=True)
    for lab in labels:
        f = os.path.join(OUT, "hidden", f"eval_{slug(lab)}.json")
        if os.path.exists(f):
            continue
        model, ov = MODELS[lab]
        out = {}
        for name, ts in (("hr", N.HELD), ("sharp_held", sharp_held)):
            r = C.evaluate("NNMap", f"n36_hid_{name}_" + slug(lab), open(model).read(), ov, trials=30, tracks=ts)
            out[name] = {str(m): dict(r[m]) for m in C.MULTS}
            print(C.summary_line(f"{lab} {name}", r), flush=True)
        json.dump(out, open(f, "w"), indent=1, default=str)


def cmd_fa(labels):
    import failure_analysis as FA
    FA.OUT = os.path.join(OUT, "failure")
    os.makedirs(FA.OUT, exist_ok=True)
    FA.CTRL = {lab: ("NNMap", MODELS[lab][0], {}) for lab in labels}
    FA.OVR = {lab: MODELS[lab][1] for lab in labels}
    FA.cmd_eval()


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    {"teacher": cmd_teacher, "dagger": cmd_dagger, "es": cmd_es, "select": cmd_select}.get(a[0], lambda: None)()
    if a[0] in ("main", "hidden", "fa"):
        {"main": cmd_main, "hidden": cmd_hidden, "fa": cmd_fa}[a[0]](a[1:] or list(MODELS))
