// The page your phone shows when you open Dimer's address. It is plain HTML, CSS and JavaScript,
// stored inside the program. It talks to the robot through /api/... addresses (see net.h).
#pragma once

const char DIMER_PAGE[] = R"rawpage(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>Theodor</title>
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="theme-color" content="#000000">
<style>
:root{--bg:#000;--group:#1c1c1e;--cell:#2c2c2e;--sep:#38383a;--text:#fff;--dim:#8e8e93;--blue:#0a84ff;--green:#30d158;--red:#ff453a;--orange:#ff9f0a;--r:14px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;background:var(--bg);color:var(--text);font:17px/1.35 -apple-system,BlinkMacSystemFont,"SF Pro Text","Helvetica Neue",system-ui,sans-serif;-webkit-font-smoothing:antialiased}
header{position:sticky;top:0;z-index:5;padding:12px 18px 10px;background:rgba(0,0,0,.72);-webkit-backdrop-filter:saturate(180%) blur(20px);backdrop-filter:saturate(180%) blur(20px);border-bottom:.5px solid var(--sep)}
header h1{font:700 30px/1.1 -apple-system,"SF Pro Display",system-ui,sans-serif;letter-spacing:-.02em;margin:0}
.sub{display:flex;gap:6px;margin-top:6px}.chip{font-size:13px;color:var(--dim);background:var(--group);padding:3px 10px;border-radius:99px}
main{max-width:640px;margin:0 auto;padding:14px 16px 40px;display:grid;grid-template-columns:minmax(0,1fr);gap:22px}
h2{font-size:13px;font-weight:400;color:var(--dim);text-transform:uppercase;letter-spacing:.02em;margin:0 0 7px 16px}
.group{background:var(--group);border-radius:var(--r);overflow:hidden}
.pad{padding:14px 16px}
.camwrap{position:relative;width:100%;margin:0 auto;aspect-ratio:4/3;background:#000;overflow:hidden;border-radius:var(--r)}
.camwrap.side{width:min(100%,300px);aspect-ratio:3/4}
#facebox{position:absolute;display:none;border:2px solid var(--green);border-radius:10px;box-shadow:0 0 0 1px #0008;pointer-events:none;transition:all .15s}
#cam{position:absolute;left:50%;top:50%;width:100%;height:100%;object-fit:cover;transform:translate(-50%,-50%)}.camwrap.side #cam{width:133.34%;height:75%}
.top{display:flex;align-items:center;justify-content:space-between;gap:12px}
#stopbig{background:var(--red);color:#fff;font-weight:700;font-size:18px;padding:13px 30px;border-radius:99px}
.camrow{display:flex;justify-content:center;margin-top:10px}.camrow button{padding:8px 16px;border-radius:99px;font-size:14px}
.note{color:var(--dim);font-size:13px;margin:8px 16px 0}
.cell{display:flex;align-items:center;justify-content:space-between;gap:12px;min-height:46px;padding:0 16px;border-top:.5px solid var(--sep)}.cell:first-child{border-top:0}
.cell span{flex:1}
.switch{position:relative;width:51px;height:31px;border-radius:99px;background:#39393d;border:0;padding:0;min-width:0;flex:none;transition:background .2s}
.switch::after{content:"";position:absolute;top:2px;left:2px;width:27px;height:27px;border-radius:50%;background:#fff;box-shadow:0 2px 6px #0006;transition:transform .2s}
.switch.on{background:var(--green)}.switch.on::after{transform:translateX(20px)}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
button{font:500 15px -apple-system,system-ui,sans-serif;color:var(--text);background:var(--cell);border:0;border-radius:12px;padding:12px 8px;cursor:pointer}
button:active{opacity:.6}button.tint{color:var(--blue)}button.danger{color:var(--red)}button.primary{background:var(--blue);color:#fff}
.scroll{display:flex;gap:8px;overflow-x:auto;padding:12px 16px;scrollbar-width:none}.scroll::-webkit-scrollbar{display:none}
.scroll button{flex:none;border-radius:99px;padding:8px 14px;font-size:14px}
#pad{position:relative;aspect-ratio:1;width:min(100%,280px);margin:6px auto;border-radius:50%;background:radial-gradient(circle at 50% 40%,#3a3a3c,#1c1c1e 70%);box-shadow:inset 0 1px 0 #ffffff14,inset 0 -8px 24px #0008;touch-action:none}
#knob{position:absolute;width:72px;height:72px;border-radius:50%;left:50%;top:50%;transform:translate(-50%,-50%);background:linear-gradient(#f5f5f7,#c7c7cc);box-shadow:0 6px 16px #000a}
.stats{display:grid;grid-template-columns:1fr 1fr}
.stat{padding:11px 16px;border-top:.5px solid var(--sep)}.stat:nth-child(odd){border-right:.5px solid var(--sep)}.stat:nth-child(-n+2){border-top:0}
.stat b{display:block;font-size:12px;font-weight:400;color:var(--dim);margin-bottom:2px}
.bar{height:4px;background:#3a3a3c;border-radius:2px;overflow:hidden;margin-top:6px}.bar i{display:block;height:100%;background:var(--blue);border-radius:2px}
.set{display:grid;grid-template-columns:1fr 120px}.set label,.set input{border-top:.5px solid var(--sep)}
.set label{padding:10px 16px;font-size:15px}.set small{display:block;color:var(--dim);font-size:12px}
.set input{width:100%;background:transparent;color:var(--blue);border-left:0;border-right:0;border-bottom:0;padding:10px 16px;font:inherit;font-size:15px;text-align:right;outline:none}
.set label:nth-of-type(1),.set input:nth-of-type(1){border-top:0}
details summary{list-style:none;padding:13px 16px;cursor:pointer;color:var(--blue)}details summary::-webkit-details-marker{display:none}
.edge-ok{color:var(--green)}.edge-no{color:var(--red)}
</style></head><body>
<header><div class="top"><h1 id="name">Theodor</h1><button id="stopbig" data-c="stop">STOP</button></div><div class="sub"><span class="chip" id="state">...</span><span class="chip" id="mood">...</span></div></header>
<main>
<section><div class="camwrap side" id="cambox"><img id="cam" alt="camera"><div id="facebox"></div></div><div class="camrow"><button class="tint" data-c="camturn">Turn picture</button></div><p class="note" id="camnote"></p></section>

<section><h2>Drive</h2><div class="group pad"><div id="pad"><div id="knob"></div></div>
<p class="note" style="text-align:center;margin:6px 0 0">Drag to drive. Stay put is on at every start; switch it off and Dimer drives around by itself.</p></div></section>

<section><h2>Behaviour</h2><div class="group">
<div class="cell"><span>Stay put</span><button class="switch" id="stay" data-t="stay" aria-label="Stay put"></button></div>
<div class="cell"><span>Chase the ball</span><button class="switch" id="chase" data-t="chase" aria-label="Chase ball"></button></div>
<div class="cell"><span>Follow me</span><button class="switch" id="follow" data-t="follow" aria-label="Follow me"></button></div>
</div><p class="note">Follow me: Dimer looks for your face and turns on the spot to keep facing you. It works with Stay put on, and STOP switches it off. Sit in front of it, in good light, up to about 1.5 m away.</p></section>

<section><h2>Do something</h2><div class="group pad"><div class="grid">
<button class="tint" data-c="hello">Say hello</button><button class="tint" data-c="dance">Dance</button><button class="tint" data-c="sleep">Sleep</button>
<button class="tint" data-c="wake">Wake up</button><button class="tint" data-c="learnball">Learn ball</button><button class="tint" data-c="fixscreen">Fix screen</button></div>
<p class="note" style="margin:10px 0 0">Learn ball: hold the ball in the middle of the picture, then tap. Fix screen: if the eyes are frozen, tap it and wait 2 seconds. Tap again only if they are still frozen (up to 7 times).</p></div></section>

<section><h2>Moods</h2><div class="group"><div class="scroll" id="moods"></div></div></section>
<section><h2>Sounds</h2><div class="group"><div class="scroll" id="sounds"></div></div></section>

<section><h2>Senses</h2><div class="group stats" id="stats"></div></section>

<section><h2>Settings</h2><div class="group"><div class="set" id="settings"></div></div>
<p class="note">Changes work at once. Save keeps them after switching off.</p>
<div class="grid" style="margin-top:10px"><button class="primary" data-c="save">Save</button><button class="tint" data-c="restart">Restart</button><button class="danger" data-c="reset">Defaults</button></div></section>

<section><div class="group"><details><summary>Track tests (hold Dimer in the air)</summary>
<div class="grid pad" style="grid-template-columns:1fr 1fr"><button data-c="testL" data-a="1">Left forward</button><button data-c="testL" data-a="-1">Left back</button>
<button data-c="testR" data-a="1">Right forward</button><button data-c="testR" data-a="-1">Right back</button></div>
<p class="note" style="margin:0 16px 14px">A track that runs the wrong way: set its flip to 1 in Settings.</p></details></div></section>
</main>
<script>
const $=s=>document.querySelector(s);
// Give up on a lost request, so one lost reply never freezes the page.
const get=(u,ms)=>{const a=new AbortController(),t=setTimeout(()=>a.abort(),ms);return fetch(u,{signal:a.signal,cache:'no-store'}).then(r=>r.text()).finally(()=>clearTimeout(t))};
const cmd=(c,a=0,b=0,ms=4000)=>get(`/api/cmd?c=${c}&a=${a}&b=${b}`,ms).catch(()=>{});
const MOODS=["normal","happy","surprised","scared","sleepy","dizzy","love","focused","asleep","angry","sad","skeptic","squint","glee","worried","annoyed"];
const SOUNDS=["beep","hello","happy","question","scared","sleepy","whee","love","dance","friend","found"];
const cap=t=>t[0].toUpperCase()+t.slice(1);
MOODS.forEach((m,i)=>{const b=document.createElement('button');b.textContent=cap(m);b.onclick=()=>cmd('mood',i);$('#moods').append(b)});
SOUNDS.forEach((m,i)=>{const b=document.createElement('button');b.textContent='♪ '+cap(m);b.onclick=()=>cmd('say',i);$('#sounds').append(b)});
document.querySelectorAll('button[data-c]').forEach(b=>b.onclick=()=>{
  if(b.dataset.c==='reset'&&!confirm('Forget all saved settings?'))return;
  cmd(b.dataset.c,b.dataset.a||0)});
document.querySelectorAll('button[data-t]').forEach(b=>b.onclick=()=>cmd(b.dataset.t,b.classList.contains('on')?0:1));
const cam=$('#cam');cam.src=`http://${location.hostname}:81/stream`;
cam.onerror=()=>{$('#camnote').textContent='No camera picture (camera off or not found).';   // ask again in a while
  setTimeout(()=>{cam.src=`http://${location.hostname}:81/stream?t=${Date.now()}`},4000)};
cam.onload=()=>{if($('#camnote').textContent.startsWith('No camera'))$('#camnote').textContent=''};
// joystick
const pad=$('#pad'),knob=$('#knob');let jx=0,jy=0,active=false,timer=null;
function setKnob(x,y){knob.style.left=(50+x*36)+'%';knob.style.top=(50+y*36)+'%'}
function move(e){const r=pad.getBoundingClientRect();let x=(e.clientX-r.left)/r.width*2-1,y=(e.clientY-r.top)/r.height*2-1;
  const d=Math.hypot(x,y);if(d>1){x/=d;y/=d}jx=x;jy=y;setKnob(x,y)}
// One drive message at a time, so old ones never pile up on a slow link.
let driving=false;async function sendDrive(){if(driving)return;driving=true;await cmd('drive',jx.toFixed(2),(-jy).toFixed(2),500);driving=false}
pad.onpointerdown=async e=>{active=true;pad.setPointerCapture(e.pointerId);move(e);
  driving=true;await cmd('drive',0,0,1000);driving=false;if(!active)return;   // a fresh start after STOP
  clearInterval(timer);timer=setInterval(sendDrive,100)};
pad.onpointermove=e=>{if(active)move(e)};
const end=()=>{if(!active)return;active=false;clearInterval(timer);jx=jy=0;setKnob(0,0);cmd('drive',0,0);setTimeout(()=>{if(!active)cmd('drive',0,0)},300)};
pad.onpointerup=end;pad.onpointercancel=end;$('#stopbig').addEventListener('pointerdown',()=>{end();cmd('stop')});
document.addEventListener('visibilitychange',()=>{if(document.hidden)end()});
// settings
const HIDE=['tiltZeroUs','tiltDirection','tiltUsPerDeg'];
const HELP={name:['Name','shown on the page and to the other Dimer'],faceRotation:['Face rotation','1 or 3; swap if upside down'],
faceIpsPlugin:['Screen type','0 or 1: change if shapes look slanted or shifted (restart)'],faceInvert:['Invert colours','0 or 1: change if the background is white (restart)'],faceSwapRB:['Swap red/blue','0 or 1: change if the eyes are yellow (restart)'],eyeR:['Eye red','0-255'],eyeG:['Eye green','0-255'],eyeB:['Eye blue','0-255'],
motLFlip:['Left track flip','1 if it runs backwards'],motRFlip:['Right track flip','1 if it runs backwards'],motLTrim:['Left track strength','percent, 100 = normal'],motRTrim:['Right track strength','percent, 100 = normal; raise it if the robot curves right'],driveSpeed:['Drive speed','0-255'],turnSpeed:['Turn speed','0-255'],
tiltZeroUs:['Head zero pulse','microseconds for the resting position'],tiltDirection:['Head direction','1 or -1'],tiltUsPerDeg:['Head pulse per degree','about 11'],
soundVolume:['Volume','0-10000'],clapLevel:['Clap level','see loudness below while you clap'],camFlip:['Camera upside down','0 or 1'],camMirror:['Camera mirrored','0 or 1'],
ballHue:['Ball colour (hue)','0 red, 20 orange, 60 yellow, 120 green, 220 blue, 300 pink'],darkLevel:['Dark level','room brightness that means night'],
wifiName:['Home Wi-Fi name','empty = Dimer makes its own Wi-Fi (restart)'],wifiPassword:['Home Wi-Fi password','hidden once set (restart)']};
fetch('/api/config').then(r=>r.json()).then(c=>{$('#name').textContent=c.name;
  for(const k in c){if(HIDE.includes(k))continue;const h=HELP[k]||[k,''];const l=document.createElement('label');l.innerHTML=`${h[0]}<small>${h[1]}</small>`;
    const i=document.createElement('input');i.value=c[k];if(k==='wifiPassword'){i.type='password';i.placeholder='unchanged'}
    if(typeof c[k]==='number'){i.type='number';i.step=k==='tiltUsPerDeg'?'0.1':'1'}
    i.onchange=()=>fetch(`/api/set?k=${k}&v=${encodeURIComponent(i.value)}`);$('#settings').append(l,i)}});
// live status
function stat(label,val,frac){return `<div class="stat"><b>${label}</b>${val}${frac!=null?`<div class="bar"><i style="width:${Math.round(Math.max(0,Math.min(1,frac))*100)}%"></i></div>`:''}</div>`}
async function poll(){try{const s=JSON.parse(await get('/api/status',3000));
  $('#state').textContent=s.state;$('#mood').textContent=s.mood;
  if(s.camturn!==undefined){$('#cambox').classList.toggle('side',s.camturn%180!==0);cam.style.transform=`translate(-50%,-50%) rotate(${s.camturn}deg)`}
  if(!s.driving)$('#camnote').textContent='Tracks are switched off after a fault. Restart Dimer to drive again.';
  $('#chase').classList.toggle('on',!!s.chase);$('#stay').classList.toggle('on',!!s.stay);$('#follow').classList.toggle('on',!!s.follow);
  const fb=$('#facebox');if(s.face){fb.style.display='block';fb.style.left=((s.faceX*.5+.5-s.faceW/2)*100)+'%';fb.style.top=((s.faceY*.5+.5-s.faceH/2)*100)+'%';
    fb.style.width=(s.faceW*100)+'%';fb.style.height=(s.faceH*100)+'%'}else fb.style.display='none';
  const e=v=>v?'<span class="edge-no">no table</span>':'<span class="edge-ok">table</span>';
  $('#stats').innerHTML=stat('Mood energy',s.energy+' %',s.energy/100)+stat('Edge left',e(s.edgeL))+stat('Edge right',e(s.edgeR))+
   stat('Loudness',s.loud,s.loud/20000)+stat('Room light',s.light,s.light/255)+stat('Movement seen',Math.round(s.motion*100)+' %',s.motion*3)+
   stat('Ball',s.ball?`seen, ${Math.round(s.ballSize*1000)/10} %`:'not seen')+
   stat('Face',!s.cam?'no camera':s.face?'seen':s.look?'not seen':'not looking (busy)')+stat('Face search',s.faceMs?s.faceMs+' ms each':'-')+
   stat('Voice',s.quiet?`resting ${s.quiet} s (too many sounds)`:'ready')+stat('Ears',s.ears?'listening':'resting a minute (too many claps)')+
   stat('Tracks',`L ${s.motL} / R ${s.motR}`)+stat('Friend',s.friend?`${s.friend} (${s.friendRssi} dBm)`:'none nearby')+
   stat('Camera',s.cam?s.fps+' fps':'off')+stat('Up time',Math.round(s.up/60)+' min')+stat('Last start',s.reset)+stat('Track faults',s.faults)+stat('Wi-Fi signal',s.rssi?s.rssi+' dBm'+(s.rssi>-67?' good':s.rssi>-75?' weak':' very weak'):'no home Wi-Fi')+stat('Address',s.ip)+stat('Build',s.build+' / '+s.part)+stat('Free memory',Math.round(s.heap/1024)+' KB');
}catch(e){$('#state').textContent='offline'}setTimeout(poll,400)}
poll();
</script></body></html>)rawpage";
