#!/usr/bin/env python3
"""BONUS/run_bonus.py - "what if the robot had two more ToF sensors, at 90 deg left and right?" (15 Nov 2026, for fun)

    python3 BONUS/run_bonus.py              # train the 5-sensor NN-map, benchmark it against the firmware's NN-map

Everything of this experiment lives in BONUS/ and changes nothing in the project:
  BONUS/NNMap5/      the NN-map simulator + trainer, copied, with
                       * nnmap5.h: S = 5 sensors (the 3 real ones + 90 deg right / left on the body edges, x 6 cm ahead
                         of the axle, y +-7 cm), the network sees 5 points per tick in its map
                       * Robot.hpp: the two side readings simulated with the same noise and reading age (no glitch
                         filter: they only feed NN-map); safety logic, emergency, glitch filter: the 3 real sensors
                       * built deeper: per-point 24-24, head 32-32-16 (main NN-map: 16-16 / 24-16)
  BONUS/tracks/      the big test tracks (gen_big_tracks.py): ~12 m, widths 0.19-0.40 m, turns 30-180 deg both
                     ways at the tightest drivable radius, each also reversed. TEST ONLY.
  BONUS/results/     benchmark.md, the model, the log.

Training (robot's clocks: 68 ms tick, 0.03 wheel step, 44 ms reading-age spread, glitch hold 2 s): the usual training
tracks + the sharp-turn tracks of tools/exp/nnmap_sharp.py full (60-180 deg incl. horseshoes, both directions);
DAgger from scratch (teacher t-ref 0.11 / look 0.04), then ES with the x4 centring reward on straight tracks only and
centring-aware checkpoints, for ES_SECONDS. Benchmark: 20 runs per track, measured noise, the firmware's 3-sensor
NN-map (NNMap/best_nnmap_model_run25.txt, main simulator) vs the 5-sensor one, on: usual tracks / sharp held-out /
the big tracks.
"""
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
B = os.path.join(ROOT, "BONUS")
OUT = os.path.join(B, "results")
sys.path.insert(0, os.path.join(ROOT, "tools", "exp"))
sys.path.insert(0, os.path.join(ROOT, "tools", "tune"))
import nnmap_sharp as S  # noqa: E402
import tune  # noqa: E402

DEEP = ["-DNNMAP_H1=24", "-DNNMAP_H2=24", "-DNNMAP_G1=32", "-DNNMAP_G2=32", "-DNNMAP_GX=16"]
TEACHER = ["--t-ref", "0.11", "--t-look", "0.04"]
ROBOT = {"control_period_s": "0.068"}
ERR = {"steer_max_step": "0.03", "tof_latency_jitter_s": "0.044", "tof_glitch_max_hold_s": "2.0"}
ENV = dict(os.environ, OMP_NUM_THREADS=tune.THREADS)


def build5(src="NNMap5"):
    """src NNMap5 (5 sensors) or ../NNMap (the project's 3-sensor simulator), both with the deeper network."""
    exe = os.path.join(tune.WORK, "bin", "train_" + os.path.basename(src) + "_deep" + tune.EXE)
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    subprocess.run(["g++", "-std=c++17", "-O3", "-fopenmp", "-I.", "-I" + os.path.join(ROOT, "tools", "tune", "xlsx_stub")] + DEEP
                   + ["train.cpp", "-o", exe], cwd=os.path.join(B, src), check=True)
    return exe


def fair(n):
    """FAIR=3 / FAIR=5 (16 Nov, user: "extra info can't make it worse"): the SAME recipe for both robots, only the
    sensor count differs: same deeper network, planning teacher (centring 3), DAgger from scratch, no centring ES,
    same tracks and seeds. Writes results/fair_<n>.md + fair_<n>_model.txt."""
    log = os.path.join(OUT, f"fair_{n}.log")
    t0 = time.time()
    sharp_train, sharp_held = S.make_tracks(True)
    usual_train, usual_held = tune.track_sets("NNMap")
    big = sorted(f[:-6] for f in os.listdir(os.path.join(B, "tracks")) if f.endswith(".track"))
    src = os.path.join(B, "NNMap5") if n == 5 else os.path.join(ROOT, "NNMap")
    exe = build5("NNMap5" if n == 5 else "../NNMap")
    d = workdir(f"fair{n}", src, {"train_tracks": ", ".join(usual_train + sharp_train)})
    run(exe, d, ["--phase", "dagger", "--resume", "none", "--iters", os.environ.get("DAGGER_ITERS", "10"),
                 "--episodes", os.environ.get("DAGGER_EPISODES", "10"), "--rec-every", "1", "--cap", "1200000", "--seed", "55",
                 "--out", "m.txt"] + TEACHER + ["--t-plan", "1", "--t-centre", "3.0"], log)
    dst = os.path.join(OUT, f"fair_{n}_model.txt")
    shutil.copy(os.path.join(d, "m.txt"), dst)
    L = [f"# Fair test, {n} sensors", "", f"Deeper net, planning teacher c3, DAgger from scratch, no ES; {time.time() - t0:.0f} s. 20 runs per track.", "",
         "| tracks | n | crash % | mean finish s | centre mm |", "|---|---|---|---|---|"]
    per = {}
    for lab, ts in (("usual tracks (train + held-out)", usual_train + usual_held), ("sharp turns, HELD OUT", sharp_held), ("BIG tracks", big)):
        r = evaluate(exe, src, dst, ts, f"f{n}_{len(L)}", log)
        L.append(f"| {lab} | {len(ts)} | {r[0]} | {r[1]} | {r[2]} |")
        per.update(r[3])
    L += ["", "| big track | crashes / runs |", "|---|---|"] + [f"| {t} | {per[t][0]}/{per[t][1]} |" for t in big if t in per]
    open(os.path.join(OUT, f"fair_{n}.md"), "w").write("\n".join(L) + "\n")
    print("\n".join(L))


def workdir(name, src_dir, extra=None):
    """Config files of src_dir + a tracks/ folder with the project's tracks AND BONUS/tracks."""
    d = os.path.join(tune.WORK, "bonus", name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(os.path.join(d, "tracks"))
    for f in os.listdir(src_dir):
        if f.endswith(".txt"):
            shutil.copy(os.path.join(src_dir, f), d)
    for td in (os.path.join(ROOT, "tracks"), os.path.join(B, "tracks")):
        for f in os.listdir(td):
            if f.endswith(".track"):
                shutil.copy(os.path.join(td, f), os.path.join(d, "tracks", f))
    for k, v in ROBOT.items():
        tune.set_key(os.path.join(d, "sim_config.txt"), k, v)
    for k, v in ERR.items():
        tune.set_key(os.path.join(d, "error_params.txt"), k, v)
    for k, v in (extra or {}).items():
        tune.set_key(os.path.join(d, "sim_config.txt"), k, v)
    return d


def run(exe, d, args, log):
    p = subprocess.run([exe] + args, cwd=d, capture_output=True, text=True, env=ENV)
    open(log, "a").write(f"\n+ {' '.join(args)}\n" + p.stdout + p.stderr)
    print(p.stdout[-1500:], flush=True)
    return p.stdout


def evaluate(exe, src_dir, model, tracks, tag, log):
    d = workdir("eval_" + tag, src_dir)
    shutil.copy(model, os.path.join(d, "best_nnmap_model.txt"))
    out = run(exe, d, ["--phase", "eval", "--trials", os.environ.get("EVAL_TRIALS", "20"), "--tracks", ",".join(tracks),
                       "--model", "best_nnmap_model.txt", "--max-s", "400"], log)
    t = re.search(r"TOTAL crash (\d+)/(\d+) = ([\d.]+) %, finished (\d+), mean finish ([\d.]+) s", out)
    c = re.search(r"CENTRE mean \|err\| ([\d.]+) mm", out)
    per = {m.group(1): (int(m.group(2)), int(m.group(3))) for m in re.finditer(r"^\s+(\S+)\s+crash\s+(\d+)/(\d+)", out, re.M)}
    return (t.group(3) if t else "?", t.group(5) if t else "?", c.group(1) if c else "?", per)


def main():
    os.makedirs(OUT, exist_ok=True)
    if os.environ.get("FAIR"):
        return fair(int(os.environ["FAIR"]))
    log = os.path.join(OUT, "bonus.log")
    t0 = time.time()
    sharp_train, sharp_held = S.make_tracks(True)  # into tracks/ of this (throw-away) checkout
    usual_train, usual_held = tune.track_sets("NNMap")
    big = sorted(f[:-6] for f in os.listdir(os.path.join(B, "tracks")) if f.endswith(".track"))
    exe5 = build5()
    exe3 = tune.build_train("NNMap")
    src5 = os.path.join(B, "NNMap5")
    # 1. imitation from scratch
    d = workdir("train", src5, {"train_tracks": ", ".join(usual_train + sharp_train)})
    run(exe5, d, ["--phase", "dagger", "--resume", "none", "--iters", os.environ.get("DAGGER_ITERS", "6"), "--episodes", os.environ.get("DAGGER_EPISODES", "8"), "--rec-every", "1",
                  "--cap", "900000", "--seed", "55", "--out", "dagger.txt"] + TEACHER, log)
    model = os.path.join(d, "dagger.txt")
    # 2. ES: x4 centring on straight tracks only, centring-aware checkpoints
    st = S.straight_tracks(usual_train + sharp_train)
    d2 = workdir("es", src5, {"train_tracks": ", ".join(usual_train + sharp_train), "center_weight_straight": "24",
                              "center_straight_tracks": ", ".join(st)})
    shutil.copy(model, os.path.join(d2, "start.txt"))
    run(exe5, d2, ["--phase", "es", "--resume", "start.txt", "--gens", "1000000", "--seconds", os.environ.get("ES_SECONDS", "14400"),
                   "--crash-extra", "3000", "--eval-every", "10", "--eval-trials", "4", "--sel-centre", "1", "--seed", "56",
                   "--out", "es.txt"], log)
    if os.path.exists(os.path.join(d2, "es.txt")):
        model = os.path.join(d2, "es.txt")
    dst = os.path.join(OUT, "nnmap5_model.txt")
    shutil.copy(model, dst)
    base = os.path.join(ROOT, "NNMap", "best_nnmap_model_run25.txt")
    L = ["# BONUS benchmark: NN-map with 5 ToF sensors (+90 deg left / right) vs the firmware's 3-sensor NN-map", "",
         f"68 ms tick, measured noise, glitch hold 2 s, 20 runs per track; {time.time() - t0:.0f} s in total.",
         "5-sensor: deeper (per-point 24-24, head 32-32-16), DAgger from scratch on the usual + sharp-turn tracks, then ES with "
         "x4 centring on straight tracks. 3-sensor: NNMap/best_nnmap_model_run25.txt (the firmware's, trained on sharp turns).",
         f"Big test tracks (never trained on): {', '.join(big)}", "",
         "| tracks | n | 3-sensor crash % | 5-sensor crash % | 3-sensor mean finish s | 5-sensor mean finish s | 3-sensor centre mm | 5-sensor centre mm |",
         "|---|---|---|---|---|---|---|---|"]
    per_big = []
    for lab, ts in (("usual tracks (train + held-out)", usual_train + usual_held), ("sharp turns, HELD OUT", sharp_held),
                    ("BIG tracks (all turns 30-180 deg, widths 0.19-0.40 m)", big)):
        a = evaluate(exe3, os.path.join(ROOT, "NNMap"), base, ts, "b3_" + str(len(L)), log)
        b = evaluate(exe5, src5, dst, ts, "b5_" + str(len(L)), log)
        L.append(f"| {lab} | {len(ts)} | {a[0]} | {b[0]} | {a[1]} | {b[1]} | {a[2]} | {b[2]} |")
        print(L[-1], flush=True)
        if ts is big:
            per_big = [(t, a[3].get(t), b[3].get(t)) for t in big]
    L += ["", "Big tracks one by one (crashes / runs):", "", "| track | 3-sensor | 5-sensor |", "|---|---|---|"]
    L += [f"| {t} | {x[0]}/{x[1] if x else '?'} | {y[0]}/{y[1] if y else '?'} |" if x and y else f"| {t} | ? | ? |" for t, x, y in per_big]
    open(os.path.join(OUT, "benchmark.md"), "w").write("\n".join(L) + "\n")
    print("\n".join(L))


if __name__ == "__main__":
    main()
