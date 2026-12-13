#pragma once
// Web UI for Steh auf (single page, German). Styled after Apple's Human Interface
// Guidelines: system font, inset grouped lists, system colors, light/dark mode.

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="Steh auf">
<meta name="apple-mobile-web-app-status-bar-style" content="default">
<meta name="color-scheme" content="light dark">
<meta name="theme-color" content="#f2f2f7" media="(prefers-color-scheme: light)">
<meta name="theme-color" content="#000000" media="(prefers-color-scheme: dark)">
<title>Steh auf</title>
<script>try{const t=localStorage.getItem('theme');if(t)document.documentElement.dataset.theme=t}catch(e){}</script>
<style>
:root{
  --bg:#f2f2f7;--group:#fff;--label:#000;--label2:rgba(60,60,67,.6);--label3:rgba(60,60,67,.3);
  --sep:rgba(60,60,67,.29);--fill:rgba(118,118,128,.12);--fill2:rgba(118,118,128,.2);
  --blue:#007aff;--green:#34c759;--orange:#ff9500;--red:#ff3b30;--pink:#ff2d55;
}
:root[data-theme=dark]{
  --bg:#000;--group:#1c1c1e;--label:#fff;--label2:rgba(235,235,245,.6);--label3:rgba(235,235,245,.3);
  --sep:rgba(84,84,88,.6);--fill:rgba(118,118,128,.24);--fill2:rgba(118,118,128,.32);
  --blue:#0a84ff;--green:#30d158;--orange:#ff9f0a;--red:#ff453a;--pink:#ff375f;
}
@media (prefers-color-scheme:dark){:root:not([data-theme=light]){
  --bg:#000;--group:#1c1c1e;--label:#fff;--label2:rgba(235,235,245,.6);--label3:rgba(235,235,245,.3);
  --sep:rgba(84,84,88,.6);--fill:rgba(118,118,128,.24);--fill2:rgba(118,118,128,.32);
  --blue:#0a84ff;--green:#30d158;--orange:#ff9f0a;--red:#ff453a;--pink:#ff375f;
}}
:root[data-theme=dark]{color-scheme:dark}:root[data-theme=light]{color-scheme:light}
[hidden]{display:none!important}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{-webkit-text-size-adjust:100%}
body{margin:0;background:var(--bg);color:var(--label);
  font:17px/1.29 -apple-system,BlinkMacSystemFont,"SF Pro Text","Helvetica Neue",system-ui,sans-serif;letter-spacing:-.41px;
  padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)}
main{max-width:600px;margin:0 auto;padding:0 16px 48px}

/* Large title */
header{padding:20px 4px 8px}
h1{font:700 34px/41px -apple-system,BlinkMacSystemFont,"SF Pro Display",system-ui,sans-serif;letter-spacing:.37px;margin:0}
.sub{display:flex;align-items:center;gap:6px;color:var(--label2);font-size:15px;letter-spacing:-.24px;margin-top:2px}
.sub i{width:8px;height:8px;border-radius:50%;background:var(--label3);display:inline-block}
.sub i.on{background:var(--green)}

/* Hero */
.hero{background:var(--group);border-radius:12px;padding:20px 16px 16px;margin:12px 0 0;text-align:center}
.num{font:600 72px/1 ui-rounded,"SF Pro Rounded",-apple-system,system-ui,sans-serif;font-variant-numeric:tabular-nums;letter-spacing:-1px}
.num small{font-size:24px;font-weight:500;color:var(--label2);margin-left:4px;letter-spacing:0}
.status{min-height:20px;margin-top:6px;font-size:15px;letter-spacing:-.24px;color:var(--label2)}
.status.warn{color:var(--red);font-weight:600}.status.moving,.status.jog{color:var(--orange)}
.status.arrived{color:var(--green)}.status.error{color:var(--red)}
.jog{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-top:16px}

/* Buttons */
button{font:inherit;letter-spacing:inherit;border:0;background:none;color:var(--blue);cursor:pointer;
  user-select:none;-webkit-user-select:none;touch-action:manipulation;padding:0}
button:disabled{opacity:.35}
.btn{min-height:50px;border-radius:12px;font-weight:600;padding:0 16px;transition:transform .1s,opacity .1s}
.btn:active,.btn.held{transform:scale(.97);opacity:.8}
.tinted{background:color-mix(in srgb,var(--blue) 15%,transparent);color:var(--blue)}
.filled{background:var(--blue);color:#fff}
.destructive{background:var(--red);color:#fff}
.jog .btn{min-height:76px;font-size:20px;touch-action:none;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px}
.jog .btn svg{width:26px;height:26px}
.jog .btn.held{background:var(--orange);color:#fff;transform:none;opacity:1}
.stop{width:100%;margin-top:12px}
.hint{color:var(--label2);font-size:13px;letter-spacing:-.08px;margin-top:8px}
.pill{min-height:30px;border-radius:15px;padding:0 14px;font-size:15px;font-weight:600;letter-spacing:-.24px;
  background:var(--fill);color:var(--blue)}
.pill.filled{background:var(--blue);color:#fff}

/* Inset grouped list */
.sec{margin-top:35px}
.sec>h2{font-size:13px;font-weight:400;text-transform:uppercase;letter-spacing:-.08px;color:var(--label2);margin:0 16px 7px}
.list{background:var(--group);border-radius:10px;overflow:hidden}
.row{display:flex;align-items:center;gap:12px;min-height:44px;padding:6px 16px;position:relative}
.row+.row::before{content:"";position:absolute;top:0;left:16px;right:0;height:.5px;background:var(--sep)}
.row .t{flex:1;min-width:0}
.row .v{color:var(--label2);font-variant-numeric:tabular-nums}
.row .d{color:var(--label2);font-size:13px;letter-spacing:-.08px;margin-top:1px}
.row.action{color:var(--blue);cursor:pointer}
.row.action:active{background:var(--fill)}
.row.danger{color:var(--red)}
.foot{color:var(--label2);font-size:13px;letter-spacing:-.08px;margin:7px 16px 0}
input{font:inherit;letter-spacing:inherit;color:var(--label);background:none;border:0;outline:none;text-align:right;width:110px;min-width:0;padding:8px 0}
input::placeholder{color:var(--label3)}
input.wide{text-align:left;flex:1;width:auto}
.unit{color:var(--label2)}
.pos b{font-weight:400}
.pos .val{font:600 22px/1.1 ui-rounded,"SF Pro Rounded",-apple-system,system-ui,sans-serif;font-variant-numeric:tabular-nums}
.btns{display:flex;gap:8px;flex-shrink:0}
.url{font:13px/1.35 ui-monospace,"SF Mono",Menlo,monospace;color:var(--label2);word-break:break-all;margin-top:2px;letter-spacing:0}
.chev{color:var(--label3);font-size:20px}
.spin{width:18px;height:18px;border:2px solid var(--fill2);border-top-color:var(--label2);border-radius:50%;animation:r .8s linear infinite;flex-shrink:0}
@keyframes r{to{transform:rotate(360deg)}}
.banner{background:var(--group);border-radius:12px;padding:12px 16px;margin-top:12px;font-size:15px;letter-spacing:-.24px;display:flex;gap:10px;align-items:center}
.banner .ic{color:var(--orange);font-size:20px}

/* iOS switch */
.sw{position:relative;width:51px;height:31px;flex-shrink:0}
.sw input{position:absolute;inset:0;opacity:0;width:100%;height:100%;margin:0;cursor:pointer;z-index:1}
.sw span{position:absolute;inset:0;border-radius:16px;background:var(--fill2);transition:background .2s}
.sw span::after{content:"";position:absolute;top:2px;left:2px;width:27px;height:27px;border-radius:50%;background:#fff;
  box-shadow:0 3px 8px rgba(0,0,0,.15),0 3px 1px rgba(0,0,0,.06);transition:transform .2s}
.sw input:checked+span{background:var(--green)}
.sw input:checked+span::after{transform:translateX(20px)}

/* HUD */
.hud{position:fixed;left:50%;bottom:calc(24px + env(safe-area-inset-bottom));transform:translate(-50%,8px);
  background:color-mix(in srgb,var(--group) 80%,transparent);-webkit-backdrop-filter:blur(20px) saturate(180%);backdrop-filter:blur(20px) saturate(180%);
  color:var(--label);padding:12px 18px;border-radius:14px;font-size:15px;font-weight:500;letter-spacing:-.24px;
  box-shadow:0 8px 30px rgba(0,0,0,.18);opacity:0;transition:opacity .2s,transform .2s;pointer-events:none;max-width:90vw;text-align:center}
.hud.on{opacity:1;transform:translate(-50%,0)}
@media (prefers-reduced-motion:reduce){*{transition:none!important;animation:none!important}}
</style>
</head>
<body>
<main>
<header>
  <h1>Steh auf</h1>
  <div class="sub"><i id="dot"></i><span id="desk">Verbinde …</span></div>
</header>

<div class="banner" id="nopair" hidden><span class="ic">⚠︎</span><span>Noch kein Tisch gekoppelt. Unten unter <b>Tisch</b> nach Tischen suchen.</span></div>

<div class="hero">
  <div class="num"><span id="h">–</span><small>cm</small></div>
  <div class="status" id="msg"></div>
  <div class="jog">
    <button class="btn tinted" id="up" aria-label="Hoch, gedrückt halten"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><path d="M6 15l6-6 6 6"/></svg>Hoch</button>
    <button class="btn tinted" id="down" aria-label="Runter, gedrückt halten"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"><path d="M6 9l6 6 6-6"/></svg>Runter</button>
  </div>
  <div class="hint">Zum Fahren gedrückt halten</div>
  <button class="btn destructive stop" id="stop">Stopp</button>
</div>

<section class="sec">
  <h2>Höhe einstellen</h2>
  <div class="list">
    <div class="row">
      <input class="wide" id="cm" type="number" inputmode="decimal" step="0.5" placeholder="Höhe in cm, z. B. 112">
      <button class="pill filled" id="go">Fahren</button>
    </div>
  </div>
</section>

<section class="sec">
  <h2>Positionen</h2>
  <div class="list">
    <div class="row pos"><div class="t"><b>Position 1</b><div class="val" id="p1">–</div></div>
      <div class="btns"><button class="pill" data-save="1">Sichern</button><button class="pill filled" data-go="1">Anfahren</button></div></div>
    <div class="row pos"><div class="t"><b>Position 2</b><div class="val" id="p2">–</div></div>
      <div class="btns"><button class="pill" data-save="2">Sichern</button><button class="pill filled" data-go="2">Anfahren</button></div></div>
  </div>
  <div class="foot">„Sichern“ übernimmt die aktuelle Höhe. Zum Eintippen eines Werts auf die Zahl tippen.</div>
</section>

<section class="sec">
  <h2>Webhooks</h2>
  <div class="list">
    <div class="row action" data-copy="u1"><div class="t"><span>Position 1</span><div class="url" id="u1"></div></div></div>
    <div class="row action" data-copy="u2"><div class="t"><span>Position 2</span><div class="url" id="u2"></div></div></div>
    <div class="row action" data-copy="us"><div class="t"><span>Stopp</span><div class="url" id="us"></div></div></div>
  </div>
  <div class="foot">Antippen kopiert die URL. Aufruf per GET oder POST. Vor der Fahrt blinkt die LED rot, ein zweiter Aufruf während der Fahrt stoppt den Tisch.</div>
  <div class="list" style="margin-top:16px">
    <div class="row action danger" id="newsec">Neuen Schlüssel erzeugen</div>
  </div>
</section>

<section class="sec">
  <h2>Tisch</h2>
  <div class="list">
    <div class="row"><div class="t">Gerät</div><div class="v" id="pdesk">–</div></div>
    <div class="row"><div class="t">Status</div><div class="v" id="pstat">–</div></div>
    <div class="row action" id="scan"><div class="t">Tische suchen</div><div class="spin" id="scanspin" hidden></div></div>
  </div>
  <div class="foot" id="pairstate"></div>
  <div class="list" id="scanres" style="margin-top:16px" hidden></div>
  <div class="list" style="margin-top:16px">
    <div class="row action danger" id="forget">Tisch vergessen</div>
  </div>
</section>

<section class="sec">
  <h2>Einstellungen</h2>
  <div class="list">
    <div class="row"><div class="t">Dunkelmodus</div><label class="sw"><input type="checkbox" id="dark" role="switch" aria-label="Dunkelmodus"><span></span></label></div>
    <div class="row"><div class="t">Warnton vor Webhook-Fahrt</div><label class="sw"><input type="checkbox" id="beep" role="switch" aria-label="Warnton"><span></span></label></div>
    <div class="row action" id="beeptest" role="button"><div class="t">Warnton testen</div></div>
    <div class="row"><div class="t">Warnzeit vor Webhook-Fahrt</div><input id="warn" type="number" inputmode="decimal" min="0" max="15" step="0.5"><span class="unit">s</span></div>
    <div class="row"><div class="t">Anzeige am Bedienteil</div><input id="cal" type="number" inputmode="decimal" step="0.1" placeholder="–"><span class="unit">cm</span></div>
  </div>
  <div class="foot" id="calinfo"></div>
</section>

<section class="sec">
  <h2>Info</h2>
  <div class="list">
    <div class="row"><div class="t">Firmware</div><div class="v" id="ver">–</div></div>
    <div class="row"><div class="t">IP-Adresse</div><div class="v" id="ip">–</div></div>
    <div class="row"><div class="t">WLAN-Signal</div><div class="v" id="wifi">–</div></div>
    <div class="row"><div class="t">Läuft seit</div><div class="v" id="up2">–</div></div>
  </div>
  <div class="list" style="margin-top:16px">
    <div class="row action danger" id="reboot">Neu starten</div>
  </div>
</section>
</main>
<div class="hud" id="hud" role="status" aria-live="polite"></div>

<script>
const $=id=>document.getElementById(id);
let S={},jogTimer=null,scanning=false;
function hud(t){const e=$('hud');e.textContent=t;e.classList.add('on');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('on'),2000)}
async function api(path,quiet){try{const r=await fetch(path,{method:'POST'});const j=await r.json();if(!quiet&&j.msg&&j.msg!='ok')hud(j.msg);else if(!j.ok&&!quiet)hud(j.msg||'Fehler');return j}catch(e){if(!quiet)hud('ESP nicht erreichbar');return{}}}
const cm=mm=>mm>0?(mm/10).toFixed(1).replace('.',','):'–';
const dur=s=>s<3600?Math.floor(s/60)+' min':s<86400?Math.floor(s/3600)+' h '+Math.floor(s%3600/60)+' min':Math.floor(s/86400)+' d '+Math.floor(s%86400/3600)+' h';

async function poll(){
  try{
    const r=await fetch('/api/status');S=await r.json();
    $('dot').classList.toggle('on',S.connected);
    $('desk').textContent=S.connected?(S.desk||'Tisch')+' verbunden':(S.paired?'Verbinde mit '+(S.desk||'Tisch')+' …':'Kein Tisch gekoppelt');
    $('nopair').hidden=S.paired;
    $('h').textContent=S.connected?cm(S.height):'–';
    const m=$('msg');m.className='status '+S.state;m.textContent=S.state=='idle'?(S.connected?'Bereit':''):S.msg;
    $('p1').innerHTML=S.pos1?cm(S.pos1)+' <span class="unit" style="font-size:15px">cm</span>':'leer';
    $('p2').innerHTML=S.pos2?cm(S.pos2)+' <span class="unit" style="font-size:15px">cm</span>':'leer';
    const base=location.origin+'/hook/'+S.secret+'/';
    $('u1').textContent=base+'pos1';$('u2').textContent=base+'pos2';$('us').textContent=base+'stop';
    $('pdesk').textContent=S.paired?(S.desk||'Tisch'):'keins';
    $('pstat').textContent=S.connected?'Verbunden':S.paired?'Getrennt':'–';
    $('pstat').style.color=S.connected?'var(--green)':'';
    $('beep').checked=!!S.beep;
    if(document.activeElement!==$('warn'))$('warn').value=S.warnMs/1000;
    $('calinfo').textContent='Tiefste Stellung '+cm(S.offset/10)+' cm '+(S.offsetManual?'(manuell kalibriert)':S.dpgOffset>=0?'(vom Tisch gemeldet)':'(Schätzwert)')+'. Nur nötig, wenn die Höhe hier nicht mit dem Bedienteil übereinstimmt.';
    $('ver').textContent=S.version;$('ip').textContent=S.ip;$('wifi').textContent=S.rssi+' dBm';$('up2').textContent=dur(S.uptime);
    const ps=['','Suche läuft …','','Verbinde … Jetzt die Bluetooth-Taste am Tisch gedrückt halten, bis die Kopplung bestätigt wird.','Gekoppelt.','Kopplung fehlgeschlagen. Bluetooth-Taste am Tisch drücken und erneut versuchen.'];
    $('pairstate').textContent=ps[S.pair]||'';
    $('scanspin').hidden=!(S.pair==1||S.pair==3);
    if(S.pair==2&&scanning){scanning=false;loadScan()}
  }catch(e){$('dot').classList.remove('on');$('desk').textContent='ESP nicht erreichbar'}
}
setInterval(poll,500);poll();

function jogStart(dir,btn){
  if(jogTimer)return;
  btn.classList.add('held');
  if(navigator.vibrate)navigator.vibrate(10);
  const send=()=>fetch('/api/jog?dir='+dir,{method:'POST'}).catch(()=>{});
  send();jogTimer=setInterval(send,250);
}
function jogEnd(){
  if(!jogTimer)return;
  clearInterval(jogTimer);jogTimer=null;
  document.querySelectorAll('.held').forEach(b=>b.classList.remove('held'));
  fetch('/api/stop',{method:'POST'}).catch(()=>{});
}
for(const dir of ['up','down']){
  const b=$(dir);
  b.addEventListener('pointerdown',e=>{e.preventDefault();b.setPointerCapture(e.pointerId);jogStart(dir,b)});
  ['pointerup','pointercancel','lostpointercapture'].forEach(ev=>b.addEventListener(ev,jogEnd));
  b.addEventListener('contextmenu',e=>e.preventDefault());
}
window.addEventListener('blur',jogEnd);
document.addEventListener('visibilitychange',()=>{if(document.hidden)jogEnd()});

const mq=matchMedia('(prefers-color-scheme: dark)');
function isDark(){const t=document.documentElement.dataset.theme;return t?t=='dark':mq.matches}
function syncTheme(){const d=isDark();$('dark').checked=d;
  document.querySelectorAll('meta[name=theme-color]').forEach(m=>{m.content=d?'#000000':'#f2f2f7';m.removeAttribute('media')})}
$('dark').addEventListener('change',()=>{const t=$('dark').checked?'dark':'light';document.documentElement.dataset.theme=t;
  try{localStorage.setItem('theme',t)}catch(e){}syncTheme()});
mq.addEventListener('change',syncTheme);syncTheme();

$('stop').onclick=()=>api('/api/stop');
$('go').onclick=()=>{const v=parseFloat($('cm').value.replace(',','.'));if(!v)return hud('Höhe eingeben');$('cm').blur();api('/api/goto?cm='+v)};
$('cm').addEventListener('keydown',e=>{if(e.key=='Enter')$('go').click()});
document.querySelectorAll('[data-go]').forEach(b=>b.onclick=()=>{const n=b.dataset.go;if(!S['pos'+n])return hud('Position '+n+' ist leer');api('/api/goto?pos='+n)});
document.querySelectorAll('[data-save]').forEach(b=>b.onclick=()=>{if(!S.connected)return hud('Tisch nicht verbunden');api('/api/save?pos='+b.dataset.save)});
['p1','p2'].forEach((id,i)=>{$(id).style.cursor='pointer';$(id).onclick=()=>{const n=i+1;const v=prompt('Position '+n+' in cm',S['pos'+n]?String(S['pos'+n]/10).replace('.',','):'');if(v)api('/api/save?pos='+n+'&cm='+parseFloat(v.replace(',','.')))}});
document.querySelectorAll('[data-copy]').forEach(r=>r.onclick=()=>{const t=$(r.dataset.copy).textContent;
  (navigator.clipboard?navigator.clipboard.writeText(t):Promise.reject()).then(()=>hud('URL kopiert'),()=>{prompt('URL kopieren:',t)})});
$('newsec').onclick=()=>{if(confirm('Neuen Schlüssel erzeugen?\nDie bisherigen Webhook-URLs funktionieren danach nicht mehr.'))api('/api/settings?newsecret=1').then(()=>hud('Neuer Schlüssel erzeugt'))};
$('beep').addEventListener('change',()=>api('/api/settings?beep='+($('beep').checked?1:0),true).then(()=>hud('Gespeichert')));
$('beeptest').addEventListener('click',()=>api('/api/beep',true).then(j=>hud(j.ok?'Piep':'ESP nicht erreichbar')));
$('warn').addEventListener('change',()=>api('/api/settings?warn='+Math.round(parseFloat($('warn').value.replace(',','.'))*1000),true).then(()=>{$('warn').blur();hud('Gespeichert')}));
$('cal').addEventListener('change',()=>{const v=$('cal').value.replace(',','.');if(!v)return;if(!confirm('Kalibrieren auf '+v.replace('.',',')+' cm?'))return;api('/api/settings?cal='+v,true).then(j=>{$('cal').value='';$('cal').blur();hud(j.ok?'Kalibriert':(j.msg||'Fehler'))})});
$('reboot').onclick=()=>{if(confirm('ESP neu starten?'))api('/api/reboot').then(()=>hud('Startet neu …'))};
$('forget').onclick=()=>{if(confirm('Gekoppelten Tisch vergessen?\nDanach muss er neu gekoppelt werden.'))api('/api/forget')};
$('scan').onclick=async()=>{$('scanres').hidden=true;$('scanres').innerHTML='';scanning=true;await api('/api/scan',true)};
async function loadScan(){
  const r=await fetch('/api/scanresult');const list=await r.json();
  list.sort((a,b)=>(b.likely-a.likely)||(b.rssi-a.rssi));
  const el=$('scanres');el.innerHTML='';el.hidden=false;
  if(!list.length){el.innerHTML='<div class="row"><div class="t" style="color:var(--label2)">Keine Geräte gefunden</div></div>';return}
  for(const d of list){
    const row=document.createElement('div');row.className='row action';
    const t=document.createElement('div');t.className='t';
    const n=document.createElement('div');n.style.color='var(--label)';n.textContent=d.name+(d.likely?'  ·  Tisch':'');
    const s=document.createElement('div');s.className='d';s.textContent=d.addr+'  ·  '+d.rssi+' dBm';
    t.append(n,s);const c=document.createElement('span');c.className='chev';c.textContent='›';
    row.append(t,c);
    row.onclick=()=>{hud('Jetzt die Bluetooth-Taste am Tisch drücken');api('/api/pair?addr='+d.addr+'&name='+encodeURIComponent(d.name),true);el.hidden=true};
    el.append(row);
  }
}
</script>
</body>
</html>)HTML";
