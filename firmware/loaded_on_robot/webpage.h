// webpage.h - the tuning page served at http://<robot>/ . Plain HTML/JS, no internet needed.
// It only talks to the robot through /cmd (the same text commands as serial/TCP), /params, /tel, /log, /nnw, /map.
// The SAME page also runs over Bluetooth LE: opened from a secure page (http://localhost, https, e.g. GitHub Pages;
// web/index.html is this page, written by tools/gen_ble_page.py) it shows "Connect Bluetooth" and sends each request
// as a "WEB <id> ..." line over the Nordic UART Service (ble_link.h, bleWeb in newest_firmware.ino).
#pragma once
static const char WEB_PAGE[] = R"WEBPAGE(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Robot tuning</title>
<style>
:root{--bg:#0f172a;--fg:#e2e8f0;--mut:#94a3b8;--card:#1e293b;--acc:#38bdf8;--bad:#f87171;--ok:#4ade80}
body{margin:0;font:14px system-ui,sans-serif;background:var(--bg);color:var(--fg)}
header{display:flex;flex-wrap:wrap;gap:8px;align-items:center;padding:10px 14px;background:#020617;position:sticky;top:0;z-index:2}
header b{font-size:16px;margin-right:8px}
main{display:grid;grid-template-columns:repeat(auto-fit,minmax(320px,1fr));gap:12px;padding:12px}
section{background:var(--card);border-radius:8px;padding:10px 12px}
h2{font-size:14px;margin:0 0 8px;color:var(--acc)}
button{background:#334155;color:var(--fg);border:0;border-radius:6px;padding:7px 11px;font:inherit;cursor:pointer}
button.on{background:var(--acc);color:#000}button.stop{background:var(--bad);color:#000;font-weight:700}
input,textarea{background:#0b1220;color:var(--fg);border:1px solid #334155;border-radius:5px;padding:4px 6px;font:inherit}
table{width:100%;border-collapse:collapse}td{padding:2px 4px;border-bottom:1px solid #263247}
td input{width:90px}.mut{color:var(--mut);font-size:12px}
#log{height:220px;overflow:auto;background:#020617;padding:6px;font:12px ui-monospace,monospace;white-space:pre-wrap}
.kv{display:grid;grid-template-columns:auto 1fr;gap:2px 10px;font:13px ui-monospace,monospace}
.row{display:flex;flex-wrap:wrap;gap:6px;margin:4px 0}
</style></head><body>
<header><b>Robot</b>
<button data-m="NN">NN</button><button data-m="PID">PID</button><button data-m="LF">LineFit</button><button data-m="LFH" title="LineFit with Hough wall finding">LF-Hough</button><button data-m="LF-RANSAC" title="LineFit with RANSAC line fits">LF-RANSAC</button><button data-m="MAP">NN-map</button><button data-m="NN-LineFit" title="network on LineFit's outputs">NN-LineFit</button><button data-m="MANUAL">Manual</button>
<button id="blec" style="display:none" title="Web Bluetooth (Chrome / Edge)">Connect Bluetooth</button>
<button id="start">START</button><button class="stop" id="stop" title="Space or Esc">STOP (Space)</button>
<button id="cut" title="C: save the log so far as a file, keep driving">CUT LOG (C)</button><span class="mut">Logs: USB cable only (get_log.bat)</span>
<span id="hdr" class="mut"></span></header>
<main>
<section><h2>Live controller</h2><div class="kv" id="live"></div>
<div class="mut">Wheel target (what the controller asks, after speed_scale) vs measured (encoders), m/s. REACT [v] [mm] measures the reaction time.</div></section>
<section><h2>Live telemetry</h2><div class="kv" id="tel"></div></section>
<section><h2>Manual drive (m/s)</h2>
<div class="row">Left <input id="ml" type="range" min="-0.4" max="0.4" step="0.01" value="0"><span id="mlv">0</span></div>
<div class="row">Right <input id="mr" type="range" min="-0.4" max="0.4" step="0.01" value="0"><span id="mrv">0</span></div>
<div class="row"><button id="mzero">zero</button><span class="mut">Sent every 200 ms while MANUAL runs; the robot stops if it hears nothing for link_to_s.</span></div></section>
<section><h2>Profile &amp; sensor test</h2>
<div class="row"><button data-c="LOAD FINAL" id="pfinal">FINAL (drive)</button><button data-c="LOAD SENSORS" id="psens">SENSORS (motors off)</button></div>
<div class="mut">SENSORS: every control tick (ToF data-ready) is recorded. With robot_link.py connected (WiFi or USB)
the records stream to the PC; otherwise (also with only this page open) they go to the flash log. The summary gives
reading age, loop period, sensor rate, noise and the <b>tof_latency_s</b> value for the sim.</div>
<div class="row"><button data-c="LOG SUMMARY">Summary</button><button data-c="LOG STATUS">Log status</button>
<span class="mut">Log downloads: USB cable only (get_log.bat / robot_link.py LOG GET), never over WiFi.</span>
<button id="lclear">Clear log</button></div></section>
<section><h2>Calibration</h2>
<div class="row"><button data-c="CAL DIR">a0 Direction check</button><button data-c="CAL TICKS">a Ticks/rev (turn by hand)</button><button data-c="CAL END">a: done</button></div>
<div class="row"><input id="cd" value="1.0" size="4"> m <button id="cdrive">b Drive</button> real <input id="cdr" size="4"> m rot <input id="cdrot" size="3" value="0">° <button id="cdist">b: result</button></div>
<div class="row"><input id="cs" value="5" size="3"> turns <button id="cspin">c Spin</button> real <input id="csr" size="4"> <button id="cturns">c: result</button></div>
<div class="row"><button data-c="CAL MAXSPEED">d Max speed (wheels up)</button><button data-c="CAL FF">d Feedforward sweep</button></div>
<div class="row"><button data-c="CAL STEP">e Step test</button><button data-c="CAL AUTOTUNE">e Auto-tune</button></div>
<div class="row"><input id="tn" value="200" size="4"> samples, true <input id="tt" size="5"> mm <button id="ctof">f ToF stats</button></div>
<div class="row"><button data-c="CAL APPLY">Apply suggestion</button><button data-c="CAL STOP">Abort</button><button data-c="SAVE">SAVE</button></div></section>
<section><h2>Log</h2><div id="log"></div>
<div class="row"><input id="cmd" placeholder="command, e.g. STATUS" style="flex:1"><button id="send">send</button></div></section>
<section style="grid-column:1/-1"><h2>Live map: how the robot sees the world (odometry + ToF)</h2>
<div class="row"><label><input type="checkbox" id="mon"> <b>map ON</b></label><button id="mclr">Clear</button><button id="mzi">+</button><button id="mzo">&minus;</button>
<label class="mut"><input type="checkbox" id="mfol" checked> follow robot</label>
<label class="mut"><input type="checkbox" id="mbeam" checked> beams</label>
<span class="mut"><label><input type="checkbox" class="msens" data-k="2" checked> <b style="color:#4dabf7">&#9632;</b> left</label> &nbsp;<label><input type="checkbox" class="msens" data-k="1" checked> <b style="color:#e64980">&#9632;</b> front</label> &nbsp;<label><input type="checkbox" class="msens" data-k="0" checked> <b style="color:#ff9f1c">&#9632;</b> right</label> &nbsp;<b style="color:#94a3b8">&mdash;</b> path &nbsp;grid 10 cm &middot; <span id="minfo">off (tick "map ON")</span></span></div>
<canvas id="map" style="display:block;width:100%;height:460px;background:#020617;border-radius:6px"></canvas>
<div class="mut">Odometry starts at (0,0) facing right at every START and drifts over time; each dot is one ToF return placed at the robot's estimated pose at that tick. Faded beams = no return (beyond max range).</div></section>
<section style="grid-column:1/-1"><h2>Parameters</h2>
<div class="row"><button id="reload">reload</button><button data-c="SAVE">SAVE to flash</button><button id="defaults">reset to defaults</button>
<span class="mut">Edited values apply at once (Enter); SAVE keeps them after a reboot.</span></div>
<div id="params"></div></section>
<section style="grid-column:1/-1"><h2>NN weights</h2>
<textarea id="nnw" rows="4" style="width:100%" placeholder="paste best_robot_model.txt or 66 numbers"></textarea>
<div class="row"><input type="file" id="nnf"><button id="nnup">upload</button><button data-c="NNGET">show current</button></div></section>
</main>
<script>
const $=id=>document.getElementById(id);
// ---- link: HTTP when the robot served this page, Bluetooth LE otherwise (same requests, see bleWeb in the firmware)
const ON_ROBOT=location.protocol==='http:'&&!['localhost','127.0.0.1'].includes(location.hostname);
const NUS='6e400001-b5a3-f393-e0a9-e50e24dcca9e',NUS_RX='6e400002-b5a3-f393-e0a9-e50e24dcca9e',NUS_TX='6e400003-b5a3-f393-e0a9-e50e24dcca9e';
const B={rx:null,dev:null,q:Promise.resolve(),buf:'',id:0,pend:new Map(),cur:null,body:[],onLine:null};
function bleFeed(t){B.buf+=t;let i;while((i=B.buf.indexOf('\n'))>=0){let l=B.buf.slice(0,i);B.buf=B.buf.slice(i+1);if(l.endsWith('\r'))l=l.slice(0,-1);
 let m;if(B.cur===null&&(m=/^@(\d+)\{$/.exec(l))){B.cur=+m[1];B.body=[];continue;}
 if(B.cur!==null&&l==='@'+B.cur+'}'){const p=B.pend.get(B.cur);B.pend.delete(B.cur);B.cur=null;if(p){clearTimeout(p.tm);p.res(B.body.join('\n'));}continue;}
 if(B.cur!==null){B.body.push(l);continue;}
 if(B.onLine)B.onLine(l);}}
function bleWrite(t){const by=new TextEncoder().encode(t+'\n');B.q=B.q.then(async()=>{for(let i=0;i<by.length;i+=20){const p=by.slice(i,i+20);
 if(B.rx.writeValueWithoutResponse)await B.rx.writeValueWithoutResponse(p);else await B.rx.writeValue(p);}}).catch(()=>{});return B.q;}
async function bleConnect(){const dev=await navigator.bluetooth.requestDevice({filters:[{services:[NUS]},{namePrefix:'STR-Robot'}],optionalServices:[NUS]});
 const svc=await (await dev.gatt.connect()).getPrimaryService(NUS);B.rx=await svc.getCharacteristic(NUS_RX);const tx=await svc.getCharacteristic(NUS_TX);
 const dec=new TextDecoder();tx.addEventListener('characteristicvaluechanged',e=>bleFeed(dec.decode(e.target.value,{stream:true})));await tx.startNotifications();
 dev.addEventListener('gattserverdisconnected',()=>{B.dev=null;B.rx=null;$('blec').textContent='Connect Bluetooth';addLog('# Bluetooth link lost');});
 B.dev=dev;B.buf='';B.cur=null;$('blec').textContent='Bluetooth: '+dev.name;addLog('# connected over Bluetooth to '+dev.name);loadParams();}
function bleReq(r){if(!B.rx)return Promise.reject(new Error('not connected'));const id=++B.id;
 return new Promise((res,rej)=>{const tm=setTimeout(()=>{B.pend.delete(id);rej(new Error('timeout'));},5000);B.pend.set(id,{res,tm});bleWrite('WEB '+id+' '+r);});}
// api(): fetch() over HTTP, or the same request over Bluetooth; answers have .text() / .json() like a fetch Response.
async function api(path,opt){if(ON_ROBOT)return fetch(path,opt);
 const u=new URL(path,'http://x'),q=u.searchParams;let r;
 if(u.pathname==='/cmd')r='CMD '+(q.get('c')||'');else if(u.pathname==='/tel')r='TEL';else if(u.pathname==='/params')r='PARAMS';
 else if(u.pathname==='/log')r='LOG '+(q.get('since')||0);else if(u.pathname==='/map')r='MAP '+(q.get('since')||0);
 else if(u.pathname==='/nnw')r='NNW '+String(opt&&opt.body||'').replace(/\s+/g,' ').trim();else throw new Error('not over Bluetooth: '+path);
 const t=await bleReq(r);return {text:async()=>t,json:async()=>JSON.parse(t)};}
if(!ON_ROBOT){$('blec').style.display='';$('blec').onclick=()=>bleConnect().catch(e=>addLog('# Bluetooth: '+e.message));
 if(!('bluetooth' in navigator))addLog('# This browser has no Web Bluetooth: use Chrome or Edge (desktop or Android), from https or http://localhost.');}
let mode='',run=0,runid=0,logseq=0,hdr=[];
async function cmd(c){const r=await api('/cmd?c='+encodeURIComponent(c));const t=await r.text();addLog('> '+c+'\n'+t.trim());return t;}
function addLog(t){const l=$('log');l.textContent+=t+'\n';l.scrollTop=1e9;}
document.querySelectorAll('[data-m]').forEach(b=>b.onclick=()=>cmd('MODE '+b.dataset.m));
document.querySelectorAll('[data-c]').forEach(b=>b.onclick=()=>cmd(b.dataset.c));
$('start').onclick=()=>cmd('START');
// Logs: every control tick of a run is in the robot's flash (independent of WiFi). One "run" = START .. STOP, or
// up to a CUT. dl(n) saves segment n as robot_run<n>_<mode>_<time>.csv (readable controller columns included).
function dl(n){const a=document.createElement('a');const t=new Date().toISOString().slice(0,19).replace(/[-:T]/g,'');
 a.href='/runlog.csv?run='+n;a.download=`robot_run${n}_${mode}_${t}.csv`;document.body.appendChild(a);a.click();a.remove();
 addLog('> downloading log of run '+n);}
async function cut(){await cmd('CUT');}
$('cut').onclick=cut;
// STOP: port 81 (never queued behind other requests, see robot_fw.ino) three times, plus the normal /cmd path.
// The answer from port 81 is shown: "STOP acknowledged in N ms" = the robot stopped its motors at that moment.
// No answer = the robot did not get it (WiFi) -- use the robot's power switch.
let stopAck=0;
function estop(){const t0=performance.now(),id=++stopAck;let ok=false;addLog('> STOP sent');
 if(!ON_ROBOT){if(!B.rx){addLog('!! not connected');return;}  // Bluetooth: a plain STOP line, three times; its answer is the ack
  B.onLine=l=>{if(!ok&&id===stopAck&&/^OK stopped/.test(l)){ok=true;addLog('STOP acknowledged by the robot in '+Math.round(performance.now()-t0)+' ms (Bluetooth)');}};
  [0,150,400].forEach(d=>setTimeout(()=>{if(!ok)bleWrite('STOP');},d));
  setTimeout(()=>{if(!ok&&id===stopAck)addLog('!! NO STOP ACK after 2 s over Bluetooth: use the robot\'s power switch.');},2000);return;}
 [0,150,400,900].forEach(d=>setTimeout(()=>{if(ok)return;fetch('http://'+location.hostname+':81/stop',{cache:'no-store'})
  .then(r=>r.text()).then(()=>{if(!ok&&id===stopAck){ok=true;addLog('STOP acknowledged by the robot in '+Math.round(performance.now()-t0)+' ms');}}).catch(()=>{});},d));
 setTimeout(()=>{if(!ok&&id===stopAck)addLog('!! NO STOP ACK after 2 s: the robot did not answer on port 81 (WiFi?). Old firmware or old page? Reload (Ctrl+F5).');},2000);
 cmd('STOP').catch(()=>{});}
$('stop').onpointerdown=e=>{e.preventDefault();estop();};$('stop').onclick=e=>e.preventDefault();
document.addEventListener('keydown',e=>{const t=e.target.tagName;if(t==='TEXTAREA'||(t==='INPUT'&&!['checkbox','range','file','button'].includes(e.target.type)))return;if(e.key===' '||e.key==='Escape'){e.preventDefault();estop();}else if(e.key==='c'||e.key==='C'){e.preventDefault();cut();}});
$('send').onclick=()=>{cmd($('cmd').value);$('cmd').value='';};$('cmd').onkeydown=e=>{if(e.key==='Enter')$('send').onclick();};
$('cdrive').onclick=()=>cmd('CAL DRIVE '+$('cd').value);$('cdist').onclick=()=>cmd('CAL DIST '+$('cdr').value+' '+$('cdrot').value);
$('cspin').onclick=()=>cmd('CAL SPIN '+$('cs').value);$('cturns').onclick=()=>cmd('CAL TURNS '+$('csr').value);
$('ctof').onclick=()=>cmd('CAL TOF '+$('tn').value+' '+($('tt').value||0));
$('lclear').onclick=()=>{if(confirm('Erase the sensor log in flash?'))cmd('LOG CLEAR');};
$('defaults').onclick=async()=>{if(confirm('Restore all compiled-in defaults and erase saved values?')){await cmd('DEFAULTS');loadParams();}};
['ml','mr'].forEach(id=>$(id).oninput=()=>$(id+'v').textContent=$(id).value);
$('mzero').onclick=()=>{$('ml').value=0;$('mr').value=0;$('mlv').textContent=0;$('mrv').textContent=0;};
setInterval(()=>{if(mode==='MANUAL'&&run)api('/cmd?c='+encodeURIComponent('M '+$('ml').value+' '+$('mr').value));},200);
async function loadParams(){const ps=await (await api('/params')).json();const g={};ps.forEach(p=>(g[p.g]=g[p.g]||[]).push(p));
 let h='';for(const k in g){h+=`<h2>${k}</h2><table>`;for(const p of g[k])h+=`<tr><td>${p.n}</td><td><input data-n="${p.n}" value="${p.v}"></td><td class="mut">default ${p.d} · ${p.h}</td></tr>`;h+='</table>';}
 $('params').innerHTML=h;$('params').querySelectorAll('input').forEach(i=>i.onkeydown=e=>{if(e.key==='Enter')cmd('SET '+i.dataset.n+' '+i.value);});}
$('reload').onclick=loadParams;
$('nnup').onclick=async()=>{let t=$('nnw').value;const f=$('nnf').files[0];if(f)t=await f.text();
 const r=await api('/nnw',{method:'POST',body:t});addLog('> NN upload\n'+(await r.text()).trim());};
async function poll(){try{const j=await (await api('/tel')).json();mode=j.mode;run=j.run;runid=j.runid;
 $('pfinal').classList.toggle('on',j.profile==='FINAL');$('psens').classList.toggle('on',j.profile==='SENSORS');
 $('hdr').textContent=`${j.profile==='SENSORS'?'SENSORS (motors off, log '+j.slog+') · ':''}${j.mode} ${j.run?'RUNNING':'stopped'} · ${j.bat} V · loop ${(j.period_us/1000).toFixed(1)} ms · overruns ${j.overruns} · fw ${j.fw||'OLD (no port-81 STOP)'} · up ${j.up_s??'?'} s, started by: ${j.rst??'?'}`;
 document.querySelectorAll('[data-m]').forEach(b=>b.classList.toggle('on',b.dataset.m===j.mode));
 hdr=j.hdr.split(',').slice(1);const v=j.tel.split(',').slice(1);let h='';
 const show=['mode','state','tof_r_mm','tof_f_mm','tof_l_mm','vel_l','vel_r','cmd_l','cmd_r','pwm_l','pwm_r','ticks_l','ticks_r','bat','odo_x','odo_y','odo_th','c0','c1','c2','c3','compute_us','period_us','age_r_ms','age_f_ms','age_l_ms'];
 hdr.forEach((n,i)=>{if(show.includes(n))h+=`<span>${n}</span><span>${v[i]??''}</span>`;});$('tel').innerHTML=h;
 {const g=n=>v[hdr.indexOf(n)],f=(x,d=3)=>isNaN(+x)?'-':(+x).toFixed(d),ST=['navigating','EMERGENCY stop','EMERGENCY reverse'];
  const T={PID:['error L-R m','integral','D (filtered)','turn m/s'],LF:['axis rad','walls seen','centre err m','brake'],LFH:['axis rad','walls seen','centre err m','brake'],NN:['in R','in F','in L','in enc L'],MAP:['speed frac','turn frac','map points','odo heading rad'],'LF-RANSAC':['axis rad','walls seen','centre err m','brake'],'NN-LineFit':['speed frac','turn frac','axis rad','walls seen']}[g('mode')]||['c0','c1','c2','c3'];
  const bar=(t,m)=>`${f(t)} / ${f(m)} <span style="color:${Math.abs(t-m)>0.03?'var(--bad)':'var(--ok)'}">Δ${f(m-t)}</span>`;
  let L=`<span>mode / state</span><span>${g('mode')} · ${ST[+g('state')]??g('state')}</span>`;
  T.forEach((n,i)=>L+=`<span>${n}</span><span>${f(g('c'+i),4)}</span>`);
  L+=`<span>left tgt / meas</span><span>${bar(+g('cmd_l'),+g('vel_l'))}</span><span>right tgt / meas</span><span>${bar(+g('cmd_r'),+g('vel_r'))}</span>`;
  L+=`<span>ToF L F R mm</span><span>${g('filt_l_mm')} ${g('filt_f_mm')} ${g('filt_r_mm')}</span>`;$('live').innerHTML=L;}
 if(j.logseq!==logseq){const L=await (await api('/log?since='+logseq)).json();L.lines.forEach(addLog);logseq=L.seq;}
}catch(e){$('hdr').textContent='link lost';}setTimeout(poll,250);}
// ---- live map (/map): pose + ToF ranges per control tick -> world points
const MC=['#ff9f1c','#e64980','#4dabf7'];const MSHOW=[true,true,true];  // sensor 0 right, 1 front, 2 left (firmware order)
const M={next:0,run:-1,pts:[],path:[],last:null,geo:null,max:1.3,zoom:300,dirty:true};
const MAXPTS=40000;
function mClear(){M.pts=[];M.path=[];M.last=null;M.dirty=true;}
function mAdd(t){  // t = [seq,run,ok,x,y,th,rR,rF,rL]
 const [,rn,ok,x,y,th]=t;
 if(rn!==M.run){M.run=rn;mClear();}  // a new START resets the odometry to (0,0,0): start a new map
 const c=Math.cos(th),s=Math.sin(th);M.last=t;
 const pl=M.path[M.path.length-1];if(!pl||Math.hypot(pl[0]-x,pl[1]-y)>0.005)M.path.push([x,y]);
 if(!M.geo)return;
 for(let k=0;k<3;k++){if(!(ok&(1<<k)))continue;
  const [px,py,ad]=M.geo[k],a=th+ad*Math.PI/180,r=t[6+k];
  const sx=x+c*px-s*py,sy=y+s*px+c*py;M.pts.push([sx+r*Math.cos(a),sy+r*Math.sin(a),k]);}
 if(M.pts.length>MAXPTS)M.pts.splice(0,M.pts.length-MAXPTS);
}
async function mpoll(){if(!$('mon').checked){setTimeout(mpoll,500);return;}try{const j=await (await api('/map?since='+M.next,{cache:'no-store'})).json();
 if(j.next<M.next){M.run=-1;mClear();}  // robot rebooted
 M.geo=j.geo;M.max=j.max;j.t.forEach(mAdd);M.next=j.next;M.dirty=M.dirty||j.t.length>0;
 const L=M.last;$('minfo').textContent=L?`run ${L[1]} · x ${L[3].toFixed(2)} y ${L[4].toFixed(2)} m · heading ${(L[5]*180/Math.PI).toFixed(0)}° · ${M.pts.length} points`:'no ticks yet';
}catch(e){$('minfo').textContent='no map data (link lost?)';}setTimeout(mpoll,500);}
function mDraw(){requestAnimationFrame(mDraw);if(!M.dirty||!$('mon').checked)return;M.dirty=false;
 const cv=$('map'),dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.clientHeight;
 if(cv.width!==Math.round(W*dpr)||cv.height!==Math.round(H*dpr)){cv.width=Math.round(W*dpr);cv.height=Math.round(H*dpr);}
 const g=cv.getContext('2d');g.setTransform(dpr,0,0,dpr,0,0);g.clearRect(0,0,W,H);
 // view: follow = robot in the centre at the chosen zoom; otherwise fit everything seen
 let cx=0,cy=0,k=M.zoom;
 if($('mfol').checked&&M.last){cx=M.last[3];cy=M.last[4];}
 else{let x0=Infinity,x1=-Infinity,y0=Infinity,y1=-Infinity;const ext=p=>{x0=Math.min(x0,p[0]);x1=Math.max(x1,p[0]);y0=Math.min(y0,p[1]);y1=Math.max(y1,p[1]);};
  M.pts.forEach(ext);M.path.forEach(ext);
  if(x0===Infinity){x0=-0.5;x1=0.5;y0=-0.5;y1=0.5;}
  cx=(x0+x1)/2;cy=(y0+y1)/2;k=Math.min(W/Math.max(x1-x0+0.3,0.5),H/Math.max(y1-y0+0.3,0.5));}
 const X=x=>W/2+(x-cx)*k,Y=y=>H/2-(y-cy)*k;  // world y points up on screen
 // grid: 10 cm, every metre brighter
 const gx0=cx-W/2/k,gx1=cx+W/2/k,gy0=cy-H/2/k,gy1=cy+H/2/k;
 if(k*0.1>=6){for(let i=Math.floor(gx0*10);i<=gx1*10;i++){g.strokeStyle=i%10?'#111c33':'#24324d';g.beginPath();g.moveTo(X(i/10),0);g.lineTo(X(i/10),H);g.stroke();}
  for(let i=Math.floor(gy0*10);i<=gy1*10;i++){g.strokeStyle=i%10?'#111c33':'#24324d';g.beginPath();g.moveTo(0,Y(i/10));g.lineTo(W,Y(i/10));g.stroke();}}
 // start marker
 g.strokeStyle='#64748b';g.beginPath();g.arc(X(0),Y(0),5,0,2*Math.PI);g.stroke();
 // path
 if(M.path.length>1){g.strokeStyle='#94a3b8';g.lineWidth=1.5;g.beginPath();g.moveTo(X(M.path[0][0]),Y(M.path[0][1]));
  for(const p of M.path)g.lineTo(X(p[0]),Y(p[1]));g.stroke();g.lineWidth=1;}
 // ToF points, colour per sensor
 const d=Math.max(2,Math.min(4,k*0.006));
 for(const p of M.pts){if(!MSHOW[p[2]])continue;g.fillStyle=MC[p[2]];g.fillRect(X(p[0])-d/2,Y(p[1])-d/2,d,d);}
 // robot body + beams of the newest tick
 const L=M.last;if(L&&M.geo){const [,,ok,x,y,th]=L,c=Math.cos(th),s=Math.sin(th),W2=(p,q)=>[x+c*p-s*q,y+s*p+c*q];
  const fr=M.geo[3],re=M.geo[4],hw=M.geo[5]/2;
  if($('mbeam').checked)for(let i=0;i<3;i++){if(!MSHOW[i])continue;const [px,py,ad]=M.geo[i],a=th+ad*Math.PI/180,[sx,sy]=W2(px,py),hit=ok&(1<<i),r=hit?L[6+i]:M.max;
   g.strokeStyle=MC[i];g.globalAlpha=hit?0.9:0.25;g.setLineDash(hit?[]:[4,4]);g.beginPath();g.moveTo(X(sx),Y(sy));g.lineTo(X(sx+r*Math.cos(a)),Y(sy+r*Math.sin(a)));g.stroke();}
  g.globalAlpha=1;g.setLineDash([]);
  const C=[W2(fr,hw),W2(fr,-hw),W2(-re,-hw),W2(-re,hw)];
  g.fillStyle='rgba(56,189,248,0.25)';g.strokeStyle='#38bdf8';g.lineWidth=2;g.beginPath();C.forEach((p,i)=>i?g.lineTo(X(p[0]),Y(p[1])):g.moveTo(X(p[0]),Y(p[1])));g.closePath();g.fill();g.stroke();
  const [nx,ny]=W2(fr,0);g.beginPath();g.moveTo(X(x),Y(y));g.lineTo(X(nx),Y(ny));g.stroke();g.lineWidth=1;}
 // scale bar
 g.fillStyle='#94a3b8';g.font='12px system-ui';const sb=k>=200?0.1:k>=40?0.5:1;g.fillRect(10,H-14,sb*k,3);g.fillText((sb*100)+' cm',10,H-20);
}
$('mclr').onclick=()=>{mClear();};
$('mzi').onclick=()=>{M.zoom=Math.min(M.zoom*1.4,3000);$('mfol').checked=true;M.dirty=true;};
$('mzo').onclick=()=>{M.zoom=Math.max(M.zoom/1.4,20);$('mfol').checked=true;M.dirty=true;};
['mfol','mbeam','mon'].forEach(id=>$(id).onchange=()=>M.dirty=true);
document.querySelectorAll('.msens').forEach(c=>c.onchange=()=>{MSHOW[+c.dataset.k]=c.checked;M.dirty=true;});
window.addEventListener('resize',()=>M.dirty=true);
mpoll();requestAnimationFrame(mDraw);
if(ON_ROBOT)loadParams();poll();
</script></body></html>)WEBPAGE";
