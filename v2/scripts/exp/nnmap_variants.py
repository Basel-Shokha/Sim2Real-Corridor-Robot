#!/usr/bin/env python3
"""nnmap_variants.py - JOB 7 (NN-map history length) and JOB 9 (NN-map capacity): train every variant the same way and
compare.

    python tools/exp/nnmap_variants.py train VARIANT [VARIANT ...]   # imitation (DAgger) then ES, same budget for all
    python tools/exp/nnmap_variants.py eval  VARIANT [VARIANT ...]   # crash % 0x/1x/2x, training + held-out tracks
    python tools/exp/nnmap_variants.py report                        # docs/results/nnmap_history + nnmap_capacity

Same for every variant: training tracks = the 72 real-width tracks; DAgger 6 iterations x 4 episodes per track; then
ES for --es-gens generations (24 antithetic pairs x 24 tracks = 1 152 episodes per generation); the same training seed.
Selection between the DAgger and the ES model: crash % on the TRAINING tracks at 1x with evaluation seed 7 (never one of
the reporting seeds 0/1/2). Held-out = tools/gen_heldout_rw_tracks.py (hr_*, 12 tracks at 19-20 cm, never trained on).
Models: docs/results/nnmap_models/<variant>.txt (the committed NNMap/best_nnmap_model.txt is not touched).

History: the map keeps K point sets, one stored per step_m driven (or 3 deg turned): window D = (K-1) x step_m + this
tick's set. Today: K 20, step 1 cm = "the last 20 readings" ~ 20 cm.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402

FW = os.path.join(C.ROOT, "sim", "firmware", "robot_fw")
MODELS = os.path.join(C.RESULTS, "nnmap_models")
HELD = []
for t in ("hr_err_D", "hr_err_E", "hr_bend_l2", "hr_s2", "hr_long", "hr_narrow"):
    HELD += [t, t + "_rev"]

# name -> (compile-time defines, history step in m or None = 1 cm default)
V = {
    "base":     ({}, None),                                                  # K 20, 1 cm: ~20 cm (today)
    "K25":      ({"NNMAP_K": 25}, None),                                     # last 25 readings, 1 cm: ~25 cm
    "D10":      ({}, 0.10 / 20),                                             # K 20 over 10 cm
    "D30":      ({}, 0.30 / 20),
    "D40":      ({}, 0.40 / 20),
    "wide":     ({"NNMAP_H1": 32, "NNMAP_H2": 32}, None),                    # per-point 32-32
    "deep":     ({"NNMAP_G1": 32, "NNMAP_G2": 32, "NNMAP_GX": 16}, None),    # head 32-32-16-2
    "both":     ({"NNMAP_H1": 32, "NNMAP_H2": 32, "NNMAP_G1": 32, "NNMAP_G2": 32, "NNMAP_GX": 16}, None),
    "pp3x24":   ({"NNMAP_H1": 24, "NNMAP_H2": 24, "NNMAP_H3": 24}, None),    # per-point 24-24-24 (3 layers), head as today
    "wide_k25": ({"NNMAP_H1": 32, "NNMAP_H2": 32, "NNMAP_K": 25}, None),    # JOB 9: best capacity + best history (JOB 7)
    "nnlf":     ({"NNLF": 1}, None),                                         # JOB 6: NN-LineFit (NNMap/LfNet.hpp)
    "nnlf_fb":  ({"NNLF": 1, "NNLF_FB": 1}, None),                           # NN-LineFit + LineFit's start-up PID fallback
    # NN-slot (NNMap/SlotNet.hpp): every point slot its own layer of U nodes (connected to that point only), no pooling,
    # then a fully connected head (60U + 2) -> 24 -> 16 -> 2. docs/results/nnslot
    "slot1":    ({"NNSLOT": 1}, None),                                       # A: 1 node per point
    "slot4":    ({"NNSLOT": 4}, None),                                       # B: 4 nodes per point
    # JOB 10: speed range [v_min, top] instead of [0, top]; v_min chosen by training three values (the imitation target
    # cannot learn a floor through the sigmoid, so the floor is a trained hyper-parameter: the best of 3 is kept)
    "vmin03":   ({}, None, {"nnmap_v_min": 0.03}),
    "vmin06":   ({}, None, {"nnmap_v_min": 0.06}),
    "vmin09":   ({}, None, {"nnmap_v_min": 0.09}),
}


def defs(name):
    d = V[name][0]
    return [f"-D{k}={v}" for k, v in sorted(d.items())]


def _exe(kind, name):
    tag = "_".join(f"{k.replace('NNMAP_', '')}{v}" for k, v in sorted(V[name][0].items())) or "default"
    exe = os.path.join(tune.WORK, "bin", f"{kind}_NNMap_{tag}")
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    if kind == "evalrun":
        src = os.path.join(C.ROOT, "scripts", "tune", "evalrun.cpp")
        cmd = ["g++", "-std=c++17", "-O3", "-fopenmp", "-DCTRL_NNMAP"] + defs(name) + ["-I.", src, "-o", exe]
    else:
        src = os.path.join(C.ROOT, "sim", "NNMap", "train.cpp")
        cmd = ["g++", "-std=c++17", "-O3", "-fopenmp"] + defs(name) + ["-I.", "-I" + os.path.join(C.ROOT, "scripts", "tune", "xlsx_stub"), src, "-o", exe]
    return tune._build_if_changed(exe, tune._deps("NNMap", src), cmd, os.path.join(C.ROOT, "sim", "NNMap"))


def overrides(name):
    ov = {"sim_config.txt": {"train_tracks": ", ".join(C.RW)}}
    ep = {}
    if V[name][1]:
        ep["nnmap_step_m"] = V[name][1]
    if len(V[name]) > 2:
        ep.update(V[name][2])
    if ep:
        ov["error_params.txt"] = ep
    return ov


def macs(name):
    """Multiply-adds per control tick (full map): per-point net x points + head."""
    d = V[name][0]
    if d.get("NNLF"):  # 10-16-16-2 MLP (+ LineFit's own fit, not counted)
        return 10 * 16 + 16 * 16 + 16 * 2, 32, 10 * 16 + 16 + 16 * 16 + 16 + 16 * 2 + 2
    if d.get("NNSLOT"):  # locally connected 4 -> U per slot, head (60U + 2) -> 24 -> 16 -> 2
        U = d["NNSLOT"]; NP = 60; HI = NP * U + 2
        m = NP * 4 * U + HI * 24 + 24 * 16 + 16 * 2
        return m, NP * U + 24 + 16, NP * (4 * U + U) + HI * 24 + 24 + 24 * 16 + 16 + 16 * 2 + 2
    K = d.get("NNMAP_K", 20); H1 = d.get("NNMAP_H1", 16); H2 = d.get("NNMAP_H2", 16)
    G1 = d.get("NNMAP_G1", 24); G2 = d.get("NNMAP_G2", 16); GX = d.get("NNMAP_GX", 0); H3 = d.get("NNMAP_H3", 0)
    NP = 3 * K
    per_point = 4 * H1 + H1 * H2 + H2 * H3
    HP = H3 or H2
    head = (2 * HP + 2) * G1 + G1 * G2 + (G2 * GX + GX * 2 if GX else G2 * 2)
    weights = 4 * H1 + H1 + H1 * H2 + H2 + H2 * H3 + H3 + (2 * HP + 2) * G1 + G1 + G1 * G2 + G2 + ((G2 * GX + GX + GX * 2) if GX else G2 * 2) + 2
    return NP * per_point + head, NP * (H1 + H2 + H3) + G1 + G2 + GX, weights


def train(name, a):
    t0 = time.time()
    exe = _exe("train", name)
    d = tune.workdir("NNMap", f"nv_{name}", overrides(name))
    env = dict(os.environ, OMP_NUM_THREADS=tune.THREADS)
    log = open(os.path.join(d, "train.log"), "w")

    def run(args):
        p = subprocess.run([exe] + args + ["--seed", str(a.seed)], cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)
        log.write(p.stdout); log.flush()
        for ln in p.stdout.splitlines():
            if ln.startswith(("[DAgger", "[ES")):
                print(f"  {name}: {ln}", flush=True)
        return p.returncode

    run(["--phase", "dagger", "--resume", "none", "--iters", str(a.iters), "--episodes", str(a.episodes), "--out", "dagger.txt"])
    t_dag = time.time() - t0
    cands = ["dagger.txt"]
    if a.es_gens > 0:
        run(["--phase", "es", "--resume", "dagger.txt", "--gens", str(a.es_gens), "--out", "es.txt"])
        if os.path.exists(os.path.join(d, "es.txt")):
            cands.append("es.txt")
    # selection on the training tracks, 1x, seed 7 (not a reporting seed)
    best = None
    for c in cands:
        text = open(os.path.join(d, c)).read()
        r = evaluate(name, f"sel_{name}_{c[:-4]}", text, tracks=C.RW, mults=(1.0,), seeds=(7,), trials=5)
        print(f"  {name}: {c} training-track crash 1x (seed 7) {r[1.0]['crash']:.1f} %", flush=True)
        if best is None or r[1.0]["crash"] < best[1]:
            best = (c, r[1.0]["crash"], text)
    os.makedirs(MODELS, exist_ok=True)
    open(os.path.join(MODELS, f"{name}.txt"), "w").write(best[2])
    meta = dict(variant=name, chosen=best[0], train_minutes=round((time.time() - t0) / 60, 1), dagger_minutes=round(t_dag / 60, 1),
                iters=a.iters, episodes=a.episodes, es_gens=a.es_gens, seed=a.seed, defines=V[name][0], step_m=V[name][1],
                extra=V[name][2] if len(V[name]) > 2 else {})
    json.dump(meta, open(os.path.join(MODELS, f"{name}.json"), "w"), indent=1)
    print(f"{name}: trained in {meta['train_minutes']} min, chose {best[0]}", flush=True)


def evaluate(name, label, model_text, tracks=None, mults=C.MULTS, seeds=C.SEEDS, trials=10):
    exe = _exe("evalrun", name)
    real = tune.build
    tune.build = lambda folder: exe  # common.run_raw builds through tune.build: use this variant's evalrun
    try:
        return C.evaluate("NNMap", label, model_text, overrides(name), trials=trials, mults=mults, seeds=seeds, tracks=tracks)
    finally:
        tune.build = real


def cmd_eval(names, a):
    """One JSON per variant (docs/results/nnmap_models/eval_<variant>.json), so parallel runs do not clash."""
    for n in names:
        text = open(os.path.join(MODELS, f"{n}.txt")).read()
        rt = evaluate(n, f"ev_{n}_train", text, tracks=C.RW, trials=a.trials)
        rh = evaluate(n, f"ev_{n}_held", text, tracks=HELD, trials=a.trials * 3)
        keys = ("crash", "std", "ci", "n", "finish_s", "speed", "he_std", "lat_std", "seeds")
        res = {"train": {f"{m:g}": {k: rt[m][k] for k in keys} for m in C.MULTS},
               "held": {f"{m:g}": {k: rh[m][k] for k in keys} for m in C.MULTS},
               "macs": macs(n)[0], "tanh": macs(n)[1], "weights": macs(n)[2]}
        json.dump(res, open(os.path.join(MODELS, f"eval_{n}.json"), "w"), indent=1)
        print(f"{n}: " + C.summary_line("train", rt) + " || " + C.summary_line("held-out", rh), flush=True)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["train", "eval", "both"])
    ap.add_argument("names", nargs="+")
    ap.add_argument("--iters", type=int, default=6)
    ap.add_argument("--episodes", type=int, default=4)
    ap.add_argument("--es-gens", type=int, default=20)
    ap.add_argument("--seed", type=int, default=11)
    ap.add_argument("--trials", type=int, default=10)
    a = ap.parse_args()
    for n in a.names:
        if a.cmd in ("train", "both"):
            train(n, a)
        if a.cmd in ("eval", "both"):
            cmd_eval([n], a)
