#!/usr/bin/env python3
"""nnmap_center.py - make NN-map hold the middle of straight corridors without losing what it does well (15 Nov).

The run25 NN-map (NNMap/best_nnmap_model_run25.txt, the model in firmware/robot_fw_run25_nnmap) drives ~2 cm off the
centre line in the simulator too (CENTRE mean |err| 19.5 mm with 4 trials; real run 133: holds 1-2 cm left or right).
Every variant here starts FROM that model at the run25 clocks (68 ms tick) and only fine-tunes it:

    python tools/exp/nnmap_center.py run VARIANT     # fine-tune, then evaluate baseline + variant (20 runs / track)

    es_c12     evolution strategies on the NN reward with centring weight 12 (was 6), narrower (sigma 0.20 of the free
               half width, was 0.30)
    es_c24     same, centring weight 24, sigma 0.15
    dag_ref08  DAgger (imitation) resumed, teacher aims 8 cm ahead instead of 11 (pulls back to the middle sooner)
    xi_dag     NEW INPUTS (NNMAP_XI=2): side balance + both-walls flag into the head, zero-initialised from run25; DAgger
    xi_dag_es  same new inputs: DAgger, then es_c12
    xi_scratch same new inputs, trained from scratch like run25 (DAgger 6 x 8, seed 51)

Every trainer only saves a model that crashes no more than the starting model on the training tracks (DAgger: resumed
model is the bar; ES: checkpoint = fewest crashes). The report gives, for the baseline and the variant on all tracks
(training + held-out) at 0x and 1x noise: crash %, mean finish, and CENTRE (mean |centre error| on the ticks the robot
drives parallel to the track). A variant is worth flashing only if crash % is not worse AND the centre error is clearly
smaller. Results: docs/results/nnmap_center/<variant>.md and <variant>.txt (the model).
"""
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "tune"))
import tune  # noqa: E402

OUT = os.path.join(ROOT, "docs", "results", "nnmap_center")
BASE = os.path.join(ROOT, "NNMap", "best_nnmap_model_run25.txt")
RUN25 = {"sim_config.txt": {"control_period_s": "0.068"},
         "error_params.txt": {"steer_max_step": "0.03", "tof_latency_jitter_s": "0.044"}}
TEACHER = ["--t-ref", "0.11", "--t-look", "0.04"]  # tools/nnmap_run25.py
ES_SECONDS = int(os.environ.get("ES_SECONDS", str(7 * 3600)))  # Kaggle CPU sessions stop at 12 h


def cfg(extra):
    o = {k: dict(v) for k, v in RUN25.items()}
    o["sim_config.txt"].update(extra)
    return o


def es_args(seconds, sel=0):
    return ["--phase", "es", "--gens", "1000000", "--seconds", str(seconds), "--crash-extra", "3000", "--eval-every", "10", "--eval-trials", "4",
            "--sel-centre", str(sel)]


DAG = ["--phase", "dagger", "--iters", "6", "--episodes", "8", "--rec-every", "1", "--cap", "600000"]
XI = {"xi_dag": 2, "xi_dag_es": 2, "xi_scratch": 2, "xi_c24s": 2}  # topology variants: NNMAP_XI extra head inputs (side balance + flag)
V = {
    "es_c12":    [(cfg({"center_weight": "12", "center_sigma_frac": "0.20"}), lambda s: es_args(s))],
    "es_c24":    [(cfg({"center_weight": "24", "center_sigma_frac": "0.15"}), lambda s: es_args(s))],
    "dag_ref08": [(cfg({}), lambda s: DAG + ["--t-ref", "0.08", "--t-look", "0.04"])],
    # Round 2 (15 Nov): heavier centring, and ES checkpoints that keep a better-centred model (--sel-centre 1)
    "es_c24s":   [(cfg({"center_weight": "24", "center_sigma_frac": "0.15"}), lambda s: es_args(s, 1))],
    "es_c48s":   [(cfg({"center_weight": "48", "center_sigma_frac": "0.10"}), lambda s: es_args(s, 1))],
    "xi_c24s":   [(cfg({}), lambda s: DAG + TEACHER),  # the extra inputs (fewer crashes in round 1) + heavy centring
                  (cfg({"center_weight": "24", "center_sigma_frac": "0.15"}), lambda s: es_args(s, 1))],
    # Topology (the user's idea, like the point map itself): the head also gets the side balance (mean lateral
    # position of this tick's left and right hits = offset from the middle) and a both-walls-seen flag. Starts from
    # the run25 weights with ZERO weights on the new inputs (drives exactly like it at first), then:
    "xi_dag":     [(cfg({}), lambda s: DAG + TEACHER)],                                   # imitation
    "xi_dag_es":  [(cfg({}), lambda s: DAG + TEACHER),                                    # imitation, then ES c12
                   (cfg({"center_weight": "12", "center_sigma_frac": "0.20"}), lambda s: es_args(s))],
    "xi_scratch": [(cfg({}), lambda s: ["--phase", "dagger", "--iters", "6", "--episodes", "8", "--rec-every", "1",
                                        "--cap", "600000", "--resume", "none", "--seed", "51"] + TEACHER)],  # from scratch, as run25 was
}


def build(xi):
    """The trainer, with NNMAP_XI extra head inputs when xi > 0 (default build otherwise)."""
    if not xi:
        return tune.build_train("NNMap")
    exe = os.path.join(tune.WORK, "bin", f"train_NNMap_xi{xi}" + tune.EXE)
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    src = os.path.join(ROOT, "NNMap", "train.cpp")
    return tune._build_if_changed(exe, tune._deps("NNMap", src), ["g++", "-std=c++17", "-O3", "-fopenmp", "-I.",
                                  "-I" + os.path.join(ROOT, "tools", "tune", "xlsx_stub"), f"-DNNMAP_XI={xi}", "train.cpp",
                                  "-o", exe], os.path.join(ROOT, "NNMap"))


def widen(src, dst, xi):
    """run25 model -> the same network with xi extra head inputs whose weights are 0 (identical outputs)."""
    toks = open(src).read().split()
    hdr = toks[:9]  # topology nnmap K FI H1 H2 G1 G2 NO
    K, FI, H1, H2, G1, G2, NO = map(int, hdr[2:9])
    i = 9
    w = []
    while toks[i] != "map":
        w.append(toks[i]); i += 1
    HI = 2 * H2 + 2
    at = FI * H1 + H1 + H1 * H2 + H2 + HI * G1  # end of g1's existing rows
    w = w[:at] + ["0"] * (xi * G1) + w[at:]
    with open(dst, "w") as f:
        f.write(" ".join(hdr) + f" xi {xi}\n")
        for k in range(0, len(w), 16):
            f.write(" ".join(w[k:k + 16]) + "\n")
        f.write(" ".join(toks[i:]) + "\n")


def sh(exe, d, args, log):
    env = dict(os.environ, OMP_NUM_THREADS=tune.THREADS)
    print("+", " ".join([os.path.basename(exe)] + args), flush=True)
    with open(log, "a") as f:
        p = subprocess.run([exe] + args, cwd=d, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        f.write(p.stdout)
    print(p.stdout[-1500:], flush=True)
    return p.stdout


def evaluate(exe, model, name, log):
    rows = []
    for mult in ("1",):  # the trainer's eval runs at the configured (measured, 1x) noise
        d = tune.workdir("NNMap", f"c_eval_{name}_{mult}", cfg({}))
        shutil.copy(model, os.path.join(d, "best_nnmap_model.txt"))
        out = sh(exe, d, ["--phase", "eval", "--trials", os.environ.get("EVAL_TRIALS", "20"), "--tracks", "all", "--model", "best_nnmap_model.txt"], log)
        t = re.search(r"TOTAL crash (\d+)/(\d+) = ([\d.]+) %, finished (\d+), mean finish ([\d.]+) s", out)
        c = re.search(r"CENTRE mean \|err\| ([\d.]+) mm, rms ([\d.]+) mm", out)
        rows.append((mult, t.group(3) if t else "?", t.group(5) if t else "?", c.group(1) if c else "?", c.group(2) if c else "?"))
    return rows


def main():
    if len(sys.argv) < 3 or sys.argv[1] != "run" or sys.argv[2] not in V:
        sys.exit(__doc__)
    name = sys.argv[2]
    os.makedirs(OUT, exist_ok=True)
    log = os.path.join(OUT, name + ".log")
    xi = XI.get(name, 0)
    exe = build(xi)
    base_exe = build(0)
    t0 = time.time()
    model = BASE
    if xi:
        model = os.path.join(OUT, name + "_start.txt")
        widen(BASE, model, xi)
    stages = V[name]
    for i, (ov, args) in enumerate(stages):
        left = ES_SECONDS - int(time.time() - t0)
        d = tune.workdir("NNMap", f"c_train_{name}_{i}", ov)
        shutil.copy(model, os.path.join(d, "start.txt"))
        a = args(max(600, left // (len(stages) - i)))
        if "--resume" not in a:
            a = a + ["--resume", "start.txt"]
        if "--seed" not in a:
            a = a + ["--seed", "15"]
        sh(exe, d, a + ["--out", "out.txt"], log)
        if os.path.exists(os.path.join(d, "out.txt")):
            model = os.path.join(d, "out.txt")
    last = model + ".last" if os.path.exists(model + ".last") else None  # ES: final weights besides the checkpoint
    dst = os.path.join(OUT, name + ".txt")
    shutil.copy(model, dst)
    base = evaluate(base_exe, BASE, "base_" + name, log)
    var = evaluate(exe, dst, name, log)
    lastrows = []
    if last:
        shutil.copy(last, os.path.join(OUT, name + "_last.txt"))
        lastrows = evaluate(exe, os.path.join(OUT, name + "_last.txt"), name + "_last", log)
    L = [f"# NN-map centring: {name}", "", f"Fine-tuned from best_nnmap_model_run25.txt at the run25 clocks; {time.time() - t0:.0f} s.",
         "All tracks (training + held-out), 20 runs per track, measured noise (1x). CENTRE = mean / rms |centre error| while parallel to the track.", "",
         "| model | noise | crash % | mean finish s | centre mean mm | centre rms mm |", "|---|---|---|---|---|---|"]
    for lab, rows in (("baseline run25", base), (name + " (checkpoint)", var), (name + " (final)", lastrows)):
        for m, cr, fin, cm, cr2 in rows:
            L.append(f"| {lab} | {m}x | {cr} | {fin} | {cm} | {cr2} |")
    open(os.path.join(OUT, name + ".md"), "w").write("\n".join(L) + "\n")
    print("\n".join(L))


if __name__ == "__main__":
    main()
