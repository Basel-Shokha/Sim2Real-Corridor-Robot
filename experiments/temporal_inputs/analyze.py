import csv, glob, os, statistics as st
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), "results")
VAR = {"v0":"BASELINE","v1":"V1 closing-speed","v2":"V2 raw history"}
import sys
SEEDS = ["0","100","200","300","400"]
# A run whose search never left the all-crash plateau is a failure of the trainer, not a measurement
# of the variant. Reported separately rather than silently averaged in or silently dropped.
DROP_DEGENERATE = "--drop-degenerate" in sys.argv

def load(tag):
    rows={}
    p=f"{R}/bench_{tag}.csv"
    if not os.path.exists(p): return None
    for r in csv.DictReader(open(p)):
        rows[(r["track"], float(r["multiplier"]))]=(
            float(r["crash_rate_pct"]), float(r["completion_rate_pct"]),
            None if r["avg_finish_time_s"]=="N/A" else float(r["avg_finish_time_s"]))
    return rows

def degenerate(v,s):
    p=f"{R}/trainlog_{v}_s{s}.txt"
    if not os.path.exists(p): return False
    for line in open(p):
        if "Best saved" in line:
            try: return float(line.split("uniform fitness ")[1].split()[0]) < 0
            except Exception: return False
    return False

DEGEN={(v,s) for v in VAR for s in SEEDS if degenerate(v,s)}
data={v:{s:(None if (DROP_DEGENERATE and (v,s) in DEGEN) else load(f"{v}_s{s}")) for s in SEEDS} for v in VAR}
print("collapsed runs (never escaped the all-crash plateau): "
      + (", ".join(f"{VAR[v]} seed {s}" for v,s in sorted(DEGEN)) or "none")
      + ("  [EXCLUDED below]" if DROP_DEGENERATE else "  [INCLUDED below]"))
mults=[0.0,0.5,1.0,2.0]

def agg(v,track,m,idx):
    vals=[data[v][s][(track,m)][idx] for s in SEEDS
          if data[v][s] and (track,m) in data[v][s] and data[v][s][(track,m)][idx] is not None]
    return vals

def block(track,title):
    print(f"\n### {title}")
    print(f"{'mult':>5} | {'variant':<18} | {'crash %':>16} | {'completion %':>16} | {'finish s':>14}")
    print("-"*84)
    for m in mults:
        for v in VAR:
            c,f,t = agg(v,track,m,0), agg(v,track,m,1), agg(v,track,m,2)
            if not c: continue
            def fmt(x,d=1):
                if not x: return "n/a"
                return f"{st.mean(x):6.{d}f}" + (f" +-{st.stdev(x):4.{d}f}" if len(x)>1 else "")
            print(f"{m:5.1f} | {VAR[v]:<18} | {fmt(c):>16} | {fmt(f):>16} | {fmt(t,2):>14}")
        print("-"*84)

block("OVERALL","OVERALL (all 5 tracks pooled, 50 trials/track/tier, mean +- sd over 3 training seeds)")
tracks=sorted({k[0] for s in SEEDS if data['v0'][s] for k in data['v0'][s]} - {"OVERALL"})
for t in tracks: block(t, f"track: {t}")

print("\n### final training fitness (uniform, last generation)")
print(f"{'variant':<18} | " + " | ".join(f"seed {s:>3}" for s in SEEDS) + " |   mean")
for v in VAR:
    fs=[]
    for s in SEEDS:
        p=f"{R}/train_{v}_s{s}.csv"
        if DROP_DEGENERATE and (v,s) in DEGEN: fs.append(float('nan'))
        elif os.path.exists(p):
            rows=list(csv.DictReader(open(p)))
            fs.append(float(rows[-1]["best_fitness"]) if rows else float('nan'))
        else: fs.append(float('nan'))
    ok=[x for x in fs if x==x]
    print(f"{VAR[v]:<18} | " + " | ".join(f"{x:8.1f}" for x in fs) + f" | {(st.mean(ok) if ok else float('nan')):8.1f}")

print("\n### best saved checkpoint per run (uniform fitness / crashed episodes)")
for v in VAR:
    for s in SEEDS:
        p=f"{R}/trainlog_{v}_s{s}.txt"
        if os.path.exists(p):
            for line in open(p):
                if "Best saved" in line: print(f"{VAR[v]:<18} seed {s:>3}: {line.strip().split('Best saved: ')[1]}")
