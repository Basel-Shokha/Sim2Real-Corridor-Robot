#!/usr/bin/env python3
"""BONUS/draw_tracks.py - BONUS/tracks/*.track -> BONUS/results/big_tracks.svg (walls black, centre line dashed)."""
import os
B = os.path.dirname(os.path.abspath(__file__))
names = sorted(f for f in os.listdir(os.path.join(B, "tracks")) if f.endswith(".track") and not f.endswith("_rev.track"))
parts, x0 = [], 0.0
for n in names:
    walls, cen = [], []
    for ln in open(os.path.join(B, "tracks", n)):
        t = ln.split()
        if t and t[0] == "wall": walls.append(tuple(map(float, t[1:5])))
        if t and t[0] == "center": cen.append(tuple(map(float, t[1:3])))
    xs = [w[i] for w in walls for i in (0, 2)]; ys = [w[i] for w in walls for i in (1, 3)]
    mx, my, Mx, My = min(xs), min(ys), max(xs), max(ys)
    k = 70.0
    tx = lambda x: (x - mx) * k + x0 + 20
    ty = lambda y: (My - y) * k + 40
    g = [f'<text x="{x0 + 20}" y="25" font-size="16" font-family="sans-serif">{n[:-6]}</text>']
    g += [f'<line x1="{tx(a):.1f}" y1="{ty(b):.1f}" x2="{tx(c):.1f}" y2="{ty(d):.1f}" stroke="#111" stroke-width="2"/>' for a, b, c, d in walls]
    if cen:
        g.append('<polyline fill="none" stroke="#e8590c" stroke-dasharray="4 4" stroke-width="1" points="'
                 + " ".join(f"{tx(x):.1f},{ty(y):.1f}" for x, y in cen) + '"/>')
    parts += g
    x0 += (Mx - mx) * k + 60
    Hmax = max(globals().get('Hmax', 0), (My - my) * k + 80)
W = x0 + 20
os.makedirs(os.path.join(B, "results"), exist_ok=True)
open(os.path.join(B, "results", "big_tracks.svg"), "w").write(
    f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.0f}" height="{Hmax:.0f}" viewBox="0 0 {W:.0f} {Hmax:.0f}" style="background:#fff">'
    + "".join(parts) + "</svg>")
print("wrote BONUS/results/big_tracks.svg")
