#pragma once
// Web UI for Steh auf (single page, German).

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#14161a">
<title>Steh auf</title>
<style>
:root{--bg:#14161a;--card:#1e2127;--line:#2c3038;--txt:#e9ebef;--mut:#8c93a0;--acc:#f0a23b;--ok:#4cc27a;--err:#e5534b;--blue:#5b9cf0}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;font:16px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--txt)}
main{max-width:520px;margin:0 auto;padding:18px 16px 40px}
h1{font-size:20px;margin:4px 0 14px;display:flex;align-items:center;gap:10px}
h1 .dot{width:10px;height:10px;border-radius:50%;background:var(--err)}
h1 .dot.on{background:var(--ok)}
h1 small{font-weight:400;color:var(--mut);font-size:13px;margin-left:auto}
h2{font-size:13px;text-transform:uppercase;letter-spacing:.08em;color:var(--mut);margin:0 0 10px;font-weight:600}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:16px;margin-bottom:14px}
.height{text-align:center;padding:8px 0 4px}
.height .v{font-size:64px;font-weight:700;font-variant-numeric:tabular-nums;letter-spacing:-.02em}
.height .u{font-size:22px;color:var(--mut);margin-left:4px}
.msg{text-align:center;color:var(--mut);min-height:22px;font-size:14px}
.msg.warn{color:var(--err);font-weight:600}.msg.moving{color:var(--acc)}.msg.arrived{color:var(--ok)}.msg.error{color:var(--err)}
.jog{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px}
button{font:inherit;border:0;border-radius:12px;padding:14px 12px;background:#2b3039;color:var(--txt);cursor:pointer;user-select:none;-webkit-user-select:none;touch-action:manipulation}
button:active,button.held{background:#3a404b}
button.big{font-size:20px;padding:22px 12px;touch-action:none}
button.pri{background:var(--acc);color:#1b1206;font-weight:600}
button.stop{background:var(--err);color:#fff;font-weight:700;width:100%;margin-top:10px}
button.sm{padding:9px 12px;font-size:14px}
button:disabled{opacity:.4}
.row{display:flex;gap:8px;align-items:center}
input{font:inherit;background:#15181d;color:var(--txt);border:1px solid var(--line);border-radius:10px;padding:12px;width:100%;min-width:0}
.pos{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.pos .p{background:#171a1f;border:1px solid var(--line);border-radius:12px;padding:12px;display:flex;flex-direction:column;gap:8px}
.pos .p b{font-size:26px;font-variant-numeric:tabular-nums}
.pos .p span{color:var(--mut);font-size:13px}
.url{font:12px/1.4 ui-monospace,Menlo,monospace;background:#15181d;border:1px solid var(--line);border-radius:8px;padding:8px;word-break:break-all;margin:4px 0 8px;cursor:pointer}
.mut{color:var(--mut);font-size:13px}
details summary{cursor:pointer;color:var(--mut);font-size:14px;list-style:none}
details summary::before{content:"▸ "}details[open] summary::before{content:"▾ "}
.dev{display:flex;justify-content:space-between;align-items:center;padding:8px 0;border-top:1px solid var(--line)}
.dev:first-child{border-top:0}
.toast{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:#2b3039;padding:10px 16px;border-radius:10px;font-size:14px;opacity:0;transition:opacity .2s;pointer-events:none}
.toast.on{opacity:1}
.banner{background:#3a2a12;border:1px solid var(--acc);color:#ffd9a3;border-radius:12px;padding:12px;margin-bottom:14px;font-size:14px}
</style>
</head>
<body>
<main>
<h1><span class="dot" id="dot"></span>Steh auf<small id="desk">–</small></h1>

<div class="banner" id="nopair" hidden>Noch kein Tisch gekoppelt. Unten unter <b>Tisch koppeln</b> starten.</div>

<div class="card">
  <div class="height"><span class="v" id="h">–</span><span class="u">cm</span></div>
  <div class="msg" id="msg"></div>
  <div class="jog">
    <button class="big" id="up">▲ Hoch</button>
    <button class="big" id="down">▼ Runter</button>
  </div>
  <div class="mut" style="text-align:center;margin-top:6px">Gedrückt halten zum Fahren</div>
  <button class="stop" id="stop">STOPP</button>
</div>

<div class="card">
  <h2>Höhe einstellen</h2>
  <div class="row">
    <input id="cm" type="number" inputmode="decimal" step="0.5" placeholder="z. B. 112">
    <button class="pri" id="go" style="white-space:nowrap">Fahren</button>
  </div>
</div>

<div class="card">
  <h2>Gespeicherte Positionen</h2>
  <div class="pos">
    <div class="p"><span>Position 1</span><b id="p1">–</b>
      <button class="pri sm" data-go="1">Anfahren</button>
      <button class="sm" data-save="1">Aktuelle Höhe speichern</button>
      <button class="sm" data-edit="1">cm eingeben</button></div>
    <div class="p"><span>Position 2</span><b id="p2">–</b>
      <button class="pri sm" data-go="2">Anfahren</button>
      <button class="sm" data-save="2">Aktuelle Höhe speichern</button>
      <button class="sm" data-edit="2">cm eingeben</button></div>
  </div>
</div>

<div class="card">
  <h2>Webhooks (Stream Deck)</h2>
  <div class="mut">Aufruf per GET oder POST. Vor der Fahrt blinkt die LED rot. Ein zweiter Aufruf während der Fahrt stoppt den Tisch. Antippen kopiert die URL.</div>
  <div style="margin-top:8px">Position 1<div class="url" id="u1"></div>
  Position 2<div class="url" id="u2"></div>
  Stopp<div class="url" id="us"></div></div>
  <div class="row"><button class="sm" id="newsec">Neuen Schlüssel erzeugen</button></div>
</div>

<div class="card">
  <h2>Tisch koppeln</h2>
  <div class="mut" id="pairinfo">Gekoppelt: <span id="pdesk">–</span></div>
  <div class="row" style="margin-top:10px;flex-wrap:wrap">
    <button class="sm" id="scan">Tische suchen</button>
    <button class="sm" id="forget">Tisch vergessen</button>
  </div>
  <div id="scanres" style="margin-top:10px"></div>
  <div class="mut" id="pairstate" style="margin-top:6px"></div>
</div>

<div class="card">
  <details>
    <summary>Einstellungen</summary>
    <div style="margin-top:12px">
      <div class="mut">Warnzeit vor Webhook-Fahrt (Sekunden)</div>
      <div class="row" style="margin:6px 0 14px"><input id="warn" type="number" min="0" max="15" step="0.5"><button class="sm" id="savewarn">Speichern</button></div>
      <div class="mut">Kalibrieren: Höhe, die das Bedienteil gerade anzeigt (cm)</div>
      <div class="row" style="margin:6px 0 6px"><input id="cal" type="number" step="0.1"><button class="sm" id="savecal">Übernehmen</button></div>
      <div class="mut" id="calinfo"></div>
      <div class="row" style="margin-top:14px"><button class="sm" id="reboot">Neustart</button></div>
      <div class="mut" id="sys" style="margin-top:10px"></div>
    </div>
  </details>
</div>
</main>
<div class="toast" id="toast"></div>

<script>
const $=id=>document.getElementById(id);
let S={}, jogTimer=null, scanning=false;
function toast(t){const e=$('toast');e.textContent=t;e.classList.add('on');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('on'),2200)}
async function api(path,quiet){try{const r=await fetch(path,{method:'POST'});const j=await r.json();if(!quiet&&j.msg&&j.msg!='ok')toast(j.msg);if(!j.ok&&!quiet)toast(j.msg||'Fehler');return j}catch(e){if(!quiet)toast('Keine Verbindung zum ESP');return{}}}
const cm=mm=>mm>0?(mm/10).toFixed(1).replace('.',','):'–';

async function poll(){
  try{
    const r=await fetch('/api/status');S=await r.json();
    $('dot').classList.toggle('on',S.connected);
    $('desk').textContent=S.connected?(S.desk||'Tisch')+' verbunden':(S.paired?'verbinde …':'nicht gekoppelt');
    $('nopair').hidden=S.paired;
    $('h').textContent=S.connected?cm(S.height):'–';
    const m=$('msg');m.className='msg '+S.state;
    m.textContent=S.state=='idle'?'':S.msg;
    $('p1').textContent=cm(S.pos1);$('p2').textContent=cm(S.pos2);
    const base=location.origin+'/hook/'+S.secret+'/';
    $('u1').textContent=base+'pos1';$('u2').textContent=base+'pos2';$('us').textContent=base+'stop';
    $('pdesk').textContent=S.paired?(S.desk||'Tisch')+' ('+S.addr+')':'keiner';
    if(document.activeElement!==$('warn'))$('warn').value=S.warnMs/1000;
    $('calinfo').textContent='Rohwert '+S.raw+' · Versatz '+(S.offset/100).toFixed(1)+' cm '+(S.offsetManual?'(manuell)':S.dpgOffset>=0?'(vom Tisch)':'(Standard)');
    $('sys').textContent='Firmware '+S.version+' · IP '+S.ip+' · WLAN '+S.rssi+' dBm · läuft seit '+Math.floor(S.uptime/60)+' min';
    const ps=['','Suche läuft …','','Verbinde … jetzt die Bluetooth-Taste am Tisch gedrückt halten, bis die Kopplung bestätigt wird.','Gekoppelt ✓','Kopplung fehlgeschlagen. Bluetooth-Taste am Tisch drücken und erneut versuchen.'];
    $('pairstate').textContent=ps[S.pair]||'';
    if(S.pair==2&&scanning){scanning=false;loadScan()}
  }catch(e){$('dot').classList.remove('on');$('desk').textContent='ESP nicht erreichbar'}
}
setInterval(poll,500);poll();

function jogStart(dir,btn){
  if(jogTimer)return;
  btn.classList.add('held');
  const send=()=>fetch('/api/jog?dir='+dir,{method:'POST'}).catch(()=>{});
  send();jogTimer=setInterval(send,250);
}
function jogEnd(){
  if(!jogTimer)return;
  clearInterval(jogTimer);jogTimer=null;
  document.querySelectorAll('.held').forEach(b=>b.classList.remove('held'));
  fetch('/api/stop',{method:'POST'}).catch(()=>{});
}
for(const [id,dir] of [['up','up'],['down','down']]){
  const b=$(id);
  b.addEventListener('pointerdown',e=>{e.preventDefault();b.setPointerCapture(e.pointerId);jogStart(dir,b)});
  b.addEventListener('pointerup',jogEnd);b.addEventListener('pointercancel',jogEnd);b.addEventListener('lostpointercapture',jogEnd);
  b.addEventListener('contextmenu',e=>e.preventDefault());
}
window.addEventListener('blur',jogEnd);
document.addEventListener('visibilitychange',()=>{if(document.hidden)jogEnd()});

$('stop').onclick=()=>api('/api/stop');
$('go').onclick=()=>{const v=parseFloat($('cm').value.replace(',','.'));if(!v)return toast('Höhe eingeben');api('/api/goto?cm='+v)};
$('cm').addEventListener('keydown',e=>{if(e.key=='Enter')$('go').click()});
document.querySelectorAll('[data-go]').forEach(b=>b.onclick=()=>{const n=b.dataset.go;if(!S['pos'+n])return toast('Position '+n+' ist leer');api('/api/goto?pos='+n)});
document.querySelectorAll('[data-save]').forEach(b=>b.onclick=()=>{if(!S.connected)return toast('Tisch nicht verbunden');api('/api/save?pos='+b.dataset.save)});
document.querySelectorAll('[data-edit]').forEach(b=>b.onclick=()=>{const n=b.dataset.edit;const v=prompt('Position '+n+' in cm',S['pos'+n]?(S['pos'+n]/10):'');if(v)api('/api/save?pos='+n+'&cm='+parseFloat(v.replace(',','.')))});
document.querySelectorAll('.url').forEach(e=>e.onclick=()=>{navigator.clipboard?.writeText(e.textContent).then(()=>toast('Kopiert'),()=>toast('Kopieren nicht möglich'))});
$('newsec').onclick=()=>{if(confirm('Neuen Schlüssel erzeugen? Die alten Webhook-URLs funktionieren dann nicht mehr.'))api('/api/settings?newsecret=1')};
$('savewarn').onclick=()=>api('/api/settings?warn='+Math.round(parseFloat($('warn').value.replace(',','.'))*1000)).then(()=>toast('Gespeichert'));
$('savecal').onclick=()=>{const v=$('cal').value.replace(',','.');if(!v)return;api('/api/settings?cal='+v).then(j=>{if(j.ok)toast('Kalibriert')})};
$('reboot').onclick=()=>{if(confirm('ESP neu starten?'))api('/api/reboot')};
$('forget').onclick=()=>{if(confirm('Gekoppelten Tisch vergessen?'))api('/api/forget')};
$('scan').onclick=async()=>{$('scanres').innerHTML='';scanning=true;await api('/api/scan',true)};
async function loadScan(){
  const r=await fetch('/api/scanresult');const list=await r.json();
  list.sort((a,b)=>(b.likely-a.likely)||(b.rssi-a.rssi));
  const el=$('scanres');el.innerHTML='';
  if(!list.length){el.innerHTML='<div class="mut">Nichts gefunden.</div>';return}
  for(const d of list){
    const row=document.createElement('div');row.className='dev';
    const name=document.createElement('div');name.innerHTML='<b></b><div class="mut"></div>';
    name.querySelector('b').textContent=d.name+(d.likely?' ★':'');name.querySelector('.mut').textContent=d.addr+' · '+d.rssi+' dBm';
    const b=document.createElement('button');b.className='sm pri';b.textContent='Koppeln';
    b.onclick=()=>{toast('Jetzt die Bluetooth-Taste am Tisch drücken');api('/api/pair?addr='+d.addr+'&name='+encodeURIComponent(d.name),true);el.innerHTML=''};
    row.append(name,b);el.append(row);
  }
}
</script>
</body>
</html>)HTML";
