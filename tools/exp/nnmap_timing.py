#!/usr/bin/env python3
"""nnmap_timing.py - NN-map at the MEASURED ToF timing (~36 ms per sensor), four ways to clock it (comparison only).

    python tools/exp/nnmap_timing.py teacher                  # teacher crash % per timing and look-ahead (pick t-ref)
    python tools/exp/nnmap_timing.py train  VARIANT SEED      # DAgger + ES, the same budget for every variant
    python tools/exp/nnmap_timing.py eval   VARIANT SEED      # all / held-out / sharp tracks, 0x/1x/2x, speeds
    python tools/exp/nnmap_timing.py committed                # the committed run25 model under A's timing
    python tools/exp/nnmap_timing.py report                   # docs/results/nnmap_timing/table.csv + README numbers

ToF (all variants): each sensor delivers a sample every ~36 ms (TOF TEST on the robot); reading age 13-41 ms (run 53 at
36 ms, incl. budget/2), i.e. tof_latency_s 0.013 + U(0, 0.028).
  A  NN-map as committed: 68 ms tick (firmware ctrl_min_ms), all three readings fresh at a tick, smoothing 0.03 per tick
  B  NN-map on every fresh sensor set: 36 ms tick, smoothing 0.0159 per tick (the same 0.44 m/s per s)
  C  NN-map every 10 ms (fixed_clock): each sensor ranges on its own (36 ms x (1 + N(0, 1 %)), random phase, usable 3 ms
     after completion, ranged at budget/2 before it -> age 13-49 ms); a point is placed only from a NEW reading; between
     readings every stored point is moved into the current robot frame by the 10 ms encoder odometry (quantised encoders,
     wheel PID, wheel-scale / motor errors as always in the sim); point ages advance in real time (nnmap_map_timing 1)
  D  as C, but the network sees the map frozen at the last new reading (nnmap_map_timing 2): isolates the odometry update
Nothing in the firmware, the defaults or the committed models changes (work in tools/tune workdirs with overrides).
"""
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
import nnmap_variants as N  # noqa: E402

OUT = os.path.join(C.RESULTS, "nnmap_timing")
TOF = {"sim_config.txt": {"tof_period_s": 0.036}, "error_params.txt": {"tof_latency_s": 0.013, "tof_latency_jitter_s": 0.028}}
VAR = {
    "A": {"sim_config.txt": {"control_period_s": 0.068}, "error_params.txt": {"steer_max_step": 0.03}},
    "B": {"sim_config.txt": {"control_period_s": 0.036}, "error_params.txt": {"steer_max_step": 0.0159}},
    # fixed_clock scales steer_max_step by tick / 25 ms: 0.011 -> 0.0044 per 10 ms tick = 0.44 m/s per s
    "C": {"sim_config.txt": {"control_period_s": 0.010},
          "error_params.txt": {"fixed_clock": 1, "fc_read_s": 0.003, "steer_max_step": 0.011, "nnmap_map_timing": 1}},
    "D": {"sim_config.txt": {"control_period_s": 0.010},
          "error_params.txt": {"fixed_clock": 1, "fc_read_s": 0.003, "steer_max_step": 0.011, "nnmap_map_timing": 2}},
}
SPEEDS = [0.156, 0.18, 0.21, 0.25]
COMMITTED = os.path.join(C.ROOT, "NNMap", "best_nnmap_model_run25.txt")
TEACHER_REFS = (0.05, 0.08, 0.11)
ITERS, EPISODES, ES_GENS = int(os.environ.get("NT_ITERS", 6)), int(os.environ.get("NT_EPISODES", 4)), int(os.environ.get("NT_ES", 30))
TRIALS = int(os.environ.get("NT_TRIALS", 10))


def merge(*ds):
    out = {}
    for d in ds:
        for f, kv in d.items():
            out.setdefault(f, {}).update(kv)
    return out


def ov(v, train_tracks=True):
    o = merge(TOF, VAR[v])
    if train_tracks:
        o = merge(o, {"sim_config.txt": {"train_tracks": ", ".join(C.RW)}})
    return o


def sharp_tracks():
    import nnmap_sharp as S
    tr, held = S.make_tracks(full=False)  # writes sx_* into tracks/ (generated, not committed)
    return tr + held


def classify(t):
    """90-degree corner / S-bend / other, from the track name."""
    if t.startswith("c90_") or re.match(r"sx_90_", t):
        return "corner90"
    if t.startswith(("m_s90_", "w20_s", "hr_s2", "sx_s90_")):
        return "sbend"
    return "other"


def teacher_ref(v):
    p = os.path.join(OUT, "teacher.json")
    return json.load(open(p))[v]["best"] if os.path.exists(p) else 0.08


def cmd_teacher():
    exe = tune.build_train("NNMap")
    res = {}
    for v in VAR:
        res[v] = {}
        for r in TEACHER_REFS:
            d = tune.workdir("NNMap", f"nt_teach_{v}_{r}", ov(v))
            p = subprocess.run([exe, "--phase", "teacher", "--trials", "5", "--t-ref", str(r)], cwd=d, capture_output=True,
                               text=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
            m = re.search(r"TOTAL crash (\d+)/(\d+) = ([\d.]+) %", p.stdout)
            res[v][str(r)] = float(m.group(3)) if m else None
            print(v, r, res[v][str(r)], flush=True)
        res[v]["best"] = min(TEACHER_REFS, key=lambda r: res[v][str(r)] if res[v][str(r)] is not None else 1e9)
    os.makedirs(OUT, exist_ok=True)
    json.dump(res, open(os.path.join(OUT, "teacher.json"), "w"), indent=1)


def cmd_train(v, seed):
    t0 = time.time()
    exe = N._exe("train", "base")
    d = tune.workdir("NNMap", f"nt_{v}_{seed}", ov(v))
    env = dict(os.environ, OMP_NUM_THREADS=tune.THREADS)
    log = open(os.path.join(d, "train.log"), "w")
    T = ["--t-ref", str(teacher_ref(v)), "--seed", str(seed)]

    def run(args):
        p = subprocess.run([exe] + args + T, cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)
        log.write(p.stdout); log.flush()
        for ln in p.stdout.splitlines():
            if ln.startswith(("[DAgger", "[ES")):
                print(f"  {v}{seed}: {ln}", flush=True)

    run(["--phase", "dagger", "--resume", "none", "--iters", str(ITERS), "--episodes", str(EPISODES), "--out", "dagger.txt"])
    cands = ["dagger.txt"]
    if ES_GENS > 0:
        run(["--phase", "es", "--resume", "dagger.txt", "--gens", str(ES_GENS), "--out", "es.txt"])
        if os.path.exists(os.path.join(d, "es.txt")):
            cands.append("es.txt")
    best = None
    for c in cands:  # selection: training tracks, 1x, seed 7 (not a reporting seed)
        text = open(os.path.join(d, c)).read()
        r = C.evaluate("NNMap", f"nt_sel_{v}_{seed}_{c[:-4]}", text, ov(v, False), trials=5, mults=(1.0,), seeds=(7,))
        print(f"  {v}{seed}: {c} selection crash {r[1.0]['crash']:.1f} %", flush=True)
        if best is None or r[1.0]["crash"] < best[1]:
            best = (c, r[1.0]["crash"], text)
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, f"model_{v}_s{seed}.txt"), "w").write(best[2])
    json.dump(dict(chosen=best[0], sel_crash=best[1], minutes=round((time.time() - t0) / 60, 1), iters=ITERS, episodes=EPISODES,
                   es_gens=ES_GENS, t_ref=teacher_ref(v)), open(os.path.join(OUT, f"train_{v}_s{seed}.json"), "w"), indent=1)


def virt(s):
    import job11 as J
    return J.virt(s)


def cmd_eval(v, seed, model_path, tag):
    t0 = time.time()
    model = open(model_path).read()
    o = ov(v, False)
    keys = ("crash", "std", "ci", "n", "c", "finish_s", "speed", "he_std", "lat_std", "seeds")
    out = {}
    sharp = sharp_tracks()
    for name, tracks, k in (("all", C.RW, 1), ("held", N.HELD, 3), ("sharp", sharp, 3)):
        r = C.evaluate("NNMap", f"nt_ev_{tag}_{name}", model, o, trials=TRIALS * k,
                       tracks=tracks)
        cat = {}
        for m in C.MULTS:
            cc = {"corner90": [0, 0], "sbend": [0, 0], "other": [0, 0]}
            for s, rows in r["rows"].items():
                for (t, mm), x in rows.items():
                    if mm == m:
                        cc[classify(t)][0] += x["crashes"]; cc[classify(t)][1] += x["trials"]
            cat[f"{m:g}"] = cc
        out[name] = {f"{m:g}": {kk: r[m][kk] for kk in keys} for m in C.MULTS}
        out[name + "_cat"] = cat
        print(tag, C.summary_line(name, r), flush=True)
    sp = {}
    for s in SPEEDS:
        r = C.evaluate("NNMap", f"nt_sp_{tag}_{s}", model, merge(o, virt(s)), trials=5, mults=(1.0,))
        sp[str(s)] = (r[1.0]["crash"], r[1.0]["speed"])
    out["speeds"] = sp
    out["max_safe_speed"] = max([s for s in SPEEDS if sp[str(s)][0] <= sp[str(SPEEDS[0])][0] + 5.0] or [SPEEDS[0]])
    out["minutes"] = round((time.time() - t0) / 60, 1)
    json.dump(out, open(os.path.join(OUT, f"eval_{tag}.json"), "w"), indent=1, default=str)
    print(tag, "speeds", sp, "safe", out["max_safe_speed"], flush=True)


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[0] == "teacher":
        cmd_teacher()
    elif a[0] == "train":
        cmd_train(a[1], int(a[2]))
    elif a[0] == "eval":
        cmd_eval(a[1], int(a[2]), os.path.join(OUT, f"model_{a[1]}_s{a[2]}.txt"), f"{a[1]}_s{a[2]}")
    elif a[0] == "committed":
        cmd_eval("A", 0, COMMITTED, "A_committed")
    elif a[0] != "report":
        sys.exit(__doc__)


def cmd_report():
    """table.csv: per variant, pooled over the 3 trained seeds (crash % = all crashes / all runs; ± = std between seeds)."""
    import statistics as st
    rows, md = [], []
    for v, tags in (("A committed", ["A_committed"]),) + tuple((v, [f"{v}_s{s}" for s in (1, 2, 3)]) for v in VAR):
        E = [json.load(open(os.path.join(OUT, f"eval_{t}.json"))) for t in tags]
        r = {"variant": v}
        for name in ("all", "held", "sharp"):
            for m in ("0", "1", "2"):
                c = sum(e[name][m]["c"] for e in E); n = sum(e[name][m]["n"] for e in E)
                per = [e[name][m]["crash"] for e in E]
                r[f"{name}_{m}x"] = round(100.0 * c / n, 1)
                r[f"{name}_{m}x_sd"] = round(st.pstdev(per), 1) if len(per) > 1 else 0.0
            for k in ("corner90", "sbend"):
                cc = [sum(e[name + "_cat"]["1"][k][i] for e in E) for i in (0, 1)]
                r[f"{name}_{k}_1x"] = f"{cc[0]}/{cc[1]}"
        r["he_std"] = round(st.mean(e["all"]["1"]["he_std"] for e in E), 2)
        r["lat_std"] = round(st.mean(e["all"]["1"]["lat_std"] for e in E), 1)
        r["speed"] = round(st.mean(e["all"]["1"]["speed"] for e in E), 3)
        r["safe_mean"] = round(st.mean(e["max_safe_speed"] for e in E), 3)
        r["safe_max"] = max(e["max_safe_speed"] for e in E)
        r["safe_per_seed"] = " / ".join(str(e["max_safe_speed"]) for e in E)
        rows.append(r)
    C.write_csv(os.path.join(OUT, "table.csv"), list(rows[0].keys()), [list(x.values()) for x in rows])
    for x in rows:
        print(x)


if __name__ == "__main__" and sys.argv[1:2] == ["report"]:
    cmd_report()
