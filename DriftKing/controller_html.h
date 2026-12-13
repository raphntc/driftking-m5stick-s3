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
header{display:flex;align-items:center;gap:8px;padding:6px 10px;background:#141828;border-bottom:2px solid #ff3c5a}
.logo{font-weight:900;letter-spacing:1px;font-size:16px;white-space:nowrap;cursor:pointer}.logo b{color:#ffd600}
.dot{width:10px;height:10px;border-radius:50%;background:#f33;box-shadow:0 0 8px #f33;flex:none}
.dot.on{background:#3e5;box-shadow:0 0 8px #3e5}
.stat{display:flex;flex-direction:column;align-items:center;min-width:50px;line-height:1.05}
.stat small{font-size:10px;color:#8a90a8;letter-spacing:.5px}.stat span{font-size:18px;font-weight:800;font-variant-numeric:tabular-nums}
#pend{color:#ffd600}#mult{color:#0df}
#ping{font-size:11px;font-weight:800;color:#8a90a8;min-width:38px;text-align:center;font-variant-numeric:tabular-nums}
#ping.ok{color:#3e5}#ping.mid{color:#ffd600}#ping.bad{color:#f55}
.sp{flex:1}
button.top{background:#262c44;color:#fff;border:0;border-radius:10px;padding:8px 11px;font-weight:800;font-size:13px}
button.top.go{background:#3e5;color:#062}
button.top.act{background:#0df;color:#023}
main{display:grid;grid-template-columns:1fr 1fr;gap:10px;padding:10px;min-height:0}
#steer{position:relative;background:radial-gradient(circle at 50% 55%,#1b2036,#10131f);border-radius:22px;border:2px solid #232a45;overflow:hidden;display:flex;align-items:center;justify-content:center}
#wheel{width:min(62%,62vh);aspect-ratio:1;border-radius:50%;border:14px solid #2d3557;position:relative}
#wheel:before{content:"";position:absolute;left:50%;top:50%;width:100%;height:14px;transform:translate(-50%,-50%);background:#2d3557}
#wheel:after{content:"";position:absolute;left:50%;top:-14px;width:10px;height:22px;transform:translateX(-50%);background:#ff3c5a;border-radius:4px}
#hub{position:absolute;left:50%;top:50%;width:34%;height:34%;transform:translate(-50%,-50%);border-radius:50%;background:#ff3c5a;box-shadow:inset 0 -4px 0 #a01830}
#bar{position:absolute;left:12%;right:12%;bottom:12px;height:8px;background:#232a45;border-radius:4px}
#barv{position:absolute;top:0;bottom:0;left:50%;width:0;background:#0df;border-radius:4px}
.hint{position:absolute;top:10px;left:0;right:0;text-align:center;font-size:12px;color:#6c7392}
#pedals{display:grid;grid-template-columns:1fr 1.15fr;grid-template-rows:1fr 1fr;gap:10px;min-height:0}
.btn{position:relative;overflow:hidden;border-radius:20px;display:flex;flex-direction:column;align-items:center;justify-content:center;font-weight:900;font-size:clamp(14px,3.2vw,22px);letter-spacing:1px;border:3px solid rgba(255,255,255,.08);transition:transform .05s,filter .05s;box-shadow:0 6px 0 rgba(0,0,0,.45)}
.btn small{font-size:11px;font-weight:600;opacity:.75;letter-spacing:0;margin-top:2px}
.btn.on{transform:translateY(4px) scale(.97);filter:brightness(1.3);box-shadow:0 2px 0 rgba(0,0,0,.45)}
.btn .lvl{position:absolute;left:0;right:0;bottom:0;height:0;background:rgba(255,255,255,.22);pointer-events:none}
.btn .pct{position:absolute;top:8px;right:12px;font-size:12px;font-weight:800;opacity:.8;font-variant-numeric:tabular-nums}
#hb{background:linear-gradient(#ff8a00,#d65a00)}
#brk{background:linear-gradient(#e0334f,#9e1530)}
#gas{grid-row:1/3;grid-column:2;background:linear-gradient(#36e36a,#11a13e);color:#04230e}
.ov{position:fixed;inset:0;background:rgba(8,10,18,.94);display:none;align-items:center;justify-content:center;flex-direction:column;gap:14px;text-align:center;padding:20px;z-index:9}
.ov.show{display:flex}
#overlay h2{margin:0;font-size:22px}#overlay p{margin:0;color:#9aa1bf;max-width:420px}
#flash{position:fixed;inset:0;pointer-events:none;opacity:0;transition:opacity .35s;z-index:8}
#bkd{position:fixed;right:10px;top:54px;background:#0d1020e8;border:1px solid #2a3150;border-radius:10px;padding:8px 10px;font:12px/1.45 ui-monospace,monospace;color:#cfd6ee;pointer-events:none;opacity:0;transition:opacity .3s;z-index:7;min-width:170px}
#bkd b{color:#ffd600}#bkd .r{display:flex;justify-content:space-between;gap:12px}#bkd .t{border-top:1px solid #2a3150;margin-top:3px;padding-top:3px;font-weight:900;font-size:14px}
#toast{position:fixed;left:50%;top:58px;transform:translateX(-50%);font-weight:900;font-size:24px;text-shadow:0 2px 0 #000;pointer-events:none;opacity:0;transition:opacity .3s;z-index:8;white-space:nowrap}
/* ajustes */
#cfg{justify-content:flex-start;align-items:stretch;text-align:left;padding:12px 16px;overflow-y:auto;touch-action:pan-y;user-select:auto}
#cfg h2{margin:0;font-size:18px;display:flex;align-items:center;gap:10px}
#cfg h3{margin:6px 0 0;font-size:13px;color:#ffd600;letter-spacing:1px}
.cols{display:grid;grid-template-columns:1fr 1fr;gap:6px 24px}
.row{display:grid;grid-template-columns:120px 1fr 48px;align-items:center;gap:8px;font-size:13px;color:#c8cde0}
.row output{text-align:right;font-weight:800;color:#fff;font-variant-numeric:tabular-nums}
.row input[type=range]{width:100%;accent-color:#0df;touch-action:pan-x}
.seg{display:flex;gap:4px}.seg button{flex:1;background:#262c44;color:#fff;border:0;border-radius:8px;padding:7px 4px;font-weight:700;font-size:12px}
.seg button.act{background:#0df;color:#023}
#diag{font-size:12px;color:#9aa1bf;line-height:1.6}#diag b{color:#fff}
.ok2{color:#3e5}.no2{color:#f55}
/* painel de desempenho */
#perf{position:fixed;right:10px;top:54px;width:250px;background:rgba(10,12,22,.88);border:1px solid #2d3557;border-radius:10px;padding:6px 8px;font-size:11px;color:#c8cde0;z-index:7;pointer-events:none;display:none;font-variant-numeric:tabular-nums}
#perf.show{display:block}#perf canvas{width:100%;height:60px;display:block}
#perf .big{font-size:14px;font-weight:900;color:#fff}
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
    <div class="logo" id="logo" title="toque para ver o desempenho">DRIFT <b>KING</b></div>
    <div class="stat"><small>PONTOS</small><span id="score">0</span></div>
    <div class="stat"><small>DRIFT</small><span id="pend">-</span></div>
    <div class="stat"><small>MULT</small><span id="mult">x1</span></div>
    <div class="stat"><small>KM/H</small><span id="spd">0</span></div>
    <div class="stat"><small>VOLTA</small><span id="lap">-</span></div>
    <div class="sp"></div>
    <div id="ping">--ms</div>
    <button class="top" id="tilt">TOQUE</button>
    <button class="top" id="cfgb" aria-label="ajustes">&#9881;</button>
    <button class="top" id="fs" aria-label="tela cheia">&#x26F6;</button>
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
      <div class="btn" id="brk"><div class="lvl"></div><span class="pct"></span>FREIO<small>r&eacute; parado</small></div>
      <div class="btn" id="gas"><div class="lvl"></div><span class="pct"></span>ACELERA<small id="gash">mais alto = mais pé</small></div>
    </div>
  </main>
</div>
<div id="flash"></div>
<div id="toast"></div>
<div id="bkd"></div>
<div id="perf"><div><span class="big" id="pfps">-- fps</span> &nbsp;quadro <b id="pft">--</b> ms &middot; pior <b id="pmx">--</b></div><canvas id="pgraph" width="500" height="120"></canvas><div id="pstages"></div><div id="pinfo"></div></div>
<div class="ov" id="overlay"><h2 id="ovt">Conectando...</h2><p id="ovp">Ligando ao DriftKing pelo Wi-Fi do M5Stick.</p></div>
<div class="ov" id="cfg">
  <h2><span>AJUSTES DO CONTROLE</span><span class="sp"></span><button class="top go" id="cfgok">PRONTO</button></h2>
  <div class="cols">
    <div>
      <h3>VOLANTE</h3>
      <div class="row"><span>Sensibilidade</span><input type="range" id="c_sens" min="0.5" max="2" step="0.05"><output id="o_sens"></output></div>
      <div class="row"><span>Curva (suave no centro)</span><input type="range" id="c_expo" min="0" max="1" step="0.05"><output id="o_expo"></output></div>
      <div class="row"><span>Zona morta</span><input type="range" id="c_dead" min="0" max="0.2" step="0.01"><output id="o_dead"></output></div>
      <div class="row"><span>Volta ao centro</span><div class="seg" id="c_ret"><button data-v="inst">Na hora</button><button data-v="fast">Rápida</button><button data-v="slow">Lenta</button><button data-v="hold">Não volta</button></div><span></span></div>
      <h3>INCLINAR</h3>
      <div class="row"><span>Ângulo máximo</span><input type="range" id="c_tilt" min="15" max="45" step="1"><output id="o_tilt"></output></div>
      <div class="row"><span>Posição reta</span><button class="top" id="zero">ZERAR AGORA</button><output id="o_zero"></output></div>
    </div>
    <div>
      <h3>PEDAIS</h3>
      <div class="row"><span>Acelerador e freio</span><div class="seg" id="c_ana"><button data-v="1">Analógico</button><button data-v="0">Liga/desliga</button></div><span></span></div>
      <h3>JOGO (salvo no M5Stick)</h3>
      <div class="row"><span>Ajudas</span><div class="seg" id="g_as"><button data-v="2">Iniciante ×0,6</button><button data-v="1">Normal ×0,8</button><button data-v="0">Pro ×1,0</button></div><span></span></div>
      <div class="row"><span>Física</span><div class="seg" id="g_ph"><button data-v="1">2.0</button><button data-v="0">Clássica</button></div><span></span></div>
      <h3>TELA E DESEMPENHO</h3>
      <div class="row"><span>Painel de desempenho</span><div class="seg" id="c_perf"><button data-v="1">Mostrar</button><button data-v="0">Esconder</button></div><span></span></div>
      <h3>DIAGNÓSTICO</h3>
      <div id="diag"></div>
      <button class="top" id="reset" style="margin-top:8px">Voltar ao padrão</button>
    </div>
  </div>
</div>
<div id="rot"><div class="ph"></div>Gire o celular para jogar na horizontal</div>
<script>
(()=>{
const $=id=>document.getElementById(id);
const clamp=(v,a,b)=>v<a?a:v>b?b:v;

// ---------------- ajustes (salvos no celular)
const DEF={sens:1,expo:0.3,dead:0.04,ret:'fast',tilt:28,zero:0,ana:1,perf:0};
let C=Object.assign({},DEF);
try{Object.assign(C,JSON.parse(localStorage.getItem('dk.cfg')||'{}'));}catch(e){}
const save=()=>{try{localStorage.setItem('dk.cfg',JSON.stringify(C));}catch(e){}};

// ---------------- estado de entrada
const S={steer:0,thr:0,brk:0,hb:0};
let raw=0,touching=false;          // valor cru do volante (-1..1) e dedo no volante?
let ws=null,mode='touch',lastState=-1,tiltSeen=0,tiltRaw=0;
const host=location.hostname||'192.168.4.1';
const wsPort=new URLSearchParams(location.search).get('ws')||81;  // ?ws= so para testes
const stats={lat:[],sent:0,rtt:0,pk:0,lastEv:0};
window.dkStats=stats;  // usado pelos testes automaticos

// ---------------- websocket
function connect(){
  try{ws=new WebSocket('ws://'+host+':'+wsPort+'/');ws.binaryType='arraybuffer';}catch(e){setTimeout(connect,1000);return;}
  ws.onopen=()=>{$('dot').classList.add('on');$('overlay').classList.remove('show');lastPkt='';push();};
  ws.onclose=()=>{$('dot').classList.remove('on');setPing(-1);showOverlay('Reconectando...','Verifique se o celular continua no Wi-Fi do DriftKing. A corrida fica pausada.');setTimeout(connect,800);};
  ws.onerror=()=>{try{ws.close();}catch(e){}};
  ws.onmessage=e=>{if(typeof e.data!=='string')return;let m;try{m=JSON.parse(e.data);}catch(_){return;}
    if(m.t==='s')hud(m);else if(m.t==='e')ev(m);else if(m.t==='b')breakdown(m);else if(m.t==='c')gameCfg(m);else if(m.t==='o')pong(m.v);else if(m.t==='p')perf(m);};
}
function showOverlay(t,p){$('ovt').textContent=t;$('ovp').textContent=p;$('overlay').classList.add('show');}
const open=()=>ws&&ws.readyState===1;
function send(s){if(open())ws.send(s);}

// pacote binario de 6 bytes: 'I', seq, volante int8, acelerador, freio, bits
const pk=new Uint8Array(6);let seq=0,lastPkt='';
function pkt(){
  pk[0]=73;pk[1]=seq&255;pk[2]=(Math.round(S.steer*100))&255;
  pk[3]=Math.round(S.thr*100);pk[4]=Math.round(S.brk*100);pk[5]=S.hb?1:0;
  return pk[2]+','+pk[3]+','+pk[4]+','+pk[5];
}
function sendPkt(){if(!open())return;seq++;pkt();ws.send(pk);stats.sent++;
  if(stats.lastEv){stats.lat.push(performance.now()-stats.lastEv);if(stats.lat.length>200)stats.lat.shift();stats.lastEv=0;}}
function push(){const k=pkt();if(k!==lastPkt){lastPkt=k;sendPkt();}}   // envia mudancas na hora
setInterval(()=>{pkt();lastPkt=pkt();sendPkt();},16);                  // batimento 60 Hz

// ---------------- ping
let pingId=0;const pingT={};
function setPing(ms){const p=$('ping');
  if(ms<0){p.textContent='--ms';p.className='';return;}
  p.textContent=Math.round(ms)+'ms';p.className=ms<30?'ok':ms<80?'mid':'bad';}
setInterval(()=>{if(!open())return;pingId=(pingId+1)%100000;pingT[pingId]=performance.now();send('p,'+pingId);},1000);
function pong(id){const t=pingT[id];if(t===undefined)return;delete pingT[id];
  const r=performance.now()-t;stats.rtt=stats.rtt?stats.rtt*0.7+r*0.3:r;setPing(stats.rtt);}

// ---------------- HUD do jogo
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
// conta do drift somado (P2)
function breakdown(m){
  const r=(a,b)=>'<div class="r"><span>'+a+'</span><span>'+b+'</span></div>';
  const f=v=>String(v).replace('.',',');
  $('bkd').innerHTML=r('DRIFT',m.base)+r('Comprimento ('+m.lm+' m)','+'+m.len)+r('Ângulo máx. ('+m.ad+'°)','+'+m.ang)
    +r('Velocidade ('+m.sk+' km/h)','+'+m.spd)+r('Transições ('+m.tn+'×)','+'+m.tr)
    +(m.w||m.sv?r('Muro '+m.w+'× · Salvou '+m.sv+'×',''):'')
    +(m.as<1?r('Ajudas','×'+f(m.as)):'')
    +'<div class="r t"><span>×'+f(m.m)+'</span><b>'+m.tot+'</b></div>';
  const b=$('bkd');b.style.opacity=1;clearTimeout(breakdown.h);breakdown.h=setTimeout(()=>b.style.opacity=0,3200);
}
let G={as:1,ph:1};
function gameCfg(m){G={as:m.as,ph:m.ph};syncGame();}
function syncGame(){[['g_as','as'],['g_ph','ph']].forEach(([id,k])=>
  $(id).querySelectorAll('button').forEach(b=>b.classList.toggle('act',b.dataset.v==String(G[k]))));}
[['g_as','assist','as'],['g_ph','phys','ph']].forEach(([id,cmd,k])=>
  $(id).addEventListener('click',e=>{const b=e.target.closest('button');if(!b)return;G[k]=+b.dataset.v;syncGame();send(cmd+','+b.dataset.v);}));
function ev(m){
  switch(m.e){
    case 'bank':vib([30,40,30]);flash('#3e5');toast('+'+m.v,'#ffd600');break;
    case 'wipe':vib(250);flash('#f33');toast('PERDEU O DRIFT','#f55');break;
    case 'crash':vib([80,40,80]);flash('#f33');break;
    case 'mult':vib(25);toast('×'+String(m.v/10).replace('.',','),'#0df');break;
    case 'lap':vib([40,60,40]);toast('VOLTA!','#0df');break;
    case 'count':vib(40);break;
    case 'go':vib(200);toast('VAI!','#3e5');break;
    case 'finish':vib([100,60,100,60,200]);toast('FIM! '+m.v+' pts','#ffd600');break;
  }
}

// ---------------- pedais: analogicos (altura do dedo) com multitoque
function pedal(id,key,analog){
  const el=$(id),pts=new Map(),lvl=el.querySelector('.lvl'),pct=el.querySelector('.pct');
  const valAt=y=>{if(!analog||!C.ana)return 1;const r=el.getBoundingClientRect();
    return clamp((1-(y-r.top)/r.height)*1.25,0.15,1);};   // 20% de cima = 100%
  const upd=()=>{let v=0;pts.forEach(x=>{if(x>v)v=x;});S[key]=v;el.classList.toggle('on',v>0);
    if(lvl){lvl.style.height=(v*100)+'%';pct.textContent=v>0&&C.ana?Math.round(v*100)+'%':'';}push();};
  el.addEventListener('pointerdown',e=>{e.preventDefault();stats.lastEv=performance.now();wake();
    pts.set(e.pointerId,valAt(e.clientY));try{el.setPointerCapture(e.pointerId);}catch(_){};if(key==='hb')vib(15);upd();});
  el.addEventListener('pointermove',e=>{if(!pts.has(e.pointerId))return;stats.lastEv=performance.now();pts.set(e.pointerId,valAt(e.clientY));upd();});
  const end=e=>{if(!pts.delete(e.pointerId))return;stats.lastEv=performance.now();upd();};
  ['pointerup','pointercancel','lostpointercapture'].forEach(t=>el.addEventListener(t,end));
}
pedal('gas','thr',true);pedal('brk','brk',true);pedal('hb','hb',false);

// ---------------- volante: zona morta + curva + volta ao centro
function shape(x){
  const a=Math.abs(x);if(a<C.dead)return 0;
  const n=Math.min(1,(a-C.dead)/(1-C.dead));
  return Math.sign(x)*((1-C.expo)*n+C.expo*n*n*n);
}
function setRaw(v){raw=clamp(v,-1,1);S.steer=shape(raw);drawSteer();push();}
function drawSteer(){
  $('wheel').style.transform='rotate('+(S.steer*120)+'deg)';
  const bv=$('barv');const w=Math.abs(S.steer)*50;bv.style.width=w+'%';bv.style.left=(S.steer<0?50-w:50)+'%';
}
const RET={inst:1e9,fast:7,slow:2.5,hold:0};
let lastT=performance.now();
function tick(t){const dt=Math.min(0.1,(t-lastT)/1000);lastT=t;
  if(mode==='touch'&&!touching&&raw!==0&&C.ret!=='hold'){
    const r=RET[C.ret]*dt;setRaw(Math.abs(raw)<=r?0:raw-Math.sign(raw)*r);}
  requestAnimationFrame(tick);}
requestAnimationFrame(tick);

const st=$('steer');let sp=null,sx=0,base=0;
const RANGE=()=>Math.max(50,st.clientWidth*0.22/C.sens);
st.addEventListener('pointerdown',e=>{if(mode!=='touch')return;e.preventDefault();wake();stats.lastEv=performance.now();
  sp=e.pointerId;sx=e.clientX;base=C.ret==='hold'?raw:0;touching=true;try{st.setPointerCapture(sp);}catch(_){};});
st.addEventListener('pointermove',e=>{if(e.pointerId!==sp)return;stats.lastEv=performance.now();setRaw(base+(e.clientX-sx)/RANGE());});
const sEnd=e=>{if(e.pointerId!==sp)return;sp=null;touching=false;stats.lastEv=performance.now();if(C.ret==='inst')setRaw(0);};
['pointerup','pointercancel','lostpointercapture'].forEach(t=>st.addEventListener(t,sEnd));

// ---------------- inclinar (com calibracao)
function onTilt(e){
  tiltSeen=Date.now();
  const ang=(screen.orientation&&screen.orientation.angle)||window.orientation||0;
  let v=e.beta||0;               // paisagem: beta gira como um volante
  if(ang===270||ang===-90)v=-v;
  tiltRaw=v;
  if(mode==='tilt')setRaw((v-C.zero)/C.tilt);
}
async function enableTilt(){
  try{if(typeof DeviceOrientationEvent!=='undefined'&&DeviceOrientationEvent.requestPermission){const r=await DeviceOrientationEvent.requestPermission();if(r!=='granted')throw 0;}}catch(e){toast('Sem acesso ao giroscópio','#f55');return false;}
  window.addEventListener('deviceorientation',onTilt);return true;
}
$('tilt').onclick=async()=>{
  if(mode==='tilt'){mode='touch';$('tilt').textContent='TOQUE';$('tilt').classList.remove('act');$('hint').textContent='arraste para os lados para virar';setRaw(0);return;}
  if(!await enableTilt())return;
  mode='tilt';tiltSeen=0;$('tilt').textContent='INCLINAR';$('tilt').classList.add('act');$('hint').textContent='incline o celular como um volante';
  setTimeout(()=>{if(mode==='tilt'&&!tiltSeen){toast('Giroscópio indisponível','#f55');$('tilt').click();}},1200);
};
$('zero').onclick=async()=>{if(!tiltSeen&&!await enableTilt())return;
  setTimeout(()=>{C.zero=Math.round(tiltRaw*10)/10;save();syncCfg();toast('Reto = '+C.zero+'°','#0df');},tiltSeen?0:300);};

// ---------------- tela sempre acesa
let wl=null,wakeVideo=null,wakeMode='';
async function wake(){
  if(wl||wakeMode==='video')return;
  if('wakeLock' in navigator){try{wl=await navigator.wakeLock.request('screen');wakeMode='Wake Lock';
    wl.addEventListener('release',()=>{wl=null;});return;}catch(e){}}
  // pagina http: navegadores bloqueiam o Wake Lock; um video mudo em loop costuma segurar a tela
  try{const cv=document.createElement('canvas');cv.width=cv.height=2;const cx=cv.getContext('2d');
    const v=document.createElement('video');v.muted=true;v.playsInline=true;v.loop=true;
    v.setAttribute('playsinline','');v.style.cssText='position:fixed;width:1px;height:1px;opacity:0;pointer-events:none';
    v.srcObject=cv.captureStream(1);document.body.appendChild(v);
    setInterval(()=>{cx.fillStyle=Date.now()%2000<1000?'#000':'#010101';cx.fillRect(0,0,2,2);},1000);
    await v.play();wakeVideo=v;wakeMode='video';}catch(e){wakeMode='indisponível';}
}
document.addEventListener('visibilitychange',()=>{
  if(document.hidden){S.thr=S.brk=S.hb=0;setRaw(0);}
  else if(wakeMode==='Wake Lock')wake();
});

// ---------------- painel de desempenho (M5Stick)
const PNAMES=['céu','chão','objetos','efeitos','hud','física','rede','espera','envio'];
const PCOLS=['#7c5cff','#3e5','#0df','#ffd600','#ff8a00','#f55','#c8cde0','#555c7a','#ff3c5a'];
const hist=[];
function perf(m){
  hist.push(m);if(hist.length>120)hist.shift();
  stats.pk=m.pk||0;
  if(!C.perf)return;
  $('pfps').textContent=m.fps.toFixed(1)+' fps';$('pft').textContent=m.ft.toFixed(1);$('pmx').textContent=m.mx.toFixed(1);
  $('pstages').innerHTML=m.s.map((v,i)=>'<span style="color:'+PCOLS[i]+'">'+PNAMES[i]+' '+v.toFixed(1)+'</span>').join(' · ');
  $('pinfo').textContent='DMA: '+(m.dma===2?'buffer duplo':m.dma===1?'buffer único':'não')+' · PSRAM '+m.ps+' KB · '+m.pk+' pacotes/s';
  const g=$('pgraph').getContext('2d'),W=500,H=120,max=50;
  g.clearRect(0,0,W,H);
  g.strokeStyle='#2d3557';g.lineWidth=1;
  [16.7,33.3].forEach(ms=>{const y=H-ms/max*H;g.beginPath();g.moveTo(0,y);g.lineTo(W,y);g.stroke();});
  g.fillStyle='#6c7392';g.font='16px sans-serif';g.textAlign='right';g.fillText('60 fps',W-4,H-16.7/max*H-4);g.fillText('30 fps',W-4,H-33.3/max*H-4);g.textAlign='left';
  const bw=W/120;
  hist.forEach((h,k)=>{let y=H;h.s.forEach((v,i)=>{const hh=v/max*H;g.fillStyle=PCOLS[i];g.fillRect(k*bw,y-hh,bw-1,hh);y-=hh;});
    g.fillStyle='#fff';g.fillRect(k*bw,H-h.mx/max*H,bw-1,2);});
}
function showPerf(on){C.perf=on?1:0;save();$('perf').classList.toggle('show',!!on);syncCfg();}
$('logo').onclick=()=>showPerf(!C.perf);

// ---------------- tela de ajustes
function syncCfg(){
  [['sens',v=>v.toFixed(2)+'x'],['expo',v=>Math.round(v*100)+'%'],['dead',v=>Math.round(v*100)+'%'],['tilt',v=>v+'°']].forEach(([k,f])=>{
    $('c_'+k).value=C[k];$('o_'+k).textContent=f(+C[k]);});
  $('o_zero').textContent=C.zero+'°';
  [['c_ret','ret'],['c_ana','ana'],['c_perf','perf']].forEach(([id,k])=>{
    $(id).querySelectorAll('button').forEach(b=>b.classList.toggle('act',b.dataset.v==String(C[k])));});
  $('gash').textContent=C.ana?'mais alto = mais pé':'';
}
['sens','expo','dead','tilt'].forEach(k=>$('c_'+k).addEventListener('input',e=>{C[k]=+e.target.value;save();syncCfg();}));
[['c_ret','ret',v=>v],['c_ana','ana',v=>+v],['c_perf','perf',v=>+v]].forEach(([id,k,conv])=>
  $(id).addEventListener('click',e=>{const b=e.target.closest('button');if(!b)return;C[k]=conv(b.dataset.v);save();syncCfg();if(k==='perf')showPerf(C.perf);}));
function diag(){
  const yes=(ok,txt)=>'<span class="'+(ok?'ok2':'no2')+'">'+(ok?'✔ ':'✘ ')+txt+'</span>';
  const lat=stats.lat.length?stats.lat.reduce((a,b)=>a+b,0)/stats.lat.length:0;
  $('diag').innerHTML=[
    yes(window.isSecureContext,'página segura (https)'),
    yes(typeof DeviceOrientationEvent!=='undefined','giroscópio (inclinar)')+(tiltSeen?' <b>funcionando</b>':''),
    yes(!!navigator.vibrate,'vibração'),
    yes('wakeLock' in navigator,'Wake Lock')+' · tela acesa: <b>'+(wakeMode||'ao tocar')+'</b>',
    'ping <b>'+(stats.rtt?Math.round(stats.rtt)+' ms':'--')+'</b> · toque→envio <b>'+lat.toFixed(1)+' ms</b> · M5Stick recebe <b>'+stats.pk+'</b> pacotes/s',
  ].join('<br>');
}
$('cfgb').onclick=()=>{syncCfg();diag();$('cfg').classList.add('show');diag.h=setInterval(diag,1000);};
$('cfgok').onclick=()=>{$('cfg').classList.remove('show');clearInterval(diag.h);};
$('reset').onclick=()=>{C=Object.assign({},DEF);save();syncCfg();showPerf(0);};

// ---------------- botoes do topo
$('start').onclick=()=>{send('start');vib(30);wake();};
$('fs').onclick=()=>{const d=document.documentElement;wake();
  if(!document.fullscreenElement){(d.requestFullscreen||d.webkitRequestFullscreen||(()=>{})).call(d);try{screen.orientation.lock('landscape').catch(()=>{});}catch(e){}}
  else (document.exitFullscreen||document.webkitExitFullscreen).call(document);};
document.addEventListener('contextmenu',e=>e.preventDefault());

syncCfg();showPerf(C.perf);
showOverlay('Conectando...','Ligando ao DriftKing pelo Wi-Fi do M5Stick.');
drawSteer();connect();
})();
</script>
</body>
</html>
)DKHTML";
