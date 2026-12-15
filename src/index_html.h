// Browser control page, served from flash by Phoenix_Input_Web.h
// UI theme: "Spidey Tracker" pixel-HUD style (pixel font embedded, works offline on the ESP32 Wi-Fi)
const char index_html[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="theme-color" content="#08080a">
<title>Spidey Tracker</title>
<style>
@font-face{font-family:PX;font-weight:700;src:url(data:font/woff2;base64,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) format("woff2")}
:root{--bg:#08080a;--screen:#07111e;--frame:#5fafcb;--frame-d:#3b7f98;--frame-l:#8ed0e4;--ink:#0a1018;--fg:#e8f4f9;--dim:#8fb6c6;
 --org:#f4b26b;--org-d:#c98543;--grn:#63c58b;--grn-d:#3a8c5e;--red:#e8453c;--red-d:#a82a25;--grid:#1d4560;
 --ol:0 -3px 0 0 var(--ink),0 3px 0 0 var(--ink),-3px 0 0 0 var(--ink),3px 0 0 0 var(--ink)}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;height:100%;background:var(--bg);color:var(--fg);font:700 14px/1.25 PX,ui-monospace,Menlo,Consolas,monospace;letter-spacing:.02em;
  user-select:none;-webkit-user-select:none;-webkit-touch-callout:none;overscroll-behavior:none}
body{background:radial-gradient(ellipse at 50% 0,#13222f 0,var(--bg) 65%) fixed}
#app{display:flex;flex-direction:column;min-height:100%;padding:10px 12px 14px;gap:12px;max-width:980px;margin:0 auto}
header{display:flex;align-items:center;gap:10px}
.dot{width:12px;height:12px;background:var(--red);box-shadow:0 0 10px var(--red)}
.dot.ok{background:var(--grn);box-shadow:0 0 10px var(--grn)}
h1{font-size:15px;margin:0;text-transform:uppercase;font-weight:700;letter-spacing:.38em;color:#cfe6ef}
#feed{margin-left:auto;font-size:11px;letter-spacing:.3em;color:#7e929c}
.device{position:relative;background:var(--frame);padding:10px;margin:4px 4px 0;box-shadow:var(--ol),inset 0 0 0 3px var(--frame-l),inset 0 -8px 0 0 var(--frame-d)}
.screen{position:relative;display:flex;flex-direction:column;gap:12px;padding:30px 12px 12px 28px;background:var(--screen) radial-gradient(#17324c 1px,transparent 1.6px) 0 0/8px 8px;
  box-shadow:var(--ol),inset 0 0 0 3px #0c2236}
.screen::before{content:"";position:absolute;left:10px;top:52px;bottom:16px;width:9px;border-left:2px solid #4f8aa3;
  background:repeating-linear-gradient(to bottom,#4f8aa3 0 2px,transparent 2px 8px) 0 0/6px 100% no-repeat}
.mask{position:absolute;left:50%;top:-18px;width:46px;height:34px;margin-left:-23px;z-index:2;filter:drop-shadow(0 0 6px #e8453c88)}
.tag{align-self:center;max-width:92%;margin-top:12px;padding:6px 16px 7px;text-align:center;background:var(--org);color:var(--ink);
  box-shadow:var(--ol),inset 0 -4px 0 0 var(--org-d),inset 0 3px 0 0 #ffd9a6}
.tag i{display:block;font-style:normal;font-size:12px;letter-spacing:.16em}
#msg{display:block;font-size:13px;min-height:1.25em;text-transform:uppercase}
#msg:empty::before{content:"Online: standing by"}
.tag.bad{background:var(--red);color:#fff;box-shadow:var(--ol),inset 0 -4px 0 0 var(--red-d),inset 0 3px 0 0 #ff8a7e}
.chips{display:flex;gap:10px;flex-wrap:wrap;justify-content:center}
.chip{background:#0d2236;border-radius:0;padding:2px 9px;font-size:13px;color:var(--dim);text-transform:uppercase;box-shadow:0 0 0 2px var(--frame-d)}
.chip b{color:var(--org);font-weight:700}
.sticks{display:flex;justify-content:space-around;align-items:flex-end;gap:12px;flex:1;min-height:200px}
.stickwrap{display:flex;flex-direction:column;align-items:center;gap:12px;flex:1;min-width:0}
/* touch-action:none = the browser never scrolls/zooms when a finger is on a stick,
   so the stick keeps tracking. Everywhere else the page still scrolls normally. */
.stick{position:relative;width:min(34vw,200px);height:min(34vw,200px);border-radius:50%;touch-action:none;-ms-touch-action:none;
  background:linear-gradient(var(--grid),var(--grid)) 50% 50%/2px 74% no-repeat,linear-gradient(var(--grid),var(--grid)) 50% 50%/74% 2px no-repeat,radial-gradient(circle,#0f2640 0,#081524 72%);
  box-shadow:0 0 0 3px var(--frame-d),0 0 0 6px var(--ink)}
.knob{position:absolute;left:50%;top:50%;width:40%;height:40%;margin:-20% 0 0 -20%;border-radius:50%;display:grid;place-items:center;pointer-events:none;
  background:var(--red);box-shadow:0 0 0 3px var(--ink),inset 0 -5px 0 var(--red-d),inset 0 4px 0 #ff8a7e,0 0 16px #e8453c99}
.knob svg{width:64%;height:auto}
.lbl{color:var(--dim);font-size:12px;text-align:center;min-height:1.3em;letter-spacing:.04em}
.tab{background:var(--red);color:#fff;padding:4px 16px 4px 10px;max-width:100%;text-transform:uppercase;clip-path:polygon(0 0,calc(100% - 7px) 0,100% 50%,calc(100% - 7px) 100%,0 100%)}
.tab:empty{visibility:hidden}
.radar{position:relative;background:#050d18;box-shadow:0 0 0 3px var(--frame-d),0 0 0 6px var(--ink);margin:4px 3px}
.radar canvas{display:block;width:100%;height:230px;touch-action:none;cursor:grab}
.rbar{position:absolute;left:8px;right:8px;top:8px;display:flex;justify-content:space-between;align-items:center;pointer-events:none}
.rbar *{pointer-events:auto}
.rbar .chip.live{color:var(--grn)}
button.mini{min-height:28px;padding:2px 10px;font-size:12px;margin:3px}
.panel{display:flex;flex-direction:column;gap:12px;padding:14px 0 6px}
.pad{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:9px}
button{--c:var(--org);--cd:var(--org-d);--cl:#ffd9a6;font:inherit;letter-spacing:.01em;text-transform:uppercase;color:var(--ink);min-width:0;font-size:clamp(11px,3.1vw,15px);background:var(--c);border:0;border-radius:0;
  margin:3px;padding:10px 4px;min-height:46px;touch-action:manipulation;
  box-shadow:var(--ol),inset 0 -4px 0 0 var(--cd),inset 0 3px 0 0 var(--cl)}
button.g{--c:var(--grn);--cd:var(--grn-d);--cl:#a6edc2}
button.r{--c:var(--red);--cd:var(--red-d);--cl:#ff8a7e;color:#fff}
button:active{transform:translateY(2px);filter:brightness(1.12)}
button.act{background:#0d2236;color:var(--c);box-shadow:var(--ol),inset 0 0 0 3px var(--c)}
button.r.act{color:#fff}
#pwr{grid-column:span 2;font-size:clamp(13px,4vw,17px)}
#pwr.act{--c:var(--grn);--cd:var(--grn-d);--cl:#a6edc2;background:var(--grn);color:var(--ink);box-shadow:var(--ol),inset 0 -4px 0 0 var(--grn-d),inset 0 3px 0 0 #a6edc2}
.s2{grid-column:span 2}
small{display:block;font-size:12px;letter-spacing:0;line-height:1.15;text-transform:none;opacity:.75;margin-top:3px;font-weight:700}
.foot{display:flex;justify-content:space-between;gap:10px;flex-wrap:wrap;font-size:11px;letter-spacing:.12em;color:#7e929c}
.foot .rd{color:var(--red)}
#cal{display:none;position:fixed;inset:0;background:var(--bg) radial-gradient(#17324c 1px,transparent 1.6px) 0 0/8px 8px;z-index:10;overflow-y:auto;touch-action:pan-y;padding:12px 16px}
#cal.show{display:block}
#cal h2{font-size:15px;margin:6px 0;color:var(--org);text-transform:uppercase;letter-spacing:.14em}
.cw{color:var(--dim);font-size:12px;margin:6px 0 10px;line-height:1.4;letter-spacing:.02em}
.leg{background:#0d2236;padding:8px 10px;margin:0 3px 12px;box-shadow:0 0 0 3px var(--frame-d),0 0 0 6px var(--ink)}
.leg b{font-size:14px;color:var(--org)}
.jr{display:flex;align-items:center;gap:6px;margin-top:6px}
.jr span.n{width:50px;color:var(--dim);font-size:12px}
.jr span.v{width:52px;text-align:center;color:var(--org)}
.jr button{flex:1;min-height:40px;padding:4px 0;font-size:12px}
.crow{display:flex;gap:10px;margin:10px 0 34px}.crow button{flex:1}
@media (orientation:landscape) and (max-height:520px){
  .radar canvas{height:170px}
  #app{padding:6px 10px;gap:8px}.stick{width:min(34vh,170px);height:min(34vh,170px)}
  .screen{padding-top:26px}button{min-height:38px;padding:6px 4px}.pad{gap:7px}
}
</style>
</head>
<body>
<svg width="0" height="0" style="position:absolute" aria-hidden="true"><symbol id="spd" viewBox="0 0 13 9"><path fill="#0A1018" d="M2 0h1v1h-1z"/><path fill="#0A1018" d="M10 0h1v1h-1z"/><path fill="#0A1018" d="M1 1h1v1h-1z"/><path fill="#0A1018" d="M5 1h3v1h-3z"/><path fill="#0A1018" d="M11 1h1v1h-1z"/><path fill="#0A1018" d="M0 2h1v1h-1z"/><path fill="#0A1018" d="M4 2h5v1h-5z"/><path fill="#0A1018" d="M12 2h1v1h-1z"/><path fill="#0A1018" d="M0 3h3v1h-3z"/><path fill="#0A1018" d="M4 3h5v1h-5z"/><path fill="#0A1018" d="M10 3h3v1h-3z"/><path fill="#0A1018" d="M3 4h7v1h-7z"/><path fill="#0A1018" d="M1 5h3v1h-3z"/><path fill="#0A1018" d="M5 5h3v1h-3z"/><path fill="#0A1018" d="M9 5h3v1h-3z"/><path fill="#0A1018" d="M0 6h1v1h-1z"/><path fill="#0A1018" d="M4 6h5v1h-5z"/><path fill="#0A1018" d="M12 6h1v1h-1z"/><path fill="#0A1018" d="M1 7h1v1h-1z"/><path fill="#0A1018" d="M5 7h3v1h-3z"/><path fill="#0A1018" d="M11 7h1v1h-1z"/><path fill="#0A1018" d="M2 8h1v1h-1z"/><path fill="#0A1018" d="M10 8h1v1h-1z"/></symbol><symbol id="msk" viewBox="0 0 11 8"><path fill="#0A1018" d="M1 0h9v1h-9z"/><path fill="#0A1018" d="M0 1h1v1h-1z"/><path fill="#E8453C" d="M1 1h9v1h-9z"/><path fill="#0A1018" d="M10 1h1v1h-1z"/><path fill="#0A1018" d="M0 2h1v1h-1z"/><path fill="#E8453C" d="M1 2h1v1h-1z"/><path fill="#ffffff" d="M2 2h3v1h-3z"/><path fill="#E8453C" d="M5 2h1v1h-1z"/><path fill="#ffffff" d="M6 2h3v1h-3z"/><path fill="#E8453C" d="M9 2h1v1h-1z"/><path fill="#0A1018" d="M10 2h1v1h-1z"/><path fill="#0A1018" d="M0 3h1v1h-1z"/><path fill="#E8453C" d="M1 3h1v1h-1z"/><path fill="#ffffff" d="M2 3h3v1h-3z"/><path fill="#E8453C" d="M5 3h1v1h-1z"/><path fill="#ffffff" d="M6 3h3v1h-3z"/><path fill="#E8453C" d="M9 3h1v1h-1z"/><path fill="#0A1018" d="M10 3h1v1h-1z"/><path fill="#0A1018" d="M0 4h1v1h-1z"/><path fill="#E8453C" d="M1 4h2v1h-2z"/><path fill="#ffffff" d="M3 4h2v1h-2z"/><path fill="#E8453C" d="M5 4h1v1h-1z"/><path fill="#ffffff" d="M6 4h2v1h-2z"/><path fill="#E8453C" d="M8 4h2v1h-2z"/><path fill="#0A1018" d="M10 4h1v1h-1z"/><path fill="#0A1018" d="M0 5h1v1h-1z"/><path fill="#E8453C" d="M1 5h9v1h-9z"/><path fill="#0A1018" d="M10 5h1v1h-1z"/><path fill="#0A1018" d="M1 6h1v1h-1z"/><path fill="#E8453C" d="M2 6h7v1h-7z"/><path fill="#0A1018" d="M9 6h1v1h-1z"/><path fill="#0A1018" d="M2 7h7v1h-7z"/></symbol></svg>
<div id="app">
  <header>
    <span class="dot" id="dot"></span><h1>Spidey Tracker</h1><span id="feed">NO SIGNAL</span>
  </header>

  <div class="device">
    <div class="screen">
      <svg class="mask" viewBox="0 0 11 8" shape-rendering="crispEdges"><use href="#msk"/></svg>
      <div class="tag" id="tag"><i>HEXAPOD SIGNAL</i><b id="msg"></b></div>
      <div class="chips">
        <span class="chip">Mode <b id="sMode">-</b></span>
        <span class="chip">Gait <b id="sGait">-</b></span>
        <span class="chip">Speed <b id="sSpeed">-</b></span>
        <span class="chip">Height <b id="sH">-</b></span>
      </div>
      <div class="radar"><canvas id="pose"></canvas><div class="rbar"><span class="chip" id="poseSt">NO POSE</span><button class="g mini" id="bView">View: ISO</button></div></div>
      <div class="sticks">
        <div class="stickwrap"><div class="stick" id="stL"><div class="knob"><svg class="" viewBox="0 0 13 9" shape-rendering="crispEdges"><use href="#spd"/></svg></div></div><div class="lbl tab" id="lblL"></div></div>
        <div class="stickwrap"><div class="stick" id="stR"><div class="knob"><svg class="" viewBox="0 0 13 9" shape-rendering="crispEdges"><use href="#spd"/></svg></div></div><div class="lbl tab" id="lblR"></div></div>
      </div>
    </div>

    <div class="panel">
      <div class="pad">
        <button class="r" id="pwr" data-b="START">Power on/off</button>
        <button class="g" id="bBal" data-b="SQUARE">Balance</button>
        <button id="bGait" data-b="SELECT">Next gait<small id="selHint">leg in single-leg</small></button>

        <button class="g" id="bTr" data-b="L1">Translate</button>
        <button class="g" id="bRo" data-b="L2">Rotate</button>
        <button class="g" id="bSl" data-b="CIRCLE">Single leg</button>
        <button data-b="TRIANGLE">Body up/down</button>

        <button data-b="UP">Body +</button>
        <button data-b="DOWN">Body &minus;</button>
        <button data-b="RIGHT">Faster</button>
        <button data-b="LEFT">Slower</button>

        <button id="bR1" data-b="R1">High lift</button>
        <button id="bR2" data-b="R2">Double travel<small>hold leg in single-leg</small></button>
        <button id="bR3" data-b="R3">Right stick walks</button>
      </div>
      <div class="pad">
        <button class="g s2" id="bWave">Wave hi (RF leg)<small id="wHint">Power ON, robot in the air, sticks centred</small></button>
        <button class="r s2" id="bWStop">STOP wave</button>
      </div>
      <div class="pad">
        <button class="g s2" id="bAuto">Auto walk test<small id="aHint">Power ON, on turf, no stick needed &mdash; walks forward 10 sec</small></button>
        <button class="r s2" id="bAStop">STOP auto walk</button>
      </div>
      <button id="bCal">Calibration</button>
    </div>
  </div>
  <div class="foot"><span>WASD = LEFT STICK &middot; ARROWS = RIGHT STICK &middot; ENTER = POWER</span><span class="rd">SIGNAL 02 &middot; HEXAPOD</span></div>
</div>

<div id="cal">
  <h2>Calibration &mdash; horn fitting, one servo at a time</h2>
  <div class="cw">Robot in the AIR, legs free. 1) Enter cal mode &mdash; this turns the robot off and all servos off. 2) Tap one servo &mdash; it holds at centre (1500 &micro;s). Fit its horn, tighten the screw. 3) Tap All Off, then the next servo. Coxa: horn straight along the leg. Femur / Tibia: horn at 90&deg; to the leg.</div>
  <div class="crow" style="margin:8px 0"><button class="g" id="cEnter">Enter cal mode</button><button class="r" id="cExit">Exit cal mode</button><button id="cAllOff">All Off</button></div>
  <div id="calStatus" class="cw">Cal mode: OFF</div>
  <div id="calServos"></div>
  <h2>Fine trim (after horns are fitted, &micro;s, 10 &asymp; 1&deg;)</h2>
  <div class="cw">Press Power ON on the main page so the stand pose is held; buttons move the servo live. Left-side legs are inverted: if it goes the wrong way, press the opposite button. Save when done.</div>
  <div id="calLegs"></div>
  <div class="crow"><button class="g" id="cSave">Save to flash</button><button class="r" id="cClr">Clear all (not saved)</button><button id="cBack">Back</button></div>
</div>
<script>
(function(){
var GAITS=["Ripple 12","Tripod 8","Triple 12","Triple 16","Power Wave","Tripod 6","Pair push 24"];
var MODES=["Walk","Translate","Rotate","Single leg"];
var LEGS=["RR","RM","RF","LR","LM","LF"];
var LABELS=[
  ["Move (fwd/back, strafe)","Turn / R-stick walk"],
  ["Shift body","Yaw / body height"],
  ["Tilt body","Yaw / body height"],
  ["Foot X / Z","Foot height"]
];
var $=function(id){return document.getElementById(id)};
var ws=null,connected=false,st=null,lastRx=0,retry=null;
var axes={lx:128,ly:128,rx:128,ry:128};
var keys={};

function setMsg(t){$("msg").textContent=t||"";$("tag").classList.toggle("bad",!!t)}

var wl=null;
function keepAwake(){try{if(navigator.wakeLock&&!document.hidden){navigator.wakeLock.request("screen").then(function(l){wl=l}).catch(function(){})}}catch(e){}}
function connect(){
  if(ws&&(ws.readyState===0||ws.readyState===1))return;
  if(retry){clearTimeout(retry);retry=null}
  var s=new WebSocket("ws://"+location.host+"/ws");
  ws=s;
  s.onopen=function(){if(ws!==s)return;connected=true;lastRx=Date.now();keepAwake();$("dot").className="dot ok";$("feed").textContent="LIVE FEED";setMsg("")};
  s.onclose=function(){
    if(ws!==s)return;              /* a late close from an old socket must not touch this one */
    connected=false;$("dot").className="dot";$("feed").textContent="NO SIGNAL";setMsg("Disconnected, retrying...");
    if(retry)clearTimeout(retry);
    retry=setTimeout(connect,1000)};
  s.onerror=function(){try{s.close()}catch(e){}};
  /* one message per tick now: it carries the pose ("q") and, every 500 ms, the panel
     fields in the same object, so handle both instead of returning early */
  s.onmessage=function(e){
    lastRx=Date.now();
    try{var m=JSON.parse(e.data);if(m.q)poseIn(m.q);if(m.on!==undefined){st=m;render()}}catch(x){}};
}

function send(t){if(connected&&ws.readyState===1)ws.send(t)}

function render(){
  if(!st)return;
  var m=st.mode;
  $("sMode").textContent=st.on?MODES[m]+(m===3&&st.leg<6?" ("+LEGS[st.leg]+")":""):"Off";
  $("sGait").textContent=GAITS[st.gait]||st.gait;
  $("sSpeed").textContent=st.speed;
  $("sH").textContent=st.bodyY;
  $("pwr").classList.toggle("act",!!st.on);
  $("pwr").firstChild.nodeValue=st.on?"Power: ON":"Power: OFF";
  $("bBal").classList.toggle("act",!!st.bal);
  $("bTr").classList.toggle("act",m===1);
  $("bRo").classList.toggle("act",m===2);
  $("bSl").classList.toggle("act",m===3);
  $("bR1").classList.toggle("act",!!st.dh);
  $("bR2").classList.toggle("act",!!st.dt);
  $("bR3").classList.toggle("act",!!st.wm);
  $("bGait").firstChild.nodeValue=m===3?"Next leg":"Next gait";
  $("lblL").textContent=LABELS[m][0];
  $("lblR").textContent=LABELS[m][1];
  renderTrim();
  renderCal();
  renderWave();
  renderAuto();
  if(st.err>0){
    var LN=["RR","RM","RF","LR","LM","LF"];
    setMsg("Leg "+LN[st.err-1]+" too far / at limit — walk stopped. Release the stick to clear, then check that leg.");
  }
}


/* ---- wave ---- */
$("bWave").addEventListener("pointerdown",function(e){send("W1");e.preventDefault()});
$("bWStop").addEventListener("pointerdown",function(e){send("W0");e.preventDefault()});
function renderWave(){
  if(!st)return;
  $("bWave").classList.toggle("act",st.wv===1);
  $("wHint").textContent=st.wv===1?"waving...":(st.wv===2?"returning to stand...":(st.on?"stand still, then tap":"Power ON first"));
}
/* ---- auto walk test ---- */
$("bAuto").addEventListener("pointerdown",function(e){send("A1");e.preventDefault()});
$("bAStop").addEventListener("pointerdown",function(e){send("A0");e.preventDefault()});
function renderAuto(){
  if(!st)return;
  $("bAuto").classList.toggle("act",!!st.aw);
  $("aHint").textContent=st.aw?"walking forward...":(st.on?"Power ON, on turf, no stick needed — walks forward 10 sec":"Power ON first");
}
/* ---- calibration panel ---- */
var PINS=[[0,1,2],[4,5,6],[8,9,10],[16,17,18],[20,21,22],[24,25,26]];  /* RR RM RF LR LM LF: coxa,femur,tibia (Hex_Cfg.h) */
var JN=["Coxa","Femur","Tibia"],STEPS=[-10,-2,2,10],tv={};
(function(){
  var h="";
  for(var l=0;l<6;l++){
    h+='<div class="leg"><b>'+LEGS[l]+'</b>';
    for(var j=0;j<3;j++){
      var p=PINS[l][j];
      h+='<div class="jr"><span class="n">'+JN[j]+' '+p+'</span>';
      for(var k=0;k<2;k++)h+='<button data-p="'+p+'" data-d="'+STEPS[k]+'">'+STEPS[k]+'</button>';
      h+='<span class="v" id="tv'+p+'">0</span>';
      for(var k=2;k<4;k++)h+='<button data-p="'+p+'" data-d="'+STEPS[k]+'">+'+STEPS[k]+'</button>';
      h+='</div>';
    }
    h+='</div>';
  }
  $("calLegs").innerHTML=h;
  Array.prototype.forEach.call($("calLegs").querySelectorAll("button"),function(b){
    b.addEventListener("click",function(){send("T "+b.getAttribute("data-p")+" "+b.getAttribute("data-d"))});
  });
  /* one-servo-at-a-time horn fitting (web cal mode, "C" messages) */
  var hs="";
  for(var l=0;l<6;l++){
    hs+='<div class="leg"><b>'+LEGS[l]+'</b> <button data-leg="'+l+'">Whole leg</button>';
    hs+='<div class="jr">';
    for(var j=0;j<3;j++){
      var p=PINS[l][j];
      hs+='<button data-pin="'+p+'">'+JN[j]+' '+p+'</button>';
    }
    hs+='</div></div>';
  }
  $("calServos").innerHTML=hs;
  Array.prototype.forEach.call($("calServos").querySelectorAll("button[data-pin]"),function(b){
    b.addEventListener("click",function(){send("CE "+b.getAttribute("data-pin"))});
  });
  Array.prototype.forEach.call($("calServos").querySelectorAll("button[data-leg]"),function(b){
    b.addEventListener("click",function(){send("CL "+b.getAttribute("data-leg"))});
  });
  $("cEnter").addEventListener("click",function(){send("C1")});
  $("cExit").addEventListener("click",function(){send("C0")});
  $("cAllOff").addEventListener("click",function(){send("CO")});
  $("bCal").addEventListener("click",function(){$("cal").classList.add("show")});
  $("cBack").addEventListener("click",function(){$("cal").classList.remove("show")});
  $("cSave").addEventListener("click",function(){send("TS");this.textContent="Saved";var t=this;setTimeout(function(){t.textContent="Save to flash"},1500)});
  $("cClr").addEventListener("click",function(){if(confirm("Set all trims to 0?"))send("TC")});
})();
function renderCal(){
  if(!st)return;
  var s=$("calStatus");if(!s)return;
  var hold="none";
  if(st.cl>=0&&st.cl<6)hold=LEGS[st.cl]+" leg";
  else if(st.cp>=0){
    for(var l=0;l<6;l++)for(var j=0;j<3;j++)if(PINS[l][j]===st.cp)hold=LEGS[l]+" "+JN[j]+" (pin "+st.cp+")";
  }
  s.textContent=st.cal?"Cal mode: ON — holding: "+hold:"Cal mode: OFF";
  $("cEnter").classList.toggle("act",!!st.cal);
  Array.prototype.forEach.call($("calServos").querySelectorAll("button[data-pin]"),function(b){
    b.classList.toggle("act",st.cp>=0&&+b.getAttribute("data-pin")===st.cp);
  });
  Array.prototype.forEach.call($("calServos").querySelectorAll("button[data-leg]"),function(b){
    b.classList.toggle("act",st.cl>=0&&+b.getAttribute("data-leg")===st.cl);
  });
}
function renderTrim(){
  if(!st||!st.tr)return;
  for(var l=0;l<6;l++)for(var j=0;j<3;j++){var p=PINS[l][j],e=$("tv"+p);if(e){var v=st.tr[p];e.textContent=(v>0?"+":"")+v}}
}

/* ---- virtual sticks ---- */
function Stick(el,onChange){
  var knob=el.firstElementChild,pid=null,r=0,cx=0,cy=0;
  function upd(e){
    var dx=(e.clientX-cx)/r,dy=(e.clientY-cy)/r,l=Math.hypot(dx,dy);
    if(l>1){dx/=l;dy/=l}
    knob.style.transform="translate("+(dx*r*0.62)+"px,"+(dy*r*0.62)+"px)";
    onChange(dx,dy);
  }
  function end(e){
    if(e.pointerId!==pid)return;
    pid=null;knob.style.transform="";onChange(0,0);
  }
  el.addEventListener("pointerdown",function(e){
    if(pid!==null)return;
    pid=e.pointerId;
    try{el.setPointerCapture(pid)}catch(x){}
    var b=el.getBoundingClientRect();r=b.width/2;cx=b.left+r;cy=b.top+r;upd(e);e.preventDefault();
  });
  el.addEventListener("pointermove",function(e){if(e.pointerId===pid){upd(e);e.preventDefault()}});
  el.addEventListener("pointerup",end);
  el.addEventListener("pointercancel",end);
  el.addEventListener("lostpointercapture",end);
  /* belt and braces for older touch browsers: never let a touch on a stick scroll the page */
  el.addEventListener("touchstart",function(e){e.preventDefault()},{passive:false});
  el.addEventListener("touchmove",function(e){e.preventDefault()},{passive:false});
}
function ax(n){return Math.max(0,Math.min(255,Math.round(128+n*127)))}
Stick($("stL"),function(x,y){axes.lx=ax(x);axes.ly=ax(y)});   /* screen-up = small value, like PS2 */
Stick($("stR"),function(x,y){axes.rx=ax(x);axes.ry=ax(y)});

/* ---- buttons ---- */
Array.prototype.forEach.call(document.querySelectorAll("button[data-b]"),function(b){
  b.addEventListener("pointerdown",function(e){send("B "+b.getAttribute("data-b"));e.preventDefault()});
});

/* ---- keyboard ---- */
window.addEventListener("keydown",function(e){
  if(e.key==="Enter"&&!e.repeat){send("B START");return}
  keys[e.key.toLowerCase()]=true;
  if(e.key.indexOf("Arrow")===0)e.preventDefault();
});
window.addEventListener("keyup",function(e){keys[e.key.toLowerCase()]=false});
function kv(neg,pos){return (keys[pos]?1:0)-(keys[neg]?1:0)}

/* ---- send loop: sticks at 10 Hz, and only when they changed or the 300 ms
   heartbeat is due, so a still robot costs ~3 tiny frames a second instead of 20.
   The robot's failsafe wants one message every 500 ms; 300 ms keeps it fed. ---- */
var lastFrame="",lastTx=0;
setInterval(function(){
  var kx=kv("a","d"),ky=kv("w","s"),rx=kv("arrowleft","arrowright"),ry=kv("arrowup","arrowdown");
  var lx=kx?ax(kx):axes.lx,ly=ky?ax(ky):axes.ly,rX=rx?ax(rx):axes.rx,rY=ry?ax(ry):axes.ry;
  var f="J "+lx+" "+ly+" "+rX+" "+rY,now=Date.now();
  if(f!==lastFrame||now-lastTx>=300){lastFrame=f;lastTx=now;send(f)}
},100);
/* ---- link watchdog: a socket that stays open but stops delivering looks exactly
   like a frozen robot, so drop it and build a fresh one ---- */
setInterval(function(){
  if(connected&&Date.now()-lastRx>2000){
    var s=ws;
    connected=false;$("dot").className="dot";$("feed").textContent="NO SIGNAL";setMsg("Link stalled, reconnecting...");
    try{s.close()}catch(e){}
    if(retry)clearTimeout(retry);
    retry=setTimeout(connect,600)
  }
},500);

document.addEventListener("visibilitychange",function(){
  if(document.hidden){axes={lx:128,ly:128,rx:128,ry:128};keys={}}
  else{keepAwake();if(!connected)connect()}
});
document.addEventListener("contextmenu",function(e){e.preventDefault()});

connect();
render();

/* ===== Live 3D pose view =====
   Draws the robot from the 18 joint angles the ESP32 sends ({"q":[coxa,femur,tibia] x 6 legs}, 0.1 deg).
   These are the COMMANDED angles (servos have no feedback), i.e. how the legs should be. Pure canvas, no libraries. */
var POSE={tgt:null,cur:null,t:0},CAM={yaw:0.65,pitch:0.55,auto:true,view:0,drag:null};
var MNT=[-60,0,60,-60,0,60];                                   // coxa mount angle per leg (deg)  RR RM RF LR LM LF
var CXZ=[[43,73],[51,0],[43,-73],[-43,73],[-51,0],[-43,-73]]; // coxa pivots, view x (right+) and z (rear+), mm
var LCX=29,LFE=76,LTI=106;                                      // coxa / femur / tibia length, mm (Hex_Cfg.h)
var VIEWS=[["ISO",0.65,0.55,true],["TOP",0,1.5708,false],["SIDE",1.5708,0.08,false]];
function poseIn(q){if(q.length!==18)return;POSE.tgt=q;POSE.t=Date.now();if(!POSE.cur)POSE.cur=q.slice()}
function legPts(l,q){
  var s=l<3?1:-1,ph=(q[l*3]/10-MNT[l])*Math.PI/180,e=-q[l*3+1]/10*Math.PI/180,K=(q[l*3+2]/10+90)*Math.PI/180,tt=e-(Math.PI-K),
      dx=s*Math.cos(ph),dz=Math.sin(ph),px=CXZ[l][0],pz=CXZ[l][1],r2=LCX+LFE*Math.cos(e),y2=LFE*Math.sin(e);
  function at(r,y){return[px+dx*r,y,pz+dz*r]}
  return[[px,0,pz],at(LCX,0),at(r2,y2),at(r2+LTI*Math.cos(tt),y2+LTI*Math.sin(tt))];
}
var pc=$("pose"),px=pc.getContext("2d"),PW=0,PH=0;
function poseSize(){var r=pc.getBoundingClientRect(),d=window.devicePixelRatio||1;PW=r.width;PH=r.height;pc.width=Math.round(PW*d);pc.height=Math.round(PH*d);px.setTransform(d,0,0,d,0,0)}
function setView(i){CAM.view=i%VIEWS.length;var v=VIEWS[CAM.view];CAM.yaw=v[1];CAM.pitch=v[2];CAM.auto=v[3];$("bView").firstChild.nodeValue="View: "+v[0]}
$("bView").onclick=function(){setView(CAM.view+1)};
pc.addEventListener("pointerdown",function(e){CAM.drag=[e.clientX,e.clientY];CAM.auto=false;pc.setPointerCapture(e.pointerId)});
pc.addEventListener("pointermove",function(e){if(!CAM.drag)return;CAM.yaw+=(e.clientX-CAM.drag[0])*0.01;CAM.pitch=Math.max(0,Math.min(1.5708,CAM.pitch+(e.clientY-CAM.drag[1])*0.01));CAM.drag=[e.clientX,e.clientY]});
pc.addEventListener("pointerup",function(){CAM.drag=null});
pc.addEventListener("pointercancel",function(){CAM.drag=null});
function poseDraw(){
  requestAnimationFrame(poseDraw);
  if($("cal").classList.contains("show"))return;
  if(!PW||Math.abs(pc.getBoundingClientRect().width-PW)>1)poseSize();
  var age=Date.now()-POSE.t,ok=POSE.cur&&age<1500,chip=$("poseSt");
  chip.textContent=!ok?"NO POSE":(st&&!st.on?"POWER OFF":"LIVE");chip.className="chip"+(ok&&(!st||st.on)?" live":"");
  px.clearRect(0,0,PW,PH);
  if(!ok){px.fillStyle="#4f8aa3";px.font="700 13px PX,monospace";px.textAlign="center";px.fillText("WAITING FOR POSE...",PW/2,PH/2);return}
  for(var i=0;i<18;i++)POSE.cur[i]+=(POSE.tgt[i]-POSE.cur[i])*0.4;   // smooth between the 10 Hz updates
  if(CAM.auto&&!CAM.drag)CAM.yaw+=0.006;
  var cy=Math.cos(CAM.yaw),sy=Math.sin(CAM.yaw),cp=Math.cos(CAM.pitch),sp=Math.sin(CAM.pitch),D=560,F=Math.min(PW,PH*1.5)*1.25;
  function P(p){var x=p[0],y=p[1]+50,z=p[2],x1=x*cy+z*sy,z1=-x*sy+z*cy,y2=y*cp-z1*sp,z2=y*sp+z1*cp,k=F/(D-z2);return[PW/2+x1*k,PH*0.52-y2*k,z2]}
  var L=[],g=0,l,j;
  for(l=0;l<6;l++){L[l]=legPts(l,POSE.cur);if(l===0||L[l][3][1]<g)g=L[l][3][1]}
  px.lineCap="butt";px.lineJoin="miter";
  // ground grid under the lowest foot
  px.strokeStyle="#1d4560";px.lineWidth=1;px.beginPath();
  for(j=-250;j<=250;j+=50){var a=P([j,g,-250]),b=P([j,g,250]),c=P([-250,g,j]),d=P([250,g,j]);px.moveTo(a[0],a[1]);px.lineTo(b[0],b[1]);px.moveTo(c[0],c[1]);px.lineTo(d[0],d[1])}
  px.stroke();
  // body outline (coxa pivots) + nose marker at the front
  var ord=[0,1,2,5,4,3],bp=ord.map(function(i){return P([CXZ[i][0],0,CXZ[i][1]])});
  px.fillStyle="rgba(95,175,203,.22)";px.strokeStyle="#5fafcb";px.lineWidth=3;px.beginPath();
  bp.forEach(function(p,i){i?px.lineTo(p[0],p[1]):px.moveTo(p[0],p[1])});px.closePath();px.fill();px.stroke();
  var n1=P([0,0,-92]),n2=P([0,0,-132]);px.strokeStyle="#e8453c";px.lineWidth=4;px.beginPath();px.moveTo(n1[0],n1[1]);px.lineTo(n2[0],n2[1]);px.stroke();
  // legs, far ones first
  var pr=L.map(function(pts){return pts.map(P)}),order=[0,1,2,3,4,5].sort(function(a,b){return pr[a][3][2]-pr[b][3][2]});
  order.forEach(function(l){
    var p=pr[l],cols=["#f4b26b","#e8453c","#ff8a7e"],sh=P([L[l][3][0],g,L[l][3][2]]);
    px.fillStyle="rgba(0,0,0,.45)";px.fillRect(sh[0]-4,sh[1]-2,8,4);
    for(var s=0;s<3;s++){px.strokeStyle=cols[s];px.lineWidth=s?5:4;px.beginPath();px.moveTo(p[s][0],p[s][1]);px.lineTo(p[s+1][0],p[s+1][1]);px.stroke()}
    for(var k=0;k<3;k++){px.fillStyle="#0a1018";px.fillRect(p[k][0]-3,p[k][1]-3,6,6)}
    var down=L[l][3][1]-g<5;px.fillStyle=down?"#63c58b":"#f4b26b";px.strokeStyle="#0a1018";px.lineWidth=2;
    px.fillRect(p[3][0]-5,p[3][1]-5,10,10);px.strokeRect(p[3][0]-5,p[3][1]-5,10,10);
  });
}
setView(0);poseSize();poseDraw();

})();
</script>
</body>
</html>
)rawliteral";
