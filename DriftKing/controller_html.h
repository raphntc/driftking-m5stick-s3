// AUTO-GENERATED from web/controller.html by tools/embed_html.py - do not edit.
#pragma once

static const char CONTROLLER_HTML[] = R"DKHTML(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="theme-color" content="#0b0d16">
<title>DriftKing Controle</title>
<style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
html,body{margin:0;height:100%;overflow:hidden;background:#0b0d16;color:#fff;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;touch-action:none;overscroll-behavior:none}
#app{position:fixed;inset:0;display:grid;grid-template-rows:auto 1fr;padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)}
header{display:flex;align-items:center;gap:10px;padding:6px 12px;background:#141828;border-bottom:2px solid #ff3c5a}
.logo{font-weight:900;letter-spacing:1px;font-size:16px;white-space:nowrap}.logo b{color:#ffd600}
.dot{width:10px;height:10px;border-radius:50%;background:#f33;box-shadow:0 0 8px #f33;flex:none}
.dot.on{background:#3e5;box-shadow:0 0 8px #3e5}
.stat{display:flex;flex-direction:column;align-items:center;min-width:54px;line-height:1.05}
.stat small{font-size:10px;color:#8a90a8;letter-spacing:.5px}.stat span{font-size:18px;font-weight:800;font-variant-numeric:tabular-nums}
#pend{color:#ffd600}#mult{color:#0df}
.sp{flex:1}
button.top{background:#262c44;color:#fff;border:0;border-radius:10px;padding:8px 12px;font-weight:800;font-size:13px}
button.top.go{background:#3e5;color:#062}
button.top.act{background:#0df;color:#023}
main{display:grid;grid-template-columns:1fr 1fr;gap:10px;padding:10px;min-height:0}
#steer{position:relative;background:radial-gradient(circle at 50% 55%,#1b2036,#10131f);border-radius:22px;border:2px solid #232a45;overflow:hidden;display:flex;align-items:center;justify-content:center}
#wheel{width:min(62%,62vh);aspect-ratio:1;border-radius:50%;border:14px solid #2d3557;position:relative;transition:transform .03s linear}
#wheel:before{content:"";position:absolute;left:50%;top:50%;width:100%;height:14px;transform:translate(-50%,-50%);background:#2d3557}
#wheel:after{content:"";position:absolute;left:50%;top:-14px;width:10px;height:22px;transform:translateX(-50%);background:#ff3c5a;border-radius:4px}
#hub{position:absolute;left:50%;top:50%;width:34%;height:34%;transform:translate(-50%,-50%);border-radius:50%;background:#ff3c5a;box-shadow:inset 0 -4px 0 #a01830}
#bar{position:absolute;left:12%;right:12%;bottom:12px;height:8px;background:#232a45;border-radius:4px}
#barv{position:absolute;top:0;bottom:0;left:50%;width:0;background:#0df;border-radius:4px}
.hint{position:absolute;top:10px;left:0;right:0;text-align:center;font-size:12px;color:#6c7392}
#pedals{display:grid;grid-template-columns:1fr 1.15fr;grid-template-rows:1fr 1fr;gap:10px;min-height:0}
.btn{border-radius:20px;display:flex;flex-direction:column;align-items:center;justify-content:center;font-weight:900;font-size:clamp(14px,3.2vw,22px);letter-spacing:1px;border:3px solid rgba(255,255,255,.08);transition:transform .05s,filter .05s;box-shadow:0 6px 0 rgba(0,0,0,.45)}
.btn small{font-size:11px;font-weight:600;opacity:.75;letter-spacing:0;margin-top:2px}
.btn.on{transform:translateY(4px) scale(.97);filter:brightness(1.35);box-shadow:0 2px 0 rgba(0,0,0,.45)}
#hb{background:linear-gradient(#ff8a00,#d65a00)}
#brk{background:linear-gradient(#e0334f,#9e1530)}
#gas{grid-row:1/3;grid-column:2;background:linear-gradient(#36e36a,#11a13e);color:#04230e}
#overlay{position:fixed;inset:0;background:rgba(8,10,18,.94);display:none;align-items:center;justify-content:center;flex-direction:column;gap:14px;text-align:center;padding:20px;z-index:9}
#overlay.show{display:flex}
#overlay h2{margin:0;font-size:22px}#overlay p{margin:0;color:#9aa1bf;max-width:420px}
#flash{position:fixed;inset:0;pointer-events:none;opacity:0;transition:opacity .35s;z-index:8}
#toast{position:fixed;left:50%;top:58px;transform:translateX(-50%);font-weight:900;font-size:24px;text-shadow:0 2px 0 #000;pointer-events:none;opacity:0;transition:opacity .3s;z-index:8;white-space:nowrap}
@media (orientation:portrait){#rot{display:flex!important}}
#rot{display:none;position:fixed;inset:0;background:#0b0d16;z-index:10;align-items:center;justify-content:center;flex-direction:column;gap:12px;font-size:18px;text-align:center;padding:24px}
#rot .ph{width:60px;height:100px;border:4px solid #fff;border-radius:12px;animation:r 1.6s infinite ease-in-out}
@keyframes r{0%,20%{transform:rotate(0)}60%,100%{transform:rotate(-90deg)}}
</style>
</head>
<body>
<div id="app">
  <header>
    <div class="dot" id="dot"></div>
    <div class="logo">DRIFT <b>KING</b></div>
    <div class="stat"><small>PONTOS</small><span id="score">0</span></div>
    <div class="stat"><small>DRIFT</small><span id="pend">-</span></div>
    <div class="stat"><small>MULT</small><span id="mult">x1</span></div>
    <div class="stat"><small>KM/H</small><span id="spd">0</span></div>
    <div class="stat"><small>VOLTA</small><span id="lap">-</span></div>
    <div class="sp"></div>
    <button class="top" id="tilt">TOQUE</button>
    <button class="top" id="fs">&#x26F6;</button>
    <button class="top go" id="start">START</button>
  </header>
  <main>
    <div id="steer">
      <div class="hint" id="hint">arraste para os lados para virar</div>
      <div id="wheel"><div id="hub"></div></div>
      <div id="bar"><div id="barv"></div></div>
    </div>
    <div id="pedals">
      <div class="btn" id="hb">FREIO DE M&Atilde;O<small>drift!</small></div>
      <div class="btn" id="brk">FREIO<small>r&eacute; parado</small></div>
      <div class="btn" id="gas">ACELERA</div>
    </div>
  </main>
</div>
<div id="flash"></div>
<div id="toast"></div>
<div id="overlay"><h2 id="ovt">Conectando...</h2><p id="ovp">Ligando ao DriftKing pelo Wi-Fi do M5Stick.</p></div>
<div id="rot"><div class="ph"></div>Gire o celular para jogar na horizontal</div>
<script>
(()=>{
const $=id=>document.getElementById(id);
const S={steer:0,thr:0,brk:0,hb:0};
let ws=null,connected=false,mode='touch',lastState=-1,tiltSeen=0;
const host=location.hostname||'192.168.4.1';

// ---------------- websocket
function connect(){
  try{ws=new WebSocket('ws://'+host+':81/');}catch(e){setTimeout(connect,1000);return;}
  ws.onopen=()=>{connected=true;$('dot').classList.add('on');$('overlay').classList.remove('show');};
  ws.onclose=()=>{connected=false;$('dot').classList.remove('on');showOverlay('Reconectando...','Verifique se o celular continua no Wi-Fi do DriftKing.');setTimeout(connect,800);};
  ws.onerror=()=>{try{ws.close();}catch(e){}};
  ws.onmessage=e=>{let m;try{m=JSON.parse(e.data);}catch(_){return;}
    if(m.t==='s')hud(m);else if(m.t==='e')ev(m);};
}
function showOverlay(t,p){$('ovt').textContent=t;$('ovp').textContent=p;$('overlay').classList.add('show');}
function send(s){if(ws&&ws.readyState===1)ws.send(s);}
let lastPkt='';
function pkt(){return 'i,'+Math.round(S.steer*100)+','+Math.round(S.thr*100)+','+Math.round(S.brk*100)+','+S.hb;}
function push(){const p=pkt();if(p!==lastPkt){lastPkt=p;send(p);}}   // send changes right away
setInterval(()=>{lastPkt=pkt();send(lastPkt);},33);                 // heartbeat 30 Hz

// ---------------- HUD from the game
const STATES=['TITULO','LARGADA','CORRIDA','PAUSA','FIM'];
function hud(m){
  $('score').textContent=m.sc;
  $('pend').textContent=m.pd>0?'+'+m.pd:'-';
  $('mult').textContent='x'+m.m;
  $('spd').textContent=m.sp;
  $('lap').textContent=m.st===2||m.st===1||m.st===3?m.lap+'/'+m.laps:'-';
  const b=$('start');
  if(m.st!==lastState){lastState=m.st;
    b.textContent=(m.st===0||m.st===4)?'START':'REINICIAR';
    b.className='top'+((m.st===0||m.st===4)?' go':'');
  }
}
function vib(p){if(navigator.vibrate)try{navigator.vibrate(p);}catch(e){}}
function flash(col){const f=$('flash');f.style.background=col;f.style.transition='none';f.style.opacity=.35;requestAnimationFrame(()=>{f.style.transition='opacity .4s';f.style.opacity=0;});}
function toast(txt,col){const t=$('toast');t.textContent=txt;t.style.color=col;t.style.opacity=1;clearTimeout(toast.h);toast.h=setTimeout(()=>t.style.opacity=0,1100);}
function ev(m){
  switch(m.e){
    case 'bank':vib([30,40,30]);flash('#3e5');toast('+'+m.v,'#ffd600');break;
    case 'wipe':vib(250);flash('#f33');toast('PERDEU O DRIFT','#f55');break;
    case 'crash':vib([80,40,80]);flash('#f33');break;
    case 'mult':vib(25);break;
    case 'lap':vib([40,60,40]);toast('VOLTA!','#0df');break;
    case 'count':vib(40);break;
    case 'go':vib(200);toast('VAI!','#3e5');break;
    case 'finish':vib([100,60,100,60,200]);toast('FIM! '+m.v+' pts','#ffd600');break;
  }
}

// ---------------- pedals (multi-touch via pointer events)
function pedal(id,key,val){
  const el=$(id),active=new Set();
  const upd=()=>{const on=active.size>0;S[key]=on?val:0;el.classList.toggle('on',on);push();};
  el.addEventListener('pointerdown',e=>{e.preventDefault();active.add(e.pointerId);try{el.setPointerCapture(e.pointerId);}catch(_){};if(key==='hb')vib(15);upd();});
  const end=e=>{active.delete(e.pointerId);upd();};
  ['pointerup','pointercancel','lostpointercapture'].forEach(t=>el.addEventListener(t,end));
}
pedal('gas','thr',1);pedal('brk','brk',1);pedal('hb','hb',1);

// ---------------- steering (relative drag)
const st=$('steer');let sp=null,sx=0;
const RANGE=()=>Math.max(60,st.clientWidth*0.22);
function setSteer(v){S.steer=Math.max(-1,Math.min(1,v));drawSteer();push();}
function drawSteer(){
  $('wheel').style.transform='rotate('+(S.steer*120)+'deg)';
  const bv=$('barv');const w=Math.abs(S.steer)*50;bv.style.width=w+'%';bv.style.left=(S.steer<0?50-w:50)+'%';
}
st.addEventListener('pointerdown',e=>{if(mode!=='touch')return;e.preventDefault();sp=e.pointerId;sx=e.clientX;try{st.setPointerCapture(sp);}catch(_){};});
st.addEventListener('pointermove',e=>{if(e.pointerId!==sp)return;setSteer((e.clientX-sx)/RANGE());});
const sEnd=e=>{if(e.pointerId!==sp)return;sp=null;setSteer(0);};
['pointerup','pointercancel','lostpointercapture'].forEach(t=>st.addEventListener(t,sEnd));

// ---------------- tilt steering (optional)
function onTilt(e){
  if(mode!=='tilt')return;tiltSeen=Date.now();
  const ang=(screen.orientation&&screen.orientation.angle)||window.orientation||0;
  let v=e.beta||0;               // landscape: beta tilts like a wheel
  if(ang===270||ang===-90)v=-v;
  setSteer(v/28);
}
$('tilt').onclick=async()=>{
  if(mode==='tilt'){mode='touch';$('tilt').textContent='TOQUE';$('tilt').classList.remove('act');$('hint').textContent='arraste para os lados para virar';setSteer(0);return;}
  try{if(typeof DeviceOrientationEvent!=='undefined'&&DeviceOrientationEvent.requestPermission){const r=await DeviceOrientationEvent.requestPermission();if(r!=='granted')throw 0;}}catch(e){toast('Sem acesso ao giroscopio','#f55');return;}
  mode='tilt';tiltSeen=0;$('tilt').textContent='INCLINAR';$('tilt').classList.add('act');$('hint').textContent='incline o celular como um volante';
  window.addEventListener('deviceorientation',onTilt);
  setTimeout(()=>{if(mode==='tilt'&&!tiltSeen){toast('Giroscopio indisponivel','#f55');$('tilt').click();}},1200);
};

// ---------------- buttons
$('start').onclick=()=>{send('start');vib(30);};
$('fs').onclick=()=>{const d=document.documentElement;
  if(!document.fullscreenElement){(d.requestFullscreen||d.webkitRequestFullscreen||(()=>{})).call(d);try{screen.orientation.lock('landscape').catch(()=>{});}catch(e){}}
  else (document.exitFullscreen||document.webkitExitFullscreen).call(document);};
document.addEventListener('contextmenu',e=>e.preventDefault());
document.addEventListener('visibilitychange',()=>{if(document.hidden){S.thr=S.brk=S.hb=0;setSteer(0);}});

showOverlay('Conectando...','Ligando ao DriftKing pelo Wi-Fi do M5Stick.');
drawSteer();connect();
})();
</script>
</body>
</html>
)DKHTML";
