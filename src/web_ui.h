#pragma once
// Weboberfläche des Frostfutter-Automaten (wird direkt aus dem Flash ausgeliefert)

static const char MANIFEST_JSON[] = R"JSON({
 "name":"Frostfutter-Automat","short_name":"Frostfutter","start_url":"/","display":"standalone",
 "background_color":"#0f1720","theme_color":"#0f1720",
 "icons":[{"src":"/icon.svg","sizes":"any","type":"image/svg+xml","purpose":"any"}]
})JSON";

static const char ICON_SVG[] = R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><rect width="64" height="64" rx="14" fill="#13324a"/><g stroke="#7fd3ff" stroke-width="4" stroke-linecap="round"><line x1="32" y1="10" x2="32" y2="54"/><line x1="13" y1="21" x2="51" y2="43"/><line x1="13" y1="43" x2="51" y2="21"/></g><circle cx="32" cy="32" r="6" fill="#ffb347"/></svg>)SVG";

static const char INDEX_HTML[] = R"HTML(<!DOCTYPE html>
<html lang="de"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0f1720">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="Frostfutter">
<link rel="manifest" href="/manifest.json">
<link rel="icon" href="/icon.svg">
<link rel="apple-touch-icon" href="/icon.svg">
<title>Frostfutter-Automat</title>
<style>
:root{--bg:#0f1720;--card:#17222e;--card2:#1e2c3a;--txt:#e6edf3;--mut:#8da2b5;--acc:#3fa9f5;--ok:#3ccf7a;--warn:#f0b43c;--bad:#f0565a;--r:14px}
*{box-sizing:border-box}
html,body{margin:0;background:var(--bg);color:var(--txt);font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
header{position:sticky;top:0;z-index:5;background:#0b121a;padding:10px 14px calc(10px) 14px;padding-top:max(10px,env(safe-area-inset-top));display:flex;align-items:center;gap:10px;border-bottom:1px solid #1f2d3b}
header h1{font-size:17px;margin:0;flex:1;display:flex;align-items:center;gap:8px}
header img{width:26px;height:26px}
#clock{color:var(--mut);font-size:13px;font-variant-numeric:tabular-nums}
.dot{width:10px;height:10px;border-radius:50%;background:var(--bad);display:inline-block}
.dot.on{background:var(--ok)}
nav{display:flex;gap:4px;overflow-x:auto;padding:8px 10px;background:#0b121a;position:sticky;top:47px;z-index:4;scrollbar-width:none}
nav::-webkit-scrollbar{display:none}
nav button{flex:0 0 auto;background:transparent;color:var(--mut);border:0;padding:8px 12px;border-radius:20px;font-size:14px;cursor:pointer}
nav button.act{background:var(--acc);color:#fff}
main{max-width:980px;margin:0 auto;padding:12px 12px 90px}
section{display:none}section.act{display:block}
.grid{display:grid;gap:12px;grid-template-columns:repeat(auto-fill,minmax(290px,1fr))}
.card{background:var(--card);border-radius:var(--r);padding:14px;margin-bottom:12px}
.card h2{font-size:15px;margin:0 0 10px;color:#cfe3f5;display:flex;align-items:center;gap:8px}
.card h3{font-size:14px;margin:12px 0 6px;color:var(--mut)}
.row{display:flex;align-items:center;gap:10px;margin:8px 0;flex-wrap:wrap}
.row label,.lbl{flex:1 1 150px;color:var(--mut);font-size:14px}
.row>input,.row>select,.row>.in{flex:1 1 140px;min-width:0}
input,select{background:var(--card2);color:var(--txt);border:1px solid #2b3d4f;border-radius:10px;padding:9px 10px;font-size:15px;width:100%}
input[type=checkbox]{width:22px;height:22px;flex:0 0 auto;accent-color:var(--acc)}
input[type=range]{padding:0;accent-color:var(--acc)}
input[type=color]{padding:2px;height:40px}
.unit{color:var(--mut);font-size:13px;min-width:28px}
.in{display:flex;align-items:center;gap:6px}
button.b{background:var(--card2);color:var(--txt);border:1px solid #2f4357;border-radius:10px;padding:10px 14px;font-size:15px;cursor:pointer}
button.b:active{transform:scale(.97)}
button.p{background:var(--acc);border-color:var(--acc);color:#fff}
button.g{background:#1d6b42;border-color:#1d6b42}
button.r{background:#8e2a2d;border-color:#8e2a2d}
.btns{display:flex;gap:8px;flex-wrap:wrap;margin-top:10px}
.btns .b{flex:1 1 auto}
.big{font-size:28px;font-weight:600;font-variant-numeric:tabular-nums}
.mut{color:var(--mut);font-size:13px}
.bar{height:10px;background:var(--card2);border-radius:6px;overflow:hidden;margin:8px 0}
.bar>i{display:block;height:100%;background:var(--acc);width:0;transition:width .4s}
.kv{display:grid;grid-template-columns:1fr auto;gap:6px 12px;font-size:14px}
.kv b{font-weight:600;text-align:right;font-variant-numeric:tabular-nums}
.temps{display:grid;grid-template-columns:repeat(auto-fill,minmax(130px,1fr));gap:10px}
.temp{background:var(--card2);border-radius:12px;padding:10px}
.temp .v{font-size:24px;font-weight:600}
.temp.al{outline:2px solid var(--bad)}
.days{display:flex;gap:3px;flex-wrap:wrap}
.days label{display:flex;flex-direction:column;align-items:center;font-size:11px;color:var(--mut);flex:0 0 auto}
.days input{width:18px;height:18px}
.sched{background:var(--card2);border-radius:12px;padding:10px;margin:8px 0;display:grid;grid-template-columns:auto 1fr 1fr;gap:8px;align-items:center}
.sched .days{grid-column:1/-1}
.badge{font-size:12px;padding:2px 8px;border-radius:10px;background:var(--card2);color:var(--mut)}
.badge.ok{background:#1d4d33;color:#9ff0c0}.badge.warn{background:#5a4416;color:#ffd98a}.badge.bad{background:#5a1d20;color:#ffb3b5}
.alert{background:#5a1d20;color:#ffd0d1;padding:10px 14px;border-radius:12px;margin-bottom:12px;display:none}
.info{background:#13324a;color:#bfe3ff;padding:10px 12px;border-radius:10px;font-size:13px;margin:8px 0}
.warnbox{background:#4a3913;color:#ffe2a8;padding:10px 12px;border-radius:10px;font-size:13px;margin:8px 0}
pre.sch{background:var(--card2);padding:10px;border-radius:10px;font-size:12px;overflow:auto;color:#bcd}
#toast{position:fixed;left:50%;bottom:24px;transform:translateX(-50%) translateY(120px);visibility:hidden;background:#24364a;color:#fff;padding:12px 18px;border-radius:12px;box-shadow:0 6px 24px #0008;transition:transform .3s;z-index:9;max-width:92vw}
#toast.show{transform:translateX(-50%) translateY(0);visibility:visible}
#reboot{display:none}
.motor{display:flex;align-items:center;gap:10px}
.mbar{flex:1;height:14px;background:var(--card2);border-radius:7px;position:relative;overflow:hidden}
.mbar i{position:absolute;top:0;bottom:0;left:50%;background:var(--acc)}
.mbar:after{content:"";position:absolute;left:50%;top:0;bottom:0;width:1px;background:#567}
.seg{display:flex;background:var(--card2);border-radius:10px;padding:3px;gap:3px;flex:1 1 200px}
.seg label{flex:1;text-align:center;padding:7px 4px;border-radius:8px;cursor:pointer;color:var(--mut);font-size:14px}
.seg input{display:none}
.seg input:checked+span{color:#fff}
.seg label:has(input:checked){background:var(--acc);color:#fff}
.pinwarn{color:var(--warn);font-size:12px}
table.pins{width:100%;border-collapse:collapse}
table.pins td{padding:6px 4px;border-bottom:1px solid #223242;vertical-align:middle}
table.pins td:first-child{color:var(--mut);font-size:14px}
</style></head><body>
<header><h1><img src="/icon.svg" alt="">Frostfutter-Automat</h1><span id="clock"></span><span class="dot" id="conn" title="Verbindung"></span></header>
<nav id="tabs">
 <button data-t="home" class="act">Übersicht</button>
 <button data-t="dose">Dosierung</button>
 <button data-t="stir">Rührer</button>
 <button data-t="pump">Pumpe</button>
 <button data-t="ntc">Temperatur</button>
 <button data-t="led">LEDs</button>
 <button data-t="gpio">GPIO</button>
 <button data-t="sys">System</button>
</nav>
<main>
<div class="alert" id="alarm"></div>
<div class="warnbox" id="reboot">Einige Änderungen (Pins/WLAN/PWM-Frequenz) werden erst nach einem Neustart aktiv. <button class="b p" onclick="cmd({cmd:'reboot'});toast('Neustart...')">Jetzt neu starten</button></div>

<!-- ============================================================ ÜBERSICHT -->
<section id="t-home" class="act">
<div class="grid">
 <div class="card">
  <h2>Status <span class="badge" id="phB">Bereit</span></h2>
  <div class="big" id="phT">Bereit</div>
  <div class="bar"><i id="phBar"></i></div>
  <div class="mut" id="phInfo">&nbsp;</div>
  <div class="row"><label>Menge</label><div class="in"><input type="number" id="qMl" step="0.1" min="0.1"><span class="unit">ml</span></div></div>
  <div class="btns"><button class="b g" onclick="cmd({cmd:'dose',ml:+$('#qMl').value})">Jetzt dosieren</button><button class="b r" onclick="cmd({cmd:'abort'})">Stopp / Abbrechen</button></div>
 </div>
 <div class="card">
  <h2>Futtervorrat <span class="badge" id="resB"></span></h2>
  <div class="big"><span id="resV">–</span> <span class="mut">/ <span id="resC">–</span> ml</span></div>
  <div class="bar"><i id="resBar"></i></div>
  <div class="kv">
   <span>Heute dosiert</span><b id="today">–</b>
   <span>Letzte Dosierung</span><b id="last">–</b>
   <span>Nächste Dosierung</span><b id="next">–</b>
   <span>Dosierungen gesamt</span><b id="total">–</b>
  </div>
  <div class="btns"><button class="b" onclick="refill()">Nachgefüllt</button></div>
 </div>
 <div class="card">
  <h2>Temperaturen</h2>
  <div class="temps" id="temps"></div>
  <div class="mut" id="thermoS" style="margin-top:8px"></div>
 </div>
 <div class="card">
  <h2>Antriebe</h2>
  <div class="lbl">Rührer</div><div class="motor"><div class="mbar"><i id="stirBar"></i></div><b id="stirV" style="min-width:60px;text-align:right">0 %</b></div>
  <div class="lbl" style="margin-top:10px">Dosierpumpe</div><div class="motor"><div class="mbar"><i id="pumpBar"></i></div><b id="pumpV" style="min-width:60px;text-align:right">0 %</b></div>
  <div class="btns"><button class="b" onclick="cmd({cmd:'stir',speed:C.dose.preStirSpeed,dir:0,sec:10})">10 s rühren</button><button class="b" onclick="cmd({cmd:'stirAuto'})">Rührer Automatik</button></div>
 </div>
</div>
</section>

<!-- ============================================================ DOSIERUNG -->
<section id="t-dose">
<div class="grid">
 <div class="card">
  <h2>Dosierablauf</h2>
  <div class="info">Vor jeder Dosierung wird der Rührer für die eingestellte Zeit eingeschaltet, damit das Futter kurz vorher durchgemischt ist. Danach (optional Pause) pumpt die Pumpe die Menge.</div>
  <div class="row"><label>Rühren vor Dosierung</label><div class="in"><input type="number" data-k="dose.preStirSec" min="0" step="1"><span class="unit">s</span></div></div>
  <div class="row"><label>Rührgeschwindigkeit</label><div class="in"><input type="number" data-k="dose.preStirSpeed" min="0" max="100"><span class="unit">%</span></div></div>
  <div class="row"><label>Rührrichtung</label><select data-k="dose.preStirDir" data-n><option value="0">Vorwärts</option><option value="1">Rückwärts</option><option value="2">Wechselnd</option></select></div>
  <div class="row"><label>Pause nach Rühren</label><div class="in"><input type="number" data-k="dose.settleSec" min="0" step="0.5"><span class="unit">s</span></div></div>
  <div class="row"><label>Rührer läuft während Pumpen weiter</label><input type="checkbox" data-k="dose.stirDuring"></div>
  <div class="row"><label>Standardmenge (Button/Taster)</label><div class="in"><input type="number" data-k="dose.defaultMl" min="0.1" step="0.1"><span class="unit">ml</span></div></div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
 </div>
 <div class="card">
  <h2>Futtervorrat</h2>
  <div class="row"><label>Behältervolumen</label><div class="in"><input type="number" data-k="dose.reservoirMl" min="0" step="1"><span class="unit">ml</span></div></div>
  <div class="row"><label>Warnung unter</label><div class="in"><input type="number" data-k="dose.warnMl" min="0" step="1"><span class="unit">ml</span></div></div>
  <div class="btns"><button class="b p" data-save>Speichern</button><button class="b" onclick="refill()">Nachgefüllt (voll)</button></div>
  <div class="btns"><button class="b" onclick="if(confirm('Zähler zurücksetzen?'))cmd({cmd:'resetStats'})">Zähler zurücksetzen</button></div>
 </div>
</div>
<div class="card">
 <h2>Zeitplan</h2>
 <div class="mut">Bis zu 8 Fütterungszeiten. Uhrzeit kommt per NTP aus dem Internet (Zeitzone unter „System“).</div>
 <div id="schedList"></div>
 <div class="btns"><button class="b p" data-save>Zeitplan speichern</button></div>
</div>
</section>

<!-- ============================================================ RÜHRER -->
<section id="t-stir">
<div class="grid">
 <div class="card">
  <h2>Rührer manuell</h2>
  <div class="motor"><div class="mbar"><i id="stirBar2"></i></div><b id="stirV2" style="min-width:60px;text-align:right">0 %</b></div>
  <div class="row"><label>Geschwindigkeit <b id="msSpV">60</b> %</label><input type="range" id="msSp" min="0" max="100" value="60" oninput="$('#msSpV').textContent=this.value"></div>
  <div class="row"><span class="lbl">Richtung</span><div class="seg"><label><input type="radio" name="msDir" value="0" checked><span>Vorwärts</span></label><label><input type="radio" name="msDir" value="1"><span>Rückwärts</span></label><label><input type="radio" name="msDir" value="2"><span>Wechselnd</span></label></div></div>
  <div class="row"><label>Dauer (0 = bis Stopp)</label><div class="in"><input type="number" id="msSec" value="0" min="0"><span class="unit">s</span></div></div>
  <div class="btns"><button class="b g" onclick="stirStart()">Start</button><button class="b r" onclick="cmd({cmd:'stirStop'})">Stopp</button><button class="b" onclick="cmd({cmd:'stirAuto'})">Automatik</button></div>
  <div class="mut" id="stirMode" style="margin-top:6px"></div>
 </div>
 <div class="card">
  <h2>Rührer Automatik (unabhängig von der Pumpe)</h2>
  <div class="row"><label>Betriebsart</label><select data-k="stir.mode" data-n><option value="0">Aus</option><option value="1">Dauerbetrieb</option><option value="2">Intervall</option></select></div>
  <div class="row"><label>Geschwindigkeit</label><div class="in"><input type="number" data-k="stir.speed" min="0" max="100"><span class="unit">%</span></div></div>
  <div class="row"><label>Richtung</label><select data-k="stir.dir" data-n><option value="0">Vorwärts</option><option value="1">Rückwärts</option><option value="2">Wechselnd</option></select></div>
  <div class="row"><label>Richtungswechsel alle</label><div class="in"><input type="number" data-k="stir.altSec" min="1"><span class="unit">s</span></div></div>
  <div class="row"><label>Intervall: an</label><div class="in"><input type="number" data-k="stir.onSec" min="1"><span class="unit">s</span></div></div>
  <div class="row"><label>Intervall: aus</label><div class="in"><input type="number" data-k="stir.offSec" min="1"><span class="unit">s</span></div></div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
 </div>
 <div class="card">
  <h2>Motor-Einstellungen Rührer</h2>
  <div class="row"><label>Drehrichtung umkehren</label><input type="checkbox" data-k="stir.invert"></div>
  <div class="row"><label>Anlaufschwelle (min. PWM)</label><div class="in"><input type="number" data-k="stir.minDuty" min="0" max="99"><span class="unit">%</span></div></div>
  <div class="row"><label>Sanftanlauf 0→100 %</label><div class="in"><input type="number" data-k="stir.rampMs" min="0" max="10000" step="50"><span class="unit">ms</span></div></div>
  <div class="row"><label>PWM-Frequenz</label><div class="in"><input type="number" data-k="stir.freq" min="100" max="40000"><span class="unit">Hz</span></div></div>
  <div class="mut">Tipp: L293D/L298N 1–5 kHz (Standard 2 kHz). 20 kHz = unhörbar, nur für DRV8833/TB6612/BTS7960. Frequenzänderung erfordert Neustart.</div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
 </div>
</div>
</section>

<!-- ============================================================ PUMPE -->
<section id="t-pump">
<div class="grid">
 <div class="card">
  <h2>Pumpe manuell</h2>
  <div class="motor"><div class="mbar"><i id="pumpBar2"></i></div><b id="pumpV2" style="min-width:60px;text-align:right">0 %</b></div>
  <div class="row"><label>Geschwindigkeit <b id="mpSpV">100</b> %</label><input type="range" id="mpSp" min="1" max="100" value="100" oninput="$('#mpSpV').textContent=this.value"></div>
  <div class="row"><span class="lbl">Richtung</span><div class="seg"><label><input type="radio" name="mpDir" value="0" checked><span>Vorwärts</span></label><label><input type="radio" name="mpDir" value="1"><span>Rückwärts</span></label></div></div>
  <div class="row"><label>Dauer (0 = bis Stopp, max. 10 min)</label><div class="in"><input type="number" id="mpSec" value="5" min="0"><span class="unit">s</span></div></div>
  <div class="btns"><button class="b g" onclick="pumpStart()">Start</button><button class="b r" onclick="cmd({cmd:'pumpStop'})">Stopp</button></div>
  <div class="mut">Zum Befüllen/Entlüften des Schlauchs. Wird nicht vom Vorrat abgezogen.</div>
 </div>
 <div class="card" id="calF">
  <h2>Kalibrierung vorwärts <span class="badge" id="calFB"></span></h2>
  <div class="info">1. Schlauch füllen. 2. Messbecher unter den Auslass. 3. Kalibrierlauf starten. 4. Gepumpte Menge messen (z.B. Spritze/Waage: 1 g ≈ 1 ml) und eintragen.</div>
  <div class="row"><label>Laufzeit</label><div class="in"><input type="number" class="calSec" min="1" step="1"><span class="unit">s</span></div></div>
  <div class="btns"><button class="b g" onclick="calStart(0)">Kalibrierlauf starten</button><button class="b r" onclick="cmd({cmd:'pumpStop'})">Stopp</button></div>
  <div class="row"><label>Gemessene Menge</label><div class="in"><input type="number" class="calMl" min="0" step="0.1"><span class="unit">ml</span></div></div>
  <div class="btns"><button class="b p" onclick="calSave(0)">Kalibrierung speichern</button></div>
  <div class="mut calRes"></div>
 </div>
 <div class="card" id="calR">
  <h2>Kalibrierung rückwärts <span class="badge" id="calRB"></span></h2>
  <div class="info">Wird für das Rücksaugen benötigt. Gleiches Vorgehen: Schlauch am Behälter-Ende in den Messbecher, Pumpe läuft rückwärts.</div>
  <div class="row"><label>Laufzeit</label><div class="in"><input type="number" class="calSec" min="1" step="1"><span class="unit">s</span></div></div>
  <div class="btns"><button class="b g" onclick="calStart(1)">Kalibrierlauf starten</button><button class="b r" onclick="cmd({cmd:'pumpStop'})">Stopp</button></div>
  <div class="row"><label>Gemessene Menge</label><div class="in"><input type="number" class="calMl" min="0" step="0.1"><span class="unit">ml</span></div></div>
  <div class="btns"><button class="b p" onclick="calSave(1)">Kalibrierung speichern</button></div>
  <div class="mut calRes"></div>
 </div>
 <div class="card">
  <h2>Pumpen-Einstellungen</h2>
  <div class="row"><label>Geschwindigkeit beim Dosieren</label><div class="in"><input type="number" data-k="pump.speed" min="1" max="100"><span class="unit">%</span></div></div>
  <div class="warnbox">Die Kalibrierung gilt für genau diese Geschwindigkeit. Nach Änderung bitte neu kalibrieren.</div>
  <div class="row"><label>Förderrate vorwärts</label><div class="in"><input type="number" data-k="pump.mlsFwd" min="0" step="0.0001"><span class="unit">ml/s</span></div></div>
  <div class="row"><label>Förderrate rückwärts</label><div class="in"><input type="number" data-k="pump.mlsRev" min="0" step="0.0001"><span class="unit">ml/s</span></div></div>
  <div class="row"><label>Rücksaugen nach Dosierung</label><div class="in"><input type="number" data-k="pump.retractMl" min="0" step="0.1"><span class="unit">ml</span></div></div>
  <div class="mut">Saugt den Schlauch nach dem Dosieren leer (kein Nachtropfen / kein Futter im Schlauch). Die Menge wird bei der nächsten Dosierung automatisch wieder vorgepumpt.</div>
  <div class="row"><label>Max. Menge pro Dosierung</label><div class="in"><input type="number" data-k="pump.maxDoseMl" min="0.1" step="0.1"><span class="unit">ml</span></div></div>
  <h3>Motor</h3>
  <div class="row"><label>Drehrichtung umkehren</label><input type="checkbox" data-k="pump.invert"></div>
  <div class="row"><label>Anlaufschwelle (min. PWM)</label><div class="in"><input type="number" data-k="pump.minDuty" min="0" max="99"><span class="unit">%</span></div></div>
  <div class="row"><label>Sanftanlauf 0→100 %</label><div class="in"><input type="number" data-k="pump.rampMs" min="0" max="10000" step="50"><span class="unit">ms</span></div></div>
  <div class="row"><label>PWM-Frequenz</label><div class="in"><input type="number" data-k="pump.freq" min="100" max="40000"><span class="unit">Hz</span></div></div>
  <div class="mut">Für genaue Dosierung Sanftanlauf bei 0 lassen.</div>
  <div class="btns"><button class="b p" data-save>Speichern</button><button class="b" onclick="cmd({cmd:'resetLine'})">Schlauch gilt als gefüllt</button></div>
 </div>
</div>
</section>

<!-- ============================================================ TEMPERATUR -->
<section id="t-ntc">
<div class="card">
 <h2>NTC – allgemein</h2>
 <pre class="sch">A „NTC gegen GND“ (Standard):
3,3V ─ Festwiderstand ─┬─ GPIO
                       └─ NTC ─ GND

B „NTC gegen 3,3 V“:
3,3V ─ NTC ─┬─ GPIO
            └─ Festwiderstand ─ GND</pre>
 <div class="info">Nur ADC1-Pins verwenden (GPIO 32–39), ADC2 funktioniert bei aktivem WLAN nicht. Festwiderstand ≈ NTC-Widerstand im Arbeitsbereich wählen (bei 10k-NTC im Gefrierbereich z.B. 22k–33k für mehr Auflösung). Optional 100 nF vom GPIO nach GND gegen Rauschen.</div>
 <div class="row"><label>Teilerspannung</label><div class="in"><input type="number" data-k="ntc.vccMv" min="1000" max="5500"><span class="unit">mV</span></div></div>
 <div class="row"><label>Messungen mitteln</label><input type="number" data-k="ntc.samples" min="1" max="64"></div>
 <div class="btns"><button class="b p" data-save>Speichern</button></div>
</div>
<div class="grid" id="ntcList"></div>
<div class="card">
 <h2>Thermostat-Ausgang (optional)</h2>
 <div class="mut">Schaltet einen GPIO (Relais, Lüfter, Peltier-MOSFET) abhängig von einem Fühler. Pin unter „GPIO“ festlegen. Bei Fühlerfehler wird der Ausgang abgeschaltet.</div>
 <div class="row"><label>Aktiv</label><input type="checkbox" data-k="thermo.enabled"></div>
 <div class="row"><label>Fühler</label><select data-k="thermo.sensor" data-n id="thSens"></select></div>
 <div class="row"><label>Betriebsart</label><select data-k="thermo.cooling" data-t="bool"><option value="1">Kühlen</option><option value="0">Heizen</option></select></div>
 <div class="row"><label>Sollwert</label><div class="in"><input type="number" data-k="thermo.set" step="0.1"><span class="unit">°C</span></div></div>
 <div class="row"><label>Hysterese</label><div class="in"><input type="number" data-k="thermo.hyst" step="0.1" min="0.1"><span class="unit">K</span></div></div>
 <div class="row"><label>Ausgang invertieren (Low-aktiv)</label><input type="checkbox" data-k="thermo.invert"></div>
 <div class="btns"><button class="b p" data-save>Speichern</button></div>
</div>
</section>

<!-- ============================================================ LEDs -->
<section id="t-led">
<div class="grid">
 <div class="card">
  <h2>LED-Panels (WS2812B)</h2>
  <div class="row"><label>Modus</label><select data-k="led.mode" data-n><option value="0">Aus</option><option value="1">Feste Farbe</option><option value="2">Regenbogen</option><option value="3">Atmen</option><option value="4">Statusanzeige</option><option value="5">Temperatur (Fühler 1)</option></select></div>
  <div class="row"><label>Farbe</label><input type="color" data-k="led.color" data-t="color"></div>
  <div class="row"><label>Helligkeit <b id="briV"></b></label><input type="range" data-k="led.brightness" min="0" max="255" oninput="briInfo()"></div>
  <div class="mut" id="briA"></div>
  <div class="row"><label>Fortschritt beim Dosieren anzeigen</label><input type="checkbox" data-k="led.doseFx"></div>
  <div class="row"><label>Bei Alarm rot blinken</label><input type="checkbox" data-k="led.alarmFx"></div>
  <div class="mut">Status: grün = OK, gelb = Vorrat niedrig, blau = Pumpe manuell, cyan blinkend = Setup-WLAN, rot = Alarm.</div>
  <div class="btns"><button class="b p" data-save>Speichern</button><button class="b" onclick="cmd({cmd:'ledTest'})">LED-Test</button></div>
 </div>
 <div class="card">
  <h2>Zeitsteuerung &amp; Hardware</h2>
  <div class="row"><label>Nur zwischen Ein/Aus-Zeit leuchten</label><input type="checkbox" data-k="led.sched"></div>
  <div class="row"><label>Ein</label><input type="time" data-k="led.onMin" data-t="time"></div>
  <div class="row"><label>Aus</label><input type="time" data-k="led.offMin" data-t="time"></div>
  <div class="row"><label>Anzahl LEDs</label><input type="number" data-k="led.count" min="0" max="1024"></div>
  <div class="mut">2 Panels 8×8 = 128 LEDs. Panel 2 an DOUT von Panel 1 anschließen.</div>
  <div class="row"><label>Farbreihenfolge</label><select data-k="led.order" data-n><option value="0">GRB (WS2812B)</option><option value="1">RGB</option><option value="2">BRG</option><option value="3">RBG</option><option value="4">GBR</option><option value="5">BGR</option></select></div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
 </div>
</div>
</section>

<!-- ============================================================ GPIO -->
<section id="t-gpio">
<div class="card">
 <h2>GPIO-Zuordnung</h2>
 <div class="info">Alle Pins frei wählbar. Nach dem Speichern ist ein Neustart nötig. Nicht verfügbare Pins (Flash 6–11) werden nicht angeboten. GPIO 34–39 sind nur Eingänge.</div>
 <table class="pins">
  <tr><td colspan="2"><b>LED-Panels</b></td></tr>
  <tr><td>WS2812B Daten (DIN)</td><td><select class="pin" data-kind="out" data-k="led.pin"></select></td></tr>
  <tr><td colspan="2"><b>H-Brücke – Rührer</b></td></tr>
  <tr><td>IN1</td><td><select class="pin" data-kind="out" data-k="stir.in1"></select></td></tr>
  <tr><td>IN2</td><td><select class="pin" data-kind="out" data-k="stir.in2"></select></td></tr>
  <tr><td>EN / PWM (optional)</td><td><select class="pin" data-kind="out" data-k="stir.en"></select></td></tr>
  <tr><td colspan="2"><b>H-Brücke – Dosierpumpe</b></td></tr>
  <tr><td>IN1</td><td><select class="pin" data-kind="out" data-k="pump.in1"></select></td></tr>
  <tr><td>IN2</td><td><select class="pin" data-kind="out" data-k="pump.in2"></select></td></tr>
  <tr><td>EN / PWM (optional)</td><td><select class="pin" data-kind="out" data-k="pump.en"></select></td></tr>
  <tr><td colspan="2"><b>NTC-Fühler (ADC1)</b></td></tr>
  <tr><td>NTC 1</td><td><select class="pin" data-kind="adc" data-k="ntc.sensors.0.pin"></select></td></tr>
  <tr><td>NTC 2</td><td><select class="pin" data-kind="adc" data-k="ntc.sensors.1.pin"></select></td></tr>
  <tr><td>NTC 3</td><td><select class="pin" data-kind="adc" data-k="ntc.sensors.2.pin"></select></td></tr>
  <tr><td colspan="2"><b>Sonstiges</b></td></tr>
  <tr><td>Thermostat-Ausgang</td><td><select class="pin" data-kind="out" data-k="thermo.pin"></select></td></tr>
  <tr><td>Taster „Dosieren/Stopp“ (gegen GND)</td><td><select class="pin" data-kind="in" data-k="dose.buttonPin"></select></td></tr>
 </table>
 <div class="pinwarn" id="pinWarn"></div>
 <div class="btns"><button class="b p" onclick="savePins()">Speichern &amp; neu starten</button></div>
</div>
<div class="card">
 <h2>Verdrahtung H-Brücke</h2>
 <div class="info"><b>EN leer lassen</b> (–) bei DRV8833, MX1508, BTS7960 (R_EN/L_EN fest auf 3,3 V; RPWM/LPWM = IN1/IN2) oder L298N mit gestecktem ENA/ENB-Jumper: dann wird PWM direkt auf IN1/IN2 ausgegeben.<br><br><b>EN belegen</b> (Standard) bei L293D (Pin 1 = EN1,2 / Pin 9 = EN3,4), TB6612FNG (PWMA/PWMB) oder L298N ohne Jumper (ENA/ENB): IN1/IN2 geben die Richtung vor, EN die Geschwindigkeit.<br><br>Masse (GND) von ESP32, H-Brücke und Motorversorgung verbinden!</div>
</div>
</section>

<!-- ============================================================ SYSTEM -->
<section id="t-sys">
<div class="grid">
 <div class="card">
  <h2>WLAN</h2>
  <div class="row"><label>WLAN-Name (SSID)</label><input type="text" data-k="wifi.ssid" autocomplete="off"></div>
  <div class="row"><label>WLAN-Passwort</label><input type="password" data-k="wifi.pass" id="wpass" autocomplete="new-password"></div>
  <div class="row"><label>Gerätename (http://name.local)</label><input type="text" data-k="wifi.hostname"></div>
  <div class="row"><label>Passwort Setup-WLAN (min. 8)</label><input type="password" data-k="wifi.apPass" placeholder="unverändert" autocomplete="new-password"></div>
  <div class="row"><label>Zeitzone (POSIX)</label><input type="text" data-k="wifi.tz"></div>
  <div class="row"><label>NTP-Server</label><input type="text" data-k="wifi.ntp"></div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
  <div class="mut">Ohne WLAN-Verbindung öffnet das Gerät den Access-Point „Frostfutter-XXXX“ (Standardpasswort „frostfutter“), Oberfläche dann unter http://192.168.4.1</div>
 </div>
 <div class="card">
  <h2>Info</h2>
  <div class="kv" id="sysInfo"></div>
  <div class="btns"><button class="b" onclick="cmd({cmd:'reboot'});toast('Neustart...')">Neustart</button><button class="b r" onclick="if(confirm('Alle Einstellungen und Kalibrierungen löschen?'))cmd({cmd:'factory'})">Werkseinstellungen</button></div>
 </div>
 <div class="card">
  <h2>Sicherung</h2>
  <div class="mut">Einstellungen als Datei speichern bzw. wiederherstellen (ohne Passwörter).</div>
  <div class="btns"><button class="b" onclick="exportCfg()">Export</button><label class="b" style="text-align:center">Import<input type="file" accept=".json" style="display:none" onchange="importCfg(this)"></label></div>
 </div>
 <div class="card">
  <h2>Firmware-Update</h2>
  <div class="mut">firmware.bin aus <code>.pio/build/esp32dev/</code> auswählen.</div>
  <div class="row"><input type="file" id="fw" accept=".bin"></div>
  <div class="bar"><i id="fwBar"></i></div>
  <div class="btns"><button class="b p" onclick="ota()">Hochladen</button></div>
 </div>
</div>
</section>
</main>
<div id="toast"></div>

<script>
const $=(s,r=document)=>r.querySelector(s),$$=(s,r=document)=>[...r.querySelectorAll(s)];
let C=null,S=null,lastMsg=-1,ntcPts={};
const DAYS=['Mo','Di','Mi','Do','Fr','Sa','So'];
const GPIOS=[0,1,2,3,4,5,12,13,14,15,16,17,18,19,21,22,23,25,26,27,32,33,34,35,36,39];
const STRAP={0:'Boot',2:'Boot',5:'Boot',12:'Boot! Flash-Spannung',15:'Boot',1:'TX0 Seriell',3:'RX0 Seriell'};

function toast(t){const e=$('#toast');e.textContent=t;e.classList.add('show');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('show'),3500)}
async function cmd(o){try{await fetch('/api/cmd',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)})}catch(e){toast('Keine Verbindung')}}
const getP=(o,p)=>p.split('.').reduce((a,k)=>a==null?a:a[k],o);
function setP(o,p,v){const k=p.split('.');let a=o;k.forEach((x,i)=>{if(i==k.length-1)a[x]=v;else{if(a[x]==null)a[x]=/^\d+$/.test(k[i+1])?[]:{};a=a[x]}})}
const pad=n=>String(n).padStart(2,'0');
const f=(v,d=1)=>v==null||isNaN(v)?'–':(+v).toFixed(d).replace('.',',');

// ---------------------------------------------------------------- Tabs
$$('#tabs button').forEach(b=>b.onclick=()=>{$$('#tabs button').forEach(x=>x.classList.toggle('act',x==b));$$('section').forEach(s=>s.classList.toggle('act',s.id=='t-'+b.dataset.t));location.hash=b.dataset.t});
if(location.hash){const b=$(`#tabs button[data-t="${location.hash.slice(1)}"]`);if(b)b.click()}

// ---------------------------------------------------------------- Dynamische Elemente
function buildSched(){let h='';for(let i=0;i<8;i++){h+=`<div class="sched"><input type="checkbox" data-k="sched.${i}.enabled" title="aktiv"><input type="time" data-k="sched.${i}.min" data-t="time"><div class="in"><input type="number" data-k="sched.${i}.ml" step="0.1" min="0.1"><span class="unit">ml</span></div><div class="days" data-k="sched.${i}.days" data-t="days">${DAYS.map((d,j)=>`<label>${d}<input type="checkbox" data-b="${j}"></label>`).join('')}</div></div>`}$('#schedList').innerHTML=h}
function buildNtc(){let h='',o='';for(let i=0;i<3;i++){const p=`ntc.sensors.${i}.`;o+=`<option value="${i}">Fühler ${i+1}</option>`;
h+=`<div class="card" id="ntc${i}"><h2>Fühler ${i+1} <span class="badge" id="ntcB${i}"></span></h2>
<div class="temp" style="margin-bottom:8px"><div class="v" id="ntcT${i}">–</div><div class="mut" id="ntcI${i}"></div></div>
<div class="row"><label>Aktiv</label><input type="checkbox" data-k="${p}enabled"></div>
<div class="row"><label>Name</label><input type="text" data-k="${p}name" maxlength="19"></div>
<div class="row"><label>Nennwiderstand R25</label><div class="in"><input type="number" data-k="${p}r25" step="1"><span class="unit">Ω</span></div></div>
<div class="row"><label>B-Wert (Beta)</label><div class="in"><input type="number" data-k="${p}beta" step="1"><span class="unit">K</span></div></div>
<div class="row"><label>Festwiderstand</label><div class="in"><input type="number" data-k="${p}rSeries" step="1"><span class="unit">Ω</span></div></div>
<div class="row"><label>Schaltung</label><select data-k="${p}ntcToGnd" data-t="bool"><option value="1">A: NTC gegen GND</option><option value="0">B: NTC gegen 3,3 V</option></select></div>
<div class="row"><label>Offset</label><div class="in"><input type="number" data-k="${p}offset" step="0.01"><span class="unit">°C</span></div></div>
<div class="row"><label>Alarm</label><input type="checkbox" data-k="${p}alarm"></div>
<div class="row"><label>Alarm unter / über</label><div class="in"><input type="number" data-k="${p}tMin" step="0.5"><input type="number" data-k="${p}tMax" step="0.5"><span class="unit">°C</span></div></div>
<div class="btns"><button class="b p" data-save>Speichern</button></div>
<h3>Kalibrieren (1 Punkt → Offset)</h3>
<div class="row"><label>Referenztemperatur</label><div class="in"><input type="number" id="ref${i}" step="0.1" placeholder="z.B. 0,0 (Eiswasser)"><span class="unit">°C</span></div></div>
<div class="btns"><button class="b" onclick="ntcCal(${i})">Offset übernehmen</button></div>
<h3>Kalibrieren (2 Punkte → B-Wert &amp; R25)</h3>
<div class="mut">Fühler nacheinander in zwei bekannte Temperaturen bringen (z.B. Eiswasser 0 °C und warmes Wasser mit Referenzthermometer), jeweils warten bis der Wert stabil ist und Punkt erfassen.</div>
<div class="row"><div class="in"><input type="number" id="p1t${i}" step="0.1" placeholder="T1 °C"><button class="b" onclick="ntcPt(${i},1)">Punkt 1</button></div></div>
<div class="row"><div class="in"><input type="number" id="p2t${i}" step="0.1" placeholder="T2 °C"><button class="b" onclick="ntcPt(${i},2)">Punkt 2</button></div></div>
<div class="mut" id="ptI${i}"></div>
<div class="btns"><button class="b" onclick="ntcBeta(${i})">B-Wert &amp; R25 berechnen</button></div>
</div>`}
$('#ntcList').innerHTML=h;$('#thSens').innerHTML=o}
function buildPins(){$$('select.pin').forEach(s=>{const k=s.dataset.kind;let h='<option value="-1">– nicht verwendet –</option>';GPIOS.forEach(g=>{if(k=='out'&&g>=34)return;if(k=='adc'&&g<32)return;let n=`GPIO ${g}`;if(g>=34)n+=' (nur Eingang)';if(STRAP[g])n+=` ⚠ ${STRAP[g]}`;h+=`<option value="${g}">${n}</option>`});s.innerHTML=h;s.dataset.n='';s.onchange=checkPins})}
buildSched();buildNtc();buildPins();

// ---------------------------------------------------------------- Formular <-> Konfiguration
function fill(){$$('[data-k]').forEach(e=>{const v=getP(C,e.dataset.k);if(v===undefined)return;const t=e.dataset.t;
 if(t=='time')e.value=pad(Math.floor(v/60))+':'+pad(v%60);
 else if(t=='color')e.value='#'+(+v).toString(16).padStart(6,'0');
 else if(t=='days')$$('input',e).forEach(c=>c.checked=!!(v&(1<<c.dataset.b)));
 else if(t=='bool')e.value=v?'1':'0';
 else if(e.type=='checkbox')e.checked=!!v;
 else if(e.type=='password')e.value='';
 else e.value=v});
 $('#wpass').placeholder=C.wifi.hasPass?'unverändert (gespeichert)':'';
 $('#qMl').value=$('#qMl').value||C.dose.defaultMl;
 $$('.calSec').forEach(e=>e.value=C.pump.calSec);
 briInfo();checkPins();calInfo()}
function collect(root){const o={};$$('[data-k]',root).forEach(e=>{const k=e.dataset.k,t=e.dataset.t;let v;
 if(t=='time'){const[h,m]=(e.value||'0:0').split(':');v=(+h)*60+(+m)}
 else if(t=='color')v=parseInt(e.value.slice(1),16);
 else if(t=='days'){v=0;$$('input',e).forEach(c=>{if(c.checked)v|=1<<c.dataset.b})}
 else if(t=='bool')v=e.value=='1';
 else if(e.type=='checkbox')v=e.checked;
 else if(e.type=='password'){if(!e.value)return;v=e.value}
 else if(e.type=='number'||e.type=='range'||e.dataset.n!==undefined){if(e.value==='')return;v=+e.value}
 else v=e.value;
 setP(o,k,v)});return o}
async function saveCfg(o){try{const r=await fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});if(!r.ok)throw 0;setTimeout(loadCfg,700)}catch(e){toast('Speichern fehlgeschlagen')}}
document.addEventListener('click',e=>{const b=e.target.closest('[data-save]');if(!b)return;const root=b.closest('.card');saveCfg(collect(root))});
async function loadCfg(){try{const r=await fetch('/api/config');C=await r.json();fill()}catch(e){setTimeout(loadCfg,2000)}}

// ---------------------------------------------------------------- Aktionen
const radio=n=>+($(`input[name=${n}]:checked`).value);
function stirStart(){cmd({cmd:'stir',speed:+$('#msSp').value,dir:radio('msDir'),sec:+$('#msSec').value})}
function pumpStart(){cmd({cmd:'pump',speed:+$('#mpSp').value,dir:radio('mpDir'),sec:+$('#mpSec').value})}
function calCard(d){return $(d?'#calR':'#calF')}
function calStart(d){const s=+$('.calSec',calCard(d)).value||30;cmd({cmd:'calStart',dir:d,sec:s})}
function calSave(d){const c=calCard(d),ml=+$('.calMl',c).value;if(!(ml>0)){toast('Gemessene Menge eintragen');return}
 const sec=(S&&S.cal.done&&S.cal.dir==d)?S.cal.sec:+$('.calSec',c).value;cmd({cmd:'calSave',dir:d,ml,sec});$('.calMl',c).value='';setTimeout(loadCfg,800)}
function calInfo(){if(!C)return;[[0,C.pump.mlsFwd,'#calFB'],[1,C.pump.mlsRev,'#calRB']].forEach(([d,v,b])=>{const c=calCard(d);
 $('.calRes',c).textContent=v>0?`Aktuell: ${f(v,4)} ml/s = ${f(v*60,2)} ml/min (bei ${C.pump.speed} %)`:'Noch nicht kalibriert';
 $(b).textContent=v>0?'kalibriert':'nicht kalibriert';$(b).className='badge '+(v>0?'ok':'warn')})}
function refill(){const v=prompt('Aktueller Füllstand in ml:',C?C.dose.reservoirMl:250);if(v!==null)cmd({cmd:'refill',ml:+v.replace(',','.')})}
function ntcCal(i){const v=$('#ref'+i).value;if(v===''){toast('Referenztemperatur eintragen');return}cmd({cmd:'ntcCal',idx:i,temp:+v});setTimeout(loadCfg,800)}
function ntcPt(i,p){const t=$(`#p${p}t${i}`).value,r=S&&S.ntc[i].r;if(t===''||!r){toast('Temperatur eintragen / Fühler prüfen');return}
 ntcPts[i]=ntcPts[i]||{};ntcPts[i][p]={t:+t,r};const q=ntcPts[i];$('#ptI'+i).textContent=[1,2].filter(k=>q[k]).map(k=>`P${k}: ${q[k].t} °C ↔ ${q[k].r} Ω`).join('   ')}
function ntcBeta(i){const q=ntcPts[i];if(!q||!q[1]||!q[2]){toast('Erst beide Punkte erfassen');return}
 const T1=q[1].t+273.15,T2=q[2].t+273.15;if(Math.abs(T1-T2)<5){toast('Temperaturen zu nah beieinander (min. 5 K)');return}
 const B=Math.log(q[1].r/q[2].r)/(1/T1-1/T2),R25=q[1].r/Math.exp(B*(1/T1-1/298.15));
 const c=$('#ntc'+i);$(`[data-k="ntc.sensors.${i}.beta"]`,c).value=Math.round(B);$(`[data-k="ntc.sensors.${i}.r25"]`,c).value=Math.round(R25);$(`[data-k="ntc.sensors.${i}.offset"]`,c).value=0;
 toast(`B = ${Math.round(B)} K, R25 = ${Math.round(R25)} Ω – jetzt „Speichern“`)}
function briInfo(){const e=$('[data-k="led.brightness"]');if(!e)return;const b=+e.value,n=C?C.led.count:128;$('#briV').textContent=Math.round(b/2.55)+' %';
 const a=n*0.06*b/255;$('#briA').textContent=`Max. Strom bei Weiß ≈ ${f(a,1)} A (${n} LEDs). Netzteil entsprechend dimensionieren!`}
function checkPins(){const used={};let w=[];$$('select.pin').forEach(s=>{const v=+s.value;if(v<0)return;(used[v]=used[v]||[]).push(s.closest('tr').firstChild.textContent)});
 for(const p in used)if(used[p].length>1)w.push(`GPIO ${p} mehrfach belegt: ${used[p].join(', ')}`);
 $$('select.pin').forEach(s=>{const v=+s.value;if(STRAP[v])w.push(`GPIO ${v}: ${STRAP[v]}-Pin – kann den Start stören`)});
 $('#pinWarn').innerHTML=[...new Set(w)].join('<br>');return w}
function savePins(){const w=checkPins();if(w.some(x=>x.includes('mehrfach'))&&!confirm('Pins sind mehrfach belegt. Trotzdem speichern?'))return;
 const o={};$$('select.pin').forEach(s=>setP(o,s.dataset.k,+s.value));saveCfg(o);setTimeout(()=>{cmd({cmd:'reboot'});toast('Neustart...')},600)}
function exportCfg(){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(C,null,1)],{type:'application/json'}));a.download='frostfutter-config.json';a.click()}
function importCfg(inp){const fl=inp.files[0];if(!fl)return;fl.text().then(t=>{const o=JSON.parse(t);if(o.wifi){delete o.wifi.pass;delete o.wifi.apPass}saveCfg(o);toast('Importiert')}).catch(()=>toast('Datei ungültig'))}
function ota(){const fl=$('#fw').files[0];if(!fl){toast('Datei wählen');return}const x=new XMLHttpRequest(),fd=new FormData();fd.append('firmware',fl);
 x.upload.onprogress=e=>$('#fwBar').style.width=(e.loaded/e.total*100)+'%';x.onload=()=>toast(x.responseText);x.onerror=()=>toast('Upload fehlgeschlagen');x.open('POST','/update');x.send(fd)}

// ---------------------------------------------------------------- Status
function mbar(id,v){const e=$(id);if(!e)return;e.style.left=v>=0?'50%':(50+v/2)+'%';e.style.width=Math.abs(v)/2+'%'}
function render(){const s=S;$('#conn').classList.add('on');
 $('#clock').textContent=s.timeValid?s.time.slice(11,16):'--:--';
 $('#phT').textContent=s.phaseText+(s.doseMl?` · ${f(s.doseMl)} ml`:'');$('#phB').textContent=s.phaseText;$('#phB').className='badge'+(s.phase!='idle'?' ok':'');
 $('#phBar').style.width=(s.progress*100)+'%';
 $('#phInfo').innerHTML=s.phase=='idle'?(s.pendingMl?`Eingereiht: ${f(s.pendingMl)} ml`:'&nbsp;'):(s.remainSec?`noch ${f(s.remainSec,1)} s`:`${f(s.elapsedSec,1)} s`)+(s.pendingMl?` · danach ${f(s.pendingMl)} ml`:'');
 const r=s.res;$('#resV').textContent=f(r.remaining,0);$('#resC').textContent=f(r.capacity,0);$('#resBar').style.width=(r.capacity?Math.min(100,r.remaining/r.capacity*100):0)+'%';
 $('#resBar').style.background=r.low?'var(--warn)':'var(--ok)';$('#resB').textContent=r.low?'niedrig':'OK';$('#resB').className='badge '+(r.low?'warn':'ok');
 $('#today').textContent=f(s.todayMl)+' ml';$('#last').textContent=s.lastDose=='–'?'–':`${s.lastDose} (${f(s.lastMl)} ml)`;$('#next').textContent=s.nextDose;$('#total').textContent=s.total;
 let th='',al=[];s.ntc.forEach((n,i)=>{if(!n.enabled)return;const bad=n.fault;th+=`<div class="temp${n.alarm?' al':''}"><div class="mut">${n.name}</div><div class="v">${bad?'Fehler':f(n.t)+' °C'}</div></div>`;
  if(n.alarm)al.push(`${n.name}: ${bad?'Fühlerfehler':f(n.t)+' °C'}`);
  $('#ntcT'+i).textContent=bad?'Fühlerfehler':f(n.t,2)+' °C';$('#ntcI'+i).textContent=`ADC ${n.mv??'–'} mV · R ${n.r??'–'} Ω · ohne Offset ${f(n.raw,2)} °C`;
  $('#ntcB'+i).textContent=bad?'Fehler':(n.alarm?'Alarm':'OK');$('#ntcB'+i).className='badge '+(bad||n.alarm?'bad':'ok')});
 s.ntc.forEach((n,i)=>{if(!n.enabled){$('#ntcT'+i).textContent='deaktiviert';$('#ntcB'+i).textContent='aus';$('#ntcB'+i).className='badge'}});
 $('#temps').innerHTML=th||'<div class="mut">Keine Fühler aktiv</div>';
 $('#thermoS').textContent=C&&C.thermo.enabled?`Thermostat: ${s.thermoOn?'EIN':'aus'}`:'';
 $('#alarm').style.display=al.length?'block':'none';$('#alarm').textContent='⚠ Temperaturalarm – '+al.join(' · ');
 [['#stirBar','#stirV',s.stir],['#stirBar2','#stirV2',s.stir],['#pumpBar','#pumpV',s.pump],['#pumpBar2','#pumpV2',s.pump]].forEach(([b,v,x])=>{mbar(b,x);$(v).textContent=(x<0?'◀ ':x>0?'▶ ':'')+Math.abs(x)+' %'});
 $('#stirMode').textContent=s.stirManual?'Manuell (übersteuert die Automatik) – „Automatik“ drücken zum Zurückschalten':'Automatik aktiv';
 $('#reboot').style.display=s.rebootNeeded?'block':'none';
 const w=s.wifi;$('#sysInfo').innerHTML=`<span>Firmware</span><b>${s.fw}</b><span>WLAN</span><b>${w.sta?w.ssid+' ('+w.rssi+' dBm)':'nicht verbunden'}</b><span>IP</span><b>${w.sta?w.ip:'–'}</b>${w.ap?`<span>Setup-AP</span><b>${w.apIp}</b>`:''}<span>Uhrzeit</span><b>${s.timeValid?s.time:'nicht synchronisiert'}</b><span>Laufzeit</span><b>${Math.floor(s.uptime/3600)} h ${pad(Math.floor(s.uptime/60)%60)} min</b><span>Freier RAM</span><b>${Math.round(s.heap/1024)} kB</b>`;
 if(s.cal.done){const c=calCard(s.cal.dir);$('.calRes',c).textContent=`Lauf beendet nach ${f(s.cal.sec,1)} s – gemessene Menge eintragen und speichern.`}
 if(lastMsg>=0&&s.msgId!=lastMsg&&s.msg)toast(s.msg);lastMsg=s.msgId}
let failCount=0;
async function poll(){try{const r=await fetch('/api/status',{cache:'no-store'});S=await r.json();failCount=0;render()}catch(e){if(++failCount>2)$('#conn').classList.remove('on')}setTimeout(poll,1000)}
loadCfg().then(poll);
</script>
</body></html>)HTML";
