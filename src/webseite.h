// Einstellungsseite der Wetterstation (eine Seite, Daten per JSON von /api/...)
#pragma once

#include <Arduino.h>

static const char WEBSEITE[] PROGMEM = R"HTML(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Wetterstation</title>
<style>
:root{--rot:#c4161c;--rand:#d9d9d9;--grau:#666;--hg:#f4f4f2;--karte:#fff;--text:#1a1a1a}
@media(prefers-color-scheme:dark){:root{--rand:#3a3a3a;--grau:#a0a0a0;--hg:#161616;--karte:#222;--text:#eee}}
*{box-sizing:border-box}
body{margin:0;font:16px/1.4 system-ui,-apple-system,"Segoe UI",sans-serif;background:var(--hg);color:var(--text)}
header{background:var(--rot);color:#fff;padding:14px 16px}
header h1{margin:0;font-size:20px}
header p{margin:2px 0 0;font-size:14px;opacity:.9}
main{max-width:640px;margin:0 auto;padding:12px 16px 40px}
section{background:var(--karte);border:1px solid var(--rand);border-radius:8px;padding:12px 14px;margin:12px 0}
h2{font-size:16px;margin:0 0 10px}
label{display:block;font-size:14px;color:var(--grau);margin:10px 0 3px}
input,select,button{font:inherit;color:inherit}
input[type=text],input[type=password],input[type=number],select{width:100%;padding:8px;border:1px solid var(--rand);border-radius:6px;background:var(--karte)}
.reihe{display:flex;gap:8px}.reihe>*{flex:1}.reihe>button{flex:0 0 auto}
button{padding:8px 14px;border:1px solid var(--rand);border-radius:6px;background:var(--karte);cursor:pointer}
button.haupt{background:var(--rot);border-color:var(--rot);color:#fff;width:100%;padding:12px;font-weight:600}
button:disabled{opacity:.5}
.knoepfe{display:flex;flex-wrap:wrap;gap:8px}
.hinweis{font-size:13px;color:var(--grau);margin:4px 0 0}
.check{display:flex;align-items:center;gap:8px;margin-top:10px;color:inherit;font-size:15px}
dl{display:grid;grid-template-columns:auto 1fr;gap:4px 12px;margin:0;font-size:14px}
dt{color:var(--grau)}dd{margin:0;overflow-wrap:anywhere}
ul{list-style:none;margin:8px 0 0;padding:0}
li button{width:100%;text-align:left;margin-top:4px;color:var(--rot);border-color:var(--rot);font-weight:600;display:flex;justify-content:space-between;gap:8px}
li button::after{content:"übernehmen ›";font-weight:400;white-space:nowrap}
html[lang=en] li button::after{content:"use ›"}
#treffer .titel{font-size:13px;color:var(--grau)}
#meldung{position:sticky;bottom:12px;padding:10px 14px;border-radius:6px;background:#1a1a1a;color:#fff;display:none}
progress{width:100%;margin-top:8px}
.fehler{color:var(--rot)}
.akkuhinweis{margin:12px 0;padding:10px 14px;border:1px solid var(--rot);border-radius:8px;background:var(--karte);font-size:14px}
</style></head><body>
<header><h1>Wetterstation</h1><p id="kopf">verbinde …</p></header>
<main>
<div id="akkuhinweis" class="akkuhinweis" hidden></div>

<section><h2>Status</h2><dl id="status"></dl></section>

<section><h2>WLAN</h2>
<label for="netze">Netz</label>
<div class="reihe"><select id="netze"><option value="">– bitte suchen –</option></select>
<button type="button" id="scan">Suchen</button></div>
<label for="ssid">Name (SSID)</label><input type="text" id="ssid" autocomplete="off">
<label for="pass">Passwort</label><input type="password" id="pass" autocomplete="new-password">
</section>

<section><h2>Ort</h2>
<label for="suche">Ort suchen</label>
<div class="reihe"><input type="text" id="suche" placeholder="z. B. Hamburg">
<button type="button" id="suchen">Suchen</button></div>
<p class="hinweis">Ein Treffer wird sofort gespeichert. Die Suche braucht Internet, also zuerst das WLAN speichern. Name oder Koordinaten von Hand geändert: unten Speichern.</p>
<ul id="treffer"></ul>
<label for="ort">Anzeigename</label><input type="text" id="ort" maxlength="40">
<div class="reihe"><div><label for="lat">Breite</label><input type="text" id="lat" inputmode="decimal" placeholder="z. B. 53,5507"></div>
<div><label for="lon">Länge</label><input type="text" id="lon" inputmode="decimal" placeholder="z. B. 9,9930"></div></div>
<label for="zone">Zeitzone</label><select id="zone"></select>
</section>

<section><h2>Anzeige</h2>
<label for="panel">Panel</label>
<select id="panel"><option value="0">automatisch erkennen</option>
<option value="1">7,4" 800 × 480</option><option value="5">7,4" 800 × 480 BWRY</option><option value="4">5,81" 720 × 256</option><option value="2">5,65" 600 × 448</option><option value="3">4,2" 400 × 300</option></select>
<label class="check"><input type="checkbox" id="drehen"> um 180° drehen (Flexkabel oben, beim 5,81" links)</label>
<label for="sprache">Sprache / Language</label>
<select id="sprache"><option value="0">Deutsch</option><option value="1">English</option></select>
<label for="ptemp">Temperatur am Aufstellort (°C)</label><input type="number" id="ptemp" step="0.5" min="0" max="50">
<p class="hinweis">Wählt die Ansteuerkurve des Panels. Bleibt Schwarz grau, den Wert senken, beim 4,2" z. B. auf 15 oder 5.</p>
</section>

<section><h2>Ablauf</h2>
<label for="intervall">Aktualisieren</label>
<select id="intervall"><option value="15">alle 15 Minuten</option><option value="30">alle 30 Minuten</option><option value="60">jede Stunde</option><option value="120">alle 2 Stunden</option></select>
<div id="fenster" hidden><div class="reihe"><div><label for="von">von</label><select id="von"></select></div>
<div><label for="bis">bis</label><select id="bis"></select></div></div>
<p class="hinweis">Außerhalb dieser Zeit schläft die Station. Jede Aktualisierung mit neuem Bild kostet Akku, siehe README.</p></div>
<label for="reinigung" id="reinigungLabel">Reinigung gegen Geisterbilder</label><select id="reinigung"></select>
</section>

<section><h2>Zugang</h2>
<label for="webpass">Passwort für diese Seite (Benutzer admin)</label>
<input type="password" id="webpass" autocomplete="new-password">
<label class="check"><input type="checkbox" id="webpassWeg"> Passwort entfernen</label>
<p class="hinweis">Ohne Passwort kann jeder im WLAN die Einstellungen ändern.</p>
</section>

<button class="haupt" id="speichern">Speichern</button>

<section><h2>Aktionen</h2><div class="knoepfe">
<button data-aktion="aktualisieren">Jetzt aktualisieren</button>
<button data-aktion="reinigen">Panel reinigen</button>
<button data-aktion="neustart">Neustart</button>
<button data-aktion="zuruecksetzen" class="fehler">Werkseinstellungen</button>
</div></section>

<section><h2>Firmware</h2>
<input type="file" id="datei">
<p class="hinweis" id="fwhinweis"></p>
<p class="hinweis">Öffnet sich die Dateiauswahl nicht: Das Anmeldefenster des Einrichtungs-WLANs erlaubt keine Dateien. Dann im normalen Browser (Safari, Chrome) http://192.168.4.1 aufrufen.</p>
<button id="hochladen" style="margin-top:8px">Hochladen</button>
<progress id="fortschritt" max="100" value="0" hidden></progress>
</section>

<div id="meldung"></div>
</main>
<script>
const $=id=>document.getElementById(id);
let cfg={},timer,en=true;
const L=(de,e)=>en?e:de;

// Feste Texte der Seite: Deutsch steht im HTML, beim Umschalten ersetzt uebersetze() sie hiermit
const EN={'Wetterstation':'Weather Station','verbinde …':'connecting …','WLAN':'Wi-Fi','Netz':'Network',
 '– bitte suchen –':'– please search –','Suchen':'Search','Passwort':'Password','Ort':'Location','Ort suchen':'Search for a place',
 'Ein Treffer wird sofort gespeichert. Die Suche braucht Internet, also zuerst das WLAN speichern. Name oder Koordinaten von Hand geändert: unten Speichern.':
  'A result is saved right away. The search needs internet access, so save the Wi-Fi first. Changed the name or coordinates by hand: press Save below.',
 'Anzeigename':'Display name','Breite':'Latitude','Länge':'Longitude','Zeitzone':'Time zone','Anzeige':'Display',
 '7,4" 800 × 480':'7.4" 800 × 480','7,4" 800 × 480 BWRY':'7.4" 800 × 480 BWRY','5,81" 720 × 256':'5.81" 720 × 256','5,65" 600 × 448':'5.65" 600 × 448','4,2" 400 × 300':'4.2" 400 × 300',
 'um 180° drehen (Flexkabel oben, beim 5,81" links)':'rotate by 180° (flex cable at the top, on the 5.81" on the left)',
 'Sprache / Language':'Language / Sprache','Temperatur am Aufstellort (°C)':'Temperature where the display stands (°C)',
 'Wählt die Ansteuerkurve des Panels. Bleibt Schwarz grau, den Wert senken, beim 4,2" z. B. auf 15 oder 5.':
  'Selects the waveform of the panel. If black stays grey, lower the value, on the 4.2" e.g. to 15 or 5.',
 'Ablauf':'Schedule','Aktualisieren':'Update','alle 15 Minuten':'every 15 minutes','alle 30 Minuten':'every 30 minutes',
 'jede Stunde':'every hour','alle 2 Stunden':'every 2 hours','von':'from','bis':'until',
 'Außerhalb dieser Zeit schläft die Station. Jede Aktualisierung mit neuem Bild kostet Akku, siehe README.':
  'Outside this window the station sleeps. Every update with a new image costs battery, see README.',
 'Zugang':'Access','Passwort für diese Seite (Benutzer admin)':'Password for this page (user admin)','Passwort entfernen':'Remove password',
 'Ohne Passwort kann jeder im WLAN die Einstellungen ändern.':'Without a password, anyone on the network can change the settings.',
 'Speichern':'Save','Aktionen':'Actions','Jetzt aktualisieren':'Update now','Panel reinigen':'Clean panel','Neustart':'Restart',
 'Werkseinstellungen':'Factory reset',
 'Öffnet sich die Dateiauswahl nicht: Das Anmeldefenster des Einrichtungs-WLANs erlaubt keine Dateien. Dann im normalen Browser (Safari, Chrome) http://192.168.4.1 aufrufen.':
  'If the file picker does not open: the sign-in window of the setup Wi-Fi does not allow files. Open http://192.168.4.1 in a normal browser (Safari, Chrome) instead.',
 'Hochladen':'Upload'};
const DE=Object.fromEntries(Object.entries(EN).map(([d,e])=>[e,d]));
function uebersetze(){
 document.documentElement.lang=en?'en':'de';document.title=L('Wetterstation','Weather Station');
 const w=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);let n;
 while((n=w.nextNode())){if(n.parentNode.closest('script,#status,#treffer,#meldung,#kopf'))continue;
  // deutschen Text merken; schon englisch gesetzter (z. B. Knopf "Search") wird zurueckgefuehrt
  if(n.de===undefined){const t=n.nodeValue.trim();n.de=DE[t]?n.nodeValue.replace(t,DE[t]):n.nodeValue}
  const k=n.de.trim();n.nodeValue=en&&EN[k]?n.de.replace(k,EN[k]):n.de}
 if($('kopf').textContent==='verbinde …'||$('kopf').textContent==='connecting …')$('kopf').textContent=L('verbinde …','connecting …')}

// Texte, die von den Einstellungen abhaengen
function dynamisch(){
 const uhr=h=>L(h+' Uhr',h+':00'),r=$('reinigung'),rv=r.value;r.innerHTML='';r.append(new Option(L('aus','off'),'-1'));
 for(let h=0;h<24;h++)r.append(new Option(cfg.akku?L('sonntags ab '+h+' Uhr','Sundays from '+h+':00'):uhr(h),h));r.value=rv;
 for(const id of['von','bis']){const s=$(id),v=s.value;s.innerHTML='';for(let h=0;h<24;h++)s.append(new Option(uhr(h),h));s.value=v}
 $('reinigungLabel').textContent=L('Reinigung gegen Geisterbilder','Cleaning against ghosting')+(cfg.akku?L(' (einmal pro Woche)',' (once a week)'):'');
 $('panel').options[0].textContent=L('automatisch erkennen','detect automatically')+' ('+cfg.erkannt+')';
 $('pass').placeholder=cfg.passGesetzt?L('unverändert','unchanged'):'';
 $('webpass').placeholder=cfg.webPassGesetzt?L('unverändert','unchanged'):L('kein Passwort','no password');
 $('suche').placeholder=L('z. B. Hamburg','e.g. London');$('lat').placeholder=L('z. B. 53,5507','e.g. 51.5085');$('lon').placeholder=L('z. B. 9,9930','e.g. -0.1257');
 $('fwhinweis').textContent=L('Die .bin für '+cfg.board+'. Die komplette Datei zum Erstflashen geht auch.','The .bin for '+cfg.board+'. The complete file for the first flash works too.')}

$('sprache').onchange=()=>{en=$('sprache').value==='1';uebersetze();dynamisch();status()};

function melde(t,fehler){const m=$('meldung');m.textContent=t;m.className=fehler?'fehler':'';m.style.display='block';
 m.style.background=fehler?'#c4161c':'#1a1a1a';clearTimeout(timer);timer=setTimeout(()=>m.style.display='none',5000)}
async function hole(url,opt){const r=await fetch(url,opt);const j=await r.json().catch(()=>({}));if(!r.ok)throw new Error(j.fehler||('HTTP '+r.status));return j}
function zeit(s){if(!s)return '–';const d=new Date(s*1000);return d.toLocaleString(L('de-DE','en-GB'),{weekday:'short',hour:'2-digit',minute:'2-digit'})}

async function status(){
 try{const s=await hole('/api/status');
  $('kopf').textContent=(s.ort||L('kein Ort','no location'))+' · '+(s.verbunden?s.ip:L('WLAN nicht verbunden','Wi-Fi not connected'));
  const z=[['Panel',s.panel],['Board',s.board],['Firmware',s.version],
   [L('WLAN','Wi-Fi'),s.verbunden?s.ssid+' ('+s.rssi+' dBm)':(s.ssid?s.ssid+L(', nicht verbunden',', not connected'):L('nicht eingerichtet','not set up'))],
   [L('Adresse','Address'),s.verbunden?'http://'+s.ip+' · http://'+s.host+'.local':'–'],
   [L('Einrichtungs-WLAN','Setup Wi-Fi'),s.ap?s.apName:L('aus','off')],
   [L('Letzte Anzeige','Last update'),zeit(s.letzte)],[L('Nächste','Next'),s.beschaeftigt?L('läuft gerade','in progress'):zeit(s.naechste)],
   [L('Letzter Fehler','Last error'),s.fehler||'–'],...(s.stoerung?[[L('Störung','Fault'),s.stoerung]]:[]),[L('Freier Speicher','Free memory'),Math.round(s.heap/1024)+' KB']];
  if(s.akku){z.splice(3,0,[L('Akku','Battery'),s.akku]);
   if(s.abrufFehler)z.push([L('Abruf-Fehler','Fetch errors'),s.abrufFehler],...(s.abrufFehlerListe||[]).map((e,i)=>[i?'':L('Zuletzt','Latest'),e]));
   const h=$('akkuhinweis');h.hidden=false;const m=Math.floor(s.schlafIn/60),sek=String(s.schlafIn%60).padStart(2,'0');
   h.textContent=L('Akkubetrieb: Die Station schläft in '+m+':'+sek+' min ein. Solange diese Seite offen ist, bleibt sie wach. Danach erreichbar nach Druck auf Reset.',
    'Battery mode: the station goes to sleep in '+m+':'+sek+' min. It stays awake while this page is open. Afterwards, press Reset to reach it again.')}
  $('status').innerHTML='';for(const[k,v]of z){const dt=document.createElement('dt'),dd=document.createElement('dd');dt.textContent=k;dd.textContent=v;$('status').append(dt,dd)}
 }catch(e){$('kopf').textContent=L('keine Verbindung zur Wetterstation','no connection to the weather station')}}

async function laden(){
 cfg=await hole('/api/config');
 en=cfg.sprache===1;uebersetze();
 for(const z of cfg.zonen){const o=document.createElement('option');o.value=o.textContent=z;$('zone').append(o)}
 if(cfg.akku){$('fenster').hidden=false;$('intervall').options[0].remove()}
 dynamisch();
 $('von').value=cfg.aktivVon;$('bis').value=cfg.aktivBis;
 $('ssid').value=cfg.ssid;
 $('ort').value=cfg.ort;$('lat').value=cfg.lat??'';$('lon').value=cfg.lon??'';$('zone').value=cfg.zone;
 $('panel').value=cfg.panel;
 $('drehen').checked=cfg.drehen;$('ptemp').value=cfg.panelTemp;$('sprache').value=cfg.sprache;$('intervall').value=cfg.intervall;$('reinigung').value=cfg.reinigung;
 if(!cfg.ssid)scan();
}

async function scan(){
 $('scan').disabled=true;$('scan').textContent='…';
 try{for(let i=0;i<20;i++){const j=await hole('/api/scan');
   if(j.netze){const s=$('netze');s.innerHTML='';s.append(new Option(L('– Netz wählen (','– choose a network (')+j.netze.length+') –',''));
    for(const n of j.netze)s.append(new Option(n.ssid+'  '+n.rssi+' dBm'+(n.offen?L(' (offen)',' (open)'):''),n.ssid));break}
   await new Promise(r=>setTimeout(r,1000))}
 }catch(e){melde(L('Suche fehlgeschlagen: ','Scan failed: ')+e.message,1)}
 $('scan').disabled=false;$('scan').textContent=L('Suchen','Search')}
$('scan').onclick=scan;
$('netze').onchange=e=>{if(e.target.value){$('ssid').value=e.target.value;$('pass').value='';$('pass').placeholder='';$('pass').focus()}};

async function suchen(){
 const q=$('suche').value.trim();if(!q)return;const ul=$('treffer');ul.innerHTML='<li>'+L('suche …','searching …')+'</li>';
 try{const j=await hole('/api/ort?name='+encodeURIComponent(q));ul.innerHTML='';
  if(!j.results||!j.results.length){ul.innerHTML='<li>'+L('nichts gefunden','nothing found')+'</li>';return}
  const waehle=async t=>{$('ort').value=t.name;$('lat').value=t.latitude.toFixed(4);$('lon').value=t.longitude.toFixed(4);
   const o={ort:t.name,lat:+t.latitude.toFixed(4),lon:+t.longitude.toFixed(4)};
   const zoneOk=cfg.zonen.includes(t.timezone);if(zoneOk){$('zone').value=t.timezone;o.zone=t.timezone}
   ul.innerHTML='<li>'+L('speichere …','saving …')+'</li>';
   // Ort sofort speichern, damit er nicht verloren geht
   try{await hole('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});
    ul.innerHTML='';const li=document.createElement('li');li.className='hinweis';
    const wo=[t.name,t.admin1].filter(Boolean).join(', ')+' ('+o.lat+', '+o.lon+')';
    li.textContent=L('Gespeichert: '+wo+'. Das Wetter erscheint in etwa einer halben Minute.','Saved: '+wo+'. The weather appears in about half a minute.')+
     (zoneOk?'':L(' Zeitzone '+t.timezone+' fehlt in der Liste, bitte selbst wählen und speichern.',' Time zone '+t.timezone+' is not in the list, please choose one and save.'));
    ul.append(li);setTimeout(status,2000)
   }catch(e){ul.innerHTML='';melde(L('Ort nicht gespeichert: ','Location not saved: ')+e.message,1)}};
  // genau ein Treffer: gleich uebernehmen
  if(j.results.length===1)return waehle(j.results[0]);
  const kopf=document.createElement('li');kopf.className='titel';
  kopf.textContent=j.results.length+L(' Treffer, bitte den richtigen antippen:',' results, please tap the right one:');ul.append(kopf);
  for(const t of j.results){const b=document.createElement('button');b.type='button';
   const s=document.createElement('span');s.textContent=[t.name,t.admin1,t.country].filter(Boolean).join(', ');b.append(s);
   b.onclick=()=>waehle(t);
   const li=document.createElement('li');li.append(b);ul.append(li)}
 }catch(e){ul.innerHTML='';melde(e.message,1)}}
$('suchen').onclick=suchen;$('suche').onkeydown=e=>{if(e.key==='Enter')suchen()};

$('speichern').onclick=async()=>{
 const zahl=v=>{v=v.trim().replace(',','.');return /^-?\d+(\.\d+)?$/.test(v)?parseFloat(v):NaN};
 const lat=zahl($('lat').value),lon=zahl($('lon').value);
 const d={ssid:$('ssid').value.trim(),ort:$('ort').value.trim(),zone:$('zone').value,panel:+$('panel').value,drehen:$('drehen').checked,panelTemp:parseFloat($('ptemp').value),sprache:+$('sprache').value,
  intervall:+$('intervall').value,reinigung:+$('reinigung').value,aktivVon:+$('von').value,aktivBis:+$('bis').value};
 if(d.aktivVon>d.aktivBis)return melde(L('Zeitfenster: "von" muss vor "bis" liegen','Time window: "from" must be before "until"'),1);
 if($('pass').value||!cfg.passGesetzt||d.ssid!==cfg.ssid)d.pass=$('pass').value;
 if($('webpassWeg').checked)d.webPass='';else if($('webpass').value)d.webPass=$('webpass').value;
 if(($('lat').value.trim()&&isNaN(lat))||($('lon').value.trim()&&isNaN(lon)))return melde(L('Koordinaten bitte als Zahl, z. B. 53,5507','Please enter coordinates as numbers, e.g. 51.5085'),1);
 if(isNaN(lat)!==isNaN(lon))return melde(L('Bitte Breite und Länge eintragen oder einen Ort suchen','Please enter latitude and longitude or search for a place'),1);
 if($('ort').value.trim()&&isNaN(lat))return melde(L('Für den Ort fehlen die Koordinaten: Ort suchen und einen Treffer antippen','The location has no coordinates: search for it and tap a result'),1);
 if(!isNaN(lat)){d.lat=lat;d.lon=lon}
 if(!d.ssid)return melde(L('Bitte ein WLAN wählen','Please choose a Wi-Fi network'),1);
 try{const j=await hole('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(d)});
  melde(j.meldung||L('Gespeichert','Saved'));cfg.ssid=d.ssid;cfg.passGesetzt=!!d.ssid;cfg.sprache=d.sprache;$('pass').value='';$('pass').placeholder=L('unverändert','unchanged');setTimeout(status,3000)
 }catch(e){melde(L('Speichern fehlgeschlagen: ','Saving failed: ')+e.message,1)}};

document.querySelectorAll('[data-aktion]').forEach(b=>b.onclick=async()=>{
 const a=b.dataset.aktion;
 if(a==='zuruecksetzen'&&!confirm(L('Alle Einstellungen löschen? Danach startet die Wetterstation im Einrichtungsmodus.','Delete all settings? The weather station then restarts in setup mode.')))return;
 try{const j=await hole('/api/aktion?was='+a,{method:'POST'});melde(j.meldung||'OK')}catch(e){melde(e.message,1)}});

$('hochladen').onclick=()=>{
 const f=$('datei').files[0];if(!f)return melde(L('Bitte eine .bin wählen','Please choose a .bin file'),1);
 // Netzteil- und Akku-Firmware laufen auf demselben Chip, die Station kann sie nicht unterscheiden
 const istAkku=/akku/i.test(f.name);
 if(cfg.akku&&!istAkku&&!confirm(L('"'+f.name+'" ist keine Akku-Firmware. Danach schläft die Station nicht mehr und leert den Akku. Trotzdem hochladen?',
  '"'+f.name+'" is not the battery firmware. The station would no longer sleep and would drain the battery. Upload anyway?')))return;
 if(!cfg.akku&&istAkku&&!confirm(L('"'+f.name+'" ist die Akku-Firmware. Danach schläft die Station zwischen den Aktualisierungen und ist nur nach Reset erreichbar. Trotzdem hochladen?',
  '"'+f.name+'" is the battery firmware. The station would sleep between updates and only be reachable after Reset. Upload anyway?')))return;
 const fd=new FormData();fd.append('firmware',f,f.name);const x=new XMLHttpRequest(),p=$('fortschritt');
 p.hidden=false;p.value=0;$('hochladen').disabled=true;
 x.upload.onprogress=e=>{if(e.lengthComputable)p.value=e.loaded/e.total*100};
 x.onload=()=>{let j={};try{j=JSON.parse(x.responseText)}catch(e){}
  if(x.status===200){melde(L('Update fertig, Neustart …','Update done, restarting …'));setTimeout(()=>location.reload(),15000)}
  else{melde(L('Update fehlgeschlagen: ','Update failed: ')+(j.fehler||x.status),1);$('hochladen').disabled=false}};
 x.onerror=()=>{melde(L('Verbindung abgebrochen','Connection lost'),1);$('hochladen').disabled=false};
 x.open('POST','/update');x.send(fd)};

laden().catch(e=>melde(e.message,1)).finally(()=>{status();setInterval(status,5000)});
</script></body></html>
)HTML";
