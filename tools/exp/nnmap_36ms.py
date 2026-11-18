#!/usr/bin/env python3
"""nnmap_36ms.py - NN-map retrained at the robot's real ToF timing (36 ms tick = variant B of nnmap_timing) with the
recipe of the committed run25 model, plus an ES stage.

    python tools/exp/nnmap_36ms.py dagger SEED     # stage 1 (GitHub Actions job 1): -> docs/results/nnmap_36ms/dagger_sSEED.txt
    python tools/exp/nnmap_36ms.py es SEED         # stage 2 (job 2): ES from dagger_sSEED.txt for ES_SECONDS, then pick
                                                   #   DAgger vs ES on the training tracks (1x, seed 7) -> model_sSEED.txt
    python tools/exp/nnmap_36ms.py eval TAG        # TAG = sSEED or committed: like nnmap_timing + held-out sharp
    python tools/exp/nnmap_36ms.py report

Recipe (the committed model = docs/results/nnmap_sharp/plan_hold2.0_full, `PLAN=1 nnmap_sharp.py run 2.0 full`):
  tracks     the usual NN-map training tracks + the sharp ones of nnmap_sharp.make_tracks(full=True) (60-180 deg turns at
             0.22 m radius, 90-deg S-bends, 20/22 cm, both directions; 105/135/165 deg and the 22 cm S-bends held out)
  teacher    planning teacher, centring 3 (--t-ref 0.11 --t-look 0.04 --t-plan 1 --t-centre 3.0) WITH the fix of
             docs/results/teacher_safe (wheel cap 0.11 + the robot's output smoothing: --t-halfw 0.07 --t-cap 0.11 --t-filter 1)
  DAgger     from the committed model, 6 iterations x 8 episodes per track, every tick recorded, cap 700 000 samples
  ES         (new: the committed model had none) ES_SECONDS (default 4 h) with checkpoints every 10 generations
  glitch hold 2 s (trained value)
Timing: nnmap_timing variant B: 36 ms tick, ToF 36 ms, reading age 13-41 ms, smoothing 0.0159 per tick (0.44 m/s per s).
The committed model is evaluated at its own 68 ms tick (variant A) under the same ToF timing.
"""
import json
import os
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402
import nnmap_sharp as S  # noqa: E402
import nnmap_timing as T  # noqa: E402

OUT = os.path.join(C.RESULTS, "nnmap_36ms")
COMMITTED = os.path.join(C.ROOT, "NNMap", "best_nnmap_model_run25.txt")
TEACHER = ["--t-ref", "0.11", "--t-look", "0.04", "--t-plan", "1", "--t-centre", "3.0",
           "--t-halfw", "0.07", "--t-cap", "0.11", "--t-filter", "1"]
HOLD = {"error_params.txt": {"tof_glitch_max_hold_s": 2.0}}
ES_SECONDS = os.environ.get("ES_SECONDS", "14400")
SMOKE = os.environ.get("N36_SMOKE") == "1"  # pipeline test only: 1 DAgger iteration x 1 episode


def tracks():
    st, sh = S.make_tracks(True)
    ut, uh = tune.track_sets("NNMap")
    return ut, uh, st, sh


def cfg(v, train=None):
    o = T.merge(T.ov(v, False), HOLD)
    if train:
        o = T.merge(o, {"sim_config.txt": {"train_tracks": ", ".join(train)}})
    return o


def run(exe, d, args, log):
    t0 = time.time()
    p = subprocess.run([exe] + args, cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                       env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    open(log, "a").write(p.stdout)
    for ln in p.stdout.splitlines():
        if ln.startswith(("[DAgger", "[ES")):
            print(ln, flush=True)
    return time.time() - t0


def cmd_dagger(seed):
    ut, uh, st, sh = tracks()
    os.makedirs(OUT, exist_ok=True)
    exe = tune.build_train("NNMap")
    d = tune.workdir("NNMap", f"n36_dag_{seed}", cfg("B", ut + st))
    shutil.copy(COMMITTED, os.path.join(d, "start.txt"))
    log = os.path.join(OUT, f"train_s{seed}.log")
    s = run(exe, d, ["--phase", "dagger", "--resume", "start.txt", "--iters", "1" if SMOKE else "6", "--episodes", "1" if SMOKE else "8", "--rec-every", "1",
                     "--cap", "700000", "--seed", str(seed), "--out", "out.txt"] + TEACHER, log)
    shutil.copy(os.path.join(d, "out.txt"), os.path.join(OUT, f"dagger_s{seed}.txt"))
    json.dump({"dagger_s": round(s), "seed": seed, "cores": os.cpu_count()}, open(os.path.join(OUT, f"train_s{seed}.json"), "w"), indent=1)


def cmd_es(seed):
    ut, uh, st, sh = tracks()
    exe = tune.build_train("NNMap")
    d = tune.workdir("NNMap", f"n36_es_{seed}", cfg("B", ut + st))
    shutil.copy(os.path.join(OUT, f"dagger_s{seed}.txt"), os.path.join(d, "start.txt"))
    log = os.path.join(OUT, f"train_s{seed}.log")
    s = run(exe, d, ["--phase", "es", "--resume", "start.txt", "--gens", "1000000", "--seconds", ES_SECONDS, "--crash-extra", "3000",
                     "--eval-every", "10", "--eval-trials", "4", "--seed", str(seed + 100), "--out", "out.txt"], log)
    cands = {"dagger": open(os.path.join(OUT, f"dagger_s{seed}.txt")).read()}
    if os.path.exists(os.path.join(d, "out.txt")):
        cands["es"] = open(os.path.join(d, "out.txt")).read()
        open(os.path.join(OUT, f"es_s{seed}.txt"), "w").write(cands["es"])
    sel = {}
    for k, text in cands.items():  # selection on the training tracks (usual + sharp), 1x, seed 7 (not a reporting seed)
        r = C.evaluate("NNMap", f"n36_sel_{seed}_{k}", text, cfg("B"), trials=5, mults=(1.0,), seeds=(7,), tracks=ut + st)
        sel[k] = r[1.0]["crash"]
        print(f"s{seed} {k}: selection crash {sel[k]:.1f} %", flush=True)
    best = min(sel, key=sel.get)
    open(os.path.join(OUT, f"model_s{seed}.txt"), "w").write(cands[best])
    info = json.load(open(os.path.join(OUT, f"train_s{seed}.json")))
    info.update(es_s=round(s), es_seconds=int(ES_SECONDS), selection=sel, chosen=best)
    json.dump(info, open(os.path.join(OUT, f"train_s{seed}.json"), "w"), indent=1)


def cmd_eval(tag):
    """nnmap_timing.cmd_eval (all / held-out / sharp 32, 0x/1x/2x, corners / S-bends, speeds) + the 28 held-out sharp tracks."""
    v, path = ("A", COMMITTED) if tag == "committed" else ("B", os.path.join(OUT, f"model_{tag}.txt"))
    T.OUT = OUT
    os.makedirs(OUT, exist_ok=True)
    base = T.ov
    T.ov = lambda vv, train_tracks=True: T.merge(base(vv, train_tracks), HOLD)
    T.cmd_eval(v, 0, path, tag)
    _, _, _, sh = tracks()
    e = json.load(open(os.path.join(OUT, f"eval_{tag}.json")))
    r = C.evaluate("NNMap", f"n36_sh_{tag}", open(path).read(), T.ov(v, False), trials=30, tracks=sh)
    e["sharp_held"] = {f"{m:g}": {k: r[m][k] for k in ("crash", "std", "n", "c")} for m in C.MULTS}
    json.dump(e, open(os.path.join(OUT, f"eval_{tag}.json"), "w"), indent=1, default=str)
    print(tag, C.summary_line("sharp held-out", r), flush=True)


def cmd_report():
    T.OUT = OUT
    import statistics as st
    rows = []
    tags = ["committed"] + sorted(f[5:-5] for f in os.listdir(OUT) if f.startswith("eval_s") and f.endswith(".json"))
    for t in tags:
        e = json.load(open(os.path.join(OUT, f"eval_{t}.json")))
        r = {"model": t}
        for name in ("all", "held", "sharp", "sharp_held"):
            for m in ("0", "1", "2"):
                r[f"{name}_{m}x"] = round(e[name][m]["crash"], 1)
                r[f"{name}_{m}x_ci"] = "%.1f-%.1f" % tuple(C.wilson(e[name][m]["c"], e[name][m]["n"]))
        for name in ("all", "held", "sharp"):
            for k in ("corner90", "sbend"):
                c = e[name + "_cat"]["1"][k]
                r[f"{name}_{k}_1x"] = f"{c[0]}/{c[1]}"
        r.update(he_std=round(e["all"]["1"]["he_std"], 2), lat_std=round(e["all"]["1"]["lat_std"], 1),
                 speed=round(e["all"]["1"]["speed"], 3), max_safe=e["max_safe_speed"])
        rows.append(r)
    C.write_csv(os.path.join(OUT, "table.csv"), list(rows[0].keys()), [list(x.values()) for x in rows])
    for x in rows:
        print(x)


if __name__ == "__main__":
    a = sys.argv[1:]
    {"dagger": lambda: cmd_dagger(int(a[1])), "es": lambda: cmd_es(int(a[1])), "eval": lambda: cmd_eval(a[1]),
     "report": cmd_report}.get(a[0] if a else "", lambda: sys.exit(__doc__))()
