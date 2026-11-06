#!/usr/bin/env python3
"""gpu/bench_speed.py - how fast is the batched simulator (gpu/sim.py) at different batch sizes?

    python gpu/bench_speed.py SCENDIR NN/best_robot_model.txt [--steps 200] [--sizes 1000,10000,100000]

Prints milliseconds per step and microseconds per episode-step for each batch size (episodes are copies of the
scenarios in SCENDIR). Compare with the C++ simulator: ~2 us per episode-step on 4 CPU threads (tools/tune/evalrun,
measured 6 Nov 2026: 82 tracks x 2 noise levels x 20 trials in 2.7 s). The GPU only pays off where its us per
episode-step is clearly below that, i.e. for very large batches (large-population evolution strategies).
"""
import argparse
import json
import os
import sys
import time

import numpy as np
import torch

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sim  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("scendir"); ap.add_argument("model")
    ap.add_argument("--steps", type=int, default=200)
    ap.add_argument("--sizes", default="1000,10000,100000")
    ap.add_argument("--device", default="cuda" if torch.cuda.is_available() else "cpu")
    a = ap.parse_args()
    cfg = json.load(open(os.path.join(a.scendir, "config.json")))
    meta = json.load(open(os.path.join(a.scendir, "scen.json")))
    walls = torch.from_numpy(np.fromfile(os.path.join(a.scendir, "walls.bin"), dtype="float32")).view(-1, 4)
    model = sim.load_model(a.model)
    g = torch.Generator(device=a.device); g.manual_seed(1)
    print(f"device {a.device}" + (f" ({torch.cuda.get_device_name(0)})" if a.device == "cuda" else ""))
    for B in [int(x) for x in a.sizes.split(",")]:
        base = meta["scenarios"]
        scen = (base * (B // len(base) + 1))[:B]
        try:
            b = sim.Batch(cfg, scen, walls, model, a.device, g)
            with torch.no_grad():
                for s in range(10):
                    b.step(s)  # warm-up
                if a.device == "cuda":
                    torch.cuda.synchronize()
                t = time.time()
                for s in range(10, 10 + a.steps):
                    b.step(s)
                if a.device == "cuda":
                    torch.cuda.synchronize()
            dt = (time.time() - t) / a.steps
            print(f"batch {B:7d} (walls padded to {b.W.shape[1]}): {dt * 1000:8.2f} ms per step, "
                  f"{dt / B * 1e6:8.3f} us per episode-step")
            del b
        except RuntimeError as e:  # out of memory
            print(f"batch {B:7d}: {e}")
            break


if __name__ == "__main__":
    main()
