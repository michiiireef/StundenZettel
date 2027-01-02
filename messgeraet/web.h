#pragma once
#include <WebServer.h>
#include "ablauf.h"
#include "netz.h"
#include "firmware_update.h"
#include "leds.h"
#include "ph.h"
#include "waechter.h"
#include <lwip/sockets.h>

static WebServer web(80);

// Ein Stueck der Antwort senden. Ist das Handy mitten im Abruf weg (Display aus, Funkloch), wartet der WebServer sonst
// bei JEDEM Stueck bis zu 30 s und loop() steht minutenlang: Geraet nicht erreichbar. Deshalb hoechstens 3 s, dann trennen.
static void stueck(String &j) {
  auto &k = web.client();
  int fd = k.fd();
  if (fd >= 0) {
    fd_set w; FD_ZERO(&w); FD_SET(fd, &w);
    struct timeval t = { 3, 0 };
    if (select(fd + 1, nullptr, &w, nullptr, &t) <= 0) k.stop();      // danach kehrt jedes Senden sofort zurueck
  }
  web.sendContent(j); j = "";
}

static const char SEITE[] PROGMEM = R"HTML(<!doctype html><html lang=de><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name=theme-color content="#020d16"><title>KH Ca Mg</title><style>
:root{color-scheme:dark;--glass:rgba(14,46,66,.55);--line:rgba(120,220,255,.14);--txt:#e8f6ff;--mut:#84a8bc;--acc:#35d6ff;--ml:#6f9bff;--bad:#ff8080}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;min-height:100vh;color:var(--txt);font:15px/1.45 system-ui,Roboto,sans-serif;background:radial-gradient(120% 60% at 50% -10%,#0b4a66 0%,rgba(11,74,102,0) 60%),linear-gradient(180deg,#05263a,#020d16 70%) fixed}
header{display:flex;align-items:center;gap:10px;padding:14px 16px}header h1{font-size:18px;margin:0;flex:1}
main{max-width:760px;margin:auto;padding:0 14px 40px}
.card{background:var(--glass);border:1px solid var(--line);border-radius:20px;padding:16px;margin-bottom:14px;box-shadow:0 10px 30px rgba(0,0,0,.25)}
h2{font-size:15px;margin:0 0 12px;color:#cdefff}small,.mut{color:var(--mut);font-size:13px}
.k{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-bottom:14px}.k .card{margin:0;padding:12px 6px;text-align:center}
.k b{display:block;font-size:26px;font-variant-numeric:tabular-nums}
.btns{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}.btns button{flex:1 1 auto}
button{background:rgba(120,220,255,.08);color:var(--txt);border:1px solid rgba(120,220,255,.2);border-radius:14px;padding:11px 14px;font:inherit;font-weight:560}
button.p,button.on{background:linear-gradient(135deg,#0aa6c9,#35d6ff);border-color:transparent;color:#02202e}
button.r{background:#b93643;border-color:transparent}
input,select{background:rgba(3,20,31,.65);color:var(--txt);border:1px solid rgba(120,220,255,.18);border-radius:12px;padding:10px;font:inherit;width:100%;min-width:0}
.row{display:flex;gap:8px;align-items:center;margin:8px 0}.row button{flex:none}.it{border-top:1px solid var(--line);padding:10px 0}
.hd{display:flex;justify-content:space-between;align-items:center;font-weight:600}.bd{font-style:normal;font-size:12px;border:1px solid;border-radius:20px;padding:2px 10px}.bd.g{color:#5fe0a0}.bd.w{color:#ffc65c}.bd.x{color:var(--bad)}
.big{display:flex;align-items:baseline;gap:6px;color:var(--mut);margin:4px 0 8px}.big b{font-size:26px;color:var(--txt);font-variant-numeric:tabular-nums}.big span{margin-left:auto;font-size:13px}
.bar{height:10px;border-radius:6px;background:rgba(3,20,31,.65);overflow:hidden}.bar i{display:block;height:100%;width:0;border-radius:6px;background:var(--acc)}#aw{background:#ffc65c}
.ti{display:grid;grid-template-columns:repeat(auto-fill,minmax(98px,1fr));gap:8px;margin-top:10px}.ti>div{border:1px solid var(--line);border-radius:12px;padding:8px}.ti small{font-size:11px;white-space:nowrap}.ti b{display:block;font-size:18px;font-variant-numeric:tabular-nums}.ti .bar{height:4px;margin-top:4px}
#wa{color:#ffc65c;margin-top:6px}#wa:empty{display:none}#wt{width:100%;margin-top:12px}
.sw{display:flex;align-items:center;justify-content:space-between;padding:8px 0}.sw input[type=checkbox]{appearance:none;flex:none;width:46px;height:26px;padding:0;border-radius:13px;position:relative}.sw input[type=checkbox]:before{content:"";position:absolute;top:3px;left:3px;width:18px;height:18px;border-radius:50%;background:var(--mut)}.sw input[type=checkbox]:checked{background:var(--acc)}.sw input[type=checkbox]:checked:before{left:23px;background:#02202e}
#f{color:var(--bad);font-weight:600}#f:empty{display:none}summary{font-weight:600;color:#cdefff}td{padding:4px 8px 4px 0}
#ch{position:relative;touch-action:pan-y;margin-top:10px}svg{display:block;width:100%}svg text{fill:var(--mut);font-size:11px}
#tip{position:absolute;top:6px;pointer-events:none;background:#04202f;border:1px solid var(--line);border-radius:10px;padding:6px 9px;font-size:12px;display:none;white-space:nowrap}
.lg{display:flex;flex-wrap:wrap;gap:4px 14px;font-size:12px;color:var(--mut);margin-top:6px}.lg i{display:inline-block;width:16px;border-top:3px solid;vertical-align:middle;margin-right:5px}</style>
<header><button id=zur hidden onclick="FrostfutterApp.home()">&lsaquo; App</button><h1>KH &middot; Ca &middot; Mg</h1><small id=fw></small></header><main>
<div class=k id=k></div>
<div class=card><div id=s></div><div id=f></div><div id=wa></div><button class=p id=wt hidden></button>
<div class=btns><button class=p onclick="c('alle')">Alle messen</button><button onclick="c('test',0)">KH</button><button onclick="c('test',1)">Ca</button><button onclick="c('test',2)">Mg</button></div>
<div class=btns><button class=r onclick="c('stopp')">STOPP</button><button onclick="c('leeren')">Leeren</button></div></div>
<div class=card><h2>Titrationskurve</h2><div class=btns id=el style="margin:0 0 10px"></div>
<select id=an aria-label=Anzeige onchange=mal()></select><div class=btns style="margin-top:8px"><button onclick=kop() id=ko>Kopieren</button><button onclick=ku()>Aktualisieren</button></div>
<div id=ch><svg id=sv></svg><div id=tip></div></div><div class=lg id=lg></div><p class=mut id=kt style="margin:8px 0 0"></p></div>
<details class=card><summary>Verlauf</summary><table id=h></table></details>
<details class=card id=mk><summary>Manuelle Steuerung</summary><p class=mut>L&auml;uft auch ohne Kalibrierung. Das Volumen wird dabei nicht begrenzt: Schl&auml;uche in ein gro&szlig;es Gef&auml;&szlig; h&auml;ngen, nicht ins R&ouml;hrchen.</p>
<div class=it><b>R&uuml;hrer</b> <small id=rus></small><label class=sw>GPIO<select id=rup style="width:auto" onchange="c('rpin',0,this.value)"></select></label>
<label class=sw>Drehzahl <span id=ruv></span><input id=rut type=range min=5 max=100 step=5 style="width:55%;padding:0;accent-color:#36d1ff" oninput="ruv.textContent=this.value+' %'" onchange="c('rtempo',0,this.value)"></label>
<div class=btns><button onclick="c('ruehrer',0,1)">Einschalten</button><button onclick="c('ruehrer',0,0)">Ausschalten</button></div>
<p class=mut>Eingeschaltet l&auml;uft er bis &bdquo;Ausschalten&ldquo;, STOPP oder zur n&auml;chsten Messung. GPIO suchen: einschalten, dann oben einen GPIO nach dem anderen w&auml;hlen, bis er dreht. 13 ist der Summer. Fehlt ein GPIO, ist er schon belegt (z. B. vom LED-Streifen). EXT-Ausg&auml;nge nur w&auml;hlen, wenn dort kein Pumpenkabel steckt.</p></div>
<div class=row><select id=mz aria-label=Laufzeit><option value=2>2 Sekunden<option value=5 selected>5 Sekunden<option value=10>10 Sekunden<option value=30>30 Sekunden<option value=60>60 Sekunden<option value=120>2 Minuten</select><button class=r onclick="c('stopp')">STOPP</button></div><div id=ml></div></details>
<details class=card id=bk><summary>Beh&auml;lter und Reagenzwechsel</summary><div id=bh></div>
<div class=it><div class=hd><span>Abfallbeh&auml;lter</span><i id=ab></i></div><div class=big><b id=am></b> ml<span id=ap></span></div><div class=bar><i id=aw></i></div>
<div class=btns><button class=r onclick="confirm('Ist der Abfallbeh&auml;lter wirklich leer?')&&c('abfallleer')">Abfall geleert</button></div><div class=row><input id=ax inputmode=decimal aria-label="Gr&ouml;&szlig;e in ml"><button onclick="c('abfallmax',0,num('ax'))">Gr&ouml;&szlig;e speichern</button></div></div>
<div class=it><div class=hd><span>Beckenwasser entnommen</span></div><div class=big><b id=bw></b> Liter</div><div class=btns><button onclick="c('beckennull')">Zur&uuml;cksetzen</button></div></div>
<div class=it><div class=hd><span>Reagenzwechsel-Assistent</span></div><select id=rw aria-label=Reagenz onchange=u()></select><p class=mut id=rs></p>
<div class=btns><button onclick="c('einmessen',rw.value)">Schlauch einmessen</button></div>
<p class=mut>Automatisch: Schlauch leeren, Zeit zum Flaschentausch, Schlauch bef&uuml;llen. Gef&uuml;hrt: Der Tausch wird per Knopf best&auml;tigt. Der Schlauch muss dabei im R&ouml;hrchen h&auml;ngen.</p>
<div class=row><select id=rp aria-label=Pause><option value=5>5 s Pause<option value=10 selected>10 s Pause<option value=20>20 s Pause<option value=30>30 s Pause<option value=60>60 s Pause</select><button class=p onclick="c('wechsel',rw.value,rp.value)">Automatisch</button><button onclick="c('wechsel',rw.value,0)">Gef&uuml;hrt</button></div>
<div class=btns><button onclick="c('schlauch',rw.value,0)">Nur Schlauch leeren</button><button onclick="c('schlauch',rw.value,1)">Nur Schlauch bef&uuml;llen</button></div></div>
<div class=it><p class=mut style="margin:0">Warnung unter (Flaschen) bzw. bei weniger freiem Platz (Abfall), in %</p><div class=row><input id=wq inputmode=decimal aria-label="Warnschwelle in Prozent"><button onclick="c('warn',0,num('wq'))">Speichern</button></div></div></details>
<details class=card id=sk ontoggle="if(!this.open)lv(0)"><summary>Spektrum live</summary><div class=btns><button id=sl onclick="LE=!LE;sp(1)">LED</button><button id=si onclick="lv(!LV)">Live</button><button onclick="sp(0)">Aktualisieren</button></div>
<p class=mut id=st style="margin:10px 0"></p><svg id=sx></svg><div class=ti id=ti></div><p class=mut>Helligkeit als Sensorwert, auf Verst&auml;rkung 1x umgerechnet. F&uuml;r &micro;mol/m&sup2;/s m&uuml;sste der Sensor gegen ein Referenzger&auml;t kalibriert werden.</p></details>
<details class=card><summary>Pumpen kalibrieren</summary><p class=mut>Kalibrieren: Schlauchauslass in ein Gef&auml;&szlig; auf der Waage halten, Lauf starten, gef&ouml;rderte ml (= g) eintragen.</p><div id=pu></div></details>
<details class=card id=pk><summary>Ausg&auml;nge testen</summary><p class=mut>Dreht den Motor am gew&auml;hlten Ausgang 5 Sekunden mit dem Tempo der zugeordneten Pumpe, auch wenn sie ausgeschaltet ist, und pr&uuml;ft dabei die Pins des ESP32. Ergebnis steht oben. Die Pumpe f&ouml;rdert dabei: Schlauch in ein leeres Gef&auml;&szlig; h&auml;ngen.</p><div id=pt></div></details>
<details class=card><summary>Tests kalibrieren</summary><p class=mut>Direkt nach der Messung den Referenzwert eintragen (erst Ca, dann Mg).</p><div id=te></div></details>
<details class=card><summary>Automatik, Sensor, WLAN</summary><p class=mut>Messen alle x Stunden (0 = aus)</p><div class=row><input id=iv type=number min=0 max=168><button onclick="c('intervall',0,iv.value)">Speichern</button></div>
<div class=row><button onclick="c('sensor')">Sensor pr&uuml;fen</button><small id=se></small></div>
<p class=mut>Anderes WLAN. Es wird erst getestet und nur gespeichert, wenn es klappt.</p><input id=ws placeholder=WLAN-Name><div class=row><input id=wp type=password placeholder=Passwort><button onclick="c('wlan',0,0,{ssid:ws.value,pass:wp.value})">Verbinden</button></div><small id=wz></small></details>
<details class=card><summary>Firmware-Update</summary><p class=mut>Installiert: <span id=fv></span>. In der Arduino IDE &bdquo;Sketch &rarr; Kompilierte Bin&auml;rdatei exportieren&ldquo; w&auml;hlen und hier die Datei <b>KH_Ca_Mg_Messgeraet.ino.bin</b> ausw&auml;hlen.</p>
<input id=fd type=file accept=".bin" aria-label=Firmware-Datei><div class=btns><button class=p id=fb onclick=fwu()>Hochladen und neu starten</button></div><progress id=fp max=100 value=0 hidden style="width:100%;margin-top:10px"></progress><div class=mut id=fm style="margin-top:8px"></div></details></main>
<script>
const $=i=>document.getElementById(i),z=t=>t?new Date(t*1000).toLocaleString('de',{dateStyle:'short',timeStyle:'short'}):'',n=(v,d)=>v.toFixed(d).replace('.',','),N=['KH','Ca','Mg'];
const esc=t=>String(t).replace(/[&<>"]/g,x=>'&#'+x.charCodeAt(0)+';');
let init=0,D=null,K=null,e0=0,alt='',G=null;
try{if(typeof FrostfutterApp.home=='function')$('zur').hidden=false}catch(e){}
async function c(cmd,id=0,w=0,x={}){try{const r=await fetch('/api/befehl',{method:'POST',body:new URLSearchParams({cmd,id,w,...x})});if(!r.ok)alert(await r.text())}catch(e){alert('Keine Verbindung')}u()}
const num=i=>$(i).value.replace(',','.');
async function u(){let d;try{d=await(await fetch('/api/status')).json()}catch(e){$('s').textContent='Keine Verbindung';return}D=d;
$('s').textContent=d.status;$('f').textContent=d.fehler;$('fw').textContent='v'+d.fw;$('fv').textContent=d.fw;
$('wz').textContent={connecting:'Verbinde …',ok:'Verbunden und gespeichert',fail:'Verbindung fehlgeschlagen, altes WLAN bleibt',key:''}[d.wlan]||'';
$('k').innerHTML=d.tests.map(t=>`<div class=card><small>${t.name}</small><b>${t.ok?n(t.wert,t.name=='KH'?2:0):'–'}</b><small>${t.einheit}<br>${z(t.zeit)}</small></div>`).join('');
$('h').innerHTML=d.verlauf.map(e=>`<tr><td>${z(e[2])}<td>${d.tests[e[0]].name}<td>${n(e[1],e[0]?0:2)} ${d.tests[e[0]].einheit}`).join('')||'<tr><td class=mut>Noch keine Messung seit dem Einschalten';
$('se').textContent=d.sensor+' '+d.roh.join(' ');
const da=d.pumpen.map(p=>+p.da).join('');if(da!=dA){fuell(d,1);dA=da}else fuell(d);if(!init){init=1;$('iv').value=d.intervall;
$('pu').innerHTML=d.pumpen.map((p,i)=>`<div class=it>${esc(p.name)}<br><small id=pr${i}></small><div class=row><input id=n${i} type=number value=20000 aria-label=Schritte><button onclick="c('kallauf',${i},$('n${i}').value)">Lauf (Schritte)</button></div><div class=row><input id=m${i} inputmode=decimal placeholder=ml><button onclick="c('kalwert',${i},num('m${i}'),{n:$('n${i}').value})">ml speichern</button></div><label class=sw>Pumpe angeschlossen<input type=checkbox id=an${i} onchange="c('dran',${i},+this.checked)"></label><label class=sw>Richtung invertieren<input type=checkbox id=iv${i} onchange="c('umkehr',${i},+this.checked)"></label><label class=sw>Anlauf-Rampe (Soft-Start)<input type=checkbox id=sa${i} onchange="c('sanft',${i},+this.checked)"></label><div class=btns>${i==1?'':`<button onclick="c('entlueften',${i})">Entl&uuml;ften</button>`}</div></div>`).join('');
$('ml').innerHTML=d.pumpen.map((p,i)=>`<div class=it>${esc(p.name)} <small id=mp${i}></small><div class=btns><button onclick="c('mansek',${i},-mz.value)">&#9664; R&uuml;ckw&auml;rts</button><button onclick="c('mansek',${i},mz.value)">Vorw&auml;rts &#9654;</button></div></div>`).join('');
$('pt').innerHTML=d.ports.map((q,k)=>`<div class=it><b>${q}</b> <small id=pz${k}></small><div class=btns><button onclick="c('porttest',${k},0)">Test Richtung A</button><button onclick="c('porttest',${k},1)">Test Richtung B</button></div></div>`).join('');
$('te').innerHTML=d.tests.map((t,i)=>`<div class=it>${t.name} <small id=tf${i}></small><div class=row><input id=r${i} inputmode=decimal placeholder="Referenz ${t.einheit}"><button onclick="c('ref',${i},num('r${i}'))">Kalibrieren</button></div><div class=row><input id=x${i} inputmode=decimal value=${t.max}><button onclick="c('max',${i},num('x${i}'))">max. ml speichern</button></div></div>`).join('')}
d.pumpen.forEach((p,i)=>{$('an'+i).checked=p.da;$('mp'+i).textContent=(d.ports[p.port]||'kein Port')+(p.da?'':' · ausgeschaltet');$('iv'+i).checked=p.inv;$('sa'+i).checked=p.sanft;$('pr'+i).textContent=(!p.da?'NOCH NICHT ANGESCHLOSSEN':p.kal?p.spm.toFixed(0)+' Schritte/ml':'NICHT KALIBRIERT')+(p.reagenz?', Rest '+p.rest.toFixed(0)+' ml':'')});
{const R=d.ruehrer,o=R.pins.map(q=>`<option value=${q[0]}>GPIO ${q[0]}${{27:' (Standard)',13:' (Summer)'}[q[0]]||(q[1]?' ('+q[1]+')':'')}`).join('');if(window.RO!=o){RO=o;$('rup').innerHTML=o}
if(document.activeElement!=$('rup'))$('rup').value=R.pin;if(document.activeElement!=$('rut')){$('rut').value=R.tempo;$('ruv').textContent=R.tempo+' %'}$('rus').textContent=R.an?'läuft an GPIO '+R.pin:'aus'}
d.ports.forEach((q,k)=>{const p=d.pumpen.find(p=>p.port==k);$('pz'+k).textContent='GPIO '+d.portPin[k]+' · '+(p&&p.da?p.name:d.portPin[k]==d.ruehrer.pin?'Rührer':p?p.name+' (ausgeschaltet)':'frei')});d.tests.forEach((t,i)=>$('tf'+i).textContent='Faktor '+n(t.faktor,3));
const m=JSON.stringify(d.kurven);if(m!=alt&&!(K&&K.zustand==1&&d.kurven[e0][1]==1)){alt=m;if(d.laufTest>=0&&d.kurven[d.laufTest][1]==1)e0=d.laufTest;ku()}}
async function fwu(){if(LV){lv(0);await fetch('/api/befehl',{method:'POST',body:new URLSearchParams({cmd:'stopp'})})}const f=$('fd').files[0],m=t=>$('fm').textContent=t;if(!f)return m('Bitte zuerst eine Datei auswählen.');
if(/merged|bootloader|partitions/i.test(f.name))return m('Falsche Datei. Richtig ist KH_Ca_Mg_Messgeraet.ino.bin.');
const b=new Uint8Array(await f.arrayBuffer());if(b[0]!=0xE9)return m('Das ist keine ESP32-Firmware.');if(b.length>1966080)return m('Die Datei ist zu groß.');
if(!new TextDecoder('latin1').decode(b).includes('@@DEVTYPE='+D.type+'@@'))return m('Diese Firmware gehört zu einem anderen Gerät.');
const x=new XMLHttpRequest(),q=new FormData(),p=$('fp');q.append('firmware',f,f.name);p.hidden=false;p.value=0;$('fb').disabled=true;m('Wird hochgeladen …');
x.upload.onprogress=e=>{p.value=e.loaded/e.total*100;m('Wird hochgeladen … '+Math.round(p.value)+' %')};
x.onerror=()=>{$('fb').disabled=false;m('Verbindung unterbrochen. Die alte Version bleibt, wenn der Upload nicht fertig war.')};
x.onload=()=>{if(x.status!=200){$('fb').disabled=false;return m('Fehler: '+x.responseText)}m('Fertig. Das Gerät startet neu …');const t0=Date.now(),w=()=>fetch('/api/status',{cache:'no-store'}).then(r=>{if(!r.ok)throw 0;location.reload()}).catch(()=>Date.now()-t0<90000?setTimeout(w,2000):m('Gerät antwortet nicht. Bitte Seite neu öffnen.'));setTimeout(w,6000)};
x.open('POST','/update');x.send(q)}
// ---- Behaelter
let dA='';function fuell(d,neu){const R=d.pumpen.map((p,i)=>({...p,i})).filter(p=>p.reagenz&&p.da);
if(neu){const w=$('rw').value;$('bh').innerHTML=R.map(p=>`<div class=it><div class=hd><span>${esc(p.name)}</span><i id=bs${p.i}></i></div><div class=big><b id=bm${p.i}></b> ml<span id=bp${p.i}></span></div><div class=bar><i id=bb${p.i}></i></div><div class=btns><button onclick="c('voll',${p.i})" id=bv${p.i}></button></div><div class=row><input id=bg${p.i} inputmode=decimal value=${p.gr} aria-label="Flaschengr&ouml;&szlig;e in ml"><button onclick="c('groesse',${p.i},num('bg${p.i}'))">Gr&ouml;&szlig;e speichern</button></div></div>`).join('');
$('rw').innerHTML=R.map(p=>`<option value=${p.i}>${esc(p.name)}`).join('');if(R.some(p=>p.i==w))$('rw').value=w;$('ax').value=d.abfallMax;$('wq').value=d.warn}
const W=[],ba=(id,t,k)=>{$(id).textContent=t;$(id).className='bd '+k};
R.forEach(p=>{const q=p.rest/p.gr*100,l=p.rest<d.min,w=q<d.warn;$('bm'+p.i).textContent=n(p.rest,1);$('bp'+p.i).textContent=Math.round(q)+' % von '+n(p.gr,0)+' ml';$('bb'+p.i).style.width=Math.min(100,q)+'%';$('bv'+p.i).textContent='Voll aufgefüllt ('+n(p.gr,0)+' ml)';
ba('bs'+p.i,p.leer?'Schlauch leer':l?'Leer':w?'Niedrig':'OK',p.leer||l?'x':w?'w':'g');if(p.leer)W.push(p.name+': Schlauch leer');if(l||w)W.push(p.name+(l?' leer':' niedrig'))});
const a=d.abfall/d.abfallMax*100,v=d.abfall+d.testAbfall>d.abfallMax,w=100-a<d.warn;$('am').textContent=n(d.abfall,0);$('ap').textContent=Math.round(a)+' % von '+n(d.abfallMax,0)+' ml';$('aw').style.width=Math.min(100,a)+'%';ba('ab',v?'Voll':w?'Fast voll':'OK',v?'x':w?'w':'g');if(v||w)W.push('Abfallbehälter '+(v?'voll':'fast voll'));
$('bw').textContent=n(d.becken/1000,2);$('wa').textContent=W.join(' · ');
const s=d.pumpen[$('rw').value];if(s)$('rs').textContent=s.schl>0?'Schlauch eingemessen: '+n(s.schl,3)+' ml':'Schlauch noch nicht eingemessen, Standard '+n(d.schlStd,2)+' ml';
$('wt').hidden=!d.warten;$('wt').textContent=d.warten;$('wt').onclick=()=>{$('wt').hidden=true;c('weiter',d.warteNr)}}
// ---- Live-Spektrum
let LE=true,LV=false,sB=false;
function lv(a){LV=!!a;$('si').className=LV?'on':'';if(LV)sp(1)}
async function sp(live){if(sB)return;sB=true;$('sl').className=LE?'on':'';const f=x=>fetch('/api/befehl',{method:'POST',body:new URLSearchParams(x)}),g=async()=>(await fetch('/api/spektrum')).json();
try{const v=(await g()).nr,r=await f({cmd:'live',id:live&&LV?1:0,w:LE?1:0});if(!r.ok){$('st').textContent=await r.text();lv(0)}else for(let i=0;i<12;i++){await new Promise(q=>setTimeout(q,250));const d=await g();if(d.nr!=v){sm(d);break}}}catch(e){$('st').textContent='Keine Verbindung'}sB=false}
function sm(d){$('st').textContent=`${d.sensor} · Verstärkung ${n(d.gain,d.gain<1?1:0)}x · ${n(d.t,0)} ms · LED ${d.led?'an':'aus'}${d.voll?' · ZU HELL':''}`;const k=d.k,mx=Math.max(...k.map(e=>e[2]),1e-9),W=Math.max(300,$('sk').clientWidth-34),H=200,B=24,a=380,b=Math.max(780,k[k.length-1][1]+20),X=w=>(w-a)/(b-a)*W,Y=v=>H-B-v/mx*(H-B-14);
let g=`<defs><linearGradient id=gr gradientUnits=userSpaceOnUse x1=${X(k[0][1])} x2=${X(k[k.length-1][1])}>${k.map(e=>`<stop offset="${(e[1]-k[0][1])/(k[k.length-1][1]-k[0][1])}" stop-color="${farbe(e[1])}"/>`).join('')}</linearGradient></defs>`;
for(let w=400;w<b;w+=100)g+=`<line x1=${X(w)} x2=${X(w)} y1=8 y2=${H-B} stroke="#84a8bc" stroke-opacity=.18 /><text x=${X(w)} y=${H-7} text-anchor=middle>${w}</text>`;
const q=k.map(e=>X(e[1]).toFixed(1)+','+Y(e[2]).toFixed(1));g+=`<polygon points="${X(k[0][1])},${H-B} ${q.join(' ')} ${X(k[k.length-1][1])},${H-B}" fill="url(#gr)" fill-opacity=.35 /><polyline points="${q.join(' ')}" fill=none stroke="url(#gr)" stroke-width=2 />`+k.map(e=>`<circle cx=${X(e[1])} cy=${Y(e[2])} r=3.5 fill="${farbe(e[1])}"/>`).join('')+`<text x=${W} y=${H-7} text-anchor=end>nm</text>`;
$('sx').setAttribute('viewBox',`0 0 ${W} ${H}`);$('sx').innerHTML=g;$('ti').innerHTML=k.map(e=>`<div><small>${e[0]} · ${e[1]} nm</small><b>${n(e[2],e[2]<10?2:e[2]<100?1:0)}</b><div class=bar><i style="width:${e[2]/mx*100}%;background:${farbe(e[1])}"></i></div></div>`).join('')}
setInterval(()=>{if(LV)sp(1)},1000);setInterval(()=>{if(D&&D.warten)u()},600);
// ---- Titrationskurve
function farbe(w){return w<415?'#a879ff':w<440?'#8d86ff':w<460?'#6f9bff':w<485?'#4fc3ff':w<530?'#3fe0c0':w<552?'#4fdc6a':w<570?'#b5e04a':w<610?'#ffc65c':w<650?'#ff9a4a':w<700?'#ff6b6b':w<800?'#d9566f':'#b0a3a8'}
async function ku(){try{const i=e0,k=await(await fetch('/api/kurve?id='+i)).json();if(i==e0)K=k}catch(e){return}
$('el').innerHTML=N.map((x,i)=>`<button class="${i==e0?'on':''}" onclick="e0=${i};ku()">${x}</button>`).join('');
const v=$('an').value||'r';$('an').innerHTML='<option value=r>Standard (Farbumschlag)<option value=a>Alle '+K.kan.length+' optischen Kan&auml;le'+K.kan.map((x,i)=>`<option value=${i}>Nur ${x[0]} (${x[1]} nm)`).join('');
$('an').value=v;if($('an').selectedIndex<0)$('an').value='r';mal()}
function schritt(a){const p=10**Math.floor(Math.log10(a)),f=a/p;return(f<=1?1:f<=2?2:f<=5?5:10)*p}
function mal(){if(!K)return;const p=K.p,a=$('an').value,W=Math.max(300,$('ch').clientWidth),H=270,L=46,R=40,T=22,B=34;$('tip').style.display='none';G=null;
const st=['noch keine Messung','Messung läuft, Aktualisierung alle 5 s','fertig','abgebrochen'][K.zustand];
$('kt').textContent=`${N[e0]}: ${p.length} Punkte, ${st}`+(K.start?', '+z(K.start):'')+(K.zustand==2&&D&&D.tests[e0].ok?`. Endpunkt ${n(K.end,3)} ml`:'');
if(p.length<2){$('sv').setAttribute('viewBox',`0 0 ${W} 120`);$('sv').innerHTML=`<text x=${W/2} y=64 text-anchor=middle>Noch keine Kurve für ${N[e0]}</text>`;$('lg').innerHTML='';return}
let S=a=='r'?[{l:'Farbwert',f:'#35d6ff',v:p.map(e=>e[2]*100)}]:(a=='a'?K.kan.map((_,i)=>i):[+a]).map(i=>({l:K.kan[i][0]+' '+K.kan[i][1]+' nm',f:farbe(K.kan[i][1]),v:p.map(e=>a=='a'?(p[0][3+i]?e[3+i]/p[0][3+i]*100:0):e[3+i])}));
const ey=a=='r'?'Farbwert %':a=='a'?'% vom Start':'Sensorwert',al=S.flatMap(s=>s.v);let lo=Math.min(...al),hi=Math.max(...al);{const q=Math.max(2,hi*.1)-(hi-lo);if(q>0){hi+=q/2;lo-=q/2}}
const ys=schritt((hi-lo)/4);lo=Math.max(0,Math.floor(lo/ys)*ys);hi=Math.ceil(hi/ys)*ys;const mh=Math.max(...p.map(e=>e[1])),ms=schritt(mh/4),mt=Math.ceil(mh/ms)*ms,x0=p[0][0],x1=Math.max(p[p.length-1][0],x0+1),xs=schritt((x1-x0)/4);
const X=t=>L+(t-x0)/(x1-x0)*(W-L-R),Y=v=>H-B-(v-lo)/(hi-lo)*(H-T-B),M=v=>H-B-v/mt*(H-T-B);let g='';
for(let v=lo;v<=hi+ys/9;v+=ys)g+=`<line x1=${L} x2=${W-R} y1=${Y(v)} y2=${Y(v)} stroke="#84a8bc" stroke-opacity=.18 /><text x=${L-6} y=${Y(v)+4} text-anchor=end>${ys<1?n(v,1):Math.round(v)}</text>`;
for(let v=0;v<=mt+ms/9;v+=ms)g+=`<text x=${W-R+6} y=${M(v)+4}>${n(v,ms<.1?2:ms<1?1:0)}</text>`;
for(let t=Math.ceil(x0/xs)*xs;t<=x1;t+=xs)g+=`<text x=${X(t)} y=${H-B+16} text-anchor=middle>${Math.round(t)}</text>`;
g+=`<text x=2 y=12>${ey}</text><text x=${W-2} y=12 text-anchor=end>ml</text><text x=${(L+W-R)/2} y=${H-3} text-anchor=middle>Zeit (s)</text>`;
const li=(v,F)=>v.map((w,i)=>X(p[i][0]).toFixed(1)+','+F(w).toFixed(1)).join(' ');
g+=`<polyline points="${li(p.map(e=>e[1]),M)}" fill=none stroke="#6f9bff" stroke-width=2 stroke-dasharray="6 5" stroke-opacity=.8 />`;
S.forEach(s=>g+=`<polyline points="${li(s.v,Y)}" fill=none stroke="${s.f}" stroke-width=2 stroke-linejoin=round />`);
if(K.zustand==2){let j=p.findIndex(e=>e[1]>=K.end);if(j>0){const q=p[j-1],r=p[j],t=q[0]+(r[0]-q[0])*(K.end-q[1])/((r[1]-q[1])||1),x=X(t);g+=`<line x1=${x} x2=${x} y1=${T} y2=${H-B} stroke="#e8f6ff" stroke-opacity=.6 /><text x=${x-5} y=${T+10} text-anchor=end style="fill:#e8f6ff">Endpunkt ${n(K.end,2)} ml</text>`}}
g+=`<line id=cu y1=${T} y2=${H-B} stroke="#e8f6ff" stroke-opacity=.4 visibility=hidden />`;
$('sv').setAttribute('viewBox',`0 0 ${W} ${H}`);$('sv').innerHTML=g;G={X,S,p,W};
$('lg').innerHTML=S.map(s=>`<span><i style="color:${s.f}"></i>${s.l}</span>`).join('')+`<span><i style="color:#6f9bff;border-top-style:dashed"></i>${e0?'EDTA':'HCl'} ml</span>`}
$('ch').onpointermove=$('ch').onpointerdown=v=>{if(!G)return;const r=$('ch').getBoundingClientRect(),x=(v.clientX-r.left)*G.W/r.width;let b=0;G.p.forEach((e,i)=>{if(Math.abs(G.X(e[0])-x)<Math.abs(G.X(G.p[b][0])-x))b=i});
const e=G.p[b],X=G.X(e[0]),t=$('tip');$('cu').setAttribute('x1',X);$('cu').setAttribute('x2',X);$('cu').setAttribute('visibility','visible');
t.innerHTML=`<b>${n(e[1],2)} ml</b> · ${Math.round(e[0])} s<br>`+G.S.map(s=>`${s.l}: ${n(s.v[b],1)}`).join('<br>');t.style.display='block';if(X<G.W/2){t.style.left='auto';t.style.right='44px'}else{t.style.right='auto';t.style.left='50px'}};
$('ch').onpointerleave=()=>{$('tip').style.display='none';if(G)$('cu').setAttribute('visibility','hidden')};
function kop(){if(!K||!K.p.length)return;const t=['Zeit_s','ml','Farbwert'].concat(K.kan.map(x=>x[0]+'_'+x[1]+'nm')).join('\t')+'\n'+K.p.map(e=>e.map(x=>String(x).replace('.',',')).join('\t')).join('\n'),a=document.createElement('textarea');
a.value=t;document.body.append(a);a.select();const ok=document.execCommand('copy');a.remove();$('ko').textContent=ok?'Kopiert':'Fehler';setTimeout(()=>$('ko').textContent='Kopieren',1500)}
addEventListener('resize',mal);u();setInterval(u,2000);setInterval(()=>{if(K&&K.zustand==1)ku()},5000)</script></html>)HTML";

static void sendeStatus() {
  // in Stücken senden: braucht nur ~2 kB statt eines 9-kB-Blocks (wichtig, wenn der Fernzugriff läuft)
  String j; j.reserve(1800);
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
  web.send(200, "application/json", "");
  // Zum Senden die Sperre kurz freigeben: haengt das WLAN, wuerde sonst die laufende Messung mit warten
  auto fl = [&] { if (j.length() > 1300) { xSemaphoreGive(mtx); stueck(j); xSemaphoreTake(mtx, portMAX_DELAY); } };
  char b[400];
  { Sperre s;                              // nur beim Zusammenbauen sperren
  // status_/fehler_ enthalten nur eigene Texte; Anfuehrungszeichen trotzdem maskieren
  auto text = [&](const char *t) { j += '"'; for (; *t; t++) { if (*t == '"' || *t == '\\') j += '\\'; j += *t; } j += '"'; };
  j += "{\"status\":"; text(status_); j += ",\"fehler\":"; text(fehler_);
  snprintf(b, sizeof b, ",\"laeuft\":%s,\"intervall\":%u,\"sensor\":\"%s\",\"schritt\":%u,\"roehrchen\":%.1f,\"roehrchenMax\":%.0f,\"roh\":[",
           beschaeftigt ? "true" : "false", cfg.intervallH, sensor.name, (unsigned)ablaufSchritt, roehrchenMl, ROEHRCHEN_MAX_ML); j += b; fl();
  if (sensor.ok()) for (int i = 0; i < sensor.kanaele(); i++) { if (i) j += ','; j += sensor.roh[i]; }
  j += "],\"tests\":[";
  for (int i = 0; i < TESTS; i++) {
    auto &e = letzte[i];
    snprintf(b, sizeof b, "%s{\"name\":\"%s\",\"einheit\":\"%s\",\"ok\":%s,\"wert\":%.3f,\"ml\":%.3f,\"zeit\":%lu,\"faktor\":%.4f,\"max\":%.2f}",
             i ? "," : "", TEST[i].name, TEST[i].einheit, e.ok ? "true" : "false", e.wert, e.ml, (unsigned long)e.zeit, cfg.faktor[i], cfg.maxMl[i]);
    j += b; fl();
  }
  j += "],\"pumpen\":[";
  for (int i = 0; i < PUMPEN; i++) {
    snprintf(b, sizeof b, "%s{\"name\":\"%s\",\"kal\":%s,\"da\":%s,\"spm\":%.1f,\"reagenz\":%s,\"rest\":%.1f,\"inv\":%s,\"sanft\":%s,\"gr\":%.0f,\"schl\":%.3f,\"leer\":%s,\"hz\":%u,\"mlmin\":%.2f,\"mlminMax\":%.2f,\"port\":%d,\"dc\":%s}", i ? "," : "", PUMPE[i].name,
             cfg.pumpeKal[i] ? "true" : "false", pumpen::dran[i] ? "true" : "false", cfg.schritteProMl[i], PUMPE[i].reagenz ? "true" : "false", cfg.rest[i],
             pumpen::motor.umkehr[i] ? "true" : "false", pumpen::motor.sanft[i] ? "true" : "false", beh.groesse[i], beh.schlauch[i], beh.leer[i] ? "true" : "false",
             (unsigned)pumpen::hzVon(i), pumpen::hzVon(i) * 60.0f / max(cfg.schritteProMl[i], 1.0f), (pumpen::dc[i] ? pumpen::DC_HZ : pumpen::HZ_MAX) * 60.0f / max(cfg.schritteProMl[i], 1.0f), (int)pumpen::port[i], pumpen::dc[i] ? "true" : "false");
    j += b; fl();
  }
  int lauf = -1;
  snprintf(b, sizeof b, "],\"kalLauf\":[%d,%lu", (int)kalId, (unsigned long)kalN); j += b;
  j += "]";
  if (pumpen::laeuft && pumpen::gesamt && pumpen::aktId >= 0) {   // Balken: [Pumpe, Anteil fertig, ml gesamt (0 = unbekannt), Restsekunden]
    int p = pumpen::aktId; uint32_t g = pumpen::gesamt, r = min((uint32_t)pumpen::rest, g);
    snprintf(b, sizeof b, ",\"lauf\":[%d,%.4f,%.3f,%.1f],\"leert\":%s", p, (float)(g - r) / g,
             cfg.pumpeKal[p] ? g / cfg.schritteProMl[p] : 0.0f, (float)r / pumpen::hzVon(p), leert ? "true" : "false"); j += b;
  }
  j += ergNeu ? ",\"ergNeu\":true" : ",\"ergNeu\":false";
  float stand[dyn::FELDER]; dynStand(stand);
  const MessCfg &ms = messStand(); const ZeitCfg &zt = zeitStand();
  j += vormerk.dynDa || vormerk.messDa ? ",\"vormerk\":true" : ",\"vormerk\":false";
  snprintf(b, sizeof b, ",\"rzug\":[%.2f,%.2f],\"vorf\":%.2f", zurueck[P_HCL], zurueck[P_EDTA], stand[dyn::VORF]); j += b;
  j += ",\"kurven\":[";                  // je Element [Startzeit, Zustand]; Inhalt: /api/kurve?id=
  for (int i = 0; i < TESTS; i++) {
    if (kurven[i].k.zustand == K_LAEUFT) lauf = i;
    snprintf(b, sizeof b, "%s[%lu,%u]", i ? "," : "", (unsigned long)kurven[i].k.start, kurven[i].k.zustand); j += b; fl();
  }
  snprintf(b, sizeof b, "],\"laufTest\":%d,\"fw\":\"%s\",\"type\":\"%s\",\"wlan\":\"%s\"", lauf, FW_VERSION, GERAET_TYP, netz::zustand); j += b; fl();
  snprintf(b, sizeof b, ",\"abfall\":%.1f,\"abfallMax\":%.0f,\"testAbfall\":%.0f,\"becken\":%.1f,\"warn\":%.0f,\"min\":%.0f,\"schlStd\":%.2f,\"enHigh\":%s,\"warteNr\":%u,\"warten\":\"%s\"",
           beh.abfall, beh.abfallMax, TEST_ABFALL_ML, beh.becken, beh.warnProzent, FLASCHE_WARN_ML, SCHLAUCH_ML, pumpen::enHigh ? "true" : "false", warteNr, warteText); j += b; fl();
  snprintf(b, sizeof b, ",\"zeitplan\":[%u,%u,%u],\"faellig\":[", zp.h[0], zp.h[1], zp.h[2]); j += b; fl();
  { uint32_t n = jetzt(); for (int i = 0; i < TESTS; i++) { if (i) j += ','; j += (zp.h[i] && n) ? String((long)(zp.letzt[i] + zp.h[i] * 3600UL) - (long)n) : String("null"); } }
  j += "],\"mess\":{\"t\":[";
  for (int i = 0; i < TESTS; i++) {
    auto &t = ms.t[i];
    snprintf(b, sizeof b, "%s{\"smin\":%.3f,\"smax\":%.3f,\"vorlauf\":%.0f,\"umschlag\":%.2f,\"puffer\":%.2f,\"indikator\":%.2f,\"hatPuffer\":%s,\"hatIndikator\":%s,\"mlMax\":%.2f}",
             i ? "," : "", t.schrittMin, t.schrittMax, t.vorlauf * 100, t.minAenderung, t.pufferMl, t.indikatorMl,
             TEST[i].pufferPumpe >= 0 ? "true" : "false", TEST[i].indikatorPumpe >= 0 ? "true" : "false", cfg.maxMl[i]);
    j += b; fl();
  }
  snprintf(b, sizeof b, "],\"probe\":%.2f,\"spuelv\":%u,\"spueln\":%u,\"misch\":%.1f,\"ruhe\":%.1f,\"pruehr\":%.1f,\"roehrchenMax\":%.0f",
           ms.probeMl, ms.spuelVor, ms.spuelNach, ms.mischMs / 1000.0f, ms.beruhigMs / 1000.0f, ms.pufferRuehrMs / 1000.0f, ROEHRCHEN_MAX_ML); j += b; fl();
  snprintf(b, sizeof b, ",\"spuelkh\":%.1f,\"spuelcm\":%.1f,\"nachlauf\":%.0f,\"vorleer\":%.1f,\"endleer\":%.1f,\"spuelr\":%.1f}",
           zt.spuelKh, zt.spuelCaMg, (zt.abpump - 1) * 100, zt.vorLeer, zt.endLeer, zt.spuelRuehrS); j += b; fl();
  j += ",\"dyn\":{";                       // Werte und Standardwerte, Reihenfolge wie dyn::D
  for (int i = 0; i < dyn::FELDER; i++) { snprintf(b, sizeof b, "%s\"%s\":[%.5g,%.5g]", i ? "," : "", dyn::D[i].key, stand[i], dyn::D[i].std); j += b; fl(); }
  snprintf(b, sizeof b, "},\"kalZeit\":[%lu,%lu,%lu],\"rezept\":", (unsigned long)dyn::kalZeit[0], (unsigned long)dyn::kalZeit[1], (unsigned long)dyn::kalZeit[2]); j += b;
  text(dyn::rezept); fl();
  snprintf(b, sizeof b, ",\"led\":{\"pin\":%d,\"n\":%u,\"hell\":%u,\"an\":%s,\"zeigt\":%d,\"pins\":[2,16,17],\"von\":[%u,%u,%u],\"bis\":[%u,%u,%u],\"farbe\":[%lu,%lu,%lu]}",
           leds::c.pin, leds::c.n, leds::c.hell, leds::c.an ? "true" : "false", leds::zeigt,
           leds::c.von[0], leds::c.von[1], leds::c.von[2], leds::c.bis[0], leds::c.bis[1], leds::c.bis[2],
           (unsigned long)leds::c.farbe[0], (unsigned long)leds::c.farbe[1], (unsigned long)leds::c.farbe[2]); j += b; fl();
  {                                       // System-Infos wie beim Futterautomaten
    static const char *RR[] = {"unbekannt","Einschalten","extern","Software (Neustart)","Absturz","Watchdog","Watchdog","Watchdog","Tiefschlaf","Brownout (Spannung zu niedrig)","SDIO"};
    int rr = (int)esp_reset_reason(); if (rr < 0 || rr > 10) rr = 0;
    time_t t = time(nullptr); struct tm lt; localtime_r(&t, &lt); char zt[24] = "";
    if (t > 1700000000) strftime(zt, sizeof zt, "%d.%m.%Y %H:%M", &lt);
    String ss = WiFi.SSID(); ss.replace("\\", ""); ss.replace("\"", "");
    snprintf(b, sizeof b, ",\"sys\":{\"ssid\":\"%s\",\"rssi\":%d,\"ip\":\"%s\",\"sta\":%s,\"up\":%lu,\"heap\":%u,\"block\":%u,\"min\":%u,\"zeit\":\"%s\",\"reset\":\"%s\",\"ausfall\":\"%s\",\"wlanWeg\":%lu,\"mac\":\"%s\"}",
             ss.c_str(), (int)WiFi.RSSI(), WiFi.localIP().toString().c_str(), WiFi.status() == WL_CONNECTED ? "true" : "false",
             (unsigned long)(millis() / 1000), (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap(), (unsigned)ESP.getMinFreeHeap(),
             zt, RR[rr], waechter::ausfall, (unsigned long)netz::abrisse, WiFi.macAddress().c_str()); j += b; fl();
  }
  snprintf(b, sizeof b, ",\"ruehrer\":{\"an\":%s,\"pin\":%u,\"tempo\":%u,\"hz\":%u,\"ams\":%u,\"apz\":%u,\"pins\":[", ruehrHand ? "true" : "false", ruehr.pin, ruehr.prozent, ruehrHz, anlauf.ms, anlauf.prozent); j += b;
  { const char *k = "";
    for (uint8_t p : RUEHR_PINS) if (p != leds::c.pin) { snprintf(b, sizeof b, "%s[%u,\"\"]", k, p); j += b; k = ","; }
    for (auto &p : pumpen::PORT) if (ruehrPinFrei(p.pin)) { snprintf(b, sizeof b, ",[%d,\"%s\"]", p.pin, p.name); j += b; } }
  j += "]},\"portPin\":[";
  for (int k = 0; k < pumpen::PORTS; k++) { snprintf(b, sizeof b, "%s%d", k ? "," : "", pumpen::PORT[k].pin); j += b; }
  j += "]"; fl();
  j += ",\"ports\":[";
  for (int k = 0; k < pumpen::PORTS; k++) { if (k) j += ','; j += '"'; j += pumpen::PORT[k].name; j += '"'; }
  snprintf(b, sizeof b, "],\"messTest\":%d,\"messSeit\":%lu,\"plan\":%u,\"planFertig\":%u,\"planSeit\":%lu,\"dauer\":[",
           (int)messTest, messTest >= 0 ? (unsigned long)((millis() - messT0) / 1000) : 0UL, (unsigned)planMaske, (unsigned)planFertig,
           planMaske ? (unsigned long)((millis() - planT0) / 1000) : 0UL); j += b; fl();
  for (int i = 0; i < 3; i++) { j += i ? ",[" : "["; for (int k = 0; k < 4; k++) { if (k) j += ','; j += dauer[i][k]; } j += ']'; }
  j += "],\"ph\":"; ph::json(j, false); fl();
  j += ",\"verlauf\":[";
  for (int i = histN - 1, k = 0; i >= 0 && k < HISTORIE; i--, k++) {
    auto &h = hist[i % HISTORIE];
    snprintf(b, sizeof b, "%s[%u,%.2f,%lu]", k ? "," : "", h.test, h.wert, (unsigned long)h.zeit); j += b; fl();
  }
  j += "]}";
  }
  stueck(j);
  web.sendContent("");
}

// Flash schreiben haelt die Schrittpulse kurz an, eine laufende Pumpe koennte Schritte verlieren. Was waehrend eines
// Laufs gespeichert wird, kommt deshalb erst danach in den NVS.
enum : uint8_t { N_PLAN = 1, N_HZ = 2, N_RUEHR = 4, N_ANLAUF = 8, N_REZEPT = 16, N_PH = 32, N_CFG = 64 };
static uint8_t nvsOffen = 0;
static void nvsNachholen() {                // nur aus loop()/Webserver
  if (!nvsOffen || beschaeftigt) return;
  uint8_t o = nvsOffen; nvsOffen = 0;
  if (o & N_PLAN)   nvs.putBytes("plan1", &zp, sizeof zp);
  if (o & N_HZ)     nvs.putBytes("hz1", pumpen::hz, sizeof pumpen::hz);
  if (o & N_RUEHR)  nvs.putBytes("ruehr1", &ruehr, sizeof ruehr);
  if (o & N_ANLAUF) nvs.putBytes("ranlauf", &anlauf, sizeof anlauf);
  if (o & N_REZEPT) nvs.putString("rezept", dyn::rezept);
  if (o & N_PH)     ph::speichern();
  if (o & N_CFG)    speichern();
}
static void sichere(uint8_t was) { nvsOffen |= was; nvsNachholen(); }

static void befehl() {
  String c = web.arg("cmd");
  int id = web.arg("id").toInt();
  float w = web.arg("w").toFloat();
  bool pOk = id >= 0 && id < PUMPEN, tOk = id >= 0 && id < TESTS, ok = false;

  if (c == "neustart" || c == "werk") {
    if (beschaeftigt) { web.send(409, "text/plain", "Gerät misst gerade"); return; }
    if (c == "werk") { Sperre s; nvs.clear(); }   // Messwerte, Kalibrierung, Einstellungen; WLAN und Cloud bleiben
    web.send(200, "text/plain", "ok"); delay(400); ESP.restart(); return;
  }
  if (c == "stopp") { abbruch = true; ruehrHand = false; if (!beschaeftigt || ruehrenErlaubt(aktuell)) ruehrer(false); web.send(200, "text/plain", "ok"); return; }
  if (c == "istleer") {                    // Nutzer sieht: das Roehrchen ist leer. Beendet das Leeren bzw. setzt den Stand
    if (leert) leerOk = true;
    else if (!beschaeftigt) { roehrchenMl = dyn::v[dyn::REST]; nvs.putFloat("rohr", roehrchenMl); }
    else { web.send(409, "text/plain", "Geht nur beim Leeren oder wenn das Geraet ruht"); return; }
    web.send(200, "text/plain", "ok"); return;
  }
  if (c == "weiter") { if (warteText[0] && id == warteNr) weiter = true; web.send(200, "text/plain", "ok"); return; }
  if (c == "live" && (liveAn || !beschaeftigt)) {   // id 1 = laufend, 0 = ein Bild; w = LED
    liveLed = w == 1; liveBis = millis() + (id == 1 ? 4000 : 0);
    if (liveAn || beauftrage(B_LIVE)) web.send(200, "text/plain", "ok");
    else web.send(409, "text/plain", "Geraet arbeitet gerade");
    return;
  }
  // pH-Sonde: geht auch während einer Messung
  if (c == "phan" || c == "phkanal" || c == "phkal" || c == "phreset" || c == "phoff" || c == "phtage") {
    bool k = false;
    if (c == "phan") { k = w == 0 || w == 1; if (k) { ph::c.an = w == 1; if (ph::c.an) ph::starten(); } }
    else if (c == "phkanal") { k = w >= 0 && w <= 3; if (k) { ph::c.kanal = (uint8_t)w; ph::starten(); } }
    else if (c == "phkal") {             // id = Punkt 0/1, w = pH der Pufferlösung; nimmt die aktuelle Spannung
      k = (id == 0 || id == 1) && w >= 1 && w <= 13 && ph::da && isfinite(ph::mv);
      if (k) { ph::Cfg x = ph::c; x.u[id] = ph::mv; x.p[id] = w; k = ph::gueltig(x) || id == 0;
        if (k) { if (id == 1) { x.off = 0; time_t n = time(nullptr); if (n > 1700000000) x.kalZeit = (uint32_t)n; } ph::c = x; } }
    }
    else if (c == "phoff") { k = fabsf(w) <= 5; if (k) ph::c.off = w; }
    else if (c == "phtage") { k = w >= 0 && w <= 365; if (k) ph::c.tage = (uint16_t)w; }
    else { uint8_t an = ph::c.an, kn = ph::c.kanal; uint16_t tg = ph::c.tage; ph::standard(); ph::c.an = an; ph::c.kanal = kn; ph::c.tage = tg; k = true; }   // Kalibrierung zurück
    if (k) sichere(N_PH);
    web.send(k ? 200 : 400, "text/plain", k ? "ok" : "Eingabe ungueltig oder Sonde nicht bereit");
    return;
  }
  if (c == "ranlauf") {                    // Anlaufstoss: w = ms (0 = aus), n = Prozent
    int pz = web.arg("n").toInt();
    if (!(w >= 0 && w <= RUEHR_ANLAUF_MAX_MS) || pz < 1 || pz > 100) { web.send(400, "text/plain", "Anlauf: 0 bis 2 s und 1 bis 100 %"); return; }
    anlauf.ms = (uint16_t)w; anlauf.prozent = (uint16_t)pz; sichere(N_ANLAUF);
    web.send(200, "text/plain", "ok"); return;
  }
  if (c == "ruehrer" || c == "rtempo" || c == "rfreq") {            // geht auch, waehrend eine Pumpe von Hand laeuft
    if (c != "rtempo" && beschaeftigt && !ruehrenErlaubt(aktuell)) { web.send(409, "text/plain", "Geraet arbeitet gerade"); return; }
    if (c == "ruehrer" && (w == 0 || w == 1)) { ruehrHand = w == 1; ruehrer(ruehrHand); web.send(200, "text/plain", "ok"); return; }
    if (c == "rtempo" && w >= 1 && w <= 100) {
      ruehr.prozent = (uint8_t)w; sichere(N_RUEHR);
      if (ruehrAn) ledcWrite(ruehr.pin, ruehr.prozent * 255 / 100);
      web.send(200, "text/plain", "ok"); return;
    }
    if (c == "rfreq" && w >= RUEHR_HZ_MIN && w <= RUEHR_HZ_MAX) {
      ruehrHz = (uint16_t)w; nvs.putUShort("ruehrhz", ruehrHz);
      if (!ledcChangeFrequency(ruehr.pin, ruehrHz, 8)) { web.send(409, "text/plain", "Frequenz laesst sich an diesem GPIO nicht einstellen"); return; }
      if (ruehrAn) ledcWrite(ruehr.pin, ruehr.prozent * 255 / 100);
      web.send(200, "text/plain", "ok"); return;
    }
    web.send(400, "text/plain", "Eingabe ungueltig oder unplausibel"); return;
  }
  if (liveAn) {                                     // alles andere hat Vorrang vor dem Live-Bild
    abbruch = true;
    for (int i = 0; i < 200 && beschaeftigt; i++) delay(10);
  }
  // Reine Einstellungen gehen auch waehrend eines Laufs; dyn und mess gelten dann ab der naechsten Messung
  bool einstellung = c == "dyn" || c == "mess" || c == "plan" || c == "intervall" || c == "max" || c == "rezept" || c == "warn" || c == "abfallmax" || c == "tempo";
  if (beschaeftigt && !einstellung) { web.send(409, "text/plain", "Geraet arbeitet gerade"); return; }

  if (pOk && (c == "kallauf" || c == "mansek" || c == "dauer" || c == "manuell" || c == "testml" || c == "entlueften" || c == "wechsel" || c == "schlauch" || c == "einmessen")) {
    bool ohneKal = c == "kallauf" || c == "mansek" || c == "dauer";  // gleich sagen, was fehlt, statt "ok"
    const char *t = !pumpen::dran[id] ? "Diese Pumpe ist ausgeschaltet. Erst bei ihr \"Pumpe angeschlossen\" einschalten."
      : pumpen::enPin(id) < 0 ? "Diese Pumpe hat keinen Port. Erst einen waehlen."
      : !ohneKal && !cfg.pumpeKal[id] ? "Diese Pumpe ist noch nicht kalibriert. Zum Testen geht die manuelle Steuerung nach Sekunden." : nullptr;
    if (t) { web.send(409, "text/plain", t); return; }
  }
  if (pOk && (((c == "port" || c == "tausch") && w >= 0 && w < (float)pumpen::PORTS && pumpen::PORT[(int)w].pin == ruehr.pin)
           || (c == "dran" && w == 1 && pumpen::enPin(id) == ruehr.pin))) {
    web.send(409, "text/plain", "Dieser Ausgang ist dem Ruehrer zugeordnet. Erst beim Ruehrer einen anderen GPIO waehlen."); return;
  }

  if      (c == "alle")       ok = beauftrage(B_ALLE);
  else if (c == "test")       ok = tOk && beauftrage(B_TEST, id);
  else if (c == "leeren")     ok = beauftrage(B_LEEREN);
  else if (c == "sensor")     ok = beauftrage(B_SENSOR);
  else if (c == "entlueften") ok = pOk && id != P_ABWASSER && beauftrage(B_ENTLUEFTEN, id);
  else if (c == "kallauf")    ok = pOk && w >= 100 && w <= (pumpen::dc[id] ? 600000 : 5000000) && beauftrage(B_PUMPE_KAL, id, (uint32_t)w);
  else if (c == "kalwert") {
    float n = pOk && kalId == id ? (float)kalN : web.arg("n").toFloat();   // gefahrene Schritte gehen vor
    ok = pOk && w > 0.05f && w < 5000 && n >= 100;
    if (ok) { Sperre s; cfg.schritteProMl[id] = n / w; cfg.pumpeKal[id] = true; }
  }
  else if (c == "umkehr" || c == "sanft") {
    ok = pOk && (w == 0 || w == 1);
    if (ok) {
      (c == "umkehr" ? pumpen::motor.umkehr : pumpen::motor.sanft)[id] = w == 1;
      nvs.putBytes("mot1", &pumpen::motor, sizeof pumpen::motor);
    }
  }
  else if (c == "dc") {                   // 1 = DC-Pumpe am Schrittmotor-Treiber, 0 = Schrittmotor; danach neu kalibrieren
    ok = pOk && (w == 0 || w == 1);
    if (ok && pumpen::dc[id] != (w == 1)) {
      kalId = -1;
      Sperre s; pumpen::dc[id] = w == 1; cfg.pumpeKal[id] = false;
      cfg.schritteProMl[id] = pumpen::dc[id] ? 1000 : 5000;   // Startwert: 1 ml/s bzw. 5000 Schritte/ml
      nvs.putBytes("dc1", pumpen::dc, sizeof pumpen::dc);
    }
  }
  else if (c == "tempo" && pOk && pumpen::dc[id]) ok = false;   // DC: Tempo nur über Vref
  else if (c == "tempo") {                // w = ml/min (Pumpe muss kalibriert sein)
    float spm = pOk ? cfg.schritteProMl[id] : 0;
    float h = w * spm / 60.0f;
    if (h > pumpen::HZ_MAX && h < pumpen::HZ_MAX * 1.1f) h = pumpen::HZ_MAX;   // gerundeter Hoechstwert aus der App
    ok = pOk && cfg.pumpeKal[id] && h >= pumpen::HZ_MIN && h <= pumpen::HZ_MAX;
    if (ok) { pumpen::hz[id] = (uint16_t)lroundf(h); sichere(N_HZ); }
  }
  else if (c == "port") {                 // w = Port-Index, -1 = keiner; belegter Port wird getauscht
    int k = (int)w;
    ok = pOk && k >= -1 && k < pumpen::PORTS;
    if (ok) {
      for (int i = 0; i < PUMPEN; i++) if (i != id && k >= 0 && pumpen::port[i] == k) pumpen::port[i] = pumpen::port[id];
      pumpen::port[id] = (int8_t)k;
      pumpen::motorenAus();
      nvs.putBytes("port1", pumpen::port, sizeof pumpen::port);
    }
  }
  else if (c == "tausch") {               // w = Port-Index: am Ausgang w haengt in Wirklichkeit Pumpe id
    int k = (int)w, j = -1;                // Motor, Schlauch und Flasche bleiben am Ausgang, nur die Aufgabe wechselt
    ok = pOk && k >= 0 && k < pumpen::PORTS;
    if (ok && pumpen::port[id] != k) {
      pumpen::motorenAus(); kalId = -1;
      for (int i = 0; i < PUMPEN; i++) if (pumpen::port[i] == k) j = i;
      if (j >= 0) {
        Sperre s;
        std::swap(pumpen::dran[id], pumpen::dran[j]);
        std::swap(pumpen::dc[id], pumpen::dc[j]);
        std::swap(pumpen::hz[id], pumpen::hz[j]);
        std::swap(pumpen::motor.umkehr[id], pumpen::motor.umkehr[j]);
        std::swap(pumpen::motor.sanft[id], pumpen::motor.sanft[j]);
        std::swap(cfg.schritteProMl[id], cfg.schritteProMl[j]);
        std::swap(cfg.pumpeKal[id], cfg.pumpeKal[j]);
        if (PUMPE[id].reagenz && PUMPE[j].reagenz) {
          std::swap(cfg.rest[id], cfg.rest[j]);
          std::swap(beh.groesse[id], beh.groesse[j]);
          std::swap(beh.schlauch[id], beh.schlauch[j]);
          std::swap(beh.leer[id], beh.leer[j]);
          std::swap(zurueck[id], zurueck[j]); nvs.putBytes("rzug", zurueck, sizeof zurueck);
        }
        pumpen::port[j] = pumpen::port[id];
      } else if (pumpen::port[id] >= 0) { Sperre s; cfg.pumpeKal[id] = false; }   // dort haengt ein anderer, unbekannter Motor
      pumpen::port[id] = (int8_t)k;
      nvs.putBytes("dran", pumpen::dran, sizeof pumpen::dran);
      nvs.putBytes("dc1", pumpen::dc, sizeof pumpen::dc);
      nvs.putBytes("hz1", pumpen::hz, sizeof pumpen::hz);
      nvs.putBytes("mot1", &pumpen::motor, sizeof pumpen::motor);
      nvs.putBytes("port1", pumpen::port, sizeof pumpen::port);
    }
  }
  else if (c == "manuell")   ok = pOk && fabsf(w) >= 0.01f && fabsf(w) <= 50 && beauftrage(B_MANUELL, id, (uint32_t)(int32_t)lroundf(w * 1000));
  else if (c == "mansek") {                        // w = Sekunden, negativ = rueckwaerts; auch unkalibriert
    int sek = abs((int)w);
    ok = pOk && sek >= 1 && sek <= 120 && beauftrage(B_HANDSEK, id, (uint32_t)sek << 1 | (w < 0));
  }
  else if (c == "dauer")    ok = pOk && (w == 1 || w == -1) && beauftrage(B_HANDSEK, id, DAUER_MAX_S << 1 | (w < 0));   // bis STOPP
  else if (c == "porttest") ok = id >= 0 && id < pumpen::PORTS && (w == 0 || w == 1) && beauftrage(B_PORT, id, (uint32_t)w);
  else if (c == "rpin") {
    ok = ruehrPinFrei((int)w) && (int)w != leds::c.pin;
    if (ok) { if (ruehr.pin != (int)w) ruehrUmstecken((uint8_t)w); nvs.putBytes("ruehr1", &ruehr, sizeof ruehr); }
  }
  else if (c == "testml")    ok = pOk && w >= 0.01f && w <= 20 && beauftrage(B_TESTML, id, (uint32_t)lroundf(w * 1000));
  else if (c == "enpol") {
    ok = w == 0 || w == 1;
    if (ok) { pumpen::enHigh = w == 1; pumpen::motorenAus(); nvs.putBool("enp", pumpen::enHigh); }
  }
  else if (c == "dran") {
    ok = pOk && (w == 0 || w == 1);
    if (ok) { pumpen::dran[id] = w == 1; nvs.putBytes("dran", pumpen::dran, sizeof pumpen::dran); }
  }
  else if (c == "voll")      { ok = pOk; if (ok) { Sperre s; cfg.rest[id] = beh.groesse[id]; } }
  else if (c == "groesse")   { ok = pOk && w >= 20 && w <= 2000; if (ok) { Sperre s; beh.groesse[id] = w; cfg.rest[id] = min(cfg.rest[id], w); } }
  else if (c == "warn")      { ok = w >= 1 && w <= 90; if (ok) { Sperre s; beh.warnProzent = w; } }
  else if (c == "abfallmax") { ok = w >= 100 && w <= 20000; if (ok) { Sperre s; beh.abfallMax = w; } }
  else if (c == "abfallleer") { ok = true; Sperre s; beh.abfall = 0; }
  else if (c == "beckennull") { ok = true; Sperre s; beh.becken = 0; }
  else if (c == "wechsel")     ok = pOk && PUMPE[id].reagenz && (w == 0 || (w >= 5 && w <= 120)) && beauftrage(B_WECHSEL, id, (uint32_t)w);
  else if (c == "schlauch")    ok = pOk && PUMPE[id].reagenz && (w == 0 || w == 1) && beauftrage(B_SCHLAUCH, id, (uint32_t)w);
  else if (c == "einmessen")   ok = pOk && (PUMPE[id].reagenz || id == P_PROBE) && beauftrage(B_EINMESSEN, id);
  else if (c == "ref")         ok = tOk && kalibriereTest(id, w);
  else if (c == "max")       {
    float platz = 0;
    if (tOk) { float d[dyn::FELDER]; dynStand(d); platz = min(platzMl(mes, id), platzMl(messStand(), id, d)); }
    ok = tOk && w >= 0.5f && w <= platz;
    if (ok) { Sperre s; cfg.maxMl[id] = w; }
  }
  else if (c == "intervall") {             // alle drei Tests gleich (alte Weboberflaeche)
    ok = w >= 0 && w <= 168;
    if (ok) { Sperre s; cfg.intervallH = (uint16_t)w; for (int i = 0; i < TESTS; i++) zp.h[i] = (uint16_t)w; } sichere(N_PLAN);
  }
  else if (c == "plan") {                  // Intervall eines Tests in Stunden, 0 = aus
    ok = tOk && w >= 0 && w <= 720;
    if (ok) { zp.h[id] = (uint16_t)w; sichere(N_PLAN); }
  }
  else if (c == "leitungvoll") {           // Nutzer sieht: die Titrierleitung ist bis zum Schlauchende voll
    ok = pOk && titrierLeitung((uint8_t)id);
    if (ok) { merkeZurueck((uint8_t)id, 0); Sperre s; beh.leer[id] = false; }
  }
  else if (c == "smartkal") { String n = web.arg("n"); n.replace(',', '.'); ok = smartKal(w, n.toFloat()); }   // w = wahrer KH, n = gemessener
  else if (c == "rezept") {                // Notiz; Steuerzeichen werden zu Leerzeichen
    String t = web.arg("text"); for (unsigned i = 0; i < t.length(); i++) if ((uint8_t)t[i] < 32) t.setCharAt(i, ' ');
    ok = t.length() < sizeof dyn::rezept;
    if (ok) { { Sperre s; strlcpy(dyn::rezept, t.c_str(), sizeof dyn::rezept); } sichere(N_REZEPT); }
  }
  else if (c == "dyn") {                   // beliebige Felder aus dyn::D; alles oder nichts
    float neu[dyn::FELDER]; dynStand(neu);
    bool da[dyn::FELDER] = {}, eins = false;
    for (int i = 0; i < dyn::FELDER; i++) if (web.hasArg(dyn::D[i].key) && web.arg(dyn::D[i].key).length()) {
      String t = web.arg(dyn::D[i].key); t.replace(',', '.'); neu[i] = t.toFloat(); da[i] = eins = true;
    }
    ok = eins && dyn::gueltig(neu) && messGueltig(messStand(), neu) && zeitGueltig(zeitStand(), neu);   // Restwasser kann den Platz im Roehrchen sprengen
    if (ok) {
      for (int i = 0; i < dyn::FELDER; i++) if (da[i]) { vormerk.feld[i] = true; vormerk.v[i] = neu[i]; }
      vormerk.dynDa = true;
      vormerkUebernehmen();
    }
  }
  else if (c == "mess" || c == "messreset") {   // Messeinstellungen; id = Test, 9 = nur allgemeine
    MessCfg m = messStand(); ZeitCfg z = zeitStand();
    float d[dyn::FELDER]; dynStand(d);
    if (c == "messreset") { messStandard(); m = mes; z = ZEIT_STANDARD; ok = true;
      { Sperre s; for (int i = 0; i < dyn::LEITUNG; i++) dyn::v[i] = dyn::D[i].std; dyn::v[dyn::RUECK] = dyn::D[dyn::RUECK].std; dyn::v[dyn::DURCH] = dyn::D[dyn::DURCH].std; }     // Leitung, Konzentration und Offsets bleiben
      dynStand(d); nvs.putBytes("dyn1", dyn::v, sizeof dyn::v); }
    else {
      ok = tOk || id == 9;
      auto da = [](const char *k) { return web.hasArg(k) && web.arg(k).length() > 0; };
      auto f = [](const char *k) { String v = web.arg(k); v.replace(',', '.'); return v.toFloat(); };
      if (ok && tOk) {
        MessTest &t = m.t[id];
        if (da("smin")) t.schrittMin = f("smin");
        if (da("smax")) t.schrittMax = f("smax");
        if (da("vorlauf")) t.vorlauf = f("vorlauf") / 100;
        if (da("umschlag")) t.minAenderung = f("umschlag");
        if (da("puffer")) t.pufferMl = f("puffer");
        if (da("indikator")) t.indikatorMl = f("indikator");
      }
      if (ok) {
        if (da("probe")) m.probeMl = f("probe");
        if (da("spuelv")) m.spuelVor = (uint8_t)f("spuelv");
        if (da("spueln")) m.spuelNach = (uint8_t)f("spueln");
        if (da("spuelkh")) z.spuelKh = f("spuelkh");
        if (da("spuelcm")) z.spuelCaMg = f("spuelcm");
        if (da("vorleer")) z.vorLeer = f("vorleer");
        if (da("endleer")) z.endLeer = f("endleer");
        if (da("spuelr")) z.spuelRuehrS = f("spuelr");
        if (da("nachlauf")) z.abpump = 1 + f("nachlauf") / 100;
        if (da("misch")) m.mischMs = (uint16_t)(f("misch") * 1000);
        if (da("ruhe")) m.beruhigMs = (uint16_t)(f("ruhe") * 1000);
        if (da("pruehr")) m.pufferRuehrMs = (uint16_t)(f("pruehr") * 1000);
      }
    }
    ok = ok && messGueltig(m, d) && zeitGueltig(z, d);
    if (ok) {
      vormerk.m = m; vormerk.z = z; vormerk.messDa = true;
      vormerkUebernehmen();
    }
  }
  else if (c.startsWith("led")) {
    leds::Cfg x = leds::c;
    if (c == "ledtest") { ok = tOk && leds::c.pin >= 0; if (ok) leds::test(id); }
    else {
      if (c == "ledpin") x.pin = (int8_t)w;
      else if (c == "ledn") {
        x.n = (uint16_t)w;
        for (int i = 0; i < TESTS; i++) { if (x.bis[i] > x.n) x.bis[i] = x.n; if (x.von[i] > x.bis[i]) x.von[i] = x.bis[i]; }
      }
      else if (c == "ledhell") x.hell = (uint8_t)constrain((int)w, 0, 255);
      else if (c == "ledan") x.an = w == 1;
      else if (c == "ledbereich" && tOk) { x.von[id] = (uint16_t)w; x.bis[id] = (uint16_t)web.arg("b").toInt(); }
      else if (c == "ledfarbe" && tOk) x.farbe[id] = (uint32_t)web.arg("w").toInt() & 0xFFFFFF;
      ok = (c != "ledbereich" && c != "ledfarbe") || tOk;
      ok = ok && leds::gueltig(x) && !(c == "ledpin" && x.pin == ruehr.pin) && w >= 0 - (c == "ledpin");
      if (ok) {
        if (x.pin != leds::c.pin || x.n != leds::c.n) leds::schreibe(-1);   // alte LEDs ausschalten
        leds::c = x; leds::speichern();
      }
    }
  }
  else if (c == "wlan") {
    if (web.arg("ssid").length() && !netz::testT0) {
      web.send(200, "text/plain", "ok");
      netz::teste(web.arg("ssid"), web.arg("pass"));
      return;
    }
  }
  if (ok) sichere(N_CFG);
  if (ok) web.send(200, "text/plain", "ok");
  else web.send(400, "text/plain", "Eingabe ungueltig oder unplausibel");
}

// Eine Titrationskurve: p = [Zeit s, ml, Farbwert, Kanal 1, Kanal 2, ...]. Stueckweise
// gesendet, damit kein grosser zusammenhaengender Speicher noetig ist.
static void sendeKurve() {
  int id = web.arg("id").toInt();
  if (id < 0 || id >= TESTS) { web.send(400, "text/plain", "id 0..2"); return; }
  Kurve &q = kurven[id];
  KKopf k; { Sperre s; k = q.k; }
  const Kanal *l; int nk = Kurve::kanaele(k.typ, l);
  char b[220];
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
  web.send(200, "application/json", "");
  snprintf(b, sizeof b, "{\"id\":%d,\"zustand\":%u,\"start\":%lu,\"end\":%.3f,\"kan\":[", id, k.zustand, (unsigned long)k.start, k.endMl);
  String j; j.reserve(1500); j = b;
  for (int i = 0; i < nk; i++) { snprintf(b, sizeof b, "%s[\"%s\",%u]", i ? "," : "", l[i].name, l[i].nm); j += b; }
  j += "],\"p\":[";
  for (int i = 0; i < k.n; i++) {
    KPunkt x; { Sperre s; if (q.k.n < k.n) break; x = q.p[i]; }     // inzwischen neu gestartet
    int m = snprintf(b, sizeof b, "%s[%.1f,%.3f,%.4f", i ? "," : "", x.zeit / 10.0f, x.ml / 1000.0f, x.r / 10000.0f);
    for (int c = 0; c < nk; c++) m += snprintf(b + m, sizeof b - m, ",%u", x.k[c]);
    j += b; j += ']';
    if (j.length() > 1200) { stueck(j); if (!web.client().connected()) return; }
  }
  j += "]}";
  stueck(j);
  web.sendContent("");
}

static void sendeSpektrum() {
  auto x = bild; { Sperre s; x = bild; }
  const Kanal *l; int nk = Kurve::kanaele(sensor.typ(), l);
  float f = sensor.faktor(x.gain);
  char b[160];
  snprintf(b, sizeof b, "{\"nr\":%lu,\"sensor\":\"%s\",\"gain\":%.1f,\"t\":50,\"led\":%s,\"voll\":%s,\"k\":[",
           (unsigned long)x.nr, sensor.name, f, x.led ? "true" : "false", x.voll ? "true" : "false");
  String j; j.reserve(700); j = b;
  for (int i = 0; i < nk; i++) { snprintf(b, sizeof b, "%s[\"%s\",%u,%.3f]", i ? "," : "", l[i].name, l[i].nm, x.roh[l[i].idx] / f); j += b; }
  j += "]}";
  web.send(200, "application/json", j);
}

static void webStart() {
  web.on("/api/spektrum", HTTP_GET, sendeSpektrum);
  web.on("/", HTTP_GET, [] { web.send_P(200, "text/html", SEITE); });
  web.on("/api/status", HTTP_GET, sendeStatus);
  web.on("/api/kurve", HTTP_GET, sendeKurve);
  web.on("/api/ph", HTTP_GET, [] { String j; j.reserve(web.hasArg("h") ? 1900 : 300); ph::json(j, web.hasArg("h")); web.send(200, "application/json", j); });
  web.on("/api/befehl", HTTP_POST, befehl);
  Serial.printf("Firmware %s %s\n", FW_VERSION, KENNUNG);
  static const char *kopf[] = { "Origin" };
  web.collectHeaders(kopf, 1);
  web.on("/update", HTTP_POST, [] { ota::antwort(web); }, [] { ota::empfang(web); });
  web.begin();
}
