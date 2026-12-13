# gpu_kernel.py - runs ON KAGGLE with a GPU (kaggle-train.yml with gpu_bench = true). Trains nothing.
#
# 1. correctness: the batched simulator (gpu/sim.py, CUDA) and the C++ benchmark (tools/tune evalrun) drive the same
#    scenarios (all tracks, 0x and 1x noise, 20 trials); per track: crashes and mean finish time side by side.
# 2. speed: gpu/bench_speed.py at batch sizes up to 300 000 episodes vs the C++ simulator's us per episode-step.
# Report: /kaggle/working/results/gpu_bench.txt (the fetch workflow prints it).
import glob
import json
import os
import subprocess
import sys
import time

def sh(cmd, check=False):
    print("+", cmd, flush=True)
    return subprocess.run(cmd, shell=True, check=check, capture_output=True, text=True)

src = glob.glob("/kaggle/input/**/repo.tar.gz", recursive=True)
if not src:
    sys.exit("code dataset str-robot-src not attached")
os.makedirs("repo", exist_ok=True)
sh(f"tar -xzf {src[0]} -C repo", check=True)
os.chdir("repo")
os.makedirs("/kaggle/working/results", exist_ok=True)
rep = open("/kaggle/working/results/gpu_bench.txt", "w")
def say(s):
    print(s, flush=True); rep.write(s + "\n"); rep.flush()

say(sh("nvidia-smi --query-gpu=name,memory.total --format=csv,noheader").stdout.strip() or "no GPU visible")
say(sh("nproc").stdout.strip() + " CPU cores")
sc = "/kaggle/working/sc"
os.makedirs(sc, exist_ok=True)
r = sh("cd NN && g++ -std=c++17 -O2 -I. -I../firmware/shared_with_simulator ../gpu/scenarios.cpp -o /kaggle/working/scen")
say(r.stderr[-2000:])
say(sh(f"cd NN && /kaggle/working/scen {sc} --tracks all --trials 20 --mults 0,1").stdout.strip())

# C++ reference
t = time.time()
cpp = sh("""cd /kaggle/working/repo && python3 -c "
import sys, json; sys.path.insert(0, 'tools/tune'); import tune
d = tune.workdir('NN', 'gpucmp'); rows, _ = tune.run('NN', d, 'all', 20, (0.0, 1.0))
print(json.dumps({k[0] + '|' + str(k[1]): v for k, v in rows.items()}))" """)
cpp_s = time.time() - t
try:
    C = json.loads(cpp.stdout.strip().splitlines()[-1])
except Exception:
    say("C++ reference failed: " + cpp.stderr[-2000:]); C = {}
# GPU
t = time.time()
gp = sh(f"cd NN && python3 ../gpu/sim.py {sc} best_robot_model.txt --device cuda --chunk 100000")
gpu_s = time.time() - t
G = {}
for ln in gp.stdout.splitlines():
    if ln.startswith("R,"):
        _, tr, m, n, c, f, tt = ln.split(","); G[f"{tr}|{float(m)}"] = (int(n), int(c), int(f), float(tt))
say(gp.stderr[-1500:])
say(f"\nC++ evalrun {cpp_s:.1f} s, GPU sim {gpu_s:.1f} s (same {sum(v[0] for v in C.values()) if C else '?'} episodes)")
tc = gc = tn = 0
say("track|noise: C++ crashes / finish s  vs  GPU crashes / finish s")
for k in sorted(C):
    n, c, f, tt = C[k]; gn, gc_, gf, gt = G.get(k, (0, -1, 0, 0))
    tc += c; gc += max(gc_, 0); tn += n
    say(f"  {k:28} {c:3d}/{n} {tt:6.2f}   {gc_:3d}/{gn} {gt:6.2f}" + ("   <-- differs" if abs(c - gc_) >= 3 else ""))
if tn:
    say(f"TOTAL crashes: C++ {100 * tc / tn:.1f} %, GPU {100 * gc / tn:.1f} %")
say("\nspeed (C++: ~2 us per episode-step on 4 threads):")
say(sh(f"python3 gpu/bench_speed.py {sc} NN/best_robot_model.txt --device cuda --sizes 1000,10000,100000,300000").stdout)
rep.close()
