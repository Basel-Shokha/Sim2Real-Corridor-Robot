"""view_log.py - draw robot run logs on the PC: odometry path + every ToF return, one picture per run.

    python tools/view_log.py logs\\runlog_..._all.csv     (or drag a CSV onto view_log.bat)
    python tools/view_log.py                              (the newest CSV in logs/)

Writes <csv name>_view.html next to the CSV and opens it in the browser. No extra Python packages; the robot is
not involved. Every run in the file is drawn as a small preview; click one to open it large with a time slider
(robot outline, beams and the path up to that moment).

What is drawn is the robot's OWN estimate: the pose comes from the wheel encoders (odometry, drifts over a long
run), each dot is a valid ToF return (range status 0, closer than tof_max) placed from that pose and the sensor's
mount. Colours: orange = right ToF, pink = front ToF, blue = left ToF, grey line = path.
"""
import csv
import glob
import json
import os
import sys
import webbrowser

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# Robot geometry (firmware config.h, from robot_hardware.txt): sensor x, y (m, robot frame), angle (deg); body
SENSORS = [[0.10076, -0.01024, -45.0], [0.10500, 0.0, 0.0], [0.09864, 0.00812, 45.0]]  # right, front, left
BODY = {"front": 0.14, "rear": 0.04, "width": 0.14}
TOF_MAX = 1.3
MODES = {"0": "IDLE", "1": "PID", "2": "NN", "3": "LineFit", "4": "MANUAL", "5": "CALIB", "6": "NN-map", "7": "LF-Hough"}


def load(path):
    runs = {}
    with open(path, newline="") as f:
        for r in csv.DictReader(f):
            try:
                t = float(r["t_ms"]) / 1000.0
                x, y, th = float(r["odo_x"]), float(r["odo_y"]), float(r["odo_th"])
                rng = [float(r["in_r_m"]), float(r["in_f_m"]), float(r["in_l_m"])]
                st = [r["st_r"], r["st_f"], r["st_l"]]
            except (KeyError, ValueError):
                continue  # not a run-log row
            ok = 0
            for k in range(3):
                if st[k] == "0" and 0.0 < rng[k] < TOF_MAX - 1e-3:
                    ok |= 1 << k
            run = runs.setdefault(r["run"], {"run": int(r["run"]), "mode": MODES.get(r["mode"], r["mode"]), "rows": []})
            run["rows"].append([round(t, 3), round(x, 4), round(y, 4), round(th, 4),
                                round(rng[0], 3), round(rng[1], 3), round(rng[2], 3), ok, int(r.get("state") or 0)])
    out = []
    for v in runs.values():
        rows = v["rows"]
        t0 = rows[0][0]
        for row in rows:
            row[0] = round(row[0] - t0, 3)
        v["dur"] = rows[-1][0]
        out.append(v)
    out.sort(key=lambda v: v["run"])
    return out


PAGE = r"""<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Run log viewer</title><style>
:root{--bg:#0f172a;--fg:#e2e8f0;--mut:#94a3b8;--card:#1e293b;--acc:#38bdf8}
body{margin:0;font:14px system-ui,sans-serif;background:var(--bg);color:var(--fg)}
header{padding:10px 16px;background:#020617;display:flex;gap:16px;flex-wrap:wrap;align-items:center}
.leg b{font-size:15px}.mut{color:var(--mut)}
#grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(190px,1fr));gap:10px;padding:12px}
.tile{background:var(--card);border-radius:8px;padding:6px;cursor:pointer;border:2px solid transparent}
.tile.on{border-color:var(--acc)}.tile canvas{width:100%;height:150px;display:block;background:#020617;border-radius:5px}
.tile div{font-size:12px;margin-top:4px}
#big{padding:0 12px 12px}#bc{width:100%;height:62vh;display:block;background:#020617;border-radius:8px}
.row{display:flex;gap:10px;align-items:center;flex-wrap:wrap;margin:8px 0}input[type=range]{flex:1;min-width:200px}
button{background:#334155;color:var(--fg);border:0;border-radius:6px;padding:6px 10px;font:inherit;cursor:pointer}
</style></head><body>
<header><b>Run log viewer</b><span class="mut" id="src"></span>
<span class="leg">show: <label><input type="checkbox" class="sens" data-k="2" checked> <b style="color:#4dabf7">&#9632;</b> left</label> &nbsp;<label><input type="checkbox" class="sens" data-k="1" checked> <b style="color:#e64980">&#9632;</b> front</label> &nbsp;<label><input type="checkbox" class="sens" data-k="0" checked> <b style="color:#ff9f1c">&#9632;</b> right</label> &nbsp;<b style="color:#94a3b8">&mdash;</b> path &nbsp;<span class="mut">grid 10 cm</span></span></header>
<div id="grid"></div>
<div id="big"><div class="row"><b id="title"></b><button id="play">&#9654; play</button>
<input type="range" id="sl" min="0" max="0" value="0"><span id="tinfo" class="mut"></span></div>
<div class="row mut"><label><input type="checkbox" id="all" checked> show the whole run (untick: only up to the slider)</label>
<span>Scroll = zoom, drag = move, double-click = fit</span></div><canvas id="bc"></canvas></div>
<script>
const D=__DATA__;const $=id=>document.getElementById(id);
const MC=['#ff9f1c','#e64980','#4dabf7'];const SHOW=[true,true,true];  // sensor 0 right, 1 front, 2 left
// world points of a run: [x,y,sensor,rowIndex]
function points(run){const P=[];run.rows.forEach((r,i)=>{const [,x,y,th]=r,c=Math.cos(th),s=Math.sin(th);
 for(let k=0;k<3;k++){if(!(r[7]&(1<<k)))continue;const [px,py,ad]=D.sensors[k],a=th+ad*Math.PI/180,d=r[4+k];
  const sx=x+c*px-s*py,sy=y+s*px+c*py;P.push([sx+d*Math.cos(a),sy+d*Math.sin(a),k,i]);}});return P;}
D.runs.forEach(r=>{r.pts=points(r);});
function bounds(run,upto){let x0=1/0,x1=-1/0,y0=1/0,y1=-1/0;const e=(x,y)=>{x0=Math.min(x0,x);x1=Math.max(x1,x);y0=Math.min(y0,y);y1=Math.max(y1,y);};
 run.rows.forEach((r,i)=>{if(i<=upto)e(r[1],r[2]);});run.pts.forEach(p=>{if(p[3]<=upto)e(p[0],p[1]);});
 if(x0===1/0){x0=-0.5;x1=0.5;y0=-0.5;y1=0.5;}return [x0,x1,y0,y1];}
function draw(cv,run,upto,view,detail){const dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.clientHeight;
 if(cv.width!==Math.round(W*dpr)||cv.height!==Math.round(H*dpr)){cv.width=Math.round(W*dpr);cv.height=Math.round(H*dpr);}
 const g=cv.getContext('2d');g.setTransform(dpr,0,0,dpr,0,0);g.clearRect(0,0,W,H);
 const {cx,cy,k}=view,X=x=>W/2+(x-cx)*k,Y=y=>H/2-(y-cy)*k;
 if(detail&&k*0.1>=6){const gx0=cx-W/2/k,gx1=cx+W/2/k,gy0=cy-H/2/k,gy1=cy+H/2/k;
  for(let i=Math.floor(gx0*10);i<=gx1*10;i++){g.strokeStyle=i%10?'#111c33':'#24324d';g.beginPath();g.moveTo(X(i/10),0);g.lineTo(X(i/10),H);g.stroke();}
  for(let i=Math.floor(gy0*10);i<=gy1*10;i++){g.strokeStyle=i%10?'#111c33':'#24324d';g.beginPath();g.moveTo(0,Y(i/10));g.lineTo(W,Y(i/10));g.stroke();}}
 const R=run.rows,n=Math.min(upto,R.length-1);
 g.strokeStyle='#94a3b8';g.lineWidth=detail?1.5:1;g.beginPath();g.moveTo(X(R[0][1]),Y(R[0][2]));
 for(let i=1;i<=n;i++)g.lineTo(X(R[i][1]),Y(R[i][2]));g.stroke();g.lineWidth=1;
 const d=detail?Math.max(2,Math.min(4,k*0.006)):1.6;
 for(const p of run.pts){if(p[3]>n||!SHOW[p[2]])continue;g.fillStyle=MC[p[2]];g.fillRect(X(p[0])-d/2,Y(p[1])-d/2,d,d);}
 g.strokeStyle='#64748b';g.beginPath();g.arc(X(R[0][1]),Y(R[0][2]),detail?5:3,0,2*Math.PI);g.stroke();
 const r=R[n],[,x,y,th]=r,c=Math.cos(th),s=Math.sin(th),T=(p,q)=>[x+c*p-s*q,y+s*p+c*q];
 if(detail)for(let i=0;i<3;i++){if(!SHOW[i])continue;const [px,py,ad]=D.sensors[i],a=th+ad*Math.PI/180,[sx,sy]=T(px,py),hit=r[7]&(1<<i),L=hit?r[4+i]:D.tofmax;
  g.strokeStyle=MC[i];g.globalAlpha=hit?0.9:0.25;g.setLineDash(hit?[]:[4,4]);g.beginPath();g.moveTo(X(sx),Y(sy));g.lineTo(X(sx+L*Math.cos(a)),Y(sy+L*Math.sin(a)));g.stroke();}
 g.globalAlpha=1;g.setLineDash([]);
 const B=D.body,hw=B.width/2,C=[T(B.front,hw),T(B.front,-hw),T(-B.rear,-hw),T(-B.rear,hw)];
 g.fillStyle=r[8]?'rgba(248,113,113,0.35)':'rgba(56,189,248,0.25)';g.strokeStyle=r[8]?'#f87171':'#38bdf8';g.lineWidth=detail?2:1;
 g.beginPath();C.forEach((p,i)=>i?g.lineTo(X(p[0]),Y(p[1])):g.moveTo(X(p[0]),Y(p[1])));g.closePath();g.fill();g.stroke();
 const [nx,ny]=T(B.front,0);g.beginPath();g.moveTo(X(x),Y(y));g.lineTo(X(nx),Y(ny));g.stroke();g.lineWidth=1;
 if(detail){g.fillStyle='#94a3b8';g.font='12px system-ui';const sb=k>=200?0.1:k>=40?0.5:1;g.fillRect(10,H-14,sb*k,3);g.fillText((sb*100)+' cm',10,H-20);}}
function fit(cv,run,upto){const [x0,x1,y0,y1]=bounds(run,upto),W=cv.clientWidth,H=cv.clientHeight;
 return {cx:(x0+x1)/2,cy:(y0+y1)/2,k:Math.min(W/Math.max(x1-x0+0.3,0.5),H/Math.max(y1-y0+0.3,0.5))};}
// previews
let cur=null,view=null;
D.runs.forEach((run,i)=>{const t=document.createElement('div');t.className='tile';
 t.innerHTML=`<canvas></canvas><div><b>run ${run.run}</b> · ${run.mode} · ${run.dur.toFixed(1)} s · ${run.rows.length} ticks</div>`;
 $('grid').appendChild(t);run.tile=t;t.onclick=()=>select(i);});
function drawTiles(){D.runs.forEach(run=>{const cv=run.tile.querySelector('canvas');draw(cv,run,run.rows.length-1,fit(cv,run,run.rows.length-1),false);});}
function select(i){cur=D.runs[i];D.runs.forEach(r=>r.tile.classList.toggle('on',r===cur));
 $('sl').max=cur.rows.length-1;$('sl').value=cur.rows.length-1;view=fit($('bc'),cur,cur.rows.length-1);
 $('title').textContent=`run ${cur.run} · ${cur.mode}`;renderBig();$('big').scrollIntoView({behavior:'smooth'});}
$('sl').oninput=()=>{renderBig();};$('all').onchange=()=>renderBig();
let playing=false,timer=null;
$('play').onclick=()=>{playing=!playing;$('play').innerHTML=playing?'&#10074;&#10074; pause':'&#9654; play';
 if(playing){if(+$('sl').value>=cur.rows.length-1)$('sl').value=0;let last=performance.now();
  const step=now=>{if(!playing)return;const r=cur.rows,i=+$('sl').value,t=r[i][0]+(now-last)/1000;last=now;let j=i;
   while(j<r.length-1&&r[j+1][0]<=t)j++;$('sl').value=j;renderBig();if(j>=r.length-1){playing=false;$('play').innerHTML='&#9654; play';return;}requestAnimationFrame(step);};
  requestAnimationFrame(step);}};
function renderBig(){if(!cur)return;const i=+$('sl').value,r=cur.rows[i],full=$('all').checked;
 // dots/path: whole run or up to the slider; robot + beams: at the slider
 const cv=$('bc');drawRun(cv,cur,full?cur.rows.length-1:i,i);
 $('tinfo').textContent=`t ${r[0].toFixed(2)} / ${cur.dur.toFixed(1)} s · x ${r[1].toFixed(2)} y ${r[2].toFixed(2)} m · heading ${(r[3]*180/Math.PI).toFixed(0)}° · R ${(r[4]*1000).toFixed(0)} F ${(r[5]*1000).toFixed(0)} L ${(r[6]*1000).toFixed(0)} mm${r[8]?' · EMERGENCY':''}`;}
function drawRun(cv,run,upto,at){// draw path/dots up to "upto", robot at "at"
 const rows=run.rows.slice(0,upto+1),shown={rows:rows,pts:run.pts.filter(p=>p[3]<=upto)};
 // put the robot at "at": draw() puts it at the last row, so swap that row in a copy
 const robotRow=run.rows[at],copy=rows.slice();copy.push(robotRow);
 draw(cv,{rows:copy,pts:shown.pts},copy.length-1,view,true);}
// pan / zoom
const bc=$('bc');let drag=null;
bc.addEventListener('wheel',e=>{if(!cur)return;e.preventDefault();const f=e.deltaY<0?1.2:1/1.2,rc=bc.getBoundingClientRect(),
 mx=(e.clientX-rc.left-bc.clientWidth/2)/view.k+view.cx,my=-(e.clientY-rc.top-bc.clientHeight/2)/view.k+view.cy;
 view.k*=f;view.cx=mx-(mx-view.cx)/f;view.cy=my-(my-view.cy)/f;renderBig();},{passive:false});
bc.onmousedown=e=>drag={x:e.clientX,y:e.clientY,cx:view&&view.cx,cy:view&&view.cy};
window.onmouseup=()=>drag=null;
window.onmousemove=e=>{if(!drag||!cur)return;view.cx=drag.cx-(e.clientX-drag.x)/view.k;view.cy=drag.cy+(e.clientY-drag.y)/view.k;renderBig();};
bc.ondblclick=()=>{if(cur){view=fit(bc,cur,cur.rows.length-1);renderBig();}};
window.onresize=()=>{drawTiles();renderBig();};
document.querySelectorAll('.sens').forEach(c=>c.onchange=()=>{SHOW[+c.dataset.k]=c.checked;drawTiles();renderBig();});
$('src').textContent=D.src+' · '+D.runs.length+' run(s) · click a run';
drawTiles();if(D.runs.length)select(D.runs.length-1);
</script></body></html>"""


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if args:
        paths = args
    else:
        cands = sorted(glob.glob(os.path.join(ROOT, "logs", "*.csv")) + glob.glob(os.path.join(ROOT, "*.csv")),
                       key=os.path.getmtime)
        alls = [c for c in cands if c.endswith("_all.csv")]  # get_log.bat writes _all.csv, then _run<N>.csv
        if alls:
            cands = alls
        if not cands:
            sys.exit("No CSV given and none in logs/. Usage: python tools/view_log.py <runlog.csv>")
        paths = [cands[-1]]
    for p in paths:
        runs = load(p)
        if not runs:
            print(f"{p}: no run-log rows (is it a run log from LOG GET / the web page?)")
            continue
        data = {"src": os.path.basename(p), "runs": runs, "sensors": SENSORS, "body": BODY, "tofmax": TOF_MAX}
        out = os.path.splitext(p)[0] + "_view.html"
        with open(out, "w", encoding="utf-8") as f:
            f.write(PAGE.replace("__DATA__", json.dumps(data, separators=(",", ":"))))
        print(f"{p}: {len(runs)} run(s) -> {out}")
        if "--no-open" not in sys.argv:
            webbrowser.open("file:///" + os.path.abspath(out).replace("\\", "/"))


if __name__ == "__main__":
    main()
