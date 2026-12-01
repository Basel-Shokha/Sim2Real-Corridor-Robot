// webpage.h - the tuning page served at http://<robot>/ . Plain HTML/JS, no internet needed.
// It only talks to the robot through /cmd (the same text commands as serial/TCP), /params, /tel, /log, /nnw.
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
<button data-m="NN">NN</button><button data-m="PID">PID</button><button data-m="LF">LineFit</button><button data-m="MAP">NN-map</button><button data-m="MANUAL">Manual</button>
<button id="start">START</button><button class="stop" id="stop" title="Space or Esc">STOP (Space)</button>
<button id="cut" title="C: save the log so far as a file, keep driving">CUT LOG (C)</button><button id="dlast" title="Download the newest log segment">Download last log</button><label class="mut"><input type="checkbox" id="autodl" checked> auto-download on STOP / CUT</label>
<span id="hdr" class="mut"></span></header>
<main>
<section><h2>Live controller</h2><div class="kv" id="live"></div>
<div class="mut">Wheel target (what the controller asks, after speed_scale) vs measured (encoders), m/s. REACT [v] [mm] measures the reaction time.</div></section>
<section><h2>Live telemetry</h2><div class="kv" id="tel"></div></section>
<section><h2>Manual drive (m/s)</h2>
<div class="row">Left <input id="ml" type="range" min="-0.4" max="0.4" step="0.01" value="0"><span id="mlv">0</span></div>
<div class="row">Right <input id="mr" type="range" min="-0.4" max="0.4" step="0.01" value="0"><span id="mrv">0</span></div>
<div class="row"><button id="kbd" title="MANUAL + START, then drive with the arrow keys; Space / Esc stops">Keyboard drive (arrows)</button> speed <input id="kv" type="range" min="0.03" max="0.156" step="0.005" value="0.10"><span id="kvv">0.10</span> m/s</div>
<div class="row"><button id="mzero">zero</button><span class="mut">Sent every 200 ms while MANUAL runs; the robot stops if it hears nothing for link_to_s.</span></div></section>
<section><h2>Profile &amp; sensor test</h2>
<div class="row"><button data-c="LOAD FINAL" id="pfinal">FINAL (drive)</button><button data-c="LOAD SENSORS" id="psens">SENSORS (motors off)</button></div>
<div class="mut">SENSORS: every control tick (ToF data-ready) is recorded. With robot_link.py connected (WiFi or USB)
the records stream to the PC; otherwise (also with only this page open) they go to the flash log. The summary gives
reading age, loop period, sensor rate, noise and the <b>tof_latency_s</b> value for the sim.</div>
<div class="row"><button data-c="LOG SUMMARY">Summary</button><button data-c="LOG STATUS">Log status</button>
<a href="/senslog.csv" download="senslog.csv"><button>Download sensor log (CSV)</button></a><a href="/runlog.csv" download="runlog_all.csv"><button>Download ALL runs (CSV)</button></a>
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
let mode='',run=0,runid=0,logseq=0,hdr=[];
async function cmd(c){const r=await fetch('/cmd?c='+encodeURIComponent(c));const t=await r.text();addLog('> '+c+'\n'+t.trim());return t;}
function addLog(t){const l=$('log');l.textContent+=t+'\n';l.scrollTop=1e9;}
document.querySelectorAll('[data-m]').forEach(b=>b.onclick=()=>cmd('MODE '+b.dataset.m));
document.querySelectorAll('[data-c]').forEach(b=>b.onclick=()=>cmd(b.dataset.c));
$('start').onclick=()=>cmd('START');
// Logs: every control tick of a run is in the robot's flash (independent of WiFi). One "run" = START .. STOP, or
// up to a CUT. dl(n) saves segment n as robot_run<n>_<mode>_<time>.csv (readable controller columns included).
// The robot sends raw 100-byte records (/runlog.bin, run_log.h RunRec); the CSV is built here (same columns as
// /runlog.csv), which is ~4.5x less to transfer and no float formatting on the robot.
const RUN_HDR='t_ms,run,mode,state,tof_r_mm,tof_f_mm,tof_l_mm,st_r,st_f,st_l,fresh,in_r_m,in_f_m,in_l_m,enc_l_in,enc_r_in,dt_s,'+
 'out_l,out_r,speed_scale,cmd_l,cmd_r,vel_l,vel_r,pwm_l,pwm_r,c0,c1,c2,c3,age_r_ms,age_f_ms,age_l_ms,odo_x,odo_y,odo_th,ctrl_raw_l,ctrl_raw_r';
const NAMED={1:'nn_in_r,nn_in_f,nn_in_l,nn_in_enc_l,nn_in_enc_r,nn_out_l,nn_out_r',2:'pid_err_LminusR_m,pid_integral,pid_deriv,pid_turn_mps',
 3:'lf_axis_rad,lf_walls_seen,lf_centre_err_m,lf_brake'};
const MODES={0:'IDLE',1:'NN',2:'PID',3:'LF',4:'MANUAL',5:'CAL',6:'MAP'};
function g(x,p){if(!isFinite(x))return String(x);if(x===0)return '0';let s=x.toPrecision(p);
 if(s.includes('e')){let[m,e]=s.split('e');if(m.includes('.'))m=m.replace(/0+$/,'').replace(/\.$/,'');const n=+e;return m+'e'+(n<0?'-':'+')+String(Math.abs(n)).padStart(2,'0');}
 if(s.includes('.'))s=s.replace(/0+$/,'').replace(/\.$/,'');return s;}
function runCsv(buf,named,vmax){const d=new DataView(buf),R=100,n=Math.floor(buf.byteLength/R),out=[RUN_HDR+(named&&NAMED[named]?','+NAMED[named]:'')];
 for(let i=0;i<n;i++){const o=i*R,f=k=>d.getFloat32(o+k,true),u8=k=>d.getUint8(o+k),u16=k=>d.getUint16(o+k,true),i16=k=>d.getInt16(o+k,true);
  const ss=f(76),c=[f(40),f(44),f(48),f(52)],v=[
   (d.getUint32(o,true)/1000).toFixed(3),u16(4),u8(6),u8(7),u16(60),u16(62),u16(64),u8(66),u8(67),u8(68),u8(69),
   g(f(8),9),g(f(12),9),g(f(16),9),g(f(20),9),g(f(24),9),g(f(28),9),g(f(32),9),g(f(36),9),g(ss,4),
   Math.fround(f(32)*ss).toFixed(5),Math.fround(f(36)*ss).toFixed(5),f(20).toFixed(5),f(24).toFixed(5),i16(56),i16(58),
   g(c[0],6),g(c[1],6),g(c[2],6),g(c[3],6),(u16(70)/100).toFixed(2),(u16(72)/100).toFixed(2),(u16(74)/100).toFixed(2),
   f(80).toFixed(4),f(84).toFixed(4),f(88).toFixed(4),f(92).toFixed(5),f(96).toFixed(5)];
  if(named===1){const F=Math.fround,ms=F(vmax>0?vmax:1);v.push(c[0].toFixed(5),c[1].toFixed(5),c[2].toFixed(5),c[3].toFixed(5),(F(F(f(24)/ms)+1)*0.5).toFixed(5),F(f(92)/ms).toFixed(5),F(f(96)/ms).toFixed(5));}
  else if(named===2||named===3)v.push(g(c[0],6),g(c[1],6),g(c[2],6),g(c[3],6));
  out.push(v.join(','));}
 return {csv:out.join('\n')+'\n',n};}
async function dl(n){const t0=performance.now();addLog('> downloading log of run '+n+' ...');
 try{const r=await fetch('/runlog.bin?run='+n,{cache:'no-store'});const buf=await r.arrayBuffer();
  const run=r.headers.get('X-Run')||n,md=+(r.headers.get('X-Mode')||0),vmax=+(r.headers.get('X-Vmax')||0);
  const {csv,n:recs}=runCsv(buf,md,vmax);if(!recs){addLog('log of run '+run+' is empty');return;}
  const t=new Date().toISOString().slice(0,19).replace(/[-:T]/g,''),a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}));a.download=`robot_run${run}_${MODES[md]||md}_${t}.csv`;
  document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),5000);
  addLog(`saved ${a.download}: ${recs} ticks, ${(buf.byteLength/1024).toFixed(0)} KB in ${((performance.now()-t0)/1000).toFixed(1)} s`);}
 catch(e){addLog('!! log download failed: '+e+' (Download last log tries again; the log stays in the robot)');}}
$('dlast').onclick=()=>dl('last');
async function cut(){const t=await cmd('CUT');const m=t.match(/CUT log (\d+) ended/);if(m&&$('autodl').checked)setTimeout(()=>dl(m[1]),300);}
$('cut').onclick=cut;
// STOP: port 81 (never queued behind other requests, see robot_fw.ino) three times, plus the normal /cmd path.
// The answer from port 81 is shown: "STOP acknowledged in N ms" = the robot stopped its motors at that moment.
// No answer = the robot did not get it (WiFi) -- use the robot's power switch.
let stopAck=0;
function estop(){const t0=performance.now(),id=++stopAck;let ok=false;addLog('> STOP sent');
 if(kbd){kbd=false;$('kbd').classList.remove('on');for(const k in keys)keys[k]=false;}
 const wasRun=run,rid=runid;if(wasRun&&$('autodl').checked)setTimeout(()=>dl(rid),1500);
 [0,150,400,900].forEach(d=>setTimeout(()=>{if(ok)return;fetch('http://'+location.hostname+':81/stop',{cache:'no-store'})
  .then(r=>r.text()).then(()=>{if(!ok&&id===stopAck){ok=true;addLog('STOP acknowledged by the robot in '+Math.round(performance.now()-t0)+' ms');}}).catch(()=>{});},d));
 setTimeout(()=>{if(!ok&&id===stopAck)addLog('!! NO STOP ACK after 2 s: the robot did not answer on port 81 (WiFi?). Old firmware or old page? Reload (Ctrl+F5).');},2000);
 cmd('STOP').catch(()=>{});}
$('stop').onpointerdown=e=>{e.preventDefault();estop();};$('stop').onclick=e=>e.preventDefault();
document.addEventListener('keydown',e=>{if(kbd&&e.key.startsWith('Arrow')){e.preventDefault();if(!keys[e.key]){keys[e.key]=true;kdown[e.key]=performance.now();kbdApply();}return;}
 const t=e.target.tagName;if(t==='TEXTAREA'||(t==='INPUT'&&!['checkbox','range','file','button'].includes(e.target.type)))return;if(e.key===' '||e.key==='Escape'){e.preventDefault();estop();}else if(e.key==='c'||e.key==='C'){e.preventDefault();cut();}});
$('send').onclick=()=>{cmd($('cmd').value);$('cmd').value='';};$('cmd').onkeydown=e=>{if(e.key==='Enter')$('send').onclick();};
$('cdrive').onclick=()=>cmd('CAL DRIVE '+$('cd').value);$('cdist').onclick=()=>cmd('CAL DIST '+$('cdr').value+' '+$('cdrot').value);
$('cspin').onclick=()=>cmd('CAL SPIN '+$('cs').value);$('cturns').onclick=()=>cmd('CAL TURNS '+$('csr').value);
$('ctof').onclick=()=>cmd('CAL TOF '+$('tn').value+' '+($('tt').value||0));
$('lclear').onclick=()=>{if(confirm('Erase the sensor log in flash?'))cmd('LOG CLEAR');};
$('defaults').onclick=async()=>{if(confirm('Restore all compiled-in defaults and erase saved values?')){await cmd('DEFAULTS');loadParams();}};
['ml','mr'].forEach(id=>$(id).oninput=()=>$(id+'v').textContent=$(id).value);
// Keyboard drive: arrows = forward / back / turn (combine: up+left = curve left); release = stop the wheels.
// The targets go out at once on every key change and every 200 ms as a heartbeat (the robot stops after link_to_s).
let kbd=false;const keys={};
// Gentle start: a key starts at 25 % of the speed and reaches 100 % after 0.7 s held (a tap = a small nudge).
const kdown={};
function ramp(k){if(!keys[k])return 0;const h=performance.now()-(kdown[k]||performance.now());return Math.min(1,0.25+0.75*h/700);}
function kbdApply(){const V=+$('kv').value;let l=0,r=0;
 const fu=ramp('ArrowUp'),fd=ramp('ArrowDown'),fl=ramp('ArrowLeft'),fr=ramp('ArrowRight');
 const v=V*Math.max(fu,fd),t=V*0.6*Math.max(fl,fr);
 if(keys.ArrowUp){l+=v;r+=v;}if(keys.ArrowDown){l-=v;r-=v;}
 if(keys.ArrowLeft){l-=t;r+=t;}if(keys.ArrowRight){l+=t;r-=t;}
 const c=x=>Math.max(-0.156,Math.min(0.156,x)).toFixed(3);
 $('ml').value=c(l);$('mr').value=c(r);$('mlv').textContent=c(l);$('mrv').textContent=c(r);
 if(kbd)fetch('/cmd?c='+encodeURIComponent('M '+c(l)+' '+c(r))).catch(()=>{});}
$('kv').oninput=()=>{$('kvv').textContent=(+$('kv').value).toFixed(3);kbdApply();};
$('kbd').onclick=async()=>{if(kbd){estop();return;}
 for(const k in keys)keys[k]=false;$('kbd').blur();
 await cmd('MODE MANUAL');
 // The robot stops MANUAL by itself after link_to_s (0.5 s) without a command: start the heartbeat BEFORE START
 // (the START answer can take a few hundred ms over WiFi) and send the first target right after it.
 kbd=true;$('kbd').classList.add('on');
 const t=await cmd('START');
 if(!/^OK/.test(t.trim())){kbd=false;$('kbd').classList.remove('on');addLog('keyboard drive NOT started: '+t.trim());return;}
 kbdApply();addLog('keyboard drive ON: arrow keys drive, Space / Esc stops');};
// Heartbeat for keyboard drive: every 100 ms (half the robot's 0.5 s link timeout would be too tight at 200 ms).
setInterval(()=>{if(kbd)kbdApply();},100);
document.addEventListener('keyup',e=>{if(kbd&&e.key.startsWith('Arrow')){e.preventDefault();keys[e.key]=false;kbdApply();}});
window.addEventListener('blur',()=>{if(kbd){for(const k in keys)keys[k]=false;kbdApply();}});  // window left: wheels stop
$('mzero').onclick=()=>{$('ml').value=0;$('mr').value=0;$('mlv').textContent=0;$('mrv').textContent=0;};
setInterval(()=>{if(!kbd&&mode==='MANUAL'&&run)fetch('/cmd?c='+encodeURIComponent('M '+$('ml').value+' '+$('mr').value));},200);
async function loadParams(){const ps=await (await fetch('/params')).json();const g={};ps.forEach(p=>(g[p.g]=g[p.g]||[]).push(p));
 let h='';for(const k in g){h+=`<h2>${k}</h2><table>`;for(const p of g[k])h+=`<tr><td>${p.n}</td><td><input data-n="${p.n}" value="${p.v}"></td><td class="mut">default ${p.d} · ${p.h}</td></tr>`;h+='</table>';}
 $('params').innerHTML=h;$('params').querySelectorAll('input').forEach(i=>i.onkeydown=e=>{if(e.key==='Enter')cmd('SET '+i.dataset.n+' '+i.value);});}
$('reload').onclick=loadParams;
$('nnup').onclick=async()=>{let t=$('nnw').value;const f=$('nnf').files[0];if(f)t=await f.text();
 const r=await fetch('/nnw',{method:'POST',body:t});addLog('> NN upload\n'+(await r.text()).trim());};
async function poll(){try{const j=await (await fetch('/tel')).json();mode=j.mode;run=j.run;runid=j.runid;
 $('pfinal').classList.toggle('on',j.profile==='FINAL');$('psens').classList.toggle('on',j.profile==='SENSORS');
 $('hdr').textContent=`${j.profile==='SENSORS'?'SENSORS (motors off, log '+j.slog+') · ':''}${j.mode} ${j.run?'RUNNING':'stopped'} · ${j.bat} V · loop ${(j.period_us/1000).toFixed(1)} ms · overruns ${j.overruns} · fw ${j.fw||'OLD (no port-81 STOP)'} · up ${j.up_s??'?'} s, started by: ${j.rst??'?'}${j.heap?` · RAM free ${(j.heap/1024).toFixed(0)} KB (largest block ${(j.heap_blk/1024).toFixed(0)} KB)`:''}`;
 document.querySelectorAll('[data-m]').forEach(b=>b.classList.toggle('on',b.dataset.m===j.mode));
 hdr=j.hdr.split(',').slice(1);const v=j.tel.split(',').slice(1);let h='';
 const show=['mode','state','tof_r_mm','tof_f_mm','tof_l_mm','vel_l','vel_r','cmd_l','cmd_r','pwm_l','pwm_r','ticks_l','ticks_r','bat','odo_x','odo_y','odo_th','c0','c1','c2','c3','compute_us','period_us','age_r_ms','age_f_ms','age_l_ms'];
 hdr.forEach((n,i)=>{if(show.includes(n))h+=`<span>${n}</span><span>${v[i]??''}</span>`;});$('tel').innerHTML=h;
 {const g=n=>v[hdr.indexOf(n)],f=(x,d=3)=>isNaN(+x)?'-':(+x).toFixed(d),ST=['navigating','EMERGENCY stop','EMERGENCY reverse'];
  const T={PID:['error L-R m','integral','D (filtered)','turn m/s'],LF:['axis rad','walls seen','centre err m','brake'],NN:['in R','in F','in L','in enc L']}[g('mode')]||['c0','c1','c2','c3'];
  const bar=(t,m)=>`${f(t)} / ${f(m)} <span style="color:${Math.abs(t-m)>0.03?'var(--bad)':'var(--ok)'}">Δ${f(m-t)}</span>`;
  let L=`<span>mode / state</span><span>${g('mode')} · ${ST[+g('state')]??g('state')}</span>`;
  T.forEach((n,i)=>L+=`<span>${n}</span><span>${f(g('c'+i),4)}</span>`);
  L+=`<span>left tgt / meas</span><span>${bar(+g('cmd_l'),+g('vel_l'))}</span><span>right tgt / meas</span><span>${bar(+g('cmd_r'),+g('vel_r'))}</span>`;
  L+=`<span>ToF L F R mm</span><span>${g('filt_l_mm')} ${g('filt_f_mm')} ${g('filt_r_mm')}</span>`;$('live').innerHTML=L;}
 if(j.logseq!==logseq){const L=await (await fetch('/log?since='+logseq)).json();L.lines.forEach(addLog);logseq=L.seq;}
}catch(e){$('hdr').textContent='link lost';}setTimeout(poll,250);}
loadParams();poll();
</script></body></html>)WEBPAGE";
