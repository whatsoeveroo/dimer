// The page your phone shows when you open Dimer's address. It is plain HTML, CSS and JavaScript,
// stored inside the program. It talks to the robot through /api/... addresses (see net.h).
#pragma once

const char DIMER_PAGE[] = R"rawpage(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>Dimer</title>
<style>
:root{--bg:#0e1116;--card:#171b22;--line:#262c36;--text:#e8edf3;--dim:#8a94a3;--accent:#28dcff;--warn:#ffb020;--bad:#ff5a6a;--good:#4be38a}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:15px/1.4 -apple-system,system-ui,sans-serif}
header{position:sticky;top:0;z-index:2;background:var(--bg);padding:10px 14px;display:flex;gap:10px;align-items:center;border-bottom:1px solid var(--line)}
header h1{font-size:18px;margin:0;flex:1}.chip{padding:3px 9px;border-radius:99px;background:var(--card);border:1px solid var(--line);font-size:12px}
main{max-width:760px;margin:0 auto;padding:12px;display:grid;gap:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:12px}
.card h2{font-size:13px;letter-spacing:.06em;text-transform:uppercase;color:var(--dim);margin:0 0 10px}
#cam{width:100%;aspect-ratio:4/3;background:#000;border-radius:10px;object-fit:cover;display:block}
.row{display:flex;gap:8px;flex-wrap:wrap}
button{background:#222a35;color:var(--text);border:1px solid var(--line);border-radius:10px;padding:10px 12px;font:inherit;cursor:pointer;flex:1 1 auto;min-width:84px}
button:active{transform:scale(.97)}button.on{background:var(--accent);color:#001218;border-color:var(--accent)}button.danger{border-color:var(--bad);color:var(--bad)}
.drive{display:grid;grid-template-columns:1fr 64px;gap:12px;align-items:stretch}
#pad{position:relative;aspect-ratio:1;max-height:260px;border-radius:50%;background:radial-gradient(circle,#1e2530 0,#141920 70%);border:1px solid var(--line);touch-action:none;margin:auto;width:100%}
#knob{position:absolute;width:64px;height:64px;border-radius:50%;background:var(--accent);left:50%;top:50%;transform:translate(-50%,-50%);box-shadow:0 0 18px #28dcff66}
.vslider{display:flex;flex-direction:column;align-items:center;gap:6px;color:var(--dim);font-size:12px}
.vslider input{writing-mode:vertical-lr;direction:rtl;height:200px;width:32px}
.stats{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:8px}
.stat{background:#11151b;border-radius:10px;padding:8px 10px}.stat b{display:block;font-size:12px;color:var(--dim);font-weight:500}
.bar{height:6px;background:#0a0d11;border-radius:3px;overflow:hidden;margin-top:4px}.bar i{display:block;height:100%;background:var(--accent)}
.set{display:grid;grid-template-columns:1fr 130px;gap:6px 10px;align-items:center}.set label{font-size:14px}.set small{display:block;color:var(--dim);font-size:12px}
.set input{width:100%;background:#0f1318;color:var(--text);border:1px solid var(--line);border-radius:8px;padding:7px}
details summary{cursor:pointer;color:var(--dim)}.note{color:var(--dim);font-size:13px}
.edge-ok{color:var(--good)}.edge-no{color:var(--bad)}
</style></head><body>
<header><h1 id="name">Dimer</h1><span class="chip" id="state">...</span><span class="chip" id="mood">...</span></header>
<main>
<section class="card"><img id="cam" alt="camera"><p class="note" id="camnote"></p></section>

<section class="card"><h2>Drive</h2>
<div class="drive"><div id="pad"><div id="knob"></div></div>
<div class="vslider"><span>head up</span><input id="tilt" type="range" min="0" max="25" value="0"><span>rest</span></div></div>
<p class="note">Drag to drive. Dimer still refuses to drive off the table edge.</p></section>

<section class="card"><h2>Do something</h2><div class="row">
<button data-c="hello">Say hello</button><button data-c="dance">Dance</button><button data-c="sleep">Sleep</button>
<button data-c="wake">Wake up</button><button id="chase" data-t="chase">Chase ball</button><button id="stay" data-t="stay">Stay put</button>
<button data-c="learnball">Learn ball colour</button><button class="danger" data-c="stop">Stop</button></div>
<p class="note">Learn ball colour: hold the ball in the middle of the camera picture, then press.</p>
<div class="row" id="moods" style="margin-top:8px"></div><div class="row" id="sounds" style="margin-top:8px"></div></section>

<section class="card"><h2>Senses</h2><div class="stats" id="stats"></div></section>

<section class="card"><h2>Settings</h2>
<p class="note">Changes work at once. Press Save to keep them after switching off.</p>
<div class="set" id="settings"></div>
<div class="row" style="margin-top:10px"><button data-c="save">Save</button><button data-c="restart">Restart</button><button class="danger" data-c="reset">Back to defaults</button></div></section>

<section class="card"><details><summary>Track and head tests (hold Dimer in the air)</summary>
<div class="row" style="margin-top:10px"><button data-c="testL" data-a="1">Left forward</button><button data-c="testL" data-a="-1">Left back</button>
<button data-c="testR" data-a="1">Right forward</button><button data-c="testR" data-a="-1">Right back</button><button data-c="tiltzero">Head to rest</button></div>
<p class="note">A track that runs the wrong way: set its flip to 1 below. Head not looking straight ahead at zero: nudge "Head zero pulse" by 10 at a time.</p></details></section>
</main>
<script>
const $=s=>document.querySelector(s);
const cmd=(c,a=0,b=0)=>fetch(`/api/cmd?c=${c}&a=${a}&b=${b}`).catch(()=>{});
const MOODS=["normal","happy","surprised","scared","sleepy","dizzy","love","focused","asleep","angry","sad","skeptic","squint","glee","worried","annoyed"];
const SOUNDS=["beep","hello","happy","question","scared","sleepy","whee","love","dance","friend","found"];
MOODS.forEach((m,i)=>{const b=document.createElement('button');b.textContent=m;b.onclick=()=>cmd('mood',i);$('#moods').append(b)});
SOUNDS.forEach((m,i)=>{const b=document.createElement('button');b.textContent='♪ '+m;b.onclick=()=>cmd('say',i);$('#sounds').append(b)});
document.querySelectorAll('button[data-c]').forEach(b=>b.onclick=()=>{
  if(b.dataset.c==='reset'&&!confirm('Forget all saved settings?'))return;
  cmd(b.dataset.c,b.dataset.a||0)});
document.querySelectorAll('button[data-t]').forEach(b=>b.onclick=()=>cmd(b.dataset.t,b.classList.contains('on')?0:1));
const cam=$('#cam');cam.src=`http://${location.hostname}:81/stream`;
cam.onerror=()=>{$('#camnote').textContent='No camera picture (camera off or not found).'};
$('#tilt').oninput=e=>cmd('tilt',e.target.value);
// joystick
const pad=$('#pad'),knob=$('#knob');let jx=0,jy=0,active=false,timer=null;
function setKnob(x,y){knob.style.left=(50+x*40)+'%';knob.style.top=(50+y*40)+'%'}
function move(e){const r=pad.getBoundingClientRect();let x=(e.clientX-r.left)/r.width*2-1,y=(e.clientY-r.top)/r.height*2-1;
  const d=Math.hypot(x,y);if(d>1){x/=d;y/=d}jx=x;jy=y;setKnob(x,y)}
pad.onpointerdown=e=>{active=true;pad.setPointerCapture(e.pointerId);move(e);
  timer=setInterval(()=>cmd('drive',jx.toFixed(2),(-jy).toFixed(2)),100)};
pad.onpointermove=e=>{if(active)move(e)};
const end=()=>{if(!active)return;active=false;clearInterval(timer);jx=jy=0;setKnob(0,0);cmd('drive',0,0)};
pad.onpointerup=end;pad.onpointercancel=end;
// settings
const HELP={name:['Name','shown on the page and to the other Dimer'],faceRotation:['Face rotation','1 or 3; swap if upside down'],
faceIpsPlugin:['Screen type','0 or 1: change if shapes look slanted or shifted (restart)'],faceInvert:['Invert colours','0 or 1: change if the background is white (restart)'],faceSwapRB:['Swap red/blue','0 or 1: change if the eyes are yellow (restart)'],eyeR:['Eye red','0-255'],eyeG:['Eye green','0-255'],eyeB:['Eye blue','0-255'],
motLFlip:['Left track flip','1 if it runs backwards'],motRFlip:['Right track flip','1 if it runs backwards'],motLTrim:['Left track strength','percent, 100 = normal'],motRTrim:['Right track strength','percent, 100 = normal; raise it if the robot curves right'],driveSpeed:['Drive speed','0-255'],turnSpeed:['Turn speed','0-255'],
tiltZeroUs:['Head zero pulse','microseconds for the resting position (lowest allowed)'],tiltDirection:['Head direction','1 or -1'],tiltUsPerDeg:['Head pulse per degree','about 11'],
soundVolume:['Volume','0-10000'],clapLevel:['Clap level','see loudness below while you clap'],camFlip:['Camera upside down','0 or 1'],camMirror:['Camera mirrored','0 or 1'],
ballHue:['Ball colour (hue)','0 red, 20 orange, 60 yellow, 120 green, 220 blue, 300 pink'],darkLevel:['Dark level','room brightness that means night'],
wifiName:['Home Wi-Fi name','empty = Dimer makes its own Wi-Fi (restart)'],wifiPassword:['Home Wi-Fi password','hidden once set (restart)']};
fetch('/api/config').then(r=>r.json()).then(c=>{$('#name').textContent=c.name;
  for(const k in c){const h=HELP[k]||[k,''];const l=document.createElement('label');l.innerHTML=`${h[0]}<small>${h[1]}</small>`;
    const i=document.createElement('input');i.value=c[k];if(k==='wifiPassword'){i.type='password';i.placeholder='unchanged'}
    if(typeof c[k]==='number'){i.type='number';i.step=k==='tiltUsPerDeg'?'0.1':'1'}
    i.onchange=()=>fetch(`/api/set?k=${k}&v=${encodeURIComponent(i.value)}`);$('#settings').append(l,i)}});
// live status
function stat(label,val,frac){return `<div class="stat"><b>${label}</b>${val}${frac!=null?`<div class="bar"><i style="width:${Math.round(Math.max(0,Math.min(1,frac))*100)}%"></i></div>`:''}</div>`}
async function poll(){try{const s=await (await fetch('/api/status')).json();
  $('#state').textContent=s.state;$('#mood').textContent=s.mood;
  $('#chase').classList.toggle('on',!!s.chase);$('#stay').classList.toggle('on',!!s.stay);
  const e=v=>v?'<span class="edge-no">no table</span>':'<span class="edge-ok">table</span>';
  $('#stats').innerHTML=stat('Energy',s.energy+' %',s.energy/100)+stat('Edge left',e(s.edgeL))+stat('Edge right',e(s.edgeR))+
   stat('Loudness',s.loud,s.loud/20000)+stat('Room light',s.light,s.light/255)+stat('Movement seen',Math.round(s.motion*100)+' %',s.motion*3)+
   stat('Ball',s.ball?`seen, ${Math.round(s.ballSize*1000)/10} % of view`:'not seen')+stat('Head',s.tilt+'°',s.tilt/25)+
   stat('Tracks',`L ${s.motL} / R ${s.motR}`)+stat('Friend',s.friend?`${s.friend} (${s.friendRssi} dBm)`:'none nearby')+
   stat('Camera',s.cam?s.fps+' fps':'off')+stat('Up time',Math.round(s.up/60)+' min')+stat('Address',s.ip)+stat('Free memory',Math.round(s.heap/1024)+' KB');
}catch(e){$('#state').textContent='offline'}setTimeout(poll,400)}
poll();
</script></body></html>)rawpage";
