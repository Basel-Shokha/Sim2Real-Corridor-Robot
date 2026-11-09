#!/usr/bin/env python3
"""report.py - tables + plots from the Kaggle experiment outputs (JSON / CSV in docs/results/...).

    python tools/exp/report.py nnmap        # docs/results/nnmap_models/eval_*.json -> nnmap_history / nnmap_capacity / nnlf tables
    python tools/exp/report.py fixed_clock  # docs/results/fixed_clock/*.json -> table.csv + plot
    python tools/exp/report.py steer_speed  # docs/results/steer_speed/*.json -> table.csv
Prints markdown tables for the READMEs.
"""
import glob
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402

R = C.RESULTS


def cell(d, m):
    x = d[m]
    return f"{x['crash']:.1f} ± {x['std']:.1f}"


def nnmap():
    M = os.path.join(R, "nnmap_models")
    rows, out = [], []
    for f in sorted(glob.glob(os.path.join(M, "eval_*.json"))):
        n = os.path.basename(f)[5:-5]
        e = json.load(open(f))
        meta = json.load(open(os.path.join(M, f"{n}.json"))) if os.path.exists(os.path.join(M, f"{n}.json")) else {}
        t, h = e["train"], e["held"]
        rows.append([n, *(round(t[m]["crash"], 2) for m in ("0", "1", "2")), *(round(t[m]["std"], 2) for m in ("0", "1", "2")),
                     *(round(h[m]["crash"], 2) for m in ("0", "1", "2")), round(t["1"]["speed"], 4), round(h["1"]["speed"], 4),
                     round(t["1"]["he_std"], 2), round(t["1"]["lat_std"], 2), e["macs"], e["weights"], meta.get("chosen", ""),
                     meta.get("train_minutes", "")])
        out.append(f"| {n} | {cell(t, '0')} | {cell(t, '1')} | {cell(t, '2')} | {cell(h, '0')} | {cell(h, '1')} | {cell(h, '2')} | "
                   f"{t['1']['speed']:.3f} | {e['macs']} | {meta.get('chosen', '')} |")
    C.write_csv(os.path.join(M, "summary.csv"), ["variant", "train_0x", "train_1x", "train_2x", "std_0x", "std_1x", "std_2x", "held_0x",
                                                  "held_1x", "held_2x", "speed_train_1x", "speed_held_1x", "heading_std_deg", "lateral_std_mm",
                                                  "macs_per_tick", "weights", "chosen", "train_minutes"], rows)
    print("| variant | train 0x | train 1x | train 2x | held-out 0x | held-out 1x | held-out 2x | mean speed 1x | MACs/tick | model |")
    print("|---|---|---|---|---|---|---|---|---|---|")
    print("\n".join(out))


def fixed_clock():
    D = os.path.join(R, "fixed_clock")
    rows, out = [], []
    for f in sorted(glob.glob(os.path.join(D, "*_*.json"))):
        n = os.path.basename(f)[:-5]
        ctrl, t = n.rsplit("_", 1)
        e = json.load(open(f))
        r = e["res"]
        rows.append([ctrl, t, *(round(r[m]["crash"], 2) for m in ("0", "1", "2")), *(round(r[m]["std"], 2) for m in ("0", "1", "2")),
                     round(r["1"]["he_std"], 2), round(r["1"]["lat_std"], 2), round(r["1"]["speed"], 4), e["max_safe_speed"],
                     json.dumps(e["speeds"])])
        out.append(f"| {ctrl} | {t} | {cell(r, '0')} | {cell(r, '1')} | {cell(r, '2')} | {r['1']['he_std']:.2f} | {r['1']['lat_std']:.1f} | "
                   f"{r['1']['speed']:.3f} | {e['max_safe_speed']} |")
    C.write_csv(os.path.join(D, "table.csv"), ["controller", "timing", "crash_0x", "crash_1x", "crash_2x", "std_0x", "std_1x", "std_2x",
                                                "heading_std_deg_1x", "lateral_std_mm_1x", "mean_speed_1x", "max_safe_speed", "speeds_crash1x_speed"], rows)
    print("| controller | timing | 0x | 1x | 2x | heading std deg | lateral std mm | mean speed | max safe speed |")
    print("|---|---|---|---|---|---|---|---|---|")
    print("\n".join(out))
    try:
        p = C.plt()
        fig, ax = p.subplots(1, 2, figsize=(11, 4))
        T = ["wait25", "fc10", "fc20", "fc38"]
        for i, ctrl in enumerate(sorted({r[0] for r in rows})):
            y = [next((r[3] for r in rows if r[0] == ctrl and r[1] == t), float("nan")) for t in T]
            s = [next((r[11] for r in rows if r[0] == ctrl and r[1] == t), float("nan")) for t in T]
            ax[0].plot(T, y, "o-", label=ctrl); ax[1].plot(T, s, "o-", label=ctrl)
        ax[0].set_ylabel("crash % at 1x"); ax[1].set_ylabel("max safe speed (m/s, virtual motors)")
        for a in ax:
            a.grid(alpha=0.3); a.legend(fontsize=8)
        fig.suptitle("Fixed clock vs wait-for-all-3 (each retrained in its timing)", fontsize=10)
        fig.tight_layout(); fig.savefig(os.path.join(D, "fixed_clock.png"), dpi=110)
    except Exception as ex:  # noqa: BLE001
        print("plot failed:", ex)


def steer_speed():
    D = os.path.join(R, "steer_speed")
    rows, out = [], []
    for f in sorted(glob.glob(os.path.join(D, "*.json"))):
        n = os.path.basename(f)[:-5]
        e = json.load(open(f))
        r = e["res"]
        rows.append([n, *(round(r[m]["crash"], 2) for m in ("0", "1", "2")), *(round(r[m]["std"], 2) for m in ("0", "1", "2")),
                     round(r["1"]["speed"], 4), round(r["1"]["he_std"], 2), round(r["1"]["lat_std"], 2), json.dumps(e["info"])])
        out.append(f"| {n} | {cell(r, '0')} | {cell(r, '1')} | {cell(r, '2')} | {r['1']['speed']:.3f} | {r['1']['he_std']:.2f} | {r['1']['lat_std']:.1f} |")
    C.write_csv(os.path.join(D, "table.csv"), ["variant", "crash_0x", "crash_1x", "crash_2x", "std_0x", "std_1x", "std_2x", "mean_speed_1x",
                                                "heading_std_deg_1x", "lateral_std_mm_1x", "info"], rows)
    print("| variant | 0x | 1x | 2x | mean speed 1x | heading std | lateral std mm |")
    print("|---|---|---|---|---|---|---|")
    print("\n".join(out))


if __name__ == "__main__":
    globals()[sys.argv[1]]()
