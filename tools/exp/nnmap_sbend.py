#!/usr/bin/env python3
"""nnmap_sbend.py - close the S-bend training gap of NN-map (failure_analysis: S-bends 30-40 % at 1x, 0 % at 0x, and the
crashes need the wall jitter).

    python tools/exp/nnmap_sbend.py tracks          # writes tracks/sb_*.track (generated, not committed), prints the mix
    python tools/exp/nnmap_sbend.py train SEED      # DAgger (committed recipe) + ES -> docs/results/nnmap_sbend/model_sSEED.txt
    python tools/exp/nnmap_sbend.py eval TAG        # TAG = committed | sSEED
    python tools/exp/nnmap_sbend.py report

S-bend tracks (sb_*): two opposite turns of 60/60, 90/90 or 105/105 deg (L-R and R-L) with 10 cm straight between, radius
max(0.22 m, tightest drivable + 1 cm), corridors 18 / 20 / 22 cm, without and with one 5-12 cm wall gap (placed on the
short track, so near the bends), every track also driven backwards. 1 cm wall jitter: the simulator's 1x noise
(wall_noise_std_m 0.010, new per run), as on every track. HELD OUT (never trained): every 20 cm track with a gap.
Training set = the committed model's (usual training tracks + the sharp ones of nnmap_sharp full) + the S-bend tracks;
S-bend tracks repeated in the list until curves + S-bends are >= 40 % of all training episodes.

Recipe = the committed run25 model (docs/results/nnmap_sharp/plan_hold2.0_full) at its own clocks (68 ms tick, smoothing
0.03 per tick, glitch hold 2 s): DAgger from the committed model, 6 iterations x 8 episodes per track, every tick, cap
700 000 samples, planning teacher WITH the teacher_safe fix; then ES (ES_SECONDS, default 2 h) and a choice DAgger vs ES on
the training tracks at 1x (seed 7). Evaluation (nnmap_timing / nnmap_36ms, measured 36 ms ToF timing, 68 ms tick) on all /
held-out / sharp / held-out sharp / held-out S-bends, plus the failure_analysis section tracks (fixed spawn, 60 runs per
track per noise level, as failure_analysis.py).
"""
import json
import math
import os
import random
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import common as C  # noqa: E402
import tune  # noqa: E402
import nnmap_sharp as S  # noqa: E402
import nnmap_timing as T  # noqa: E402
import nnmap_variants as NV  # noqa: E402

OUT = os.path.join(C.RESULTS, "nnmap_sbend")
COMMITTED = os.path.join(C.ROOT, "NNMap", "best_nnmap_model_run25.txt")
TEACHER = ["--t-ref", "0.11", "--t-look", "0.04", "--t-plan", "1", "--t-centre", "3.0",
           "--t-halfw", "0.07", "--t-cap", "0.11", "--t-filter", "1"]
TRAIN_CFG = {"sim_config.txt": {"control_period_s": "0.068"},  # nnmap_sharp.cfg("2.0"): the committed model's clocks
             "error_params.txt": {"steer_max_step": "0.03", "tof_latency_jitter_s": "0.044", "tof_glitch_max_hold_s": "2.0"}}
EVAL_CFG = T.merge(T.ov("A", False), {"error_params.txt": {"tof_glitch_max_hold_s": 2.0}})  # = nnmap_36ms committed eval
ES_SECONDS = os.environ.get("ES_SECONDS", "7200")
SEC_TYPES = {"c90": ("sec_c90_",), "sbend": ("sec_sbend_",), "t105": ("sec_t105_",), "t135": ("sec_t135_",), "t180": ("sec_t180_",)}


def gen_sbends():
    import gen_narrow_tracks as g
    import gen_reversed_tracks as gr
    made = []
    for W in (0.18, 0.20, 0.22):
        w = int(round(W * 100))
        R = max(0.22, g.rc_min(W, 0.010))
        for ang in (60, 90, 105):
            for s, o in ((1, "lr"), (-1, "rl")):
                for gap in (0, 1):
                    nm = f"sb_{ang}_{o}_{w}" + ("_gap" if gap else "")
                    path = g.Path(W).straight(0.6).arc(s * ang, R, margin=0.010).straight(0.10).arc(-s * ang, R, margin=0.010).straight(0.6)
                    try:
                        g.write_track(nm, path, False, {"gap": gap}, random.Random(9100 + ang * 7 + w * 3 + s + 50 * gap), False)
                        made.append(nm)
                    except BaseException as e:
                        print("skip", nm, str(e)[-80:])
    for nm in list(made):
        r, why = gr.reverse(nm)
        if r:
            made.append(r)
        else:
            print("no reverse for", nm, why)
    held = [t for t in made if "_20_gap" in t]
    return [t for t in made if t not in held], held


def turn_deg(name):
    pts = [tuple(map(float, l.split()[1:3])) for l in open(os.path.join(C.ROOT, "tracks", name + ".track")) if l.startswith("center ")]
    hd = [math.atan2(b[1] - a[1], b[0] - a[0]) for a, b in zip(pts, pts[1:]) if math.dist(a, b) > 1e-6]
    return math.degrees(sum(abs(math.remainder(b - a, 2 * math.pi)) for a, b in zip(hd, hd[1:])))


def track_mix():
    st, sh = S.make_tracks(True)
    ut, uh = tune.track_sets("NNMap")
    bt, bh = gen_sbends()
    base = ut + st
    curvy = lambda t: turn_deg(t) >= 45.0  # a corner, turn or S-bend in it
    reps = 1
    while True:
        train = base + bt * reps
        frac = sum(curvy(t) for t in train) / len(train)
        if frac >= 0.40:
            break
        reps += 1
    sb = sum(t.startswith("sb_") or "s90" in t or t.startswith(("m_s90", "w20_s")) for t in train)
    info = dict(usual=len(ut), sharp=len(st), sbend=len(bt), sbend_reps=reps, episodes_per_iter=len(train) * 8,
                curves_and_sbends_frac=round(frac, 3), sbend_frac=round(sb / len(train), 3), sbend_held=bh,
                committed_curvy_frac=round(sum(curvy(t) for t in base) / len(base), 3))
    return train, dict(usual_held=uh, sharp_train=st, sharp_held=sh, sb_train=bt, sb_held=bh), info


def cmd_tracks():
    train, sets, info = track_mix()
    os.makedirs(OUT, exist_ok=True)
    json.dump(info, open(os.path.join(OUT, "tracks.json"), "w"), indent=1)
    print(json.dumps(info, indent=1))


def run(exe, d, args, log):
    t0 = time.time()
    p = subprocess.run([exe] + args, cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                       env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    open(log, "a").write(p.stdout)
    for ln in p.stdout.splitlines():
        if ln.startswith(("[DAgger", "[ES")):
            print(ln, flush=True)
    return time.time() - t0


def cmd_train(seed):
    train, sets, info = track_mix()
    os.makedirs(OUT, exist_ok=True)
    exe = tune.build_train("NNMap")
    cfg = T.merge(TRAIN_CFG, {"sim_config.txt": {"train_tracks": ", ".join(train)}})
    log = os.path.join(OUT, f"train_s{seed}.log")
    d = tune.workdir("NNMap", f"nsb_dag_{seed}", cfg)
    shutil.copy(COMMITTED, os.path.join(d, "start.txt"))
    t_d = run(exe, d, ["--phase", "dagger", "--resume", "start.txt", "--iters", "6", "--episodes", "8", "--rec-every", "1",
                       "--cap", "700000", "--seed", str(seed), "--out", "out.txt"] + TEACHER, log)
    dag = open(os.path.join(d, "out.txt")).read()
    open(os.path.join(OUT, f"dagger_s{seed}.txt"), "w").write(dag)
    d2 = tune.workdir("NNMap", f"nsb_es_{seed}", cfg)
    open(os.path.join(d2, "start.txt"), "w").write(dag)
    t_e = run(exe, d2, ["--phase", "es", "--resume", "start.txt", "--gens", "1000000", "--seconds", ES_SECONDS, "--crash-extra", "3000",
                        "--eval-every", "10", "--eval-trials", "4", "--seed", str(seed + 100), "--out", "out.txt"], log)
    cands = {"dagger": dag}
    if os.path.exists(os.path.join(d2, "out.txt")):
        cands["es"] = open(os.path.join(d2, "out.txt")).read()
        open(os.path.join(OUT, f"es_s{seed}.txt"), "w").write(cands["es"])
    sel = {}
    uniq = list(dict.fromkeys(train))
    for k, text in cands.items():  # training tracks, 1x, seed 7 (not a reporting seed), at the training clocks
        r = C.evaluate("NNMap", f"nsb_sel_{seed}_{k}", text, TRAIN_CFG, trials=5, mults=(1.0,), seeds=(7,), tracks=uniq)
        sel[k] = r[1.0]["crash"]
        print(f"s{seed} {k}: selection crash {sel[k]:.1f} %", flush=True)
    best = min(sel, key=sel.get)
    open(os.path.join(OUT, f"model_s{seed}.txt"), "w").write(cands[best])
    json.dump(dict(seed=seed, dagger_s=round(t_d), es_s=round(t_e), es_seconds=int(ES_SECONDS), selection=sel, chosen=best,
                   tracks=info, cores=os.cpu_count()), open(os.path.join(OUT, f"train_s{seed}.json"), "w"), indent=1)


def cats(r, m):
    cc = {}
    for s, rows in r["rows"].items():
        for (t, mm), x in rows.items():
            if mm == m:
                k = T.classify(t)
                a = cc.setdefault(k, [0, 0]); a[0] += x["crashes"]; a[1] += x["trials"]
    return cc


def cmd_eval(tag):
    path = COMMITTED if tag == "committed" else os.path.join(OUT, f"model_{tag}.txt")
    model = open(path).read()
    _, sets, _ = track_mix()
    os.makedirs(OUT, exist_ok=True)
    keys = ("crash", "std", "ci", "n", "c", "speed", "he_std", "lat_std", "finish_s")
    out = {}
    sharp32 = T.sharp_tracks()
    for name, tracks, trials, extra in (("all", C.RW, 10, ()), ("held", NV.HELD, 30, ()), ("sharp", sharp32, 30, ()),
                                         ("sharp_held", sets["sharp_held"], 30, ()), ("sbend_held", sets["sb_held"], 30, ()),
                                         ("sections", None, 20, ("--fixed-spawn",))):
        if name == "sections":
            tracks = sorted(f[:-6] for f in os.listdir(os.path.join(C.ROOT, "tracks", "failure")) if f.startswith("sec_") and f.endswith(".track"))
            tracks = ["failure/" + t for t in tracks if any(t.startswith(p) for ps in SEC_TYPES.values() for p in ps)]
        r = C.evaluate("NNMap", f"nsb_ev_{tag}_{name}", model, EVAL_CFG, trials=trials, tracks=tracks, extra=extra)
        out[name] = {f"{m:g}": {k: r[m][k] for k in keys} for m in C.MULTS}
        out[name + "_cat"] = {f"{m:g}": cats(r, m) for m in C.MULTS}
        if name == "sections":
            sec = {}
            for m in C.MULTS:
                for s, rows in r["rows"].items():
                    for (t, mm), x in rows.items():
                        if mm != m:
                            continue
                        k = next(k for k, ps in SEC_TYPES.items() if any(t.split("/")[-1].startswith(p) for p in ps))
                        a = sec.setdefault(f"{m:g}", {}).setdefault(k, [0, 0]); a[0] += x["crashes"]; a[1] += x["trials"]
            out["sections_by_type"] = sec
        print(tag, C.summary_line(name, r), flush=True)
    sp = {}
    for v in T.SPEEDS:
        r = C.evaluate("NNMap", f"nsb_sp_{tag}_{v}", model, T.merge(EVAL_CFG, T.virt(v)), trials=5, mults=(1.0,))
        sp[str(v)] = (r[1.0]["crash"], r[1.0]["speed"])
    out["speeds"] = sp
    out["max_safe_speed"] = max([v for v in T.SPEEDS if sp[str(v)][0] <= sp[str(T.SPEEDS[0])][0] + 5.0] or [T.SPEEDS[0]])
    json.dump(out, open(os.path.join(OUT, f"eval_{tag}.json"), "w"), indent=1, default=str)
    print(tag, "sections", out["sections_by_type"], "safe", out["max_safe_speed"], flush=True)


def cmd_report():
    tags = ["committed"] + sorted(f[5:-5] for f in os.listdir(OUT) if f.startswith("eval_s") and f.endswith(".json"))
    rows = []
    for t in tags:
        e = json.load(open(os.path.join(OUT, f"eval_{t}.json")))
        r = {"model": t}
        for name in ("all", "held", "sharp", "sharp_held", "sbend_held"):
            for m in ("0", "1", "2"):
                x = e[name][m]
                r[f"{name}_{m}x"] = round(x["crash"], 1)
                r[f"{name}_{m}x_ci"] = "%.1f-%.1f" % tuple(C.wilson(x["c"], x["n"]))
        for name in ("all", "held", "sharp"):
            for k in ("corner90", "sbend"):
                c = e[name + "_cat"]["1"].get(k, [0, 0])
                r[f"{name}_{k}_1x"] = f"{c[0]}/{c[1]}"
        for k in SEC_TYPES:
            for m in ("0", "1", "2"):
                c = e["sections_by_type"][m][k]
                r[f"sec_{k}_{m}x"] = round(100.0 * c[0] / c[1], 1)
        r.update(he_std=round(e["all"]["1"]["he_std"], 2), lat_std=round(e["all"]["1"]["lat_std"], 1),
                 speed=round(e["all"]["1"]["speed"], 3), max_safe=e["max_safe_speed"])
        rows.append(r)
    C.write_csv(os.path.join(OUT, "table.csv"), list(rows[0].keys()), [list(x.values()) for x in rows])
    for x in rows:
        print(x)


if __name__ == "__main__":
    a = sys.argv[1:]
    {"tracks": cmd_tracks, "train": lambda: cmd_train(int(a[1])), "eval": lambda: cmd_eval(a[1]),
     "report": cmd_report}.get(a[0] if a else "", lambda: sys.exit(__doc__))()
