// Control page served by wifi_car.cpp.

#pragma once
#include <Arduino.h>

const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="theme-color" content="#0b0d10">
<title>RC Car</title>
<style>
:root{--bg:#0b0d10;--panel:#12161b;--line:#232a33;--fg:#d7dde5;--muted:#6b7684;--accent:#ffb000;--ok:#3ddc97;--bad:#ff5d5d;
  --mono:ui-monospace,"SF Mono","Cascadia Mono",Consolas,Menlo,monospace}
*{box-sizing:border-box}
html,body{height:100%;margin:0;overscroll-behavior:none}
body{background:var(--bg);color:var(--fg);font:14px/1.3 var(--mono);display:flex;flex-direction:column;align-items:center;
  justify-content:center;gap:22px;min-height:100dvh;
  padding:16px max(16px,env(safe-area-inset-right)) max(16px,env(safe-area-inset-bottom)) max(16px,env(safe-area-inset-left));
  touch-action:none;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
.wrap{width:min(100%,520px);display:grid;gap:14px}
header{display:flex;justify-content:space-between;align-items:baseline;border-bottom:1px solid var(--line);padding-bottom:10px}
h1{margin:0;font-size:15px;font-weight:600;letter-spacing:.22em}
header span{color:var(--muted);font-size:11px;letter-spacing:.14em}
#telemetry,.t2{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));border:1px solid var(--line);background:var(--panel);border-radius:6px}
.t2 div,#telemetry div{padding:9px 10px;border-left:1px solid var(--line);min-width:0}
.t2 div:first-child,#telemetry div:first-child{border-left:0}
.t2 small,#telemetry small{display:block;color:var(--muted);font-size:10px;letter-spacing:.14em;margin-bottom:3px}
.t2 b,#telemetry b{font-weight:500;font-size:13px;font-variant-numeric:tabular-nums;white-space:nowrap}
.ok{color:var(--ok)}.bad{color:var(--bad)}.live{color:var(--accent)}
#deck{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,.8fr) minmax(0,1fr) minmax(0,1fr);align-items:center;gap:10px}
.col{display:grid;gap:10px}
button{width:100%;aspect-ratio:1;padding:0;border:1px solid var(--line);border-radius:6px;background:var(--panel);color:var(--fg);
  font:600 11px var(--mono);letter-spacing:.16em;display:grid;place-items:center;touch-action:none;-webkit-tap-highlight-color:transparent;
  transition:background .06s,border-color .06s,color .06s}
button svg{width:38%;height:38%;fill:none;stroke:currentColor;stroke-width:1.75;stroke-linecap:square}
button.on{border-color:var(--accent);color:var(--accent);background:rgba(255,176,0,.1);box-shadow:inset 0 0 0 1px var(--accent)}
button.stop{color:var(--bad);border-color:rgba(255,93,93,.45)}
button.stop.on{border-color:var(--bad);color:var(--bad);background:rgba(255,93,93,.12);box-shadow:inset 0 0 0 1px var(--bad)}
#auto{display:grid;grid-template-columns:minmax(0,1.4fr) repeat(3,minmax(0,1fr));gap:10px}
#auto button{aspect-ratio:auto;padding:12px 0}
#dots i{display:inline-block;width:10px;height:10px;margin-right:5px;border:1px solid var(--muted);border-radius:2px}
#dots i.on{background:var(--accent);border-color:var(--accent)}
footer{color:var(--muted);font-size:10px;letter-spacing:.14em;text-align:center}
/* Phone held sideways: throttle under the left thumb, steering under the right. */
@media (orientation:landscape) and (max-height:520px){
  .wrap{width:min(100%,900px);--b:min(20vw,calc((100dvh - 130px)/2))}
  header,footer{display:none}
  .t2 small{display:none}
  #deck{grid-template-columns:var(--b) 1fr var(--b) var(--b)}
  button.stop{width:calc(var(--b)*.8);justify-self:center}
}
</style></head><body>
<div class="wrap">
<header><h1>RC CAR</h1><span>ESP32 OVERRIDE</span></header>
<div id="telemetry">
<div><small>LINK</small><b id="link">--</b></div>
<div><small>LATENCY</small><b id="lat">--</b></div>
<div><small>SIGNAL</small><b id="sig">--</b></div>
<div><small>COMMAND</small><b id="cmd">IDLE</b></div>
</div>
<div id="telemetry2" class="t2">
<div><small>LINE L C R</small><b id="dots"><i></i><i></i><i></i></b></div>
<div><small>COLOUR</small><b id="col">--</b></div>
<div><small>SPEED</small><b id="spd">--</b></div>
<div><small>AUTO</small><b id="aut">OFF</b></div>
</div>
<div id="auto">
<button id="autoBtn">FOLLOW LINE</button>
<button data-speed="-1">SLOWER</button>
<button data-speed="1">FASTER</button>
<button data-stopcol="1">STOP: OFF</button>
</div>
<div id="deck">
<div class="col">
<button data-v="1" aria-label="Forward"><svg viewBox="0 0 24 24"><path d="M5 15l7-7 7 7"/></svg></button>
<button data-v="2" aria-label="Back"><svg viewBox="0 0 24 24"><path d="M5 9l7 7 7-7"/></svg></button>
</div>
<button data-v="3" class="stop" aria-label="Brake">BRAKE</button>
<button data-v="4" aria-label="Left"><svg viewBox="0 0 24 24"><path d="M15 5l-7 7 7 7"/></svg></button>
<button data-v="8" aria-label="Right"><svg viewBox="0 0 24 24"><path d="M9 5l7 7-7 7"/></svg></button>
</div>
<footer>W A S D &middot; ARROWS &middot; SPACE = BRAKE</footer>
</div>
<script>
const NAMES={1:'FWD',2:'REV',3:'BRAKE',4:'LEFT',5:'FWD + L',6:'REV + L',7:'BRAKE',8:'RIGHT',9:'FWD + R',10:'REV + R',11:'BRAKE'};
const KEYS={w:1,arrowup:1,s:2,arrowdown:2,a:4,arrowleft:4,d:8,arrowright:8,' ':3};
const $=id=>document.getElementById(id);
const touches=new Map(),keys=new Set();
const session=Math.floor(Math.random()*1e9);
let sent=0,seq=0,lastOk=0,holdStart=0;
function current(){
  let v=0;
  touches.forEach(x=>v|=x);keys.forEach(k=>v|=KEYS[k]);
  if((v&12)===12)v&=~12;
  return v;
}
function set(id,text,cls){const e=$(id);e.textContent=text;e.className=cls||''}
function online(ms){lastOk=Date.now();set('link','ONLINE','ok');set('lat',Math.round(ms)+' ms')}
function show(v){set('cmd',v?(NAMES[v]||v):'IDLE',v?'live':'')}
function lost(stopped){set('link','LOST','bad');set('lat','--');if(stopped)set('cmd','STOPPED','bad')}
// Every request gives up after 400 ms so stalled ones cannot pile up.
function get(path){
  const stop=new AbortController(),timer=setTimeout(()=>stop.abort(),400),t0=performance.now();
  return fetch(path,{cache:'no-store',signal:stop.signal}).then(r=>{if(!r.ok)throw 0;online(performance.now()-t0);return r})
    .finally(()=>clearTimeout(timer));
}
function send(v){get('/c?v='+v+'&s='+session+'&n='+(++seq)).then(()=>show(current())).catch(()=>{})}
function tick(force){
  const v=current();
  if(v&&!sent)holdStart=Date.now();
  if(force||v||sent){send(v);sent=v}
  // The car lets go 0.3 s after the last command it received; say so as soon as that is true.
  if(v&&Date.now()-Math.max(lastOk,holdStart)>350)lost(true);
}
setInterval(()=>tick(false),80);
// Speed = share of frames that carry FORWARD/BACK: [frames on, out of]. Short cycles keep it smooth.
const LEVELS=[[1,5],[1,4],[1,3],[1,2],[2,3],[3,4],[4,5],[1,0]],STOPS=['OFF','RED','GREEN','BLUE'];
const level=()=>{const i=LEVELS.findIndex(l=>st.period&&l[0]===st.on&&l[1]===st.period);return i<0?LEVELS.length-1:i};
let st={on:1,period:0,stop:0,auto:0};
function poll(){
  get('/status').then(r=>r.json()).then(s=>{st=s;set('sig',s.rssi+' dBm');
    document.querySelectorAll('#dots i').forEach((d,i)=>d.className=(s.line>>(2-i))&1?'on':'');
    set('col',s.colour+' '+s.rgbc.join(' '));set('spd',(s.period?Math.round(100*s.on/s.period):100)+' %');
    set('aut',s.auto?'ON':(s.reason?s.reason.toUpperCase():'OFF'),s.auto?'live':'');
    $('autoBtn').textContent=s.auto?'STOP':'FOLLOW LINE';$('autoBtn').classList.toggle('on',!!s.auto);
    document.querySelector('[data-stopcol]').textContent='STOP: '+STOPS[s.stop];
    if(s.auto)show(s.command)}).catch(()=>{if(Date.now()-lastOk>1500){lost(false);set('sig','--')}});
}
setInterval(poll,400);poll();
const setting=q=>get('/set?'+q).then(poll).catch(()=>{});
$('autoBtn').addEventListener('click',()=>setting('auto='+(st.auto?0:1)));
document.querySelectorAll('[data-speed]').forEach(b=>b.addEventListener('click',()=>{
  const l=LEVELS[Math.max(0,Math.min(LEVELS.length-1,level()+ +b.dataset.speed))];
  setting('on='+l[0]+'&period='+l[1])}));
document.querySelector('[data-stopcol]').addEventListener('click',()=>setting('stop='+((st.stop+1)%4)));
document.querySelectorAll('#deck button').forEach(b=>{
  const down=e=>{e.preventDefault();try{b.setPointerCapture(e.pointerId)}catch(_){}
    touches.set(e.pointerId,+b.dataset.v);b.classList.add('on');tick(true)};
  const up=e=>{if(!touches.delete(e.pointerId))return;b.classList.remove('on');tick(true)};
  b.addEventListener('pointerdown',down);b.addEventListener('pointerup',up);
  b.addEventListener('pointercancel',up);b.addEventListener('lostpointercapture',up);
  b.addEventListener('contextmenu',e=>e.preventDefault());
});
addEventListener('keydown',e=>{const k=e.key.toLowerCase();if(k in KEYS){e.preventDefault();if(!keys.has(k)){keys.add(k);tick(true)}}});
addEventListener('keyup',e=>{if(keys.delete(e.key.toLowerCase()))tick(true)});
function releaseAll(){keys.clear();touches.clear();document.querySelectorAll('.on').forEach(b=>b.classList.remove('on'));tick(true)}
addEventListener('blur',releaseAll);
document.addEventListener('visibilitychange',()=>{if(document.hidden)releaseAll()});
</script></body></html>)HTML";
