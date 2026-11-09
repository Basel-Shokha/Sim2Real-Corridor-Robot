#!/usr/bin/env python3
"""job11.py - JOB 11 (comparison only): fixed-clock control loop vs today's wait-for-all-3 loop.

    python tools/exp/job11.py CONTROLLER TIMING     # CONTROLLER: PID | LineFit | NN | NNMap ; TIMING: wait25 | fc10 | fc20 | fc38
Results: docs/results/fixed_clock/<controller>_<timing>.json + model. Nothing in the firmware, the defaults or the committed
models changes: every run works on copies (tools/tune workdirs) with error_params / sim_config overrides.

Timings
  wait25  today: the controller runs when all three sensors have a fresh sample (25 ms ToF period), reading age 13.2 ms
          + 0..18 ms (error_params.txt tof_latency_*), retrained with the same budget as the others for a fair baseline
  fcNN    fixed clock every NN ms (control_period_s), the newest sample of each sensor (fixed_clock 1: own period 25 ms
          +- 1 %, random phase, usable 2 ms after completion, ranged at budget/2 before completion; old samples held);
          PID updates its D term only on a new side reading; LineFit adds a wall point only from a new reading;
          the per-tick wheel step limit of the output smoothing is scaled to the same m/s per second.
Training (the same per controller for every timing): PID / LineFit: GA 15 generations from the committed model;
NN: imitation of the PID (collected in the same timing) + GA 15; NN-map: DAgger 6x4 + ES 30 (tools/exp/nnmap_variants.py).
Report: crash % 0x/1x/2x (3 seeds x 10 runs per track, 72 real-width tracks), wobble (heading-error and lateral std,
finished runs, 1x), mean speed, and the max safe speed: with motors that can reach 0.31 m/s, the highest top speed of
0.156 / 0.18 / 0.21 / 0.25 m/s whose crash % at 1x stays within 5 points of the same model at 0.156 m/s.
"""
import json
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import tune  # noqa: E402
import job245_train as J  # noqa: E402

OUT = os.path.join(C.RESULTS, "fixed_clock")
TIMING = {"wait25": {}, "fc10": 0.010, "fc20": 0.020, "fc38": 0.038}
SPEEDS = [0.156, 0.18, 0.21, 0.25]


def timing_ov(t):
    if t == "wait25":
        return {}
    return {"error_params.txt": {"fixed_clock": 1}, "sim_config.txt": {"control_period_s": TIMING[t]}}


def merge(*ds):
    out = {}
    for d in ds:
        for f, kv in d.items():
            out.setdefault(f, {}).update(kv)
    return out


def virt(v):
    import job3_speed as S
    return {"error_params.txt": {"exp_top_speed_mps": v, "exp_wheel_max_mps": 0.31, "battery_v": 16.1},
            "sim_config.txt": {"wheel_ff_gain": 2.785 / 2, "wheel_kp": 1, "wheel_ki": 0.0005, "wheel_kd": S.WHEEL_KD / 2}}


def train(ctrl, t):
    tov = timing_ov(t)
    J.OV = merge(J.OV, tov)  # training tracks + this timing for grid / GA / selection
    if ctrl in ("PID", "LineFit"):
        cur = open(os.path.join(C.ROOT, ctrl, tune.MODEL[ctrl])).read()
        text, _, _ = J.ga(ctrl, f"j11_{ctrl}_{t}", cur, 15)
        c0, c1 = J.score_sel(ctrl, f"j11s0_{ctrl}_{t}", cur), J.score_sel(ctrl, f"j11s1_{ctrl}_{t}", text)
        return (text if c1 <= c0 else cur), dict(start_sel=c0, ga_sel=c1)
    if ctrl == "NN":
        import job10 as T
        T.J.OV = J.OV
        os.environ["J11_TAG"] = t
        T.cmd_nn(["base"], type("A", (), {"episodes": 20, "gens": 15, "trials": 10})())  # writes steer_speed/model_nn_base.txt
        text = open(os.path.join(T.OUT, "model_nn_base.txt")).read()
        info = json.load(open(os.path.join(T.OUT, "nn_base.json")))["info"]
        for f in ("model_nn_base.txt", "nn_base.json"):  # not JOB 10's result
            os.remove(os.path.join(T.OUT, f))
        return text, info
    import nnmap_variants as N
    base_ov = N.overrides
    N.overrides = lambda name: merge(base_ov(name), tov)
    N.train("base", type("A", (), {"iters": 6, "episodes": 4, "es_gens": 30, "seed": 11})())
    text, info = open(os.path.join(N.MODELS, "base.txt")).read(), json.load(open(os.path.join(N.MODELS, "base.json")))
    for f in ("base.txt", "base.json"):  # not JOB 7's result
        os.remove(os.path.join(N.MODELS, f))
    return text, info


def main():
    ctrl, t = sys.argv[1], sys.argv[2]
    t0 = time.time()
    model, info = train(ctrl, t)
    tov = timing_ov(t)
    res = C.evaluate(ctrl, f"j11f_{ctrl}_{t}", model, tov, trials=10)
    sp = {}
    for v in SPEEDS:
        r = C.evaluate(ctrl, f"j11v_{ctrl}_{t}_{v}", model, merge(tov, virt(v)), trials=5, mults=(1.0,))
        sp[v] = (r[1.0]["crash"], r[1.0]["speed"])
    safe = max([v for v in SPEEDS if sp[v][0] <= sp[SPEEDS[0]][0] + 5.0] or [SPEEDS[0]])
    keys = ("crash", "std", "ci", "n", "finish_s", "speed", "he_std", "lat_std", "seeds", "sat_cmd")
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, f"model_{ctrl}_{t}.txt"), "w").write(model)
    json.dump({"res": {f"{m:g}": {k: res[m][k] for k in keys} for m in C.MULTS}, "speeds": {str(v): sp[v] for v in SPEEDS},
               "max_safe_speed": safe, "train": info, "minutes": round((time.time() - t0) / 60, 1)},
              open(os.path.join(OUT, f"{ctrl}_{t}.json"), "w"), indent=1, default=str)
    print(C.summary_line(f"{ctrl} {t}", res), f"| wobble he {res[1.0]['he_std']:.2f} lat {res[1.0]['lat_std']:.1f} | safe {safe}", sp, flush=True)


if __name__ == "__main__":
    main()
