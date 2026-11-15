#!/usr/bin/env python3
"""pid_sharp.py - can PID drive sharp turns? (15 Nov 2026, user: "let us see if we can really do it with PID")

    python tools/exp/pid_sharp.py run [resume]

Same sharp tracks as tools/exp/nnmap_sharp.py full: one turn of 60-180 deg (incl. 165 / 180 deg horseshoes) at the
tightest drivable radius, S-bends, corridors 20 / 22 cm, every track also driven end-to-start. HELD OUT (never trained
on): the 105 / 135 / 165 deg turns and the 22 cm S-bends, both directions. Robot settings: 68 ms tick, 0.03 m/s wheel
step, 44 ms reading-age spread, glitch hold 2 s (the firmware's).

Trains PID on the usual training tracks + the sharp ones with tools/train.py PID (grid over Kp/Ki/Kd + cruise speed,
then GA; with "resume": GA from the committed model only), then compares the committed PID and the new one, 20 runs
per track at measured noise, on: sharp trained / sharp held out / usual tracks.
Results: docs/results/pid_sharp/pid_sharp.md, the model pid_sharp.txt, the log.
"""
import os
import shutil
import subprocess
import sys
import time

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "exp"))
sys.path.insert(0, os.path.join(ROOT, "tools", "tune"))
import nnmap_sharp as S  # noqa: E402  (the same sharp tracks)
import tune  # noqa: E402

OUT = os.path.join(ROOT, "docs", "results", "pid_sharp")
ROBOT = {"sim_config.txt": {"control_period_s": "0.068"},
         "error_params.txt": {"steer_max_step": "0.03", "tof_latency_jitter_s": "0.044", "tof_glitch_max_hold_s": "2.0"}}


def crash(model_text, tracks, tag):
    d = tune.workdir("PID", "ps_" + tag, ROBOT, model_text)
    rows, _ = tune.run("PID", d, ",".join(tracks), int(os.environ.get("EVAL_TRIALS", "20")), (1.0,))
    return tune.crash_pct(rows, 1.0, tracks)


def main():
    if len(sys.argv) < 2 or sys.argv[1] != "run":
        sys.exit(__doc__)
    resume = "resume" in sys.argv[2:]
    os.makedirs(OUT, exist_ok=True)
    log = os.path.join(OUT, "pid_sharp.log")
    t0 = time.time()
    sharp_train, sharp_held = S.make_tracks(True)
    usual_train, usual_held = tune.track_sets("PID")
    model_path = os.path.join(ROOT, "PID", tune.MODEL["PID"])
    before = open(model_path).read()
    # train on the usual + sharp tracks at the robot's settings (this checkout only)
    for f, kv in ROBOT.items():
        for k, v in kv.items():
            tune.set_key(os.path.join(ROOT, "PID", f), k, v)
    tune.set_key(os.path.join(ROOT, "PID", "sim_config.txt"), "train_tracks", ", ".join(usual_train + sharp_train))
    args = [sys.executable, "tools/train.py", "PID", "--gens", os.environ.get("TRAIN_GENS", "60")] + (["--resume"] if resume else [])
    with open(log, "a") as f:
        p = subprocess.run(args, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        f.write(p.stdout)
    print(p.stdout[-3000:], flush=True)
    after = open(model_path).read()
    open(os.path.join(OUT, "pid_sharp.txt"), "w").write(after)
    sets = (("sharp, trained on", sharp_train), ("sharp, HELD OUT", sharp_held), ("usual tracks (train + held-out)", usual_train + usual_held))
    L = ["# PID on sharp turns", "",
         f"tools/train.py PID{' --resume' if resume else ''} on the usual + {len(sharp_train)} sharp tracks at 68 ms, glitch hold 2 s; "
         f"{time.time() - t0:.0f} s. 20 runs per track, measured noise.",
         f"Held out: {', '.join(sharp_held)}", "",
         "| tracks | n | committed PID crash % | sharp-trained PID crash % |", "|---|---|---|---|"]
    for i, (lab, ts) in enumerate(sets):
        L.append(f"| {lab} | {len(ts)} | {crash(before, ts, f'b{i}'):.1f} | {crash(after, ts, f'a{i}'):.1f} |")
        print(L[-1], flush=True)
    L += ["", "Models:", "", "```", "committed:", before.strip(), "sharp-trained:", after.strip(), "```"]
    open(os.path.join(OUT, "pid_sharp.md"), "w").write("\n".join(L) + "\n")
    print("\n".join(L))


if __name__ == "__main__":
    main()
