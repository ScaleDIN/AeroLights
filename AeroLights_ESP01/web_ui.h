// web_ui.h — HTML/CSS/JS UI served at http://plane.local/
// Edit this file independently; the .ino includes it at build time.
// Keep it in the same folder as AeroLights_ESP01.ino
#pragma once

const char PAGE_INDEX[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>AeroLights</title><style>
:root{--bg:#0b1016;--panel:#131b24;--edge:#243240;--ink:#e6edf3;--dim:#7d8f9f;
--amber:#ffb340;--warn:#ff6b3d}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);
font:14px/1.45 ui-sans-serif,system-ui,-apple-system,"Helvetica Neue",Arial,sans-serif;padding:14px;max-width:820px;margin:auto}
h1{font:600 15px/1 ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;letter-spacing:.28em;text-transform:uppercase;margin:0}
h2{font:600 11px/1 ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;letter-spacing:.22em;text-transform:uppercase;color:var(--amber);margin:0 0 10px}
header{display:flex;justify-content:space-between;align-items:baseline;
border-bottom:1px solid var(--edge);padding-bottom:10px;margin-bottom:14px}
.meta{font:11px ui-monospace,SFMono-Regular,Menlo,monospace;color:var(--dim)}
section{background:var(--panel);border:1px solid var(--edge);border-radius:10px;padding:14px;margin-bottom:12px}
/* scenes */
.scenes{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-bottom:6px}
.cscenes{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-bottom:8px}
.cscwrap{display:flex;flex-wrap:wrap;gap:4px}
.cscwrap button:first-child{flex:1 0 100%}  /* scene name → always its own row */
.cscwrap .icn{flex:1}                        /* icon buttons → share the row below */
/* generic button */
button{font:600 11px/1 ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;letter-spacing:.14em;text-transform:uppercase;
background:#1b2530;color:var(--ink);border:1px solid var(--edge);border-radius:8px;
padding:11px 8px;cursor:pointer}
button:hover{border-color:var(--amber)}
button:focus-visible{outline:2px solid var(--amber);outline-offset:2px}
button.on{background:var(--amber);border-color:var(--amber);color:#10151b}
button.sm{padding:6px 8px;font-size:11px}
button.icn{padding:8px 7px;flex-shrink:0}
/* form */
.row{display:flex;align-items:center;gap:10px;margin:8px 0;flex-wrap:wrap}
.row label{flex:0 0 108px;font:11px ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;letter-spacing:.1em;text-transform:uppercase;color:var(--dim)}
input[type=range]{flex:1;accent-color:var(--amber)}
input[type=number],input[type=text],input[type=password],select{
background:#0e151d;color:var(--ink);border:1px solid var(--edge);border-radius:6px;
padding:6px 8px;font:13px ui-monospace,Menlo,monospace;min-width:0}
input[type=color]{width:38px;height:28px;padding:0;border:1px solid var(--edge);border-radius:6px;background:#0e151d}
.val{font:12px ui-monospace,Menlo,monospace;color:var(--amber);min-width:44px;text-align:right}
/* strip map */
.strip{display:flex;flex-wrap:wrap;gap:5px;margin-bottom:4px}
.cell{width:30px;height:30px;border-radius:6px;border:1px solid var(--edge);
display:flex;align-items:center;justify-content:center;
font:10px ui-monospace,Menlo,monospace;font-weight:700;cursor:pointer;transition:box-shadow .12s}
.cell:hover{border-color:var(--amber)}
.cell.solo{box-shadow:0 0 0 2px var(--amber)}
.hint{font:11px ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;color:var(--dim);margin:0 0 8px}
/* map rows: index | select (fills space) | lev | default-hint */
.maprow{display:flex;align-items:center;gap:6px;margin-bottom:5px}
.maprow .midx{font:11px ui-monospace;color:var(--dim);min-width:24px;text-align:right;flex-shrink:0}
.maprow select{flex:1;min-width:0}
.maprow select option{white-space:normal}
.maprow .lev{width:50px;flex-shrink:0;padding:5px 4px;text-align:center}
.maprow .dfh{font:10px ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;color:var(--dim);flex-shrink:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;width:80px}
/* channel cards */
.ch{border-top:1px solid var(--edge);padding-top:10px;margin-top:10px}
.ch:first-of-type{border-top:0;margin-top:0;padding-top:0}
.chhead{display:flex;align-items:center;gap:8px}
.chhead b{font:600 12px ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;letter-spacing:.1em;text-transform:uppercase;flex:1}
.grid4{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin-top:8px}
.grid4 div{display:flex;flex-direction:column;gap:3px}
.grid4 small{font:10px ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;letter-spacing:.1em;text-transform:uppercase;color:var(--dim)}
/* tools */
.tools{display:flex;flex-wrap:wrap;gap:8px}
.tools button,.tools a{flex:1 1 130px;text-align:center;text-decoration:none}
.tools a{font:600 11px/1 ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;letter-spacing:.14em;text-transform:uppercase;
background:#1b2530;color:var(--ink);border:1px solid var(--edge);border-radius:8px;padding:11px 8px}
.danger{border-color:var(--warn)!important;color:var(--warn)!important}
/* network */
.netbuts{display:flex;flex-wrap:wrap;gap:8px;margin-top:10px}
.netbuts button{flex:1 1 130px}
/* countdown badge */
#cdr-badge{display:none;background:#243240;color:var(--amber);
font:600 10px ui-monospace;letter-spacing:.08em;padding:2px 7px;border-radius:10px;margin-left:8px}
/* toast */
#toast{position:fixed;left:50%;bottom:16px;transform:translateX(-50%) translateY(60px);
background:var(--amber);color:#10151b;font:600 12px ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;letter-spacing:.1em;
text-transform:uppercase;padding:9px 16px;border-radius:20px;transition:transform .2s;pointer-events:none}
#toast.show{transform:translateX(-50%) translateY(0)}
@media(prefers-reduced-motion:reduce){#toast,#toast.show,.cell{transition:none}}
@media(max-width:520px){.row label{flex-basis:80px}.scenes{grid-template-columns:repeat(2,1fr)}
.cscenes{grid-template-columns:repeat(2,1fr)}}
</style></head><body>
<header>
<h1>Aero&middot;Lights</h1>
<div style="display:flex;align-items:center">
<div class="meta" id="meta">connecting</div>
<span id="cdr-badge"></span>
</div>
</header>

<section><h2>Scene</h2>
<div class="scenes" id="scenes"></div>
<div class="cscenes" id="cscenes"></div>
<button id="resscene" class="sm danger" style="width:100%;margin-bottom:10px">↺ Reset ALL scenes to defaults</button>
<div class="row"><label>Brightness</label>
<input type="range" id="master" min="0" max="255"><span class="val" id="masterv"></span></div>
</section>

<section><h2>Strip map</h2>
<div style="background:#0e151d;border:1px solid var(--edge);border-radius:8px;padding:9px 11px;margin-bottom:10px;font:11px/1.5 ui-sans-serif,-apple-system,'Helvetica Neue',Arial,sans-serif;color:var(--dim)">
Each LED can carry up to three functions: <b style="color:var(--ink)">primary</b>, <span style="color:var(--amber)">+secondary</span> (dashed border), and <span style="color:var(--amber)">+tertiary</span> (dotted border).
Every frame the controller checks tertiary first, then secondary, then primary — the highest-priority function that is <i>both</i> in the active scene <i>and</i> currently non-zero brightness wins that frame.
A steady red nav light with a flashing white strobe on the same LED works because the strobe (secondary/tertiary) only outputs non-zero during its brief flash — the rest of the time it yields to primary and the red shows through.
</div>
<div class="strip" id="strip"></div>
<p class="hint">Tap a cell to spotlight that LED. The column after brightness shows the factory default.</p>
<div id="maplist"></div>
<div class="row"><label>LED count</label>
<input type="number" id="n" min="1" max="60" style="width:78px">
<button id="setn">Apply</button>
<button id="resmap" class="danger sm">↺ Reset all assignments</button></div>
</section>

<section><h2>Channels</h2><div id="chans"></div></section>

<section><h2>Custom Strobe Patterns</h2>
<div style="background:#0e151d;border:1px solid var(--edge);border-radius:8px;padding:9px 11px;margin-bottom:10px;font:11px/1.5 ui-sans-serif,-apple-system,'Helvetica Neue',Arial,sans-serif;color:var(--dim)">
Build your own flash-group sequence per slot — e.g. a "2-4 Flash" pattern is two groups: 2 flashes, a gap, then 4 flashes, a longer gap, then it repeats.
To use a slot, set a channel's <b style="color:var(--ink)">Mode</b> to <b style="color:var(--ink)">Custom Strobe</b> and pick the slot from the <b style="color:var(--ink)">Strobe Slot</b> field that appears — that channel's own <b style="color:var(--ink)">Flash ms</b> setting controls the pulse width.
<span style="color:var(--dim)">Limits: up to <b style="color:var(--ink)">4 groups</b> per pattern, <b style="color:var(--ink)">1–20 flashes</b> per group, <b style="color:var(--ink)">0–20,000 ms</b> gap per group. "+ Add group" greys out once a slot reaches the 4-group ceiling.</span>
</div>
<div id="strobe-slots"></div>
</section>

<section><h2>Power &amp; behaviour</h2>
<div class="row"><label>Current cap</label>
<input type="number" id="ma" min="0" max="9000" step="50" style="width:90px">
<span class="meta">mA &mdash; 0 = no cap</span></div>
<div class="row"><label>Min output</label>
<input type="number" id="mb" min="0" max="60" style="width:70px">
<span class="meta">0–60 — floor sent to any lit LED, prevents WS2812 dead zone</span></div>
<div class="row"><label>Dim curve</label>
<select id="dc">
<option value="1">Gamma 2.2 (perceptually correct)</option>
<option value="2">Square root (brighter at low end)</option>
<option value="3">Smoothstep (S-curve, soft pulse edges)</option>
</select>
<input type="checkbox" id="f0" style="margin:0"><span class="meta">enable</span>
</div>
<div class="row" id="pinrow"><label>Data GPIO</label>
<select id="pin">
<option value="0">GPIO 0 (boot-sensitive)</option>
<option value="1">GPIO 1 / TX</option>
<option value="2">GPIO 2 — default</option>
<option value="3">GPIO 3 / RX</option>
<option value="4">GPIO 4</option><option value="5">GPIO 5</option>
<option value="12">GPIO 12</option><option value="13">GPIO 13</option>
<option value="14">GPIO 14</option><option value="15">GPIO 15</option>
</select><span class="meta" id="pin-note"></span></div>
<div class="row"><label>Boot scene</label><select id="boot"></select></div>
<div class="row"><label>Options</label><span class="meta">
<label style="text-transform:none;letter-spacing:0"><input type="checkbox" id="f1"> self-test</label>&nbsp;
<label style="text-transform:none;letter-spacing:0"><input type="checkbox" id="f2"> autosave</label>
</span></div>
</section>

<section><h2>Network</h2>
<div class="row"><label>WiFi name</label>
<div style="display:flex;gap:6px;flex:1">
<input type="text" id="ssid" style="flex:1;min-width:0">
<button id="scanBtn" class="sm" style="flex-shrink:0">⟳ Scan</button>
</div></div>
<div class="row" id="scan-row" style="display:none"><label>Found networks</label>
<select id="scan-sel" style="flex:1"></select></div>
<div class="row"><label>Password</label><input type="password" id="pass" style="flex:1" placeholder="(blank = keep current password)"></div>
<div class="row"><label>Hostname
<span class="meta" style="font:10px ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;display:block;margin-top:2px">a–z, 0–9 and hyphens only; no hyphen at start or end. Sets the AP name too (e.g. <em>myplane-AP</em>).</span>
</label>
<div style="display:flex;flex-direction:column;gap:3px;flex:1">
<input type="text" id="host" maxlength="16" style="width:100%">
<span id="host-err" style="font:10px ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;color:var(--warn);display:none"></span>
</div></div>
<div class="row"><label>AP grace</label>
<input type="number" id="apcd" min="0" max="300" step="5" style="width:78px">
<span class="meta">s — AP stays up this long at boot even if STA connects</span></div>
<div class="netbuts">
<button id="wifi">Save &amp; restart</button>
<button id="clearwifi" class="danger">Clear WiFi</button>
</div></section>

<!-- Copy-to modal — shared by scene copy and channel copy.
     Fixed overlay so it appears without scrolling the page, regardless of
     where on the page the trigger button sits. -->
<div id="copy-panel" style="display:none;position:fixed;inset:0;background:rgba(0,0,0,0.6);z-index:200;align-items:center;justify-content:center;padding:16px">
<div style="background:var(--panel);border:1px solid var(--amber);border-radius:12px;padding:16px;max-width:480px;width:100%;max-height:80vh;display:flex;flex-direction:column;gap:0;box-shadow:0 8px 32px #0006">
<h2 id="copy-title" style="margin:0 0 10px;flex-shrink:0">Copy to</h2>
<div id="copy-body" style="flex:1;overflow-y:auto;min-height:0"></div>
<div style="display:flex;gap:8px;margin-top:12px;flex-wrap:wrap;align-items:center;flex-shrink:0">
<button id="copy-all" class="sm">☑ All</button>
<button id="copy-none" class="sm">☐ None</button>
<div style="flex:1"></div>
<button id="copy-cancel" class="sm danger">Cancel</button>
<button id="copy-ok" class="sm on">Copy to selected</button>
</div></div></div>

<!-- Export selector — shown when user clicks Export config -->
<div id="exp" style="display:none;position:fixed;inset:0;background:rgba(0,0,0,0.6);z-index:200;align-items:center;justify-content:center;padding:16px">
<div style="background:var(--panel);border:1px solid var(--amber);border-radius:12px;padding:16px;max-width:480px;width:100%;max-height:80vh;display:flex;flex-direction:column;gap:0;box-shadow:0 8px 32px #0006">
<h2 id="exp-title" style="margin:0 0 10px;flex-shrink:0">Export</h2>
<div id="exp-body" style="flex:1;overflow-y:auto;min-height:0"></div>
<div id="exp-meta" style="flex-shrink:0;border-top:1px solid var(--edge);padding-top:10px;margin-top:10px"></div>
<div style="display:flex;gap:8px;margin-top:12px;flex-wrap:wrap;align-items:center;flex-shrink:0">
<button id="exp-all" class="sm">☑ All</button>
<button id="exp-none" class="sm">☐ None</button>
<div style="flex:1"></div>
<button id="exp-cancel" class="sm danger">Cancel</button>
<button id="exp-ok" class="sm on">Export selected</button>
</div></div></div>

<!-- Import selector — appears as a modal when a config file is loaded -->
<div id="imp" style="display:none;position:fixed;inset:0;background:rgba(0,0,0,0.6);z-index:200;align-items:center;justify-content:center;padding:16px">
<div style="background:var(--panel);border:1px solid var(--amber);border-radius:12px;padding:16px;max-width:480px;width:100%;max-height:80vh;display:flex;flex-direction:column;gap:0;box-shadow:0 8px 32px #0006">
<h2 id="imp-title" style="margin:0 0 10px;flex-shrink:0">Import</h2>
<div id="imp-body" style="flex:1;overflow-y:auto;min-height:0"></div>
<div style="display:flex;gap:8px;margin-top:12px;flex-wrap:wrap;align-items:center;flex-shrink:0">
<button id="imp-all" class="sm">☑ All</button>
<button id="imp-none" class="sm">☐ None</button>
<div style="flex:1"></div>
<button id="imp-cancel" class="sm danger">Cancel</button>
<button id="imp-ok" class="sm on">Import selected</button>
</div></div></div>

<section><h2>Tools</h2><div class="tools">
<button id="save">Save to memory</button>
<button id="test">Self-test</button>
<button id="ident">Find my plane</button>
<a href="/update">Upload firmware</a>
<button id="exportBtn">⤓ Export config</button>
<button id="importBtn">⤒ Import config</button>
<button id="reboot" class="danger">Restart</button>
<button id="factory" class="danger">Factory reset</button>
</div></section>
<input type="file" id="importFile" accept=".json" style="display:none">

<div id="toast"></div>
<script>
const FN_BUILTIN=["-","Nav port","Nav starboard","Nav tail","Strobe tail",
"Strobe left","Strobe right","Beacon top","Beacon bottom",
"Landing left","Landing right","Taxi","Aux",
"Formation top","Formation side","Afterburner","Cockpit glow","Gear bay"];
const FN_CH_DEFAULTS=["Cust Ch1","Cust Ch2","Cust Ch3","Cust Ch4",
"Cust Ch5","Cust Ch6","Cust Ch7","Cust Ch8"];
// FN is rebuilt every draw() to pick up live custom channel names from S.chnames
let FN=[...FN_BUILTIN,...FN_CH_DEFAULTS];
const SC_BUILTIN=["Off","Ground","Taxi","Flight","Night","Ident","Combat / EMCON","Approach"];
const MD=["Steady","Single flash","Double flash","Triple flash","Pulse","Blink","Flame","ID Strobe","Custom Strobe","Bounce"];
const IDSTROBE_NAMES=["Norm","A","B","C","D","E","F"];
// Live custom strobe pattern slot names — rebuilt in draw() from S.strobe
let STROBE_SLOT_NAMES=["Strobe 1","Strobe 2","Strobe 3","Strobe 4"];
// Factory default strip map (index → function index, -1=none)
const DEFAULT_FN=[1,2,3,4,5,6,9,10,13,14,15,16,17,7,8,11,12];
let S=null,toastTmr=null;
const $=id=>document.getElementById(id);
const hex=c=>"#"+[c.r,c.g,c.b].map(v=>v.toString(16).padStart(2,"0")).join("");
function toast(t){const e=$("toast");e.textContent=t;e.classList.add("show");
 clearTimeout(toastTmr);toastTmr=setTimeout(()=>e.classList.remove("show"),1500);}
async function api(p){const r=await fetch(p);if(!r.ok)throw new Error(r.status);return r.text();}
async function load(){S=await(await fetch("/api/state")).json();draw();}

function draw(){
 // Rebuild FN with live custom channel names so strip map, channel cards and
 // import/export all show the correct user-defined labels.
 FN=[...FN_BUILTIN,...(S.chnames||FN_CH_DEFAULTS)];
 // Rebuild custom strobe pattern slot names from live state
 if(S.strobe) STROBE_SLOT_NAMES=S.strobe.map(s=>s.n||"Strobe");

 // Header
 const ip=S.ap?"AP: 192.168.4.1":S.ip;
 $("meta").textContent=ip+"  "+S.rssi+"dBm  "+S.ma+"mA  v"+S.v;
 const cdr=$("cdr-badge");
 if(S.cdr>0){cdr.style.display="inline";cdr.textContent="AP grace "+S.cdr+"s";}
 else cdr.style.display="none";

 const scNames=[...SC_BUILTIN,...(S.cnames||["Custom 1","Custom 2","Custom 3","Custom 4","Custom 5","Custom 6","Custom 7","Custom 8"])];

 // Built-in slots 0-7: ✎ rename not shown (names are hardcoded in JS, not in EEPROM).
 // Custom slots 8-15: full set including ✎ rename (8-char limit, stored in EEPROM).
 $("scenes").innerHTML=""; $("cscenes").innerHTML="";
 for(let i=0;i<16;i++){
  const n=scNames[i],isCustom=(i>=8);
  const wrap=document.createElement("div");wrap.className="cscwrap";
  const b=document.createElement("button");b.textContent=n;
  if(i===S.sc)b.className="on";
  b.onclick=()=>api("/api/scene?s="+i).then(load);
  wrap.appendChild(b);
  if(isCustom){
   const ed=document.createElement("button");ed.textContent="✎";ed.className="icn";ed.title="Rename (max 8 chars)";
   ed.onclick=()=>{
    const nm=prompt("Scene name (max 8 chars):",n);
    if(nm!=null&&nm.trim().length>0)
     api("/api/cname?i="+(i-8)+"&n="+encodeURIComponent(nm.trim().substring(0,8))).then(load);
   };
   wrap.appendChild(ed);
  }
  const cp=document.createElement("button");cp.textContent="⊹";cp.className="icn";
  cp.title="Copy '"+n+"' to another scene";cp.onclick=()=>copyScene(i,n,S.mask[i],scNames);
  wrap.appendChild(cp);
  const r=document.createElement("button");r.textContent="↺";r.className="icn";
  r.title=isCustom
   ?"Reset '"+n+"' channel definition and name to factory defaults.\nTo reset a channel's colour, mode or timing, use the ↺ on that channel's card."
   :"Reset '"+n+"' channel definition (which channels are active) to factory defaults.\nTo reset a channel's colour, mode or timing, use the ↺ on that channel's card.";
  r.onclick=()=>{
   if(!confirm("Reset '"+n+"' to factory defaults?"))return;
   let p=api("/api/reset?w=scene&s="+i);
   if(isCustom){const def=["Custom 1","Custom 2","Custom 3","Custom 4","Custom 5","Custom 6","Custom 7","Custom 8"][i-8];
    p=p.then(()=>api("/api/cname?i="+(i-8)+"&n="+encodeURIComponent(def)));}
   p.then(load).then(()=>toast(n+" reset"));
  };
  wrap.appendChild(r);
  const ex=document.createElement("button");ex.textContent="⤓";ex.className="icn";
  ex.title="Export '"+n+"' scene";ex.onclick=()=>exportScene(i,n,S.mask[i]);
  wrap.appendChild(ex);
  (i<8?$("scenes"):$("cscenes")).appendChild(wrap);
 }

 // Master brightness
 $("master").value=S.m;$("masterv").textContent=S.m;

 // Power / behaviour
 $("ma").value=S.cap;$("mb").value=S.mb||0;$("dc").value=S.dc||1;
 $("f0").checked=!!(S.fl&1);$("f1").checked=!!(S.fl&2);$("f2").checked=!!(S.fl&4);
 $("boot").innerHTML="";
 scNames.forEach((n,i)=>{const o=document.createElement("option");o.value=i;o.textContent=n;if(i===S.boot)o.selected=true;$("boot").appendChild(o);});
 if(S.dma){$("pinrow").style.display="none";}
 else{$("pinrow").style.display="";$("pin").value=S.pin;$("pin-note").textContent="";}

 // Network
 $("ssid").value=S.ssid;$("host").value=S.host;$("apcd").value=S.apcd||0;

 // Strip map
 $("strip").innerHTML="";$("maplist").innerHTML="";
 $("n").value = S.n;
 const soloSel=(S.solo!=null&&S.solo>=0)?S.solo:-1;
 for(let i=0;i<S.n;i++){
  const f=S.map[i];
  const c=document.createElement("div");
  c.className="cell"+(i===soloSel?" solo":"");
  c.textContent=i;
  c.style.background=f?hex(S.ch[f]):"#0e151d";
  c.style.color=f?"#0009":"#456";
  c.title="LED "+i+(f?": "+FN[f]:"")+" — click to spotlight";
  if(S.ll&&S.ll[i]!=null)c.style.opacity=(S.ll[i]/255).toFixed(2);
  c.onclick=()=>api("/api/solo?i="+((soloSel===i)?-1:i)).then(load);
  $("strip").appendChild(c);
  // Map row
  const row=document.createElement("div");row.className="maprow";
  const ll=S.ll&&S.ll[i]!=null?S.ll[i]:255;
  const defFn=DEFAULT_FN[i]||0;
  const defTxt=defFn?FN[defFn]:"-";
  const f2=(S.map2&&S.map2[i])||0;
  const f3=(S.map3&&S.map3[i])||0;
  const badge='<span style="color:var(--amber);font-size:11px;font-weight:700;flex-shrink:0;padding:0 1px">+</span>';
  row.innerHTML=`<span class="midx">${i}</span>
   <select data-i="${i}" title="Primary function">`+
   FN.map((n,k)=>`<option value="${k}"${k===f?" selected":""}>${n}</option>`).join("")+
   `</select>${badge}<select data-i2="${i}" style="border:1px dashed rgba(255,179,64,0.55)" title="Secondary — overrides primary when non-zero (e.g. strobe fills nav gaps)">`+
   FN.map((n,k)=>`<option value="${k}"${k===f2?" selected":""}>${n}</option>`).join("")+
   `</select>${badge}<select data-i3="${i}" style="border:1px dotted rgba(255,179,64,0.55)" title="Tertiary — overrides secondary and primary when non-zero (highest priority)">`+
   FN.map((n,k)=>`<option value="${k}"${k===f3?" selected":""}>${n}</option>`).join("")+
   `</select><input class="lev" type="number" min="0" max="255" value="${ll}" title="LED ${i} brightness 0-255" data-li="${i}">
   <span class="dfh" title="Factory default: ${defTxt}">↠${defTxt}</span>`;
  row.querySelector("select[data-i]").onchange=e=>api("/api/map?i="+e.target.dataset.i+"&f="+e.target.value).then(load);
  row.querySelector("select[data-i2]").onchange=e=>api("/api/map2?i="+e.target.dataset.i2+"&f="+e.target.value).then(load);
  row.querySelector("select[data-i3]").onchange=e=>api("/api/map3?i="+e.target.dataset.i3+"&f="+e.target.value).then(load);
  row.querySelector("input").onchange=e=>{
   const cell=$("strip").children[parseInt(e.target.dataset.li)];
   if(cell)cell.style.opacity=(e.target.value/255).toFixed(2);
   api("/api/ll?i="+e.target.dataset.li+"&v="+e.target.value);};
  $("maplist").appendChild(row);
 }

 // Channel cards
 $("chans").innerHTML="";
 for(let f=1;f<FN.length;f++){
  const c=S.ch[f],on=!!(S.mask[S.sc]&(1<<f));
  const d=document.createElement("div");d.className="ch";
  d.innerHTML=`<div class="chhead">
   <input type="color" value="${hex(c)}" data-k="col">
   <b>${FN[f]}</b>
   ${f>=18?`<button class="icn" data-k="fnrn" title="Rename (max 8 chars)">✎</button>`:''}
   <button class="icn" data-k="cpy" title="Copy ${FN[f]} settings to other channels">⊹</button>   <label class="meta" style="text-transform:none"><input type="checkbox" data-k="in"${on?" checked":""}> in ${scNames[S.sc]||"scene"}</label>
   <button class="icn" data-k="rst" title="Reset ${FN[f]} to factory defaults">↺</button>
   <button class="icn" data-k="exp" title="Export ${FN[f]} channel definition">⤓</button></div>
   <div class="row"><label>Level</label><input type="range" min="0" max="255" value="${c.l}" data-k="l"><span class="val">${c.l}</span></div>
   <div class="grid4">
    <div><small>Mode</small><select data-k="md">${MD.map((n,k)=>`<option value="${k}"${k===c.md?" selected":""}>${n}</option>`).join("")}</select></div>
    <div><small>${c.md===7?'ID Pattern':c.md===8?'Strobe Slot':'Period ms'}</small>${c.md===7
     ?`<select data-k="p" data-opts="ID Pattern">${IDSTROBE_NAMES.map((n,k)=>`<option value="${k}"${k===c.p?" selected":""}>${n}</option>`).join("")}</select>`
     :c.md===8
     ?`<select data-k="p" data-opts="Strobe Slot">${STROBE_SLOT_NAMES.map((n,k)=>`<option value="${k}"${k===c.p?" selected":""}>${n}</option>`).join("")}</select>`
     :`<input type="number" min="20" max="60000" step="10" value="${c.p}" data-k="p">`}</div>
    <div><small>${c.md===5?'Rise time ms':c.md===6?'Min brightness':c.md===9?'Beam width (must match all LEDs in group)':'Flash ms'}</small><input type="number" min="0" ${c.md===5?'max="2000" step="10"':(c.md===6||c.md===9)?'max="255" step="1"':'max="5000" step="5"'} value="${c.on}" data-k="on" title="${c.md===5?'Incandescent rise time (ms). Fall is 2× this value (tungsten cools slower than it heats). Set 0 for a hard on/off square wave.':c.md===6?'Flame: brightness floor (0=full depth, 140=always bright)':c.md===9?'Bounce: beam width 0-255. A built-in base ensures the beam always reaches the next LED, so any setting gives a gradient. 0=tightest spot, 80=smooth KITT (default), 255=wide diffuse glow':'Flash on-time in ms'}"></div>
    <div><small>${c.md===9?'Position (0=L, 255=R)':'Offset 0-255'}</small><input type="number" min="0" max="255" value="${c.ph}" data-k="ph"
     title="${c.md===9?'Bounce: this LED\'s position in the scan group. Set 0 on the left-most LED, 255 on the right-most, evenly spaced in between.':'Phase offset within the animation period. 0=in sync, 128=half period behind. Use to make two channels alternate (e.g. beacons, wig-wag strobes).'}"></div>
   </div>`;
  d.querySelectorAll("[data-k]").forEach(el=>{
   const k=el.dataset.k;
   const act=()=>{
    if(k==="cpy"){copyChannel(f,FN[f],S.ch[f]);return;}
    if(k==="fnrn"){
     const nm=prompt("Channel name (max 8 chars):",FN[f]);
     if(nm!=null&&nm.trim().length>0)
      api("/api/fnname?i="+(f-18)+"&n="+encodeURIComponent(nm.trim().substring(0,8))).then(load);
     return;}
    if(k==="exp"){exportChannel(f,S.ch[f]);return;}
    if(k==="rst"){if(confirm("Reset "+FN[f]+" to factory defaults?"))api("/api/reset?w=ch&f="+f).then(load);return;}
    if(k==="in"){let m=S.mask[S.sc];el.checked?m|=(1<<f):m&=~(1<<f);api("/api/mask?s="+S.sc+"&m="+m).then(load);return;}
    if(k==="col"){const v=el.value;api(`/api/ch?f=${f}&r=${parseInt(v.substr(1,2),16)}&g=${parseInt(v.substr(3,2),16)}&b=${parseInt(v.substr(5,2),16)}`).then(load);return;}
    api(`/api/ch?f=${f}&${k}=${el.value}`);
    // When mode changes, immediately update field labels/types so the user
    // sees the right control without needing a reload.
    if(k==="md"){
     const card=el.closest('.ch');
     const val=+el.value;
     // Flash ms <-> Rise time ms (Blink) <-> Min brightness (Flame) <-> Beam width (Bounce)
     const onInput=card.querySelector('[data-k="on"]');
     if(onInput){
      const lbl=onInput.previousElementSibling;
      const isBlink=(val===5),isFlame=(val===6),isBounce=(val===9);
      if(lbl) lbl.textContent=isBlink?'Rise time ms':isFlame?'Min brightness':isBounce?'Beam width (must match all LEDs in group)':'Flash ms';
      onInput.max=isBlink?'2000':(isFlame||isBounce)?'255':'5000';
      onInput.step=isBlink?'10':(isFlame||isBounce)?'1':'5';
      if(isBlink){
       onInput.title='Incandescent rise time (ms). Fall is 2× this value. Set 0 for hard on/off.';
       // If switching into Blink from another mode, a large leftover value (e.g. 400ms
       // from Flash2) would silently create a very long fade — clamp it down.
       if(+onInput.value>2000) onInput.value='0';
      } else if(isFlame) onInput.title='Brightness floor (0=full depth, 140=always bright)';
      else if(isBounce)  onInput.title='Beam width 0-255. 0=tightest spot, 80=smooth KITT-style gradient (default), 255=wide diffuse glow. A built-in 10% base ensures adjacent LEDs always overlap.';
      else               onInput.title='Flash on-time in ms';
     }
     // Offset label changes to Position in Bounce mode
     const phInput=card.querySelector('[data-k="ph"]');
     if(phInput){
      const phLbl=phInput.previousElementSibling;
      const isBounce=(val===9);
      if(phLbl) phLbl.textContent=isBounce?'Position (0=L, 255=R)':'Offset 0-255';
      phInput.title=isBounce
       ?"This LED's position in the scan group (0=left-most, 255=right-most, evenly spaced in between)"
       :'Phase offset within the animation period. 0=in sync, 128=half period behind.';
     }
     // Period ms <-> ID Pattern <-> Strobe Slot dropdown, depending on mode
     const pBox=card.querySelector('[data-k="p"]');
     if(pBox){
      const pLbl=pBox.previousElementSibling;
      const isIdStrobe=(val===7), isCustomStrobe=(val===8);
      const wantSelect=isIdStrobe||isCustomStrobe;
      const optNames=isIdStrobe?IDSTROBE_NAMES:isCustomStrobe?STROBE_SLOT_NAMES:null;
      const wantLabel=isIdStrobe?'ID Pattern':isCustomStrobe?'Strobe Slot':'Period ms';
      // Rebuild whenever the target shape differs OR the option set itself
      // differs (switching straight from ID Strobe to Custom Strobe needs a
      // fresh option list, not just a label change, since both render as <select>).
      const needsRebuild = wantSelect
        ? (pBox.tagName!=="SELECT" || pBox.dataset.opts!==wantLabel)
        : (pBox.tagName==="SELECT");
      if(needsRebuild){
       let el2;
       if(wantSelect){
        el2=document.createElement('select');
        optNames.forEach((n,i)=>{const o=document.createElement('option');o.value=i;o.textContent=n;el2.appendChild(o);});
        el2.dataset.opts=wantLabel;
       } else {
        el2=document.createElement('input');
        el2.type='number';el2.min='20';el2.max='60000';el2.step='10';el2.value='1000';
       }
       el2.dataset.k='p';
       pBox.replaceWith(el2);
       el2.onchange=()=>api(`/api/ch?f=${f}&p=${el2.value}`);
       if(pLbl) pLbl.textContent=wantLabel;
      }
     }
    }
   };
   if(el.type==="range"){el.oninput=()=>el.nextElementSibling.textContent=el.value;el.onchange=act;}
   else if(k==="rst"||k==="exp"||k==="fnrn"||k==="cpy")el.onclick=act;
   else el.onchange=act;
  });
  $("chans").appendChild(d);
 }

 // Custom Strobe Patterns editor
 drawStrobeSection();
}

// Event bindings
$("master").oninput=e=>$("masterv").textContent=e.target.value;
$("master").onchange=e=>api("/api/master?v="+e.target.value);
$("ma").onchange=e=>api("/api/master?cap="+e.target.value);
$("mb").onchange=e=>api("/api/master?mb="+e.target.value);
$("dc").onchange=e=>api("/api/master?dc="+e.target.value).then(()=>toast("dim curve updated"));
$("f0").onchange=()=>{let fl=S.fl;$("f0").checked?fl|=1:fl&=~1;api("/api/master?fl="+fl).then(load);};
$("f1").onchange=()=>{let fl=S.fl;$("f1").checked?fl|=2:fl&=~2;api("/api/master?fl="+fl).then(load);};
$("f2").onchange=()=>{let fl=S.fl;$("f2").checked?fl|=4:fl&=~4;api("/api/master?fl="+fl).then(load);};
$("boot").onchange=e=>api("/api/master?boot="+e.target.value);
$("apcd").onchange=e=>api("/api/master?apcd="+e.target.value);
$("pin").onchange=e=>{if(!confirm("Change data pin to GPIO "+e.target.value+"?\nController will restart."))
 {load();return;}$("pin-note").textContent="restarting…";api("/api/master?pin="+e.target.value);};
$("setn").onclick=()=>api("/api/master?n="+$("n").value).then(load).then(()=>toast("LED count updated"));
$("resmap").onclick=()=>{if(confirm("Reset all LED assignments to factory defaults?"))api("/api/reset?w=map").then(load).then(()=>toast("assignments reset"));};
$("resscene").onclick=()=>{if(confirm("Reset all scene definitions to factory defaults?"))
 api("/api/reset?w=scenes")
  .then(()=>Promise.all(["Custom 1","Custom 2","Custom 3","Custom 4","Custom 5","Custom 6","Custom 7","Custom 8"].map((n,i)=>api("/api/cname?i="+i+"&n="+encodeURIComponent(n)))))
  .then(load).then(()=>toast("All scenes reset"));};
$("save").onclick=()=>api("/api/save").then(()=>toast("saved to memory"));
$("test").onclick=()=>api("/api/test").then(()=>toast("self-test running…"));
$("ident").onclick=()=>api("/api/ident?s=30").then(()=>toast("flashing 30 s"));
$("reboot").onclick=()=>{if(confirm("Restart?"))api("/api/reboot");};
$("factory").onclick=()=>{if(confirm("Erase ALL settings?"))api("/api/factory");};
$("wifi").onclick=()=>api(`/api/wifi?s=${encodeURIComponent($("ssid").value)}&p=${encodeURIComponent($("pass").value)}&h=${encodeURIComponent($("host").value)}`).then(()=>toast("restarting…"));
$("clearwifi").onclick=()=>{if(confirm("Clear WiFi credentials?"))api("/api/clearwifi").then(()=>toast("WiFi cleared"));};

// ---- Export / Import ----
// Per-channel export — produces a small JSON, same pattern as per-scene export
function exportChannel(f,c){
  const safe=FN[f].toLowerCase().replace(/[\s/]+/g,'-');
  const obj={type:"aerolights-channel",fn:f,name:FN[f],
    r:c.r,g:c.g,b:c.b,l:c.l,md:c.md,p:c.p,on:c.on,ph:c.ph};
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([JSON.stringify(obj,null,2)],{type:'application/json'}));
  a.download='aerolights-'+(S.host||'channel')+'-'+safe+'.json';
  a.click();URL.revokeObjectURL(a.href);
}

// Per-scene export: builds a tiny JSON client-side, no server round-trip needed.
function exportScene(idx,name,mask){
  const safe=(name||("scene-"+idx)).replace(/[^a-zA-Z0-9_-]/g,"-");
  const obj={type:"aerolights-scene",v:S.v,index:idx,name:name||("Scene "+idx),mask:mask};
  const a=document.createElement("a");
  a.href=URL.createObjectURL(new Blob([JSON.stringify(obj)],{type:"application/json"}));
  a.download="aerolights-"+safe+".json";
  a.click(); URL.revokeObjectURL(a.href);
}

// Per-strobe-pattern export: builds a tiny JSON client-side, mirrors exportChannel/exportScene.
function exportStrobeSlot(idx,name,groups){
  const safe=(name||("strobe-"+idx)).replace(/[^a-zA-Z0-9_-]/g,'-');
  const obj={type:"aerolights-strobe",name:name||("Strobe "+(idx+1)),g:groups||[]};
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([JSON.stringify(obj,null,2)],{type:'application/json'}));
  a.download='aerolights-'+(S.host||'strobe')+'-'+safe+'.json';
  a.click();URL.revokeObjectURL(a.href);
}

let _imp=null;

function showImportUI(data,scNames){
  _imp=data;
  const body=$("imp-body");body.innerHTML='';
  $("imp-title").textContent='Select what to import'+(data._aircraft?' from '+data._aircraft:'');
  // If the file carries a note, show it as a prominent info box before the checklist
  if(data._note){
    const box=document.createElement('div');
    box.style.cssText='background:#0e151d;border:1px solid var(--edge);border-radius:6px;padding:9px 11px;margin-bottom:10px;font:11px/1.5 ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;color:var(--dim)';
    box.textContent=data._note;
    body.appendChild(box);
  }
  const mk=(tag,props,par)=>{const el=document.createElement(tag);if(props)Object.assign(el,props);if(par)par.appendChild(el);return el;};
  const hdr=t=>{const p=mk('p',{className:'meta'},body);p.style.cssText='margin:8px 0 4px;text-transform:uppercase;letter-spacing:.1em';p.textContent=t;};

  // ── Single channel ─────────────────────────────────────────────────
  if(data.singleChannel){
    const ch=data.singleChannel;
    hdr('Channel definition');
    const rowIdx=0;
    const wrap=mk('div',null,body);
    wrap.style.cssText='display:flex;align-items:center;gap:8px;padding:5px 8px;border-radius:5px;background:rgba(255,255,255,0.04)';
    const row=mk('label',null,wrap);row.style.cssText='display:flex;align-items:center;gap:6px;flex:1;cursor:pointer';
    const cb=mk('input',{type:'checkbox',checked:true},row);
    cb.dataset.type='chan';cb.dataset.src=ch.fn;
    // Colour swatch
    const sw=mk('span',null,row);
    sw.style.cssText='display:inline-block;width:10px;height:10px;border-radius:2px;flex-shrink:0;background:'+hex({r:ch.r,g:ch.g,b:ch.b});
    const sp=mk('span',null,row);sp.style.font='12px ui-monospace,Menlo,monospace';
    sp.innerHTML='<b>'+ch.name+'</b> <span style="color:var(--dim)">('+( MD[ch.md]||'?')+')</span>';
    const arr=mk('span',null,wrap);arr.textContent='→';arr.style.cssText='color:var(--dim);flex-shrink:0;font-size:11px';
    const sel=document.createElement('select');
    sel.style.cssText='font:11px ui-monospace,Menlo,monospace;max-width:130px;flex-shrink:0;background:#0e151d;color:var(--ink);border:1px solid var(--edge);border-radius:6px;padding:4px 6px';
    sel.dataset.csrc=ch.fn;
    // Target: all named functions (skip FN[0] which is "-"/none)
    for(let f=1;f<FN.length;f++){
      const opt=document.createElement('option');
      opt.value=f;opt.textContent=FN[f];
      if(f===ch.fn)opt.selected=true;
      sel.appendChild(opt);
    }
    wrap.appendChild(sel);
  }

  // ── Single custom strobe pattern ─────────────────────────────────────
  if(data.singleStrobe){
    const st=data.singleStrobe;
    hdr('Strobe pattern');
    const wrap=mk('div',null,body);
    wrap.style.cssText='display:flex;align-items:center;gap:8px;padding:5px 8px;border-radius:5px;background:rgba(255,255,255,0.04)';
    const row=mk('label',null,wrap);row.style.cssText='display:flex;align-items:center;gap:6px;flex:1;cursor:pointer';
    const cb=mk('input',{type:'checkbox',checked:true},row);
    cb.dataset.type='strobe';
    const sp=mk('span',null,row);sp.style.font='12px ui-monospace,Menlo,monospace';
    const shape=(st.g||[]).map(g=>g[0]).join('-')||'blank';
    sp.innerHTML='<b>'+(st.name||'Strobe')+'</b> <span style="color:var(--dim)">('+shape+' flash, '+(st.g||[]).length+' group'+((st.g||[]).length===1?'':'s')+')</span>';
    const arr=mk('span',null,wrap);arr.textContent='→';arr.style.cssText='color:var(--dim);flex-shrink:0;font-size:11px';
    const ssel=document.createElement('select');
    ssel.style.cssText='font:11px ui-monospace,Menlo,monospace;max-width:130px;flex-shrink:0;background:#0e151d;color:var(--ink);border:1px solid var(--edge);border-radius:6px;padding:4px 6px';
    ssel.dataset.strobeTarget='1';
    const curNames=S.strobe?S.strobe.map(s=>s.n):STROBE_SLOT_NAMES;
    curNames.forEach((n,i)=>{const opt=document.createElement('option');opt.value=i;opt.textContent=i+': '+n;ssel.appendChild(opt);});
    wrap.appendChild(ssel);
  }

  // ── Scenes ─────────────────────────────────────────────────────────
  if(data.mask){
    hdr('Scenes — choose target slot for each');
    const numT=S.mask?S.mask.length:16;
    let rowIdx=0;
    for(let s=0;s<data.mask.length;s++){
      if(data.mask[s]===null) continue;
      const differs=!S.mask||data.mask[s]!==S.mask[s];
      const cur=scNames[s]||('Scene '+s);
      const newN=(s>=8&&data.cnames&&data.cnames[s-8])?data.cnames[s-8]:null;
      // Alternating stripe — makes it easy to trace a row to its target dropdown
      const stripe=rowIdx%2?'background:rgba(255,255,255,0.04);':'';
      const wrap=mk('div',null,body);
      wrap.style.cssText='display:flex;align-items:center;gap:8px;padding:5px 8px;border-radius:5px;'+stripe;
      rowIdx++;
      // Label wraps checkbox + name only
      const row=mk('label',null,wrap);row.style.cssText='display:flex;align-items:center;gap:6px;flex:1;cursor:'+(differs?'pointer':'default');
      // Always enabled — unchecked by default when nothing changed, but user can still tick
      // and redirect to a different slot (e.g. copy an identical scene to a new slot).
      const cb=mk('input',{type:'checkbox',checked:differs},row);
      cb.dataset.type='scene';cb.dataset.idx=s;
      const sp=mk('span',null,row);sp.style.font='12px ui-monospace,Menlo,monospace';
      sp.innerHTML='<b>'+cur+'</b>';
      if(newN&&newN!==cur)sp.innerHTML+=' <span style="color:var(--dim)">→ "'+newN+'"</span>';
      if(s<8)sp.innerHTML+=' <span style="color:var(--warn);font-size:10px"> built-in</span>';
      if(!differs)sp.innerHTML+=' <span style="color:var(--dim);font-size:10px"> (same)</span>';
      // Target dropdown always shown — even unchanged scenes can be redirected
      const arr=mk('span',null,wrap);arr.textContent='→';arr.style.cssText='color:var(--dim);flex-shrink:0;font-size:11px';
      const sel=document.createElement('select');
      sel.style.cssText='font:11px ui-monospace,Menlo,monospace;max-width:130px;flex-shrink:0;background:#0e151d;color:var(--ink);border:1px solid var(--edge);border-radius:6px;padding:4px 6px';
      sel.dataset.src=s;
      const defT=Math.min(s,numT-1);
      for(let t=0;t<numT;t++){
        const opt=document.createElement('option');
        opt.value=t; opt.textContent=t+': '+(scNames[t]||'Scene '+t);
        if(t===defT)opt.selected=true;
        sel.appendChild(opt);
      }
      wrap.appendChild(sel);
    }
    // Note: built-in slots (0-7) don't store names in EEPROM
    const note=mk('p',null,body);
    note.style.cssText='font:10px ui-sans-serif,-apple-system,"Helvetica Neue",Arial,sans-serif;color:var(--dim);margin:6px 8px 0;line-height:1.4';
    note.textContent='⚠ Targeting slots 0–7 (built-in scenes) won\'t transfer the scene name — only the channel definition carries over.';
  }

  const others=[
    data.ch      ?{k:'ch',      t:'Channel colours, modes & timing, incl. custom strobe patterns ('+data.ch.length+' channels)'}:null,
    data.map     ?{k:'map',     t:'Strip map — primary, secondary & tertiary LED function assignments ('+data.map.length+' LEDs)'}:null,
    data.ll      ?{k:'ll',      t:'Per-LED brightness trims ('+data.ll.length+' values)'}:null,
    (data.m!=null||data.cap!=null||data.mb!=null)?{k:'settings',t:'Global settings — brightness, cap, dim curve, boot scene…'}:null,
  ].filter(Boolean);
  if(others.length){
    hdr('Other settings');
    others.forEach(o=>{
      const row=mk('label',null,body);row.style.cssText='display:flex;align-items:center;gap:8px;padding:3px 0;cursor:pointer';
      const cb=mk('input',{type:'checkbox',checked:false},row);cb.dataset.type='setting';cb.dataset.key=o.k;
      const sp=mk('span',null,row);sp.style.font='12px ui-monospace,Menlo,monospace';sp.textContent=o.t;
    });
  }
  $("imp").style.display='flex';
}

async function applyImport(){
  const data=_imp;if(!data)return;
  const scenes=[...$("imp-body").querySelectorAll('[data-type=scene]:checked')].map(cb=>+cb.dataset.idx);
  const settings=[...$("imp-body").querySelectorAll('[data-type=setting]:checked')].map(cb=>cb.dataset.key);
  const chans=[...$("imp-body").querySelectorAll('[data-type=chan]:checked')];
  const strobeCb=$("imp-body").querySelector('[data-type=strobe]:checked');
  if(!scenes.length&&!settings.length&&!chans.length&&!strobeCb){toast("Nothing selected");return;}
  $("imp").style.display='none';_imp=null;
  toast("Importing…");
  if(settings.includes('settings')){
    let mq="/api/master?";
    if(data.n!=null)mq+="n="+data.n+"&";if(data.m!=null)mq+="v="+data.m+"&";
    if(data.cap!=null)mq+="cap="+data.cap+"&";if(data.mb!=null)mq+="mb="+data.mb+"&";
    if(data.dc!=null)mq+="dc="+data.dc+"&";if(data.fl!=null)mq+="fl="+data.fl+"&";
    if(data.boot!=null)mq+="boot="+data.boot+"&";if(data.apcd!=null)mq+="apcd="+data.apcd+"&";
    if(mq.length>13)await api(mq.slice(0,-1));
  }
  if(settings.includes('ch')&&data.ch){for(let f=1;f<data.ch.length;f++){const c=data.ch[f];
    await api(`/api/ch?f=${f}&r=${c.r}&g=${c.g}&b=${c.b}&l=${c.l}&md=${c.md}&p=${c.p}&on=${c.on}&ph=${c.ph}`);}}
  if(settings.includes('map')&&data.map &&data.map .length)await api("/api/map?d=" +data.map .join(","));
  if(settings.includes('map')&&data.map2&&data.map2.length)await api("/api/map2?d="+data.map2.join(","));
  if(settings.includes('map')&&data.map3&&data.map3.length)await api("/api/map3?d="+data.map3.join(","));
  if(settings.includes('ll')&&data.ll&&data.ll.length)await api("/api/ll?d="+data.ll.join(","));
  for(const s of scenes){
    const selEl=$("imp-body").querySelector('[data-src="'+s+'"]');
    const dst=selEl?+selEl.value:s;                     // target slot from dropdown, default same
    await api("/api/mask?s="+dst+"&m="+data.mask[s]);
    // Copy name only if both source and target are custom slots and name exists
    if(dst>=8&&data.cnames&&s>=8&&(s-8)<data.cnames.length&&data.cnames[s-8])
      await api("/api/cname?i="+(dst-8)+"&n="+encodeURIComponent(data.cnames[s-8].substring(0,8)));
  }
  for(const cb of chans){
    const sel=$("imp-body").querySelector('[data-csrc="'+cb.dataset.src+'"]');
    const dst=sel?+sel.value:+cb.dataset.src;
    const ch=data.singleChannel;
    await api(`/api/ch?f=${dst}&r=${ch.r}&g=${ch.g}&b=${ch.b}&l=${ch.l}&md=${ch.md}&p=${ch.p}&on=${ch.on}&ph=${ch.ph}`);
  }
  if(strobeCb&&data.singleStrobe){
    const ssel=$("imp-body").querySelector('[data-strobe-target]');
    const dst=ssel?+ssel.value:0;
    const st=data.singleStrobe;
    await api("/api/strobe?slot="+dst+"&g="+(st.g||[]).map(p=>p.join(",")).join(","));
    if(st.name) await api("/api/strobename?slot="+dst+"&n="+encodeURIComponent(st.name.substring(0,8)));
  }
  // Custom channel names (non-fatal — older exports won't have this field)
  if(data.chnames){ for(let i=0;i<Math.min(data.chnames.length,8);i++)
    if(data.chnames[i])
      await api("/api/fnname?i="+i+"&n="+encodeURIComponent(data.chnames[i].substring(0,8))).catch(()=>{}); }
  // Custom strobe patterns (non-fatal — older exports won't have this field)
  if(settings.includes('ch')&&data.strobe){
    for(let i=0;i<Math.min(data.strobe.length,4);i++){
      const sl=data.strobe[i];
      if(sl.g&&sl.g.length)
        await api("/api/strobe?slot="+i+"&g="+sl.g.map(p=>p.join(",")).join(",")).catch(()=>{});
      if(sl.n)
        await api("/api/strobename?slot="+i+"&n="+encodeURIComponent(sl.n.substring(0,8))).catch(()=>{});
    }
  }
  await api("/api/save");toast("Import complete ✓");await load();
}

async function importConfig(file){
  let data;
  try{data=JSON.parse(await file.text());}catch(e){toast("Bad JSON file");return;}
  const scNames=[...SC_BUILTIN,...(S.cnames||["Custom 1","Custom 2","Custom 3","Custom 4","Custom 5","Custom 6","Custom 7","Custom 8"])];
  if(data.type==="aerolights-scene"){
    // Wrap the single scene as a partial config so it goes through the same
    // import panel as a full config — the user gets the target-slot dropdown
    // and the stripe guide instead of a bare confirm().
    const synth={type:"aerolights-config",mask:new Array(16).fill(null),cnames:new Array(8).fill(null)};
    synth.mask[data.index]=data.mask;
    if(data.index>=8&&data.name) synth.cnames[data.index-8]=data.name;
    if(data.name) synth._aircraft='"'+data.name+'"';
    showImportUI(synth,scNames); return;
  }
  if(data.type==="aerolights-channel"){
    // Wrap as synthetic config so the import panel handles it uniformly
    const synth={type:"aerolights-config",singleChannel:data,_aircraft:'"'+data.name+'" channel'};
    showImportUI(synth,scNames); return;
  }
  if(data.type==="aerolights-strobe"){
    const synth={type:"aerolights-config",singleStrobe:data,_aircraft:'"'+data.name+'" strobe pattern'};
    showImportUI(synth,scNames); return;
  }
  if(data.type!=="aerolights-config"){toast("Unknown file type");return;}
  showImportUI(data,scNames);
}
$("importBtn").onclick=()=>$("importFile").click();
$("importFile").onchange=async e=>{
  const f=e.target.files[0]; if(!f)return;
  try{ await importConfig(f); } catch(err){ toast("Import error: "+err.message); }
  e.target.value="";
};
$("imp-all").onclick=()=>$("imp-body").querySelectorAll('input').forEach(cb=>cb.checked=true);
$("imp-none").onclick=()=>$("imp-body").querySelectorAll('input').forEach(cb=>cb.checked=false);
$("imp-cancel").onclick=()=>{$("imp").style.display='none';_imp=null;};
$("imp-ok").onclick=applyImport;

// ---- Selective export -----------------------------------------------
// Builds the JSON from live S state — no server round-trip.
// Scenes not selected become null in the mask array; the import panel
// skips null entries so they can't be accidentally overwritten.

function showExportUI(){
  if(!S){toast("No state loaded yet");return;}
  const scNames=[...SC_BUILTIN,...(S.cnames||["Custom 1","Custom 2","Custom 3","Custom 4","Custom 5","Custom 6","Custom 7","Custom 8"])];
  const body=$("exp-body");body.innerHTML='';
  $("exp-title").textContent='Select what to export';
  const mk=(tag,props,par)=>{const el=document.createElement(tag);if(props)Object.assign(el,props);if(par)par.appendChild(el);return el;};
  const hdr=t=>{const p=mk('p',{className:'meta'},body);p.style.cssText='margin:8px 0 4px;text-transform:uppercase;letter-spacing:.1em';p.textContent=t;};

  hdr('Scenes');
  const numSc=S.mask?S.mask.length:16;
  for(let s=0;s<numSc;s++){
    const name=scNames[s]||('Scene '+s);
    const row=mk('label',null,body);row.style.cssText='display:flex;align-items:center;gap:8px;padding:3px 0;cursor:pointer';
    const cb=mk('input',{type:'checkbox',checked:true},row);cb.dataset.type='escene';cb.dataset.idx=s;
    const sp=mk('span',null,row);sp.style.font='12px ui-monospace,Menlo,monospace';
    sp.innerHTML='<b>'+name+'</b>'+(s>=8?' <span style="color:var(--dim);font-size:10px">custom</span>':'');
  }
  hdr('Other settings');
  [{k:'ch',t:'Channel colours, modes & timing, incl. custom strobe patterns'},
   {k:'map',t:'Strip map — primary, secondary & tertiary LED function assignments'},
   {k:'ll',t:'Per-LED brightness trims'},
   {k:'settings',t:'Global settings — brightness, cap, dim curve, boot scene…'}
  ].forEach(o=>{
    const row=mk('label',null,body);row.style.cssText='display:flex;align-items:center;gap:8px;padding:3px 0;cursor:pointer';
    const cb=mk('input',{type:'checkbox',checked:true},row);cb.dataset.type='esetting';cb.dataset.key=o.k;
    const sp=mk('span',null,row);sp.style.font='12px ui-monospace,Menlo,monospace';sp.textContent=o.t;
  });
  $("exp").style.display='flex';

  // Metadata inputs — below the checklist, always visible regardless of scroll
  const meta=$("exp-meta"); meta.innerHTML='';
  const ml=document.createElement('p');ml.className='meta';
  ml.style.cssText='margin:0 0 5px;text-transform:uppercase;letter-spacing:.1em';
  ml.textContent='Export notes (optional)';meta.appendChild(ml);
  const mhint=document.createElement('p');
  mhint.style.cssText='font:10px/1.4 ui-sans-serif,-apple-system,sans-serif;color:var(--dim);margin:0 0 6px';
  mhint.textContent='Shown as an info box at the top of the import dialog when someone loads this file.';
  meta.appendChild(mhint);
  const titleIn=document.createElement('input');
  titleIn.type='text';titleIn.id='exp-meta-title';
  titleIn.placeholder='Short title (e.g. F/A-18E Super Hornet — F18 lighting rig)';
  titleIn.style.cssText='width:100%;box-sizing:border-box;margin-bottom:5px';
  meta.appendChild(titleIn);
  const noteIn=document.createElement('textarea');
  noteIn.id='exp-meta-note';noteIn.rows=3;
  noteIn.placeholder='Notes — LED wiring, scene descriptions, etc.';
  noteIn.style.cssText='width:100%;box-sizing:border-box;resize:vertical';
  meta.appendChild(noteIn);
}

function doExport(){
  const selSc=[...$("exp-body").querySelectorAll('[data-type=escene]:checked')].map(cb=>+cb.dataset.idx);
  const selSt=[...$("exp-body").querySelectorAll('[data-type=esetting]:checked')].map(cb=>cb.dataset.key);
  const metaTitle=($("exp-meta-title")&&$("exp-meta-title").value.trim())||'';
  const metaNote =($("exp-meta-note") &&$("exp-meta-note").value.trim()) ||'';
  if(!selSc.length&&!selSt.length){toast("Nothing selected");return;}
  $("exp").style.display='none';
  const scNames=[...SC_BUILTIN,...(S.cnames||["Custom 1","Custom 2","Custom 3","Custom 4","Custom 5","Custom 6","Custom 7","Custom 8"])];
  const obj={type:"aerolights-config",v:S.v};
  if(metaTitle) obj._aircraft=metaTitle;
  if(metaNote)  obj._note=metaNote;
  if(selSt.includes('settings'))['n','m','cap','mb','dc','fl','boot','apcd'].forEach(k=>{if(S[k]!=null)obj[k]=S[k];});
  if(selSt.includes('ch')&&S.ch)  obj.ch=S.ch;
  if(selSt.includes('map')&&S.map)  obj.map =S.map .slice(0,S.n);
  if(selSt.includes('map')&&S.map2) obj.map2=S.map2.slice(0,S.n);
  if(selSt.includes('map')&&S.map3) obj.map3=S.map3.slice(0,S.n);
  if(selSt.includes('ll')&&S.ll)   obj.ll=S.ll.slice(0,S.n);
  if(selSc.length&&S.mask){
    obj.mask=selSc.length===S.mask.length?S.mask:S.mask.map((m,s)=>selSc.includes(s)?m:null);
    if(S.cnames)obj.cnames=S.cnames.map((n,i)=>selSc.includes(8+i)?n:null);
  }
  if(selSt.includes('ch')&&S.chnames) obj.chnames=S.chnames;
  if(selSt.includes('ch')&&S.strobe)  obj.strobe=S.strobe;
  const partial=selSc.length<(S.mask?S.mask.length:16)||selSt.length<4;
  const fname='aerolights-'+(S.host||'aerolights')+(partial?'-partial':'')+'.json';
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([JSON.stringify(obj,null,2)],{type:'application/json'}));
  a.download=fname;a.click();URL.revokeObjectURL(a.href);
  toast("Exported ✓");
}

$("exportBtn").onclick=showExportUI;
$("exp-all").onclick=()=>$("exp-body").querySelectorAll('input').forEach(cb=>cb.checked=true);
$("exp-none").onclick=()=>$("exp-body").querySelectorAll('input').forEach(cb=>cb.checked=false);
$("exp-cancel").onclick=()=>$("exp").style.display='none';
$("exp-ok").onclick=doExport;

// Hostname live validation
// Rules: 1-16 chars, a-z A-Z 0-9 and hyphens; no hyphen at start or end
const HOST_RE=/^[a-zA-Z0-9]([a-zA-Z0-9-]{0,14}[a-zA-Z0-9])?$/;
$("host").oninput=function(){
  const v=this.value,err=$("host-err");
  if(!v){err.style.display="none";this.style.borderColor="";return;}
  if(HOST_RE.test(v)){err.style.display="none";this.style.borderColor="";}
  else{
    let msg="Use letters, digits and hyphens only";
    if(v.startsWith("-")||v.endsWith("-"))msg="Cannot start or end with a hyphen";
    err.textContent=msg;err.style.display="block";
    this.style.borderColor="var(--warn)";
  }
};

// WiFi scan — polls /api/wifiscan every 500ms until results arrive.
// The server returns 202 while scanning, 200+JSON when done.
async function scanWifi(){
  const btn=$("scanBtn"),row=$("scan-row"),sel=$("scan-sel");
  btn.textContent="…";row.style.display="none";
  try{
    const r=await fetch("/api/wifiscan");
    if(r.status===202){setTimeout(scanWifi,500);return;}
    const nets=await r.json();
    sel.innerHTML='<option value="">— select network —</option>'+
     nets.map(n=>`<option value="${n.s}">${n.s} (${n.r} dBm)${n.e?" 🔒":""}</option>`).join('');
    row.style.display="";
    sel.onchange=()=>{if(sel.value)$("ssid").value=sel.value;};
    btn.textContent="⟳ Scan";
  }catch(e){btn.textContent="⟳ Scan";}
}
$("scanBtn").onclick=scanWifi;

// ---- Copy scene ----
// ---- Shared copy-to panel (scenes and channels) ----
// Shows a checkbox list of targets so the user can copy one source into
// multiple destinations at once.  Uses the same visual pattern as the
// import and export panels for consistency.

let _copyAction = null; // set by showCopyPanel, consumed by confirmCopy

function showCopyPanel(title, items, onConfirm){
  _copyAction = onConfirm;
  $("copy-title").textContent = title;
  const body = $("copy-body"); body.innerHTML = '';
  const mk = (tag,props,par) => { const el=document.createElement(tag); if(props)Object.assign(el,props); if(par)par.appendChild(el); return el; };
  items.forEach((item,idx) => {
    const stripe = idx%2 ? 'background:rgba(255,255,255,0.04);' : '';
    const wrap = mk('label',null,body);
    wrap.style.cssText = 'display:flex;align-items:center;gap:8px;padding:4px 8px;border-radius:5px;cursor:'+(item.src?'default':'pointer')+';'+stripe;
    const cb = mk('input',{type:'checkbox',checked:false,disabled:!!item.src},wrap);
    cb.dataset.val = item.value;
    const sp = mk('span',null,wrap);
    sp.style.cssText = 'font:12px ui-monospace,Menlo,monospace;'+(item.src?'color:var(--dim)':'');
    sp.textContent = item.label + (item.src ? ' ← source' : '');
  });
  $("copy-panel").style.display = 'flex'; // modal overlay — no page scroll needed
}

async function confirmCopy(){
  if(!_copyAction) return;
  const selected = [...$("copy-body").querySelectorAll('input:not(:disabled):checked')].map(cb=>cb.dataset.val);
  if(!selected.length){ toast("Nothing selected"); return; }
  $("copy-panel").style.display = 'none';
  const fn = _copyAction; _copyAction = null;
  toast("Copying…");
  await fn(selected);
}

// Copy one scene mask to multiple target scene slots
function copyScene(srcIdx, srcName, srcMask, scNames){
  const items = scNames.map((n,i) => ({label:i+': '+n, value:i, src:i===srcIdx}));
  showCopyPanel('Copy "'+srcName+'" scene to:', items, async (targets) => {
    for(const t of targets) await api('/api/mask?s='+t+'&m='+srcMask);
    await load();
    toast('Copied to '+targets.length+' scene'+(targets.length>1?'s':''));
  });
}

// Copy one channel's colour/mode/timing to multiple target function slots
function copyChannel(srcF, srcName, c){
  // Show all named functions (skip FN[0] = "–"/none)
  const items = FN.slice(1).map((n,i) => ({label:(i+1)+': '+n, value:i+1, src:(i+1)===srcF}));
  showCopyPanel('Copy "'+srcName+'" settings to:', items, async (targets) => {
    for(const t of targets)
      await api(`/api/ch?f=${t}&r=${c.r}&g=${c.g}&b=${c.b}&l=${c.l}&md=${c.md}&p=${c.p}&on=${c.on}&ph=${c.ph}`);
    await load();
    toast('Copied to '+targets.length+' channel'+(targets.length>1?'s':''));
  });
}

$("copy-all").onclick  = () => $("copy-body").querySelectorAll('input:not(:disabled)').forEach(cb=>cb.checked=true);
$("copy-none").onclick = () => $("copy-body").querySelectorAll('input:not(:disabled)').forEach(cb=>cb.checked=false);
$("copy-cancel").onclick = () => { $("copy-panel").style.display='none'; _copyAction=null; };
$("copy-ok").onclick = () => confirmCopy().catch(err=>toast("Copy error: "+err.message));
// Close on backdrop click (clicking the dimmed area outside the card)
$("copy-panel").onclick = e => { if(e.target===$("copy-panel")){ $("copy-panel").style.display='none'; _copyAction=null; } };
// Close on Escape
document.addEventListener('keydown',e=>{
  if(e.key!=='Escape')return;
  if($('copy-panel').style.display==='flex'){$('copy-panel').style.display='none';_copyAction=null;}
  if($('imp').style.display==='flex'){$('imp').style.display='none';_imp=null;}
  if($('exp').style.display==='flex') $('exp').style.display='none';
});
$('imp').onclick=e=>{if(e.target===$('imp')){$('imp').style.display='none';_imp=null;}};
$('exp').onclick=e=>{if(e.target===$('exp')) $('exp').style.display='none';};

// ---- Custom Strobe Patterns editor ----
// Illustrative group presets matching the named patterns from the source
// reference charts. Those charts print NO time axis at all (unlike the
// ID Strobe chart, which at least labels the long gaps in seconds), so these
// gap values are reasonable placeholders only — edit them after loading to
// match your own reference timing if you have exact numbers.
const QUICKFILL={
 "1 Flash":[[1,800]], "2 Flash":[[2,1200]], "3 Flash":[[3,1600]],
 "4 Flash":[[4,2000]], "6 Flash":[[6,2400]],
 "1-2 Flash":[[1,600],[2,1800]], "1-3 Flash":[[1,600],[3,2000]],
 "2-1 Flash":[[2,600],[1,1800]], "3-1 Flash":[[3,600],[1,2000]],
 "2-2 Flash":[[2,600],[2,1800]], "2-4 Flash":[[2,600],[4,2200]],
 "3-2 Flash":[[3,600],[2,1800]], "4-2 Flash":[[4,600],[2,1800]],
};

function drawStrobeSection(){
 const box=$("strobe-slots"); box.innerHTML="";
 const slots=S.strobe||[{n:"Strobe 1",g:[]},{n:"Strobe 2",g:[]},{n:"Strobe 3",g:[]},{n:"Strobe 4",g:[]}];
 slots.forEach((sl,idx)=>{
  const card=document.createElement('div'); card.className='ch';
  const head=document.createElement('div'); head.className='chhead';
  const b=document.createElement('b'); b.textContent=sl.n||("Strobe "+(idx+1)); b.style.flex='1';
  const ed=document.createElement('button'); ed.className='icn'; ed.textContent='✎'; ed.title='Rename (max 8 chars)';
  ed.onclick=()=>{const nm=prompt("Pattern name (max 8 chars):",sl.n);
   if(nm!=null&&nm.trim().length>0) api("/api/strobename?slot="+idx+"&n="+encodeURIComponent(nm.trim().substring(0,8))).then(load);};
  const ex=document.createElement('button'); ex.className='icn'; ex.textContent='⤓'; ex.title="Export '"+(sl.n||("Strobe "+(idx+1)))+"' pattern";
  ex.onclick=()=>exportStrobeSlot(idx,sl.n,sl.g);
  const clr=document.createElement('button'); clr.className='icn'; clr.textContent='✕'; clr.title='Clear this pattern (blank slot)';
  clr.onclick=()=>{if(confirm("Clear '"+(sl.n||"this pattern")+"'? All groups will be removed."))
   api("/api/strobe?slot="+idx+"&g=").then(load);};
  head.appendChild(b);head.appendChild(ed);head.appendChild(ex);head.appendChild(clr);
  card.appendChild(head);

  const rows=document.createElement('div'); rows.style.marginTop='6px';
  const groups=sl.g||[];

  const submit=()=>{
   const vals=[...rows.querySelectorAll('.sg-row')].map(r=>
    r.querySelector('[data-sg="c"]').value+","+r.querySelector('[data-sg="g"]').value
   ).join(",");
   api("/api/strobe?slot="+idx+"&g="+vals).then(load);
  };
  const mkRow=(cnt,gap)=>{
   const row=document.createElement('div'); row.className='sg-row row'; row.style.margin='4px 0';
   row.innerHTML=`<input type="number" min="1" max="20" value="${cnt}" data-sg="c" style="width:56px" title="Flash count (1-20)">
    <span class="meta" style="text-transform:none">flashes,</span>
    <input type="number" min="0" max="20000" step="10" value="${gap}" data-sg="g" style="width:80px" title="Gap after this group, ms (0-20,000)">
    <span class="meta" style="text-transform:none">ms gap</span>`;
   const rm=document.createElement('button'); rm.className='icn'; rm.textContent='✕'; rm.style.marginLeft='6px';
   rm.title='Remove this group';
   rm.onclick=()=>{row.remove();submit();};
   row.appendChild(rm);
   row.querySelectorAll('input').forEach(inp=>inp.onchange=submit);
   return row;
  };
  groups.forEach(([c,g])=>rows.appendChild(mkRow(c,g)));
  card.appendChild(rows);

  const tools=document.createElement('div'); tools.style.cssText='display:flex;gap:6px;margin-top:8px;flex-wrap:wrap;align-items:center';
  const atCap=groups.length>=4;
  const addBtn=document.createElement('button'); addBtn.className='sm';
  addBtn.textContent=atCap?'4/4 groups (max)':`+ Add group (${groups.length}/4)`;
  addBtn.disabled=atCap;
  addBtn.title=atCap?'Maximum 4 groups per pattern — remove one to add another':'Add another flash group';
  addBtn.onclick=()=>{ rows.appendChild(mkRow(1,1000)); submit(); };
  tools.appendChild(addBtn);

  const sel=document.createElement('select'); sel.className='sm';
  Object.keys(QUICKFILL).forEach(n=>{const o=document.createElement('option');o.value=n;o.textContent=n;sel.appendChild(o);});
  const loadBtn=document.createElement('button'); loadBtn.className='sm'; loadBtn.textContent='Load example';
  loadBtn.title='Loads illustrative flash timing for this named pattern — edit the values afterward to match your own reference if you have exact numbers.';
  loadBtn.onclick=()=>{
   const pat=QUICKFILL[sel.value];
   api("/api/strobe?slot="+idx+"&g="+pat.map(p=>p.join(",")).join(",")).then(load);
  };
  tools.appendChild(sel); tools.appendChild(loadBtn);
  card.appendChild(tools);

  const onMs=40; // nominal — actual pulse width is set per-channel via Flash ms
  let totalFlashes=0,totalMs=0;
  groups.forEach(([c,g])=>{totalFlashes+=c; totalMs+=onMs*(2*c-1)+g;});
  const summary=document.createElement('p'); summary.className='meta'; summary.style.marginTop='6px';
  summary.textContent=groups.length
   ?`≈ ${totalFlashes} flashes/cycle, ~${(totalMs/1000).toFixed(2)}s cycle at a 40ms flash width (each channel's own Flash ms setting determines the real pulse width)`
   :'No groups yet — add one above, then set a channel to Mode: Custom Strobe with this slot selected.';
  card.appendChild(summary);

  box.appendChild(card);
 });
}

load();
setInterval(()=>{if(!S)return;fetch("/api/state").then(r=>r.json()).then(j=>{
 S.rssi=j.rssi;S.ma=j.ma;S.cdr=j.cdr;S.ap=j.ap;
 const ip=j.ap?"AP: 192.168.4.1":j.ip;
 $("meta").textContent=ip+"  "+j.rssi+"dBm  "+j.ma+"mA  v"+j.v;
 const cdr=$("cdr-badge");
 if(j.cdr>0){cdr.style.display="inline";cdr.textContent="AP grace "+j.cdr+"s";}
 else cdr.style.display="none";});},5000);
</script></body></html>)HTML";

