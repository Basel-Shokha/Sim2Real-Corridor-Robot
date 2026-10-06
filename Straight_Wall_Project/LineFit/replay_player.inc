// The replay player: one self-contained HTML page. record.cpp replaces /*__REPLAY_DATA__*/null with the
// run's JSON and __TITLE__ with a title. Pure HTML/CSS/JS, no internet needed to open it.
const char* kPlayerHtml = R"RPLY(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>__TITLE__</title>
<style>
  :root { --bg:#0f1115; --panel:rgba(22,25,32,.92); --line:#2b303b; --text:#e6e8ee; --muted:#8b93a7; --accent:#7dd3fc;
          --s0:#4cc9f0; --s1:#ffd166; --s2:#f72585; }
  * { box-sizing:border-box; }
  html,body { margin:0; height:100%; background:var(--bg); color:var(--text); font:13px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif; overflow:hidden; }
  canvas { position:fixed; inset:0; width:100%; height:100%; cursor:grab; }
  canvas.drag { cursor:grabbing; }
  .panel { position:fixed; background:var(--panel); border:1px solid var(--line); border-radius:10px; padding:10px 12px; backdrop-filter:blur(4px); }
  #info { top:12px; left:12px; min-width:250px; }
  #info h1 { font-size:14px; margin:0 0 2px; }
  #info .sub { color:var(--muted); margin-bottom:8px; }
  .row { display:flex; justify-content:space-between; gap:12px; }
  .sw { display:inline-block; width:10px; height:10px; border-radius:50%; margin-right:6px; vertical-align:middle; }
  #layers { top:12px; right:12px; width:220px; }
  #layers h2 { font-size:12px; text-transform:uppercase; letter-spacing:.06em; color:var(--muted); margin:8px 0 4px; }
  #layers h2:first-child { margin-top:0; }
  label { display:flex; align-items:center; gap:7px; padding:2px 0; cursor:pointer; user-select:none; }
  label kbd { margin-left:auto; }
  kbd { font:11px ui-monospace,monospace; color:var(--muted); border:1px solid var(--line); border-radius:4px; padding:0 4px; }
  #bar { left:12px; right:12px; bottom:12px; display:flex; align-items:center; gap:10px; }
  #bar input[type=range] { flex:1; accent-color:var(--accent); }
  button,select { background:#1c2029; color:var(--text); border:1px solid var(--line); border-radius:6px; padding:4px 10px; font:inherit; cursor:pointer; }
  button:hover,select:hover { border-color:var(--accent); }
  #time { font-variant-numeric:tabular-nums; min-width:110px; text-align:right; }
  .outcome-FINISHED { color:#4ade80; } .outcome-CRASHED { color:#f87171; } .outcome-TIMED { color:#fbbf24; }
  #tip { position:fixed; pointer-events:none; display:none; padding:4px 8px; font-size:12px; }
  @media (max-width:700px) { #layers { top:auto; bottom:64px; width:auto; left:12px; right:12px; columns:2; } #info { min-width:0; right:12px; } }
</style>
</head>
<body>
<canvas id="c"></canvas>
<div id="info" class="panel">
  <h1 id="title"></h1>
  <div class="sub" id="sub"></div>
  <div class="row"><span>Time</span><span id="t">0.00 s</span></div>
  <div class="row"><span>State</span><span id="state"></span></div>
  <div class="row"><span>Wheels (m/s)</span><span id="wheels"></span></div>
  <div id="readings"></div>
</div>
<div id="layers" class="panel">
  <h2>Show</h2>
  <label><input type="checkbox" id="L_walls" checked> Walls <kbd>W</kbd></label>
  <label><input type="checkbox" id="L_dots" checked> Sensor dots (map) <kbd>D</kbd></label>
  <label><input type="checkbox" id="L_recent"> Only last 3 s of dots <kbd>3</kbd></label>
  <label><input type="checkbox" id="L_labels" checked> Distance labels <kbd>L</kbd></label>
  <label><input type="checkbox" id="L_rays" checked> Sensor rays <kbd>R</kbd></label>
  <label><input type="checkbox" id="L_trail" checked> Trail <kbd>T</kbd></label>
  <label><input type="checkbox" id="L_robot" checked> Robot</label>
  <label id="lines_row"><input type="checkbox" id="L_lines" checked> LineFit's wall lines</label>
  <h2>Position from</h2>
  <label><input type="radio" name="view" value="0" checked> What really happened</label>
  <label><input type="radio" name="view" value="1"> Robot's own estimate <kbd>E</kbd></label>
  <h2>Camera</h2>
  <label><input type="checkbox" id="L_follow"> Follow robot <kbd>F</kbd></label>
  <div style="color:var(--muted);margin-top:6px">Wheel: zoom &middot; drag: pan &middot; double-click: fit</div>
</div>
<div id="bar" class="panel">
  <button id="play" title="Space">Play</button>
  <button id="back" title="Left arrow">&#9664;</button>
  <button id="fwd" title="Right arrow">&#9654;</button>
  <input type="range" id="seek" min="0" value="0" step="1">
  <span id="time"></span>
  <select id="speed" title="Playback speed">
    <option value="0.25">0.25&times;</option><option value="0.5">0.5&times;</option>
    <option value="1" selected>1&times;</option><option value="2">2&times;</option><option value="4">4&times;</option>
  </select>
</div>
<div id="tip" class="panel"></div>
<script>
const R = /*__REPLAY_DATA__*/null;
const T = R.ticks, N = T.length, M = R.meta, RB = R.robot;
const COL = ['--s0','--s1','--s2'].map(v => getComputedStyle(document.documentElement).getPropertyValue(v).trim());
const STATES = ['Navigating','Scan: turn left','Scan: turn right','Scan: align'];
// Sensor names follow the visualizer (screen y points down, so a negative mount angle looks left).
const NAMES = RB.sensor_angles.map(a => Math.abs(a) < 1 ? 'Front' : (a < 0 ? 'Left' : 'Right'));
const $ = id => document.getElementById(id);
const cv = $('c'), ctx = cv.getContext('2d');

$('title').textContent = `${M.track} · ${M.controller}`;
$('sub').innerHTML = `<span class="outcome-${M.outcome.split(' ')[0]}">${M.outcome}</span> after ${(N*M.dt).toFixed(1)} s · model ${M.model || 'none'} · seed ${M.seed}`;
if (!M.has_lines) $('lines_row').style.display = 'none';
$('readings').innerHTML = [0,1,2].map(i => `<div class="row"><span><span class="sw" style="background:${COL[i]}"></span>${NAMES[i]} ToF</span><span id="r${i}"></span></div>`).join('');
$('seek').max = N - 1;

let k = 0, playing = false, speed = 1, acc = 0, view = 0;
const cam = { x:0, y:0, z:100 };
const on = id => $(id).checked;

// Tick columns: 0 t, 1-3 true pose, 4-6 estimated pose, 7-8 wheels, 9 state, 10-12 readings,
// 13-18 hits at the true pose, 19-24 hits at the estimated pose, LineFit lines (optional):
// 25-32 placed on the true pose, 33-40 on the estimated pose.
const pose = (r, v) => v ? [r[4], r[5], r[6]] : [r[1], r[2], r[3]];
const hit = (r, v, i) => { const b = (v ? 19 : 13) + 2*i; return r[b] === null ? null : [r[b], r[b+1]]; };

function fit() {
  let x0=1e9, y0=1e9, x1=-1e9, y1=-1e9;
  const add = (x,y) => { x0=Math.min(x0,x); y0=Math.min(y0,y); x1=Math.max(x1,x); y1=Math.max(y1,y); };
  for (const w of R.walls) { add(w[0],w[1]); add(w[2],w[3]); }
  for (const r of T) add(r[1], r[2]);
  const W = innerWidth, H = innerHeight;
  cam.x = (x0+x1)/2; cam.y = (y0+y1)/2;
  cam.z = Math.min(W/(x1-x0+0.4), H/(y1-y0+0.4)) * 0.85;
}
const sx = x => (x - cam.x) * cam.z + innerWidth/2;
const sy = y => (y - cam.y) * cam.z + innerHeight/2;
const wx = px => (px - innerWidth/2) / cam.z + cam.x;
const wy = py => (py - innerHeight/2) / cam.z + cam.y;

function resize() {
  const d = devicePixelRatio || 1;
  cv.width = innerWidth * d; cv.height = innerHeight * d;
  ctx.setTransform(d,0,0,d,0,0);
  draw();
}

function line(a,b,c,d,col,w) { ctx.strokeStyle=col; ctx.lineWidth=w; ctx.beginPath(); ctx.moveTo(sx(a),sy(b)); ctx.lineTo(sx(c),sy(d)); ctx.stroke(); }

function drawGrid() {
  const step = cam.z > 300 ? 0.1 : cam.z > 60 ? 0.5 : 1;
  ctx.strokeStyle = 'rgba(255,255,255,0.04)'; ctx.lineWidth = 1; ctx.beginPath();
  for (let x = Math.floor(wx(0)/step)*step; x < wx(innerWidth); x += step) { ctx.moveTo(sx(x),0); ctx.lineTo(sx(x),innerHeight); }
  for (let y = Math.floor(wy(0)/step)*step; y < wy(innerHeight); y += step) { ctx.moveTo(0,sy(y)); ctx.lineTo(innerWidth,sy(y)); }
  ctx.stroke();
}

function drawRobot(x, y, th, alpha) {
  ctx.save();
  ctx.translate(sx(x), sy(y)); ctx.rotate(th); ctx.scale(cam.z, cam.z); ctx.globalAlpha = alpha;
  const L = RB.chassis_length, Wd = RB.chassis_width;
  ctx.fillStyle = '#2563eb'; ctx.fillRect(-0.4*L, -Wd/2, L, Wd);
  ctx.fillStyle = '#9ca3af';
  for (const s of [-1, 1]) ctx.fillRect(-RB.wheel_offset - RB.wheel_length/2, s*RB.track_width/2 - RB.wheel_width/2, RB.wheel_length, RB.wheel_width);
  ctx.fillStyle = '#fff'; ctx.beginPath(); ctx.arc(0.45*L, 0, Wd*0.12, 0, 7); ctx.fill();
  ctx.restore();
}

function draw() {
  const r = T[k];
  const [px, py, pth] = pose(r, view);
  if (on('L_follow')) { cam.x = px; cam.y = py; }
  ctx.fillStyle = getComputedStyle(document.body).backgroundColor; ctx.fillRect(0,0,innerWidth,innerHeight);
  drawGrid();
  const lw = Math.max(1.5, cam.z * 0.006);

  if (on('L_walls')) {
    for (const w of R.walls) line(w[0],w[1],w[2],w[3],'#cfd5e3',lw);
    if (R.finish) { const f = R.finish; line(f[0],f[1],f[2],f[3],'#22c55e',lw*1.6); }
  }
  if (on('L_trail')) {
    ctx.strokeStyle = 'rgba(74,222,128,0.45)'; ctx.lineWidth = 1.5; ctx.beginPath();
    for (let i = 0; i <= k; i++) { const p = pose(T[i], view); i ? ctx.lineTo(sx(p[0]),sy(p[1])) : ctx.moveTo(sx(p[0]),sy(p[1])); }
    ctx.stroke();
  }
  if (on('L_dots')) {
    const from = on('L_recent') ? Math.max(0, k - Math.round(3 / M.dt)) : 0;
    const rad = Math.max(1.6, Math.min(4, cam.z * 0.008));
    for (let s = 0; s < 3; s++) {
      ctx.fillStyle = COL[s]; ctx.globalAlpha = 0.75;
      for (let i = from; i <= k; i++) { const h = hit(T[i], view, s); if (h) { ctx.beginPath(); ctx.arc(sx(h[0]), sy(h[1]), rad, 0, 7); ctx.fill(); } }
    }
    ctx.globalAlpha = 1;
  }
  if (M.has_lines && on('L_lines')) {
    for (const b of (view ? [33, 37] : [25, 29])) if (r[b] !== null && r[b] !== undefined) line(r[b], r[b+1], r[b+2], r[b+3], '#38bdf8', lw*1.3);
  }
  for (let s = 0; s < 3; s++) {
    const h = hit(r, view, s);
    const a = pth + RB.sensor_angles[s] * Math.PI / 180;
    const end = h || [px + Math.cos(a) * 0.5, py + Math.sin(a) * 0.5];
    if (on('L_rays')) {
      ctx.setLineDash(h ? [] : [4,4]);
      line(px, py, end[0], end[1], COL[s] + (h ? 'cc' : '55'), 1.5);
      ctx.setLineDash([]);
    }
    if (h) {
      ctx.fillStyle = COL[s]; ctx.beginPath(); ctx.arc(sx(h[0]), sy(h[1]), 5, 0, 7); ctx.fill();
      ctx.strokeStyle = '#000'; ctx.lineWidth = 1; ctx.stroke();
      if (on('L_labels')) {
        const txt = `${(r[10+s]*100).toFixed(1)} cm`;
        ctx.font = '600 12px system-ui,sans-serif';
        const tw = ctx.measureText(txt).width, X = sx(h[0]) + 8, Y = sy(h[1]) - 8;
        ctx.fillStyle = 'rgba(0,0,0,0.7)'; ctx.fillRect(X-3, Y-12, tw+6, 16);
        ctx.fillStyle = COL[s]; ctx.fillText(txt, X, Y);
      }
    }
  }
  if (on('L_robot')) {
    if (view === 1) { const t = pose(r, 0); drawRobot(t[0], t[1], t[2], 0.18); }  // faint: where it really is
    drawRobot(px, py, pth, 1);
  }

  $('t').textContent = `${r[0].toFixed(2)} s`;
  $('time').textContent = `${r[0].toFixed(2)} / ${T[N-1][0].toFixed(2)} s`;
  $('state').textContent = STATES[r[9]] || r[9];
  $('wheels').textContent = `L ${r[7].toFixed(2)}  R ${r[8].toFixed(2)}`;
  for (let s = 0; s < 3; s++) $('r'+s).textContent = r[10+s] >= RB.max_range - 0.01 ? 'no return' : `${(r[10+s]*100).toFixed(1)} cm`;
  $('seek').value = k;
  $('play').textContent = playing ? 'Pause' : (k >= N-1 ? 'Replay' : 'Play');
}

let last = null;
function loop(ts) {
  if (playing) {
    if (last !== null) acc += (ts - last) / 1000 * speed;
    while (acc >= M.dt && k < N-1) { k++; acc -= M.dt; }
    if (k >= N-1) playing = false;
    draw();
  }
  last = ts;
  requestAnimationFrame(loop);
}

function setK(v) { k = Math.max(0, Math.min(N-1, v)); acc = 0; draw(); }
$('play').onclick = () => { if (k >= N-1) k = 0; playing = !playing; acc = 0; draw(); };
$('back').onclick = () => { playing = false; setK(k-1); };
$('fwd').onclick = () => { playing = false; setK(k+1); };
$('seek').oninput = e => setK(+e.target.value);
$('speed').onchange = e => { speed = +e.target.value; };
document.querySelectorAll('#layers input').forEach(el => el.addEventListener('change', () => {
  if (el.name === 'view') view = +document.querySelector('input[name=view]:checked').value;
  draw();
}));
const toggle = id => { $(id).checked = !$(id).checked; draw(); };
addEventListener('keydown', e => {
  if (e.target.tagName === 'SELECT') return;
  const key = e.key.toLowerCase();
  if (key === ' ') { e.preventDefault(); $('play').click(); }
  else if (e.key === 'ArrowLeft') { playing = false; setK(k - (e.shiftKey ? 20 : 1)); }
  else if (e.key === 'ArrowRight') { playing = false; setK(k + (e.shiftKey ? 20 : 1)); }
  else if (key === 'w') toggle('L_walls');
  else if (key === 'd') toggle('L_dots');
  else if (key === '3') toggle('L_recent');
  else if (key === 'l') toggle('L_labels');
  else if (key === 'r') toggle('L_rays');
  else if (key === 't') toggle('L_trail');
  else if (key === 'f') toggle('L_follow');
  else if (key === 'e') { view = 1 - view; document.querySelector(`input[name=view][value="${view}"]`).checked = true; draw(); }
});

// Zoom around the cursor, drag to pan, double-click to fit.
cv.addEventListener('wheel', e => {
  e.preventDefault();
  const x = wx(e.clientX), y = wy(e.clientY);
  cam.z = Math.max(5, Math.min(5000, cam.z * Math.pow(1.0015, -e.deltaY)));
  if (!on('L_follow')) { cam.x = x - (e.clientX - innerWidth/2) / cam.z; cam.y = y - (e.clientY - innerHeight/2) / cam.z; }
  draw();
}, { passive:false });
let drag = null;
cv.addEventListener('pointerdown', e => { drag = { x:e.clientX, y:e.clientY, cx:cam.x, cy:cam.y }; cv.classList.add('drag'); cv.setPointerCapture(e.pointerId); });
cv.addEventListener('pointermove', e => {
  if (drag) {
    $('L_follow').checked = false;
    cam.x = drag.cx - (e.clientX - drag.x) / cam.z; cam.y = drag.cy - (e.clientY - drag.y) / cam.z; draw();
    return;
  }
  // Hover: the nearest sensor dot shows when and what it read.
  if (!on('L_dots')) { $('tip').style.display = 'none'; return; }
  let best = null, bd = 64;
  const from = on('L_recent') ? Math.max(0, k - Math.round(3 / M.dt)) : 0;
  for (let i = from; i <= k; i++) for (let s = 0; s < 3; s++) {
    const h = hit(T[i], view, s); if (!h) continue;
    const d = (sx(h[0]) - e.clientX) ** 2 + (sy(h[1]) - e.clientY) ** 2;
    if (d < bd) { bd = d; best = [i, s]; }
  }
  const tip = $('tip');
  if (best) {
    const [i, s] = best;
    tip.innerHTML = `<span class="sw" style="background:${COL[s]}"></span>${NAMES[s]}: ${(T[i][10+s]*100).toFixed(1)} cm at ${T[i][0].toFixed(2)} s`;
    tip.style.left = (e.clientX + 14) + 'px'; tip.style.top = (e.clientY + 14) + 'px'; tip.style.display = 'block';
  } else tip.style.display = 'none';
});
cv.addEventListener('pointerup', () => { drag = null; cv.classList.remove('drag'); });
cv.addEventListener('dblclick', () => { $('L_follow').checked = false; fit(); draw(); });
addEventListener('resize', resize);

fit(); resize(); requestAnimationFrame(loop);
</script>
</body>
</html>
)RPLY";
