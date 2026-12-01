#!/usr/bin/env python3
"""nnmap_sharp.py - teach NN-map sharp turns like the real track (15 Nov photo: 70-110 deg corners, a ~120 deg bend).

    python tools/exp/nnmap_sharp.py run [HOLD] [full]   # HOLD = tof_glitch_max_hold_s (default 2.0, the trained value)

    cs24 (15 Nov, user): like c24 but the x4 centring reward ONLY on straight tracks (centre line turns < 10 deg in
         total, found from the track files); curves and sharp turns keep the normal weight 6
    c24  (15 Nov, user): after the imitation, evolution strategies with the centring reward x4 (center_weight 24,
         sigma 0.15) and centring-aware checkpoints (--sel-centre 1), for ES_SECONDS (default 2 h: GitHub's 6 h cap)
    full (15 Nov, user): also horseshoe turns (165 / 180 deg, the tightest drivable U) and EVERY sharp track driven
    both ways (tools/gen_reversed_tracks.py: start <-> end), so left and right, entry and exit are all seen.

1. Generates sharp-turn tracks into tracks/ (this checkout only): one turn of 60 / 75 / 90 / 105 / 120 / 135 / 150 deg
   at the tightest drivable radius (0.22 m), left and right, corridors 20 and 22 cm; S-bends of two 90 deg turns.
   Geometries the body cannot pass are skipped (gen_narrow_tracks checks the sweep).
   HELD OUT (never trained on, the honest test): every *_105_* and *_135_* track and the 22 cm S-bend.
2. Fine-tunes the run25 NN-map (the firmware's model) at the run25 clocks (68 ms) by DAgger, with the usual training
   tracks + the new sharp ones.
3. Evaluates baseline vs new, 20 runs per track: on the sharp tracks (trained / held out) and on all usual tracks.
Results: docs/results/nnmap_sharp/hold<HOLD>.md, the model hold<HOLD>.txt, the log.
"""
import os
import random
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "scripts"))
sys.path.insert(0, os.path.join(ROOT, "scripts", "tune"))
import gen_narrow_tracks as g  # noqa: E402
import tune  # noqa: E402

OUT = os.path.join(ROOT, "results", "nnmap_sharp")
BASE = os.path.join(ROOT, "sim", "NNMap", "best_nnmap_model_run25.txt")
TEACHER = ["--t-ref", "0.11", "--t-look", "0.04"]
# PLAN=1 (env): the planning teacher (NNMap/Teacher.hpp, 15 Nov) with centring 3: in sim at 68 ms it crashes 1.2 %
# on the sharp + horseshoe tracks (old teacher 10 %) and 5.5 % on the usual ones (9.1 %), centre 4.5-6 mm.
if os.environ.get("PLAN") == "1":
    TEACHER = TEACHER + ["--t-plan", "1", "--t-centre", os.environ.get("PLAN_CENTRE", "3.0")]
SCRATCH = os.environ.get("SCRATCH") == "1"  # DAgger from scratch instead of from the run25 model


def make_tracks(full=False):
    made = []
    for W in (0.20, 0.22):
        w = int(round(W * 100))
        R = max(0.22, g.rc_min(W, 0.010))
        for ang in (60, 75, 90, 105, 120, 135, 150) + ((165, 180) if full else ()):
            for s, side in ((1, "l"), (-1, "r")):
                nm = f"sx_{ang}_{side}_{w}"
                try:
                    g.write_track(nm, g.Path(W).straight(0.7).arc(s * ang, R, margin=0.010).straight(0.9), False, {},
                                  random.Random(7700 + ang * 3 + w + s), False)
                    made.append(nm)
                except BaseException as e:  # not drivable: skipped
                    print("skip", nm, str(e)[-80:])
        for s, side in ((1, "lr"), (-1, "rl")):
            nm = f"sx_s90_{side}_{w}"
            try:
                g.write_track(nm, g.Path(W).straight(0.6).arc(s * 90, R, margin=0.010).straight(0.35)
                              .arc(-s * 90, R, margin=0.010).straight(0.7), False, {}, random.Random(7800 + w + s), False)
                made.append(nm)
            except BaseException as e:
                print("skip", nm, str(e)[-80:])
    if full:  # every track also from its end back to its start
        import gen_reversed_tracks as gr
        for nm in list(made):
            r, why = gr.reverse(nm)
            if r:
                made.append(r)
            else:
                print("no reverse for", nm, why)
    held = [t for t in made if "_105_" in t or "_135_" in t or "_165_" in t or t.startswith("sx_s90_") and "_22" in t]
    return [t for t in made if t not in held], held


def straight_tracks(names, max_turn_deg=10.0):
    """Tracks whose centre line turns less than max_turn_deg in total (sum of |heading changes| along it)."""
    import math
    out = []
    for n in names:
        try:
            pts = [tuple(map(float, l.split()[1:3])) for l in open(os.path.join(ROOT, "tracks", n + ".track")) if l.startswith("center ")]
        except OSError:
            continue
        if len(pts) < 3:
            continue
        hd = [math.atan2(b[1] - a[1], b[0] - a[0]) for a, b in zip(pts, pts[1:]) if math.hypot(b[0] - a[0], b[1] - a[1]) > 1e-6]
        turn = sum(abs(math.remainder(b - a, 2 * math.pi)) for a, b in zip(hd, hd[1:]))
        if math.degrees(turn) < max_turn_deg:
            out.append(n)
    return out


def cfg(hold, train=None):
    o = {"sim_config.txt": {"control_period_s": "0.068"},
         "error_params.txt": {"steer_max_step": "0.03", "tof_latency_jitter_s": "0.044", "tof_glitch_max_hold_s": hold}}
    if train:
        o["sim_config.txt"]["train_tracks"] = ", ".join(train)
    return o


def evaluate(exe, model, tracks, hold, tag, log):
    d = tune.workdir("NNMap", "sh_eval_" + tag, cfg(hold))
    shutil.copy(model, os.path.join(d, "best_nnmap_model.txt"))
    p = subprocess.run([exe, "--phase", "eval", "--trials", os.environ.get("EVAL_TRIALS", "20"), "--tracks", ",".join(tracks),
                        "--model", "best_nnmap_model.txt"], cwd=d, capture_output=True, text=True,
                       env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    open(log, "a").write(p.stdout + p.stderr)
    t = re.search(r"TOTAL crash (\d+)/(\d+) = ([\d.]+) %", p.stdout)
    c = re.search(r"CENTRE mean \|err\| ([\d.]+) mm", p.stdout)
    return (t.group(3) if t else "?"), (c.group(1) if c else "?")


def main():
    if len(sys.argv) < 2 or sys.argv[1] != "run":
        sys.exit(__doc__)
    hold = sys.argv[2] if len(sys.argv) > 2 else "2.0"
    full = "full" in sys.argv[3:]
    c24 = "c24" in sys.argv[3:] or "cs24" in sys.argv[3:]
    straight_only = "cs24" in sys.argv[3:]
    os.makedirs(OUT, exist_ok=True)
    tag = ("plan_" if os.environ.get("PLAN") == "1" else "") + ("scratch_" if SCRATCH else "") + f"hold{hold}" + ("_full" if full else "") + (("_cs24" if straight_only else "_c24") if c24 else "")
    log = os.path.join(OUT, tag + ".log")
    t0 = time.time()
    sharp_train, sharp_held = make_tracks(full)
    usual_train, usual_held = tune.track_sets("NNMap")
    exe = tune.build_train("NNMap")
    d = tune.workdir("NNMap", "sh_train", cfg(hold, usual_train + sharp_train))
    shutil.copy(BASE, os.path.join(d, "start.txt"))
    p = subprocess.run([exe, "--phase", "dagger", "--resume", "none" if SCRATCH else "start.txt", "--iters", "6", "--episodes", "8", "--rec-every", "1",
                        "--cap", "700000", "--seed", "21", "--out", "out.txt"] + TEACHER, cwd=d, capture_output=True, text=True,
                       env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
    open(log, "a").write(p.stdout + p.stderr)
    print(p.stdout[-2000:], flush=True)
    model = os.path.join(d, "out.txt") if os.path.exists(os.path.join(d, "out.txt")) else BASE
    if c24:  # stage 2: heavy centring reward, keep a checkpoint that centres better at no more crashes
        ov = cfg(hold, usual_train + sharp_train)
        if straight_only:
            st = straight_tracks(usual_train + sharp_train)
            print(f"straight tracks ({len(st)}): {', '.join(st)}", flush=True)
            open(log, "a").write(f"straight tracks ({len(st)}): {', '.join(st)}\n")
            ov["sim_config.txt"].update({"center_weight_straight": "24", "center_straight_tracks": ", ".join(st)})
        else:
            ov["sim_config.txt"].update({"center_weight": "24", "center_sigma_frac": "0.15"})
        d2 = tune.workdir("NNMap", "sh_es", ov)
        shutil.copy(model, os.path.join(d2, "start.txt"))
        p = subprocess.run([exe, "--phase", "es", "--resume", "start.txt", "--gens", "1000000", "--seconds",
                            os.environ.get("ES_SECONDS", "7200"), "--crash-extra", "3000", "--eval-every", "10",
                            "--eval-trials", "4", "--sel-centre", "1", "--seed", "22", "--out", "out.txt"],
                           cwd=d2, capture_output=True, text=True, env=dict(os.environ, OMP_NUM_THREADS=tune.THREADS))
        open(log, "a").write(p.stdout + p.stderr)
        print(p.stdout[-1500:], flush=True)
        if os.path.exists(os.path.join(d2, "out.txt")):
            model = os.path.join(d2, "out.txt")
    dst = os.path.join(OUT, tag + ".txt")
    shutil.copy(model, dst)
    sets = (("sharp, trained on", sharp_train), ("sharp, HELD OUT", sharp_held), ("usual tracks (train + held-out)", usual_train + usual_held))
    L = [f"# NN-map on sharp turns (glitch hold {hold} s{', horseshoes + both directions' if full else ''}{(', + ES centring x4 on straight tracks only' if straight_only else ', + ES centring x4') if c24 else ''})", "",
         f"DAgger from the run25 model at the run25 clocks, usual training tracks + {len(sharp_train)} sharp ones; {time.time() - t0:.0f} s.",
         f"Held-out sharp tracks: {', '.join(sharp_held)}. 20 runs per track, measured noise.", "",
         "| tracks | n | baseline crash % | new crash % | baseline centre mm | new centre mm |", "|---|---|---|---|---|---|"]
    for lab, ts in sets:
        b = evaluate(exe, BASE, ts, hold, "b" + str(len(L)), log)
        n = evaluate(exe, dst, ts, hold, "n" + str(len(L)), log)
        L.append(f"| {lab} | {len(ts)} | {b[0]} | {n[0]} | {b[1]} | {n[1]} |")
        print(L[-1], flush=True)
    open(os.path.join(OUT, tag + ".md"), "w").write("\n".join(L) + "\n")
    print("\n".join(L))


if __name__ == "__main__":
    main()
