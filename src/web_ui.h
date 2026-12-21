#pragma once
// Weboberfläche des Frostfutter-Automaten (wird direkt aus dem Flash ausgeliefert)

#if !DEVICE_PLANKTON
static const char MANIFEST_JSON[] = R"JSON({
 "name":"Frostfutter-Automat","short_name":"Frostfutter","start_url":"/","display":"standalone",
 "background_color":"#0f1720","theme_color":"#0f1720",
 "icons":[{"src":"/icon.svg","sizes":"any","type":"image/svg+xml","purpose":"any"}]
})JSON";

static const char ICON_SVG[] = R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="18 18 72 72"><defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#1B5A80"/><stop offset="1" stop-color="#06223A"/></linearGradient></defs><rect x="18" y="18" width="72" height="72" rx="16" fill="url(#g)"/><g transform="translate(54 57) scale(0.86) translate(-54 -54)"><path d="M54,45 L54,18 M54,45 L30.62,31.5 M54,45 L30.62,58.5 M54,45 L54,72 M54,45 L77.38,58.5 M54,45 L77.38,31.5" fill="none" stroke="#9FE3FF" stroke-width="3.4" stroke-linecap="round" stroke-linejoin="round"/><path d="M54,32.85 L59.66,27.19 M54,32.85 L48.34,27.19 M54,25.56 L58.6,20.96 M54,25.56 L49.4,20.96 M43.48,38.92 L41.41,31.2 M43.48,38.92 L35.75,41 M37.16,35.28 L35.48,29 M37.16,35.28 L30.89,36.96 M43.48,51.08 L35.75,49 M43.48,51.08 L41.41,58.8 M37.16,54.72 L30.89,53.04 M37.16,54.72 L35.48,61 M54,57.15 L48.34,62.81 M54,57.15 L59.66,62.81 M54,64.44 L49.4,69.04 M54,64.44 L58.6,69.04 M64.52,51.08 L66.59,58.8 M64.52,51.08 L72.25,49 M70.84,54.72 L72.52,61 M70.84,54.72 L77.11,53.04 M64.52,38.92 L72.25,41 M64.52,38.92 L66.59,31.2 M70.84,35.28 L77.11,36.96 M70.84,35.28 L72.52,29" fill="none" stroke="#9FE3FF" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"/><path d="M57.64,42.9 L54,40.8 L50.36,42.9 L50.36,47.1 L54,49.2 L57.64,47.1 Z" fill="#0B2A40" stroke="#9FE3FF" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/><path d="M27,60 L33,54 L52,54 L46,60 Z" fill="#E4F7FF" opacity="0.95"/><path d="M46,60 L52,54 L52,73 L46,79 Z" fill="#7FCFF0" opacity="0.95"/><path d="M27,60 L46,60 L46,79 L27,79 Z" fill="#B9ECFF" opacity="0.95"/><path d="M32.09,65.65 C32.4,63.42 35.45,62.86 37.1,64.82" fill="none" stroke="#F2A08A" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/><path d="M37.1,64.82 L38.09,63.81 M37.1,64.82 L38.37,65.33 M32.09,65.65 L30.56,64.55 M32.09,65.65 L30.62,65.92" fill="none" stroke="#F2A08A" stroke-width="0.8" stroke-linecap="round" stroke-linejoin="round"/><path d="M31.47,65.65 a0.62,0.62 0 1,0 1.24,0 a0.62,0.62 0 1,0 -1.24,0 Z" fill="#2B1B17"/><path d="M39.27,68.28 C40.66,66.69 43.34,67.81 43.63,70.19" fill="none" stroke="#F2A08A" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/><path d="M43.63,70.19 L44.92,69.89 M43.63,70.19 L44.36,71.23 M39.27,68.28 L38.63,66.64 M39.27,68.28 L37.99,67.75" fill="none" stroke="#F2A08A" stroke-width="0.8" stroke-linecap="round" stroke-linejoin="round"/><path d="M38.69,68.28 a0.58,0.58 0 1,0 1.16,0 a0.58,0.58 0 1,0 -1.16,0 Z" fill="#2B1B17"/><path d="M30.6,72.17 C31.73,70.3 34.66,70.96 35.39,73.33" fill="none" stroke="#F2A08A" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/><path d="M35.39,73.33 L36.65,72.79 M35.39,73.33 L36.32,74.26 M30.6,72.17 L29.66,70.61 M30.6,72.17 L29.2,71.85" fill="none" stroke="#F2A08A" stroke-width="0.8" stroke-linecap="round" stroke-linejoin="round"/><path d="M30,72.17 a0.6,0.6 0 1,0 1.2,0 a0.6,0.6 0 1,0 -1.2,0 Z" fill="#2B1B17"/><path d="M43.12,75.35 C42.91,77.34 40.22,77.92 38.7,76.24" fill="none" stroke="#F2A08A" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/><path d="M38.7,76.24 L37.86,77.17 M38.7,76.24 L37.56,75.82 M43.12,75.35 L44.51,76.27 M43.12,75.35 L44.41,75.06" fill="none" stroke="#F2A08A" stroke-width="0.8" stroke-linecap="round" stroke-linejoin="round"/><path d="M42.57,75.35 a0.55,0.55 0 1,0 1.1,0 a0.55,0.55 0 1,0 -1.1,0 Z" fill="#2B1B17"/><path d="M33.03,78.42 C33.37,76.64 35.86,76.32 37.11,77.97" fill="none" stroke="#F2A08A" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/><path d="M37.11,77.97 L37.94,77.19 M37.11,77.97 L38.1,78.43 M33.03,78.42 L31.84,77.47 M33.03,78.42 L31.84,78.58" fill="none" stroke="#F2A08A" stroke-width="0.8" stroke-linecap="round" stroke-linejoin="round"/><path d="M32.53,78.42 a0.5,0.5 0 1,0 1,0 a0.5,0.5 0 1,0 -1,0 Z" fill="#2B1B17"/><path d="M44.01,63.6 C43.22,65.24 40.74,64.9 39.96,62.99" fill="none" stroke="#F2A08A" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/><path d="M39.96,62.99 L38.95,63.52 M39.96,62.99 L39.12,62.28 M44.01,63.6 L44.91,64.83 M44.01,63.6 L45.2,63.76" fill="none" stroke="#F2A08A" stroke-width="0.8" stroke-linecap="round" stroke-linejoin="round"/><path d="M43.51,63.6 a0.5,0.5 0 1,0 1,0 a0.5,0.5 0 1,0 -1,0 Z" fill="#2B1B17"/><path d="M27,60 L46,60 L46,79 L27,79 Z" fill="none" stroke="#FFFFFF" stroke-width="1.2" stroke-linecap="round" stroke-linejoin="round" opacity="0.9"/><path d="M29.5,76 L29.5,63 L33,63" fill="none" stroke="#FFFFFF" stroke-width="1.3" stroke-linecap="round" stroke-linejoin="round" opacity="0.9"/><path d="M79.5,63.5 L87,56.5 C85.6,61 85.6,66 87,70.5 Z" fill="#FF7A2F"/><path d="M62,54.5 C65,49.5 71,49 75,52 L72,54.5 C69,53.5 65,53.6 62,54.5 Z" fill="#FF7A2F"/><path d="M53,64 C55,55.5 64,52 72,54.5 C77,56 80,59.5 81,63.5 C80,67.5 77,71 72,72.5 C64,75 55,72.5 53,64 Z" fill="#FF9A3D"/><path d="M60.5,56.6 C62.5,60 62.5,68 60.5,71.4 L63.8,72.6 C66,68 66,60 63.8,55.2 Z" fill="#FFFFFF"/><path d="M71,54.4 C72.6,58 72.6,69 71,72.7 L73.6,71.9 C75.2,68 75.2,59 73.6,55.2 Z" fill="#FFFFFF"/><path d="M66,65.5 C68.5,64 72,64.5 73.5,67 C71,68.5 68,68.3 66,65.5 Z" fill="#FF7A2F"/><path d="M53,64 C55,55.5 64,52 72,54.5 C77,56 80,59.5 81,63.5 C80,67.5 77,71 72,72.5 C64,75 55,72.5 53,64 Z" fill="none" stroke="#7A2E0C" stroke-width="1.1" stroke-linecap="round" stroke-linejoin="round" opacity="0.55"/><path d="M52.8,64.6 a1.5,1.9 0 1,0 3,0 a1.5,1.9 0 1,0 -3,0 Z" fill="#7A2E0C"/><path d="M55.6,60.4 a2.6,2.6 0 1,0 5.2,0 a2.6,2.6 0 1,0 -5.2,0 Z" fill="#FFFFFF"/><path d="M57.1,60.6 a1.5,1.5 0 1,0 3,0 a1.5,1.5 0 1,0 -3,0 Z" fill="#14202A"/><path d="M57.45,60 a0.55,0.55 0 1,0 1.1,0 a0.55,0.55 0 1,0 -1.1,0 Z" fill="#FFFFFF"/><path d="M49.3,61.2 a0.9,0.9 0 1,0 1.8,0 a0.9,0.9 0 1,0 -1.8,0 Z" fill="#E4F7FF"/><path d="M50.5,68.2 a0.7,0.7 0 1,0 1.4,0 a0.7,0.7 0 1,0 -1.4,0 Z" fill="#E4F7FF"/><path d="M50.4,52.5 a1.6,1.6 0 1,0 3.2,0 a1.6,1.6 0 1,0 -3.2,0 Z" fill="none" stroke="#BFEFFF" stroke-width="0.9" stroke-linecap="round" stroke-linejoin="round" opacity="0.9"/><path d="M48.2,48.3 a1.1,1.1 0 1,0 2.2,0 a1.1,1.1 0 1,0 -2.2,0 Z" fill="none" stroke="#BFEFFF" stroke-width="0.9" stroke-linecap="round" stroke-linejoin="round" opacity="0.9"/></g></svg>)SVG";
#else
static const char MANIFEST_JSON[] = R"JSON({
 "name":"Plankton-Automat","short_name":"Plankton","start_url":"/","display":"standalone",
 "background_color":"#0f1720","theme_color":"#0f1720",
 "icons":[{"src":"/icon.svg","sizes":"any","type":"image/svg+xml","purpose":"any"}]
})JSON";

static const char ICON_SVG[] = R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="18 18 72 72"><defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#11806F"/><stop offset="1" stop-color="#05283A"/></linearGradient><radialGradient id="c" cx=".4" cy=".35" r=".7"><stop offset="0" stop-color="#C9FFE9"/><stop offset=".55" stop-color="#5FE0B8"/><stop offset="1" stop-color="#1A9C86"/></radialGradient></defs><rect x="18" y="18" width="72" height="72" rx="16" fill="url(#g)"/><circle cx="44" cy="46" r="15" fill="url(#c)" opacity=".95"/><circle cx="44" cy="46" r="15" fill="none" stroke="#E6FFF6" stroke-width="1.6"/><circle cx="44" cy="46" r="10" fill="none" stroke="#0E6F62" stroke-width="1.2" stroke-dasharray="2.2 2.2"/><circle cx="44" cy="46" r="4.2" fill="#0E6F62" opacity=".75"/><path d="M44 31v30M29 46h30M33.4 35.4l21.2 21.2M54.6 35.4L33.4 56.6" stroke="#0E6F62" stroke-width=".9" opacity=".45"/><g transform="rotate(-28 67 66)"><path d="M67 54c4.6 0 7 4.6 7 10s-3 10-7 13c-4-3-7-7.6-7-13s2.4-10 7-10z" fill="#FFB36B"/><path d="M61 59.5h12M60.6 64h12.8M61.4 68.5h11.2" stroke="#C9651C" stroke-width="1" opacity=".7"/><path d="M67 77v7M67 84l-3 3M67 84l3 3" stroke="#FFB36B" stroke-width="1.6" stroke-linecap="round" fill="none"/><path d="M62 56C56 50 50 49 44 50M72 56c6-6 12-7 18-6" stroke="#FFD2A3" stroke-width="1.5" stroke-linecap="round" fill="none"/><circle cx="67" cy="57.5" r="1.6" fill="#B3261E"/></g><circle cx="28" cy="72" r="2.2" fill="#9FF5D6"/><circle cx="36" cy="78" r="1.4" fill="#9FF5D6" opacity=".8"/><circle cx="78" cy="30" r="2" fill="#9FF5D6" opacity=".85"/><circle cx="70" cy="38" r="1.3" fill="#9FF5D6" opacity=".7"/><circle cx="26" cy="28" r="1.5" fill="#9FF5D6" opacity=".6"/><circle cx="83" cy="80" r="1.6" fill="#9FF5D6" opacity=".6"/></svg>)SVG";
#endif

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
:root{--bg1:#020d16;--bg2:#05263a;--glass:rgba(14,46,66,.55);--glass2:rgba(8,30,45,.7);--line:rgba(120,220,255,.14);--txt:#e8f6ff;--mut:#84a8bc;--acc:#35d6ff;--acc2:#0aa6c9;--coral:#ff7a5c;--ok:#3fe0a0;--warn:#ffc65c;--bad:#ff5c6c;--r:20px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{background:var(--bg1)}
body{margin:0;min-height:100vh;color:var(--txt);font:15px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:radial-gradient(120% 60% at 50% -10%,#0b4a66 0%,rgba(11,74,102,0) 60%),linear-gradient(180deg,var(--bg2) 0%,var(--bg1) 70%);background-attachment:fixed}
#sea{position:fixed;inset:0;pointer-events:none;z-index:0;overflow:hidden}
#sea:before{content:"";position:absolute;inset:-20% -50% auto;height:70%;background:repeating-linear-gradient(100deg,rgba(130,230,255,.05) 0 40px,transparent 40px 110px);filter:blur(18px);animation:rays 18s ease-in-out infinite alternate}
@keyframes rays{to{transform:translateX(8%) skewX(-6deg)}}
.bub{position:absolute;bottom:-20px;border-radius:50%;border:1px solid rgba(160,235,255,.35);background:radial-gradient(circle at 30% 30%,rgba(255,255,255,.35),rgba(120,220,255,.05) 60%);animation:rise linear infinite}
@keyframes rise{0%{transform:translate(0,0);opacity:0}10%{opacity:.8}50%{transform:translate(12px,-55vh)}100%{transform:translate(-6px,-110vh);opacity:0}}
@media (prefers-reduced-motion:reduce){.bub,#sea:before,.spin{animation:none!important}}
header{position:sticky;top:0;z-index:6;display:flex;align-items:center;gap:10px;padding:12px 16px;padding-top:max(12px,env(safe-area-inset-top));background:linear-gradient(180deg,rgba(2,13,22,.9),rgba(2,13,22,.55));backdrop-filter:blur(12px);-webkit-backdrop-filter:blur(12px);border-bottom:1px solid var(--line)}
header h1{font-size:18px;margin:0;flex:1;display:flex;align-items:center;gap:10px;font-weight:650;letter-spacing:.2px}
header img{width:30px;height:30px;border-radius:9px;box-shadow:0 0 18px rgba(53,214,255,.35)}
#clock{color:var(--acc);font-size:15px;font-weight:600;font-variant-numeric:tabular-nums}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad);display:inline-block;box-shadow:0 0 8px var(--bad)}
.dot.on{background:var(--ok);box-shadow:0 0 8px var(--ok)}
main{position:relative;z-index:1;max-width:1000px;margin:0 auto;padding:14px 14px calc(110px + env(safe-area-inset-bottom))}
section{display:none;animation:fade .25s ease}section.act{display:block}
@keyframes fade{from{opacity:0;transform:translateY(6px)}}
.ptitle{font-size:24px;font-weight:700;margin:4px 4px 12px;letter-spacing:.2px}
.grid{display:grid;gap:14px;grid-template-columns:repeat(auto-fill,minmax(300px,1fr))}
.grid>.card{margin-bottom:0}
.card{background:var(--glass);backdrop-filter:blur(var(--gblur,14px));-webkit-backdrop-filter:blur(var(--gblur,14px));border:1px solid var(--line);border-radius:var(--r);padding:16px;margin-bottom:14px;box-shadow:0 10px 30px rgba(0,0,0,.25),inset 0 1px 0 rgba(255,255,255,.04)}
.card h2{font-size:15px;margin:0 0 12px;color:#cdefff;display:flex;align-items:center;gap:8px;font-weight:620}
.card h2 .ic{width:18px;height:18px;color:var(--acc)}
.card h3{font-size:13px;margin:16px 0 6px;color:var(--mut);text-transform:uppercase;letter-spacing:.8px}
.row{display:flex;align-items:center;gap:10px;margin:10px 0;flex-wrap:wrap}
.row label,.lbl{flex:1 1 150px;color:var(--mut);font-size:14px}
.row>input,.row>select,.row>.in{flex:1 1 140px;min-width:0}
input,select{background:rgba(3,20,31,.65);color:var(--txt);border:1px solid rgba(120,220,255,.18);border-radius:12px;padding:10px 12px;font-size:15px;width:100%;outline:none;transition:border-color .2s,box-shadow .2s}
input:focus,select:focus{border-color:var(--acc);box-shadow:0 0 0 3px rgba(53,214,255,.15)}
input[type=checkbox]{appearance:none;-webkit-appearance:none;width:46px;height:26px;flex:0 0 auto;border-radius:13px;padding:0;position:relative;background:rgba(3,20,31,.8);cursor:pointer}
input[type=checkbox]:after{content:"";position:absolute;top:3px;left:3px;width:18px;height:18px;border-radius:50%;background:#6c8a9c;transition:.2s}
input[type=checkbox]:checked{background:linear-gradient(90deg,var(--acc2),var(--acc));border-color:transparent}
input[type=checkbox]:checked:after{left:23px;background:#fff}
.days input[type=checkbox]{width:30px;height:30px;border-radius:9px}
.days input[type=checkbox]:after{display:none}
input[type=range]{padding:0;height:6px;border:0;accent-color:var(--acc);background:transparent}
input[type=color]{padding:3px;height:42px}
.unit{color:var(--mut);font-size:13px;min-width:28px}
.in{display:flex;align-items:center;gap:6px}
.in input{padding-left:10px;padding-right:6px}
button.b,label.b{background:rgba(120,220,255,.08);color:var(--txt);border:1px solid rgba(120,220,255,.2);border-radius:14px;padding:11px 16px;font-size:15px;font-weight:560;cursor:pointer;transition:transform .1s,filter .2s}
button.b:active,label.b:active{transform:scale(.97)}
button.p{background:linear-gradient(135deg,var(--acc2),var(--acc));border-color:transparent;color:#02202e;box-shadow:0 6px 18px rgba(53,214,255,.25)}
button.g{background:linear-gradient(135deg,#0fae83,var(--ok));border-color:transparent;color:#032419}
button.r{background:linear-gradient(135deg,#d9454f,var(--coral));border-color:transparent;color:#fff}
.btns{display:flex;gap:8px;flex-wrap:wrap;margin-top:12px}
.btns .b{flex:1 1 auto}
.big{font-size:30px;font-weight:700;font-variant-numeric:tabular-nums}
.mut{color:var(--mut);font-size:13px}
.bar{height:8px;background:rgba(3,20,31,.7);border-radius:6px;overflow:hidden;margin:10px 0}
.bar>i{display:block;height:100%;background:linear-gradient(90deg,var(--acc2),var(--acc));width:0;transition:width .5s;border-radius:6px}
.kv{display:grid;grid-template-columns:1fr auto;gap:8px 12px;font-size:14px}
.kv span{color:var(--mut)}
.kv b{font-weight:600;text-align:right;font-variant-numeric:tabular-nums}
.temps{display:grid;grid-template-columns:repeat(auto-fill,minmax(140px,1fr));gap:10px}
.temp{background:var(--glass2);border:1px solid var(--line);border-radius:16px;padding:12px;display:flex;gap:10px;align-items:center}
.temp .ic{width:28px;height:28px;color:var(--acc);flex:0 0 auto}
.temp .v{font-size:22px;font-weight:700;font-variant-numeric:tabular-nums;white-space:nowrap}
.temp .ic{width:24px!important;height:24px!important}
.temp.al{border-color:var(--bad);box-shadow:0 0 0 1px var(--bad),0 0 20px rgba(255,92,108,.25)}
.temp.al .ic{color:var(--bad)}
.days{display:flex;gap:4px;flex-wrap:wrap}
.days label{display:flex;flex-direction:column-reverse;align-items:center;gap:2px;font-size:11px;color:var(--mut);flex:0 0 auto}
.sched{background:var(--glass2);border:1px solid var(--line);border-radius:16px;padding:12px;margin:10px 0;display:grid;grid-template-columns:auto 1fr 1fr;gap:10px;align-items:center}
.sched .days{grid-column:1/-1}
.badge{font-size:12px;padding:3px 10px;border-radius:20px;background:rgba(120,220,255,.1);color:var(--mut);font-weight:600}
.badge.ok{background:rgba(63,224,160,.15);color:var(--ok)}.badge.warn{background:rgba(255,198,92,.15);color:var(--warn)}.badge.bad{background:rgba(255,92,108,.18);color:var(--bad)}
.alert{background:rgba(255,92,108,.18);border:1px solid var(--bad);color:#ffd5d9;padding:12px 16px;border-radius:16px;margin-bottom:14px;display:none}
.info{background:rgba(53,214,255,.08);border:1px solid rgba(53,214,255,.2);color:#bfeaff;padding:10px 12px;border-radius:12px;font-size:13px;margin:8px 0}
.warnbox{background:rgba(255,198,92,.1);border:1px solid rgba(255,198,92,.3);color:#ffe2a8;padding:10px 12px;border-radius:12px;font-size:13px;margin:8px 0}
pre.sch{background:rgba(3,20,31,.7);padding:12px;border-radius:12px;font-size:12px;overflow:auto;color:#bfe0ee;line-height:1.35}
#toast{position:fixed;left:50%;bottom:calc(96px + env(safe-area-inset-bottom));transform:translateX(-50%) translateY(20px);opacity:0;visibility:hidden;background:rgba(10,40,58,.95);border:1px solid var(--line);color:#fff;padding:12px 18px;border-radius:14px;box-shadow:0 8px 30px #000a;transition:.3s;z-index:20;max-width:92vw;backdrop-filter:blur(10px)}
#toast.show{transform:translateX(-50%);opacity:1;visibility:visible}
#reboot{display:none}
.motor{display:flex;align-items:center;gap:10px}
.mbar{flex:1;height:10px;background:rgba(3,20,31,.7);border-radius:6px;position:relative;overflow:hidden}
.mbar i{position:absolute;top:0;bottom:0;left:50%;background:linear-gradient(90deg,var(--acc2),var(--acc));border-radius:6px;transition:.3s}
.mbar:after{content:"";position:absolute;left:50%;top:0;bottom:0;width:1px;background:rgba(255,255,255,.25)}
.seg{display:flex;background:rgba(3,20,31,.7);border-radius:14px;padding:4px;gap:4px;flex:1 1 220px}
.seg label{flex:1;text-align:center;padding:8px 4px;border-radius:10px;cursor:pointer;color:var(--mut);font-size:14px;transition:.2s}
.seg input{display:none}
.seg label:has(input:checked){background:linear-gradient(135deg,var(--acc2),var(--acc));color:#02202e;font-weight:600}
.pinwarn{color:var(--warn);font-size:12px;margin-top:8px}
table.pins{width:100%;border-collapse:collapse}
table.pins td{padding:7px 4px;border-bottom:1px solid var(--line);vertical-align:middle}
table.pins td:first-child{color:var(--mut);font-size:14px}
code{background:rgba(3,20,31,.7);padding:1px 6px;border-radius:6px}
/* ---- Übersicht ---- */
.hero{text-align:center;padding:22px 16px 18px;background:radial-gradient(80% 70% at 50% 30%,rgba(53,214,255,.12),transparent 70%),var(--glass)}
.ringwrap{position:relative;width:230px;height:230px;margin:0 auto}
.ring{position:absolute;inset:0;transform:rotate(-90deg)}
.ring circle{fill:none;stroke-width:10}
.rbg{stroke:rgba(120,220,255,.1)}
.rfg{stroke:url(#gAcc);stroke-linecap:round;transition:stroke-dashoffset .6s;filter:drop-shadow(0 0 6px rgba(53,214,255,.6))}
.feedbtn{position:absolute;inset:22px;border-radius:50%;border:0;cursor:pointer;color:#02202e;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;background:radial-gradient(circle at 35% 30%,#8af0ff,var(--acc) 45%,var(--acc2));box-shadow:0 0 0 6px rgba(53,214,255,.08),0 12px 40px rgba(53,214,255,.35),inset 0 -8px 20px rgba(0,60,90,.35);transition:transform .15s}
.feedbtn:active{transform:scale(.96)}
.feedbtn .ic{width:46px;height:46px;stroke-width:1.6}
.feedbtn b{font-size:22px;font-weight:750}
.feedbtn small{font-size:14px;font-weight:600;opacity:.8}
.feedbtn.busy{background:radial-gradient(circle at 35% 30%,#1f5f7a,#0d3a52 60%,#082a3d);color:var(--txt);animation:pulse 1.6s ease-in-out infinite}
@keyframes pulse{50%{box-shadow:0 0 0 14px rgba(53,214,255,.05),0 12px 50px rgba(53,214,255,.45),inset 0 -8px 20px rgba(0,0,0,.3)}}
.phase{margin-top:14px}
.phase .ph{font-size:18px;font-weight:650;margin-top:6px}
.stepper{display:flex;align-items:center;justify-content:center;gap:12px;margin:14px auto 4px;max-width:280px}
.stepper button{width:46px;height:46px;border-radius:50%;border:1px solid rgba(120,220,255,.25);background:rgba(120,220,255,.08);color:var(--txt);font-size:24px;cursor:pointer}
.stepper .in{flex:1}
.stepper input{text-align:center;font-size:20px;font-weight:650}
.chip{display:inline-flex;align-items:center;gap:6px;margin-top:10px;padding:6px 12px;border-radius:20px;background:rgba(3,20,31,.55);border:1px solid var(--line);font-size:13px;color:var(--mut)}
.chip b{color:var(--txt)}
.res{display:flex;align-items:center;gap:16px}
.res .ringwrap{width:120px;height:120px;flex:0 0 auto;margin:0}
.res .ring circle{stroke-width:11}
.res .rc{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center}
.res .rc b{font-size:24px;font-weight:750}
.res.low .rfg{stroke:var(--warn);filter:drop-shadow(0 0 6px rgba(255,198,92,.6))}
.drives{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.drive{background:var(--glass2);border:1px solid var(--line);border-radius:16px;padding:12px;text-align:center}
.drive .ic{display:block;width:44px;height:44px;color:var(--acc);margin:4px auto 6px}
.drive .mbar{margin-top:8px}
.stepper input::-webkit-outer-spin-button,.stepper input::-webkit-inner-spin-button{-webkit-appearance:none;margin:0}
.stepper input{-moz-appearance:textfield}
.drive b{display:block;font-size:20px;font-variant-numeric:tabular-nums}
.spin{animation:spin 1s linear infinite;animation-play-state:paused}
@keyframes spin{to{transform:rotate(360deg)}}
.flow{animation:flow 1s ease-in-out infinite;animation-play-state:paused}
@keyframes flow{50%{transform:translateY(4px) scale(.92)}}
.fpt{display:grid;grid-template-columns:26px minmax(0,1fr) 26px 16px minmax(0,1fr) 20px;gap:8px;align-items:center;margin:8px 0}
.fpt input{text-align:center}
/* ---- Navigation ---- */
nav#tabs{position:fixed;left:0;right:0;bottom:0;z-index:8;display:flex;justify-content:space-around;padding:8px 6px calc(8px + env(safe-area-inset-bottom));background:linear-gradient(0deg,rgba(2,13,22,.95),rgba(4,24,36,.85));backdrop-filter:blur(16px);-webkit-backdrop-filter:blur(16px);border-top:1px solid var(--line)}
nav#tabs button{flex:1;max-width:110px;background:none;border:0;color:var(--mut);display:flex;flex-direction:column;align-items:center;gap:3px;font-size:11px;font-weight:600;padding:4px 0;cursor:pointer;border-radius:14px;transition:color .2s}
nav#tabs .ic{width:26px;height:26px;padding:2px;border-radius:10px;transition:.2s}
nav#tabs button.act{color:var(--acc)}
nav#tabs button.act .ic{background:rgba(53,214,255,.14);box-shadow:0 0 16px rgba(53,214,255,.3)}
@media (min-width:900px){.hero-grid{display:grid;grid-template-columns:1.1fr 1fr;gap:14px;align-items:start}}
.ledpv{display:block;width:100%;margin:10px 0 6px;border-radius:14px;background:#02080e;border:1px solid rgba(127,211,255,.12)}
#bgimg{position:fixed;inset:0;z-index:0;pointer-events:none;overflow:hidden}#bgimg>div{position:absolute;inset:0}#bgimg>div:first-child{background:center/cover no-repeat;transform:scale(1.08)}
.bgprev{height:130px;border-radius:14px;border:1px dashed rgba(127,211,255,.3);background:center/cover no-repeat rgba(0,0,0,.2);display:flex;align-items:center;justify-content:center;color:var(--mut);margin:4px 0 10px;overflow:hidden;position:relative}.bgprev.has{border-style:solid}.bgprev.has span{display:none}
.rtile{cursor:pointer;flex-direction:column;align-items:flex-start;gap:2px}.rtile .v{font-size:20px}.rtile.al{border-color:var(--warn,#ffb347)}.rtile.off{opacity:.55}
.rtile.lv0{border-color:rgba(63,224,160,.55)}.rtile.lv0 .v{color:var(--ok)}.rtile.lv1{border-color:var(--warn)}.rtile.lv1 .v{color:var(--warn)}.rtile.lv2{border-color:var(--bad);background:rgba(255,92,108,.12)}.rtile.lv2 .v{color:var(--bad)}
.emerg{position:sticky;top:62px;z-index:5;display:flex;align-items:center;gap:12px;justify-content:space-between;background:rgba(255,40,60,.92);color:#fff;border-radius:16px;padding:12px 14px;margin-bottom:14px;box-shadow:0 0 30px rgba(255,60,80,.6);animation:empulse 1s infinite alternate}.emerg b{display:block;font-size:16px}.emerg span{font-size:14px}.emerg .b{background:#fff;color:#b0001a;flex:0 0 auto;width:auto;padding:10px 14px}
@keyframes empulse{from{box-shadow:0 0 10px rgba(255,60,80,.4)}to{box-shadow:0 0 34px rgba(255,60,80,.9)}}
.rbar{margin:6px 0 4px;position:relative;padding-bottom:16px}.rseg{display:flex;height:10px;border-radius:6px;overflow:hidden}.rseg i{flex:1}.rseg .r{background:var(--bad)}.rseg .o{background:var(--warn)}.rseg .g{background:var(--ok)}.rlab span{position:absolute;top:13px;transform:translateX(-50%);font-size:11px;color:var(--mut)}
.negbtn{flex:0 0 auto;width:38px;height:38px;border-radius:12px;border:1px solid var(--line);background:rgba(120,220,255,.08);color:var(--acc);font-size:18px;font-weight:700;cursor:pointer;padding:0}
#back{flex:0 0 auto;width:44px;height:44px;margin:-8px 0 -8px -10px;background:none;border:0;color:var(--txt);cursor:pointer;display:grid;place-items:center}#back .ic{width:26px;height:26px}
.ctlsub{color:var(--mut);margin:-10px 4px 14px}
#more{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:12px}
#more .mh,#more .devh{grid-column:1/-1;color:#cdefff;font-size:15px;font-weight:620;margin:10px 4px 0}
#more button{min-width:0;min-height:112px;text-align:left;background:var(--glass);border:1px solid var(--line);color:var(--txt);border-radius:var(--r);padding:14px;display:flex;flex-direction:column;align-items:flex-start;gap:3px;font:inherit;cursor:pointer;transition:transform .1s}
#more button:active{transform:scale(.97)}#more button:focus-visible{outline:2px solid var(--acc);outline-offset:2px}
#more button .ic{width:28px;height:28px;color:var(--acc);margin-bottom:auto}
#more button b,#more .lb{font-size:16px;font-weight:650;max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
#more .st{font-size:13px;line-height:1.3;color:var(--mut);max-width:100%;overflow-wrap:anywhere}#more .st.ok{color:var(--ok)}#more .st.warn{color:var(--warn)}#more .st.bad{color:var(--bad)}
#more button.mhit{min-height:0}
body.pl #more .ffonly{display:none!important}
#more .msearch{grid-column:1/-1}#more .msearch input{width:100%;box-sizing:border-box}
#more .mres{grid-column:1/-1;display:flex;flex-direction:column;gap:6px}#more .mres:empty{display:none}
#more.searching>button,#more.searching>.mh,#more.searching>.devh{display:none}
#more .mhit{flex-direction:column;align-items:flex-start;text-align:left;padding:10px 12px;gap:2px}#more .mhit small{color:var(--mut);font-size:11px}
details.adv{margin-top:12px;border-top:1px solid var(--line);padding-top:10px}details.adv>summary{cursor:pointer;color:var(--acc);font-weight:600;font-size:14px;list-style:none;padding:4px 0}details.adv>summary::before{content:'▸ ';display:inline-block;transition:transform .2s}details.adv[open]>summary::before{transform:rotate(90deg)}details.adv>summary::-webkit-details-marker{display:none}
.flash{animation:flash 1.8s}@keyframes flash{0%,40%{box-shadow:0 0 0 2px var(--acc),0 0 24px rgba(53,214,255,.5);border-radius:12px}100%{box-shadow:none}}
.ssn{min-width:22px;color:var(--mut);font-size:.85em;text-align:right}.ssx{padding:6px 10px!important;min-width:0!important;flex:0 0 auto}.ssched{padding:10px 0;border-bottom:1px solid var(--line)}.ssched:last-child{border:0}.ssr{display:flex;gap:8px;align-items:center;margin-bottom:8px}.ssr input[type=time]{flex:1}.ssr .in{flex:1}.ssr select{flex:1}
.kb{margin-left:auto;background:none;border:0;color:var(--mut);font-size:22px;line-height:1;padding:2px 8px;border-radius:10px;cursor:pointer}.kb:active,.kb:hover{background:rgba(255,255,255,.08);color:var(--txt)}
.hero{position:relative}.kbh{position:absolute;top:10px;right:10px}
#kbm{position:fixed;z-index:60;min-width:220px;background:rgba(6,28,42,.97);border:1px solid var(--line);border-radius:14px;padding:6px;box-shadow:0 12px 40px rgba(0,0,0,.55);display:none}
#kbm.open{display:block}#kbm button{display:block;width:100%;text-align:left;background:none;border:0;color:var(--txt);padding:11px 12px;border-radius:10px;font-size:14px;cursor:pointer}#kbm button:hover,#kbm button:active{background:rgba(53,214,255,.12)}
body.pl .ffonly{display:none!important}body:not(.pl) .plonly{display:none!important}
#kbm .kbt{color:var(--mut);font-size:12px;padding:6px 12px 4px}
#mtCard.mton{border-color:var(--warn)}#mtCard.mton .pst{color:var(--warn)}.plug h2{display:flex;align-items:center;gap:10px}.pdot{width:11px;height:11px;border-radius:50%;background:#53697a;flex:0 0 auto}.pdot.on{background:var(--ok);box-shadow:0 0 8px var(--ok)}.pdot.off{background:#9fb3c2}.pdot.bad{background:var(--bad)}.pst{font-weight:600;margin:-4px 0 10px}.pbt{margin-bottom:12px}
/* ---- Glas-Optik ---- */
:root{--ga:.55;--gsheen:linear-gradient(150deg,rgba(255,255,255,calc(.26*var(--ga))) 0%,rgba(255,255,255,calc(.07*var(--ga))) 34%,rgba(255,255,255,0) 58%,rgba(120,220,255,calc(.09*var(--ga))) 100%);--gedge:rgba(255,255,255,calc(.1 + .1*var(--ga)));--gtop:rgba(255,255,255,calc(.18 + .22*var(--ga)))}
.card,#more button{background:var(--gsheen),var(--glass);border:1px solid var(--gedge);border-top-color:var(--gtop);border-left-color:rgba(255,255,255,calc(.14 + .14*var(--ga)));backdrop-filter:blur(var(--gblur,16px)) saturate(170%);-webkit-backdrop-filter:blur(var(--gblur,16px)) saturate(170%);box-shadow:0 18px 42px rgba(1,8,14,.45),0 2px 6px rgba(1,8,14,.25),inset 0 1px 0 rgba(255,255,255,calc(.1 + .2*var(--ga))),inset 0 -1px 0 rgba(0,0,0,.18)}
.temp,.sched,.drive{background:linear-gradient(160deg,rgba(255,255,255,calc(.14*var(--ga))),rgba(255,255,255,calc(.02*var(--ga)))),var(--glass2);border-color:rgba(255,255,255,calc(.07 + .08*var(--ga)));border-top-color:rgba(255,255,255,calc(.12 + .16*var(--ga)));box-shadow:inset 0 1px 0 rgba(255,255,255,calc(.12*var(--ga)))}
header{border-bottom:1px solid rgba(255,255,255,.08);box-shadow:0 8px 24px rgba(0,0,0,.18)}
nav#tabs{border-top:1px solid rgba(255,255,255,.14);box-shadow:inset 0 1px 0 rgba(255,255,255,.06),0 -10px 30px rgba(0,0,0,.25)}
#kbm{background:linear-gradient(160deg,rgba(255,255,255,.1),rgba(255,255,255,.02)),rgba(6,28,42,.82);backdrop-filter:blur(18px) saturate(170%);-webkit-backdrop-filter:blur(18px) saturate(170%);border-color:rgba(255,255,255,.16);border-top-color:rgba(255,255,255,.3)}
#more button:active{transform:scale(.98)}
</style></head><body><div id="bgimg" style="display:none"><div></div><div></div></div>
<div id="sea"><i class="bub" style="left:6%;width:8px;height:8px;animation-duration:14s;animation-delay:0s"></i><i class="bub" style="left:14%;width:5px;height:5px;animation-duration:11s;animation-delay:4s"></i><i class="bub" style="left:27%;width:10px;height:10px;animation-duration:17s;animation-delay:2s"></i><i class="bub" style="left:41%;width:6px;height:6px;animation-duration:13s;animation-delay:7s"></i><i class="bub" style="left:58%;width:12px;height:12px;animation-duration:19s;animation-delay:1s"></i><i class="bub" style="left:66%;width:5px;height:5px;animation-duration:12s;animation-delay:9s"></i><i class="bub" style="left:78%;width:9px;height:9px;animation-duration:16s;animation-delay:3s"></i><i class="bub" style="left:88%;width:6px;height:6px;animation-duration:14s;animation-delay:6s"></i><i class="bub" style="left:94%;width:11px;height:11px;animation-duration:20s;animation-delay:10s"></i></div><svg width="0" height="0" style="position:absolute"><defs><linearGradient id="gAcc" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#7cf0ff"/><stop offset="1" stop-color="#0aa6c9"/></linearGradient></defs></svg>
<header><button id="back" onclick="goBack()" aria-label="Zurück" style="display:none"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M15 5l-7 7 7 7"/></svg></button><h1><img src="/icon.svg" alt="" id="devIcon"><span id="devName">Frostfutter</span></h1><span id="clock"></span><span class="dot" id="conn" title="Verbindung"></span></header>
<main>
<div id="emerg" class="emerg" style="display:none"><div><b>⚠ NOTFALL</b><span id="emergT"></span></div><button class="b" id="emergBtn" onclick="emergMute()">Ton aus</button></div>
<div class="alert" id="alarm"></div>
<div class="warnbox" id="reboot">Einige Änderungen (Pins/WLAN/PWM-Frequenz) werden erst nach einem Neustart aktiv. <button class="b p" onclick="cmd({cmd:'reboot'});toast('Neustart...')">Jetzt neu starten</button></div>

<!-- ============================================================ ÜBERSICHT -->
<div id="kbm" onclick="event.stopPropagation()"></div>
<!-- ============================================================ STEUERUNG -->
<section id="t-ctl">
<div class="ptitle">Steuerung</div><div class="ctlsub" id="ctlSub"></div>
<div id="more"><div class="msearch"><input type="search" id="mSearch" placeholder="Einstellung suchen …" aria-label="Einstellung suchen" oninput="mFind(this.value)" autocomplete="off"></div><div id="mRes" class="mres"></div><div class="mh">Futterautomat</div><button data-tab="home"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M6 3h12v6H6zM8 9v9a3 3 0 0 0 3 3h2a3 3 0 0 0 3-3V9"/><path d="M8 14h8"/></svg><b>Übersicht</b><span class="st" id="cs-home"></span></button><button data-tab="dose"><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M2 12c3-5 10-6 14-2l4-3v10l-4-3c-4 4-11 3-14-2z"/><circle cx="7" cy="11" r=".8" fill="currentColor"/></svg><b>Füttern</b><span class="st" id="cs-dose"></span></button><button data-tab="stir"><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="2"/><path d="M12 10C11 6 12 3 15 3s2 5-1 8"/><path d="M13.7 13c3 2.6 4.6 5.3 2.6 7.3s-4.6-2.6-3.3-6.3"/><path d="M10.3 13C6.4 14 3.6 13 3.6 10.2s4.5-2.5 6.7.8"/></svg><b>Rührer</b><span class="st" id="cs-stir"></span></button><button data-tab="pump"><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3s6 7 6 11a6 6 0 0 1-12 0c0-4 6-11 6-11z"/><path d="M9.5 15a2.5 2.5 0 0 0 2.5 2.5"/></svg><b>Pumpe</b><span class="st" id="cs-pump"></span></button><button data-tab="cool" class="ffonly"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 2v20M4.9 6l14.2 12M19.1 6L4.9 18M9 4l3 3 3-3M9 20l3-3 3 3"/></svg><b>Kühlung</b><span class="st" id="cs-cool"></span></button><button data-tab="ntc" class="ffonly"><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M14 14.8V4a2 2 0 0 0-4 0v10.8a4 4 0 1 0 4 0z"/><path d="M12 9v7"/></svg><b>Fühler</b><span class="st" id="cs-ntc"></span></button><button data-tab="led"><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M9 18h6M10 21h4"/><path d="M12 3a6 6 0 0 0-3.5 10.9c.6.5 1 1.2 1 2.1h5c0-.9.4-1.6 1-2.1A6 6 0 0 0 12 3z"/></svg><b>LEDs</b><span class="st" id="cs-led"></span></button><button data-tab="gpio"><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="6" y="6" width="12" height="12" rx="2"/><path d="M9 2v4M15 2v4M9 18v4M15 18v4M2 9h4M2 15h4M18 9h4M18 15h4"/></svg><b>GPIO</b><span class="st" id="cs-gpio"></span></button><button data-tab="plug"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="4" y="4" width="16" height="16" rx="4"/><path d="M10 9v2M14 9v2M9 14h6"/></svg><b>Steckdosen</b><span class="st" id="cs-plug"></span></button><div class="mh" id="mhSet">Einstellungen</div><button data-tab="range"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M4 6h10M18 6h2M4 12h4M12 12h8M4 18h12M20 18h0"/><circle cx="16" cy="6" r="2"/><circle cx="10" cy="12" r="2"/><circle cx="18" cy="18" r="2"/></svg><b>Messwerte</b><span class="st" id="cs-range"></span></button><button data-tab="view"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="4" width="18" height="16" rx="2"/><circle cx="9" cy="10" r="2"/><path d="M21 16l-5-5-9 9"/></svg><b>Ansicht</b><span class="st" id="cs-view"></span></button><button data-tab="net"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M2 9a15 15 0 0 1 20 0M5 12.5a10 10 0 0 1 14 0M8.5 16a5 5 0 0 1 7 0"/><circle cx="12" cy="19.5" r="1"/></svg><b>WLAN</b><span class="st" id="cs-net"></span></button><button data-tab="sys"><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.7 1.7 0 0 0 .3 1.8l.1.1a2 2 0 1 1-2.8 2.8l-.1-.1a1.7 1.7 0 0 0-1.8-.3 1.7 1.7 0 0 0-1 1.5V21a2 2 0 1 1-4 0v-.1a1.7 1.7 0 0 0-1.1-1.5 1.7 1.7 0 0 0-1.8.3l-.1.1a2 2 0 1 1-2.8-2.8l.1-.1a1.7 1.7 0 0 0 .3-1.8 1.7 1.7 0 0 0-1.5-1H3a2 2 0 1 1 0-4h.1a1.7 1.7 0 0 0 1.5-1.1 1.7 1.7 0 0 0-.3-1.8l-.1-.1a2 2 0 1 1 2.8-2.8l.1.1a1.7 1.7 0 0 0 1.8.3H9a1.7 1.7 0 0 0 1-1.5V3a2 2 0 1 1 4 0v.1a1.7 1.7 0 0 0 1 1.5 1.7 1.7 0 0 0 1.8-.3l.1-.1a2 2 0 1 1 2.8 2.8l-.1.1a1.7 1.7 0 0 0-.3 1.8V9a1.7 1.7 0 0 0 1.5 1H21a2 2 0 1 1 0 4h-.1a1.7 1.7 0 0 0-1.5 1z"/></svg><b>System</b><span class="st" id="cs-sys"></span></button></div>
</section>

<section id="t-home">
<div class="hero-grid">
 <div class="card hero"><button class="kb kbh" onclick="kbOpen(event,'feed')" title="Einstellungen" aria-label="Einstellungen">⋮</button>
  <div class="ringwrap">
   <svg class="ring" viewBox="0 0 230 230"><circle class="rbg" cx="115" cy="115" r="105"/><circle class="rfg" id="feedRing" cx="115" cy="115" r="105"/></svg>
   <button class="feedbtn" id="feedBtn" onclick="feed()"><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M2 12c3-5 10-6 14-2l4-3v10l-4-3c-4 4-11 3-14-2z"/><circle cx="7" cy="11" r=".8" fill="currentColor"/></svg><b id="feedLbl">Füttern</b><small id="feedMl">– ml</small></button>
  </div>
  <div class="phase"><span class="badge" id="phB">Bereit</span><div class="ph" id="phT">Bereit</div><div class="mut" id="phInfo">&nbsp;</div></div>
  <div class="bar" style="max-width:280px;margin:10px auto"><i id="phBar"></i></div>
  <div class="stepper"><button onclick="stepMl(-0.5)">−</button><div class="in"><input type="number" id="qMl" step="0.1" min="0.1" oninput="mlLbl()"><span class="unit">ml</span></div><button onclick="stepMl(0.5)">+</button></div>
  <div class="chip">Nächste Fütterung: <b id="next2">–</b></div>
  <div class="btns" style="max-width:320px;margin:14px auto 0"><button class="b r" onclick="cmd({cmd:'abort'})">Stopp</button></div>
 </div>
 <div>
  <div class="card">
   <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3s6 7 6 11a6 6 0 0 1-12 0c0-4 6-11 6-11z"/><path d="M9.5 15a2.5 2.5 0 0 0 2.5 2.5"/></svg>Futtervorrat <span class="badge" id="resB"></span><button class="kb" onclick="kbOpen(event,'res')" title="Einstellungen" aria-label="Einstellungen">⋮</button></h2>
   <div class="res" id="resBox">
    <div class="ringwrap"><svg class="ring" viewBox="0 0 120 120"><circle class="rbg" cx="60" cy="60" r="50"/><circle class="rfg" id="resRing" cx="60" cy="60" r="50"/></svg><div class="rc"><b id="resPct">–</b><span class="mut">voll</span></div></div>
    <div style="flex:1"><div class="big"><span id="resV">–</span><span class="mut" style="font-size:14px"> / <span id="resC">–</span> ml</span></div>
     <div class="kv" style="margin-top:6px"><span>Heute</span><b id="today">–</b><span>Gesamt</span><b id="total">–</b></div></div>
   </div>
   <div class="kv" style="margin-top:12px"><span>Letzte Fütterung</span><b id="last">–</b><span>Nächste</span><b id="next">–</b></div>
   <div class="btns"><button class="b" onclick="refill()">Nachgefüllt</button></div>
  </div>
  <div class="card ffonly">
   <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M14 14.8V4a2 2 0 0 0-4 0v10.8a4 4 0 1 0 4 0z"/><path d="M12 9v7"/></svg>Temperaturen<button class="kb" onclick="kbOpen(event,'temp')" title="Einstellungen" aria-label="Einstellungen">⋮</button></h2>
   <div class="temps" id="temps"></div>
   <div class="mut" id="thermoS" style="margin-top:8px"></div>
  </div>
 </div>
</div>
<div class="card" id="reefCard" style="display:none">
 <h2><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 21v-8M12 13c-3.5 0-5.5-2.5-5.5-6.5M12 13c3.5 0 5.5-2.5 5.5-6.5M6.5 6.5V3.5M17.5 6.5V3.5M12 9V3"/></svg>Weitere Geräte <span class="badge" id="reefB"></span><button class="kb" onclick="kbOpen(event,'reef')" title="Einstellungen" aria-label="Einstellungen">⋮</button></h2>
 <div class="temps" id="reefT"></div>
 <div class="mut" id="reefS" style="margin-top:8px"></div>
</div>
<div class="card">
 <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="2"/><path d="M12 10C11 6 12 3 15 3s2 5-1 8"/><path d="M13.7 13c3 2.6 4.6 5.3 2.6 7.3s-4.6-2.6-3.3-6.3"/><path d="M10.3 13C6.4 14 3.6 13 3.6 10.2s4.5-2.5 6.7.8"/></svg>Antriebe<button class="kb" onclick="kbOpen(event,'drive')" title="Einstellungen" aria-label="Einstellungen">⋮</button></h2>
 <div class="drives">
  <div class="drive"><svg class="ic spin" id="stirIco" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="2"/><path d="M12 10C11 6 12 3 15 3s2 5-1 8"/><path d="M13.7 13c3 2.6 4.6 5.3 2.6 7.3s-4.6-2.6-3.3-6.3"/><path d="M10.3 13C6.4 14 3.6 13 3.6 10.2s4.5-2.5 6.7.8"/></svg><span class="mut">Rührer</span><b id="stirV">0 %</b><div class="mbar"><i id="stirBar"></i></div></div>
  <div class="drive"><svg class="ic flow" id="pumpIco" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3s6 7 6 11a6 6 0 0 1-12 0c0-4 6-11 6-11z"/><path d="M9.5 15a2.5 2.5 0 0 0 2.5 2.5"/></svg><span class="mut">Dosierpumpe</span><b id="pumpV">0 %</b><div class="mbar"><i id="pumpBar"></i></div></div>
 </div>
 <div class="btns"><button class="b" onclick="cmd({cmd:'stir',speed:C.dose.preStirSpeed,dir:0,sec:10})">10 s rühren</button><button class="b" onclick="cmd({cmd:'stirAuto'})">Rührer Automatik</button></div>
</div>
</section>

<!-- ============================================================ DOSIERUNG -->
<section id="t-dose">
<div class="ptitle">Füttern</div>
<div class="grid">
 <div class="card">
  <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M2 12c3-5 10-6 14-2l4-3v10l-4-3c-4 4-11 3-14-2z"/><circle cx="7" cy="11" r=".8" fill="currentColor"/></svg>Dosierablauf</h2>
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
  <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3s6 7 6 11a6 6 0 0 1-12 0c0-4 6-11 6-11z"/><path d="M9.5 15a2.5 2.5 0 0 0 2.5 2.5"/></svg>Futtervorrat</h2>
  <div class="row"><label>Behältervolumen</label><div class="in"><input type="number" data-k="dose.reservoirMl" min="0" step="1"><span class="unit">ml</span></div></div>
  <div class="row"><label>Warnung unter</label><div class="in"><input type="number" data-k="dose.warnMl" min="0" step="1"><span class="unit">ml</span></div></div>
  <div class="btns"><button class="b p" data-save>Speichern</button><button class="b" onclick="refill()">Nachgefüllt (voll)</button></div>
  <div class="btns"><button class="b" onclick="if(confirm('Zähler zurücksetzen?'))cmd({cmd:'resetStats'})">Zähler zurücksetzen</button></div>
 </div>
</div>
<div class="card">
 <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M2 12c3-5 10-6 14-2l4-3v10l-4-3c-4 4-11 3-14-2z"/><circle cx="7" cy="11" r=".8" fill="currentColor"/></svg>Zeitplan</h2>
 <div class="mut">Bis zu 8 Fütterungszeiten. Uhrzeit kommt per NTP aus dem Internet (Zeitzone unter „System“).</div>
 <div id="schedList"></div>
 <div class="btns"><button class="b p" data-save>Zeitplan speichern</button></div>
</div>
</section>

<!-- ============================================================ RÜHRER -->
<section id="t-stir">
<div class="ptitle">Rührer</div>
<div class="grid">
 <div class="card">
  <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="2"/><path d="M12 10C11 6 12 3 15 3s2 5-1 8"/><path d="M13.7 13c3 2.6 4.6 5.3 2.6 7.3s-4.6-2.6-3.3-6.3"/><path d="M10.3 13C6.4 14 3.6 13 3.6 10.2s4.5-2.5 6.7.8"/></svg>Rührer manuell</h2>
  <div class="motor"><svg class="ic spin" id="stirIco2" style="width:34px;height:34px;color:var(--acc)" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="2"/><path d="M12 10C11 6 12 3 15 3s2 5-1 8"/><path d="M13.7 13c3 2.6 4.6 5.3 2.6 7.3s-4.6-2.6-3.3-6.3"/><path d="M10.3 13C6.4 14 3.6 13 3.6 10.2s4.5-2.5 6.7.8"/></svg><div class="mbar"><i id="stirBar2"></i></div><b id="stirV2" style="min-width:60px;text-align:right">0 %</b></div>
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
  <h2>Rührer-Zeitplan</h2>
  <div class="info">In diesen Zeitfenstern läuft der Rührer mit der eingestellten Geschwindigkeit und Richtung, egal welche Betriebsart oben gewählt ist. Außerhalb gilt die Betriebsart (für „nur nach Zeitplan“ oben „Aus“ wählen). Fütterung und manueller Betrieb haben Vorrang.</div>
  <div class="mut" id="ssCount" style="margin:4px 0 6px"></div>
  <div class="mut" id="ssEmpty" style="padding:8px 0">Noch kein Zeitfenster angelegt.</div>
  <div id="stirSchedList"></div>
  <div class="btns"><button class="b" onclick="ssAdd()">+ Zeitfenster</button><button class="b p" data-save>Speichern</button></div>
  <details class="adv"><summary>Automatisch füllen</summary>
   <div class="info">Legt viele Zeitfenster auf einmal an, z.B. „ab 00:00 alle 30 min für 2 min“ = 48 Zeitfenster über den Tag. Ersetzt die bisherigen.</div>
   <div class="row"><label>Ab</label><input type="time" id="ssfStart" value="00:00"></div>
   <div class="row"><label>Alle</label><div class="in"><input type="number" id="ssfEvery" value="30" min="1" max="1440"><span class="unit">min</span></div></div>
   <div class="row"><label>Dauer je</label><div class="in"><input type="number" id="ssfDur" value="2" min="1" max="1440"><span class="unit">min</span></div></div>
   <div class="row"><label>Geschwindigkeit</label><div class="in"><input type="number" id="ssfSpeed" value="50" min="0" max="100"><span class="unit">%</span></div></div>
   <div class="row"><label>Richtung</label><select id="ssfDir"><option value="0">Vorwärts</option><option value="1">Rückwärts</option><option value="2" selected>Wechselnd</option></select></div>
   <div class="btns"><button class="b p" onclick="ssFill()">Anlegen</button></div>
  </details>
 </div>
 <div class="card">
  <h2>Motor-Einstellungen Rührer</h2>
  <div class="row"><label>Drehrichtung umkehren</label><input type="checkbox" data-k="stir.invert"></div>
  <div class="row"><label>Bremsmodus (Slow Decay)</label><input type="checkbox" data-k="stir.brake"></div>
  <div class="mut">Nur bei PWM direkt auf IN1/IN2 (kein EN-Pin, z.B. DRV8871, DRV8833). Langsame Drehzahlen werden damit ruhiger und gleichmäßiger.</div>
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
<div class="ptitle">Pumpe</div>
<div class="grid">
 <div class="card">
  <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3s6 7 6 11a6 6 0 0 1-12 0c0-4 6-11 6-11z"/><path d="M9.5 15a2.5 2.5 0 0 0 2.5 2.5"/></svg>Pumpe manuell</h2>
  <div class="motor"><svg class="ic flow" id="pumpIco2" style="width:34px;height:34px;color:var(--acc)" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3s6 7 6 11a6 6 0 0 1-12 0c0-4 6-11 6-11z"/><path d="M9.5 15a2.5 2.5 0 0 0 2.5 2.5"/></svg><div class="mbar"><i id="pumpBar2"></i></div><b id="pumpV2" style="min-width:60px;text-align:right">0 %</b></div>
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
<div class="card" id="hose">
  <h2>Schlauch leer ziehen <span class="badge" id="hoseB"></span></h2>
  <div class="info">Nach jeder Dosierung läuft die Pumpe rückwärts und zieht das Futter aus dem Schlauch zurück in den Behälter. Es tropft nichts nach und im Schlauch verdirbt kein Futter. Bei der nächsten Dosierung wird der Schlauch automatisch erst wieder gefüllt, die Futtermenge stimmt also trotzdem.</div>
  <div class="row"><label>Nach jeder Dosierung leer ziehen</label><input type="checkbox" data-k="pump.retract"></div>
  <div class="row"><label>Schlauchvolumen (Menge zum Leerziehen)</label><div class="in"><input type="number" data-k="pump.retractMl" id="hoseMl" min="0" step="0.1"><span class="unit">ml</span></div></div>
  <div class="mut">Lieber 10–20 % mehr eintragen: Zieht die Pumpe etwas Luft mit, ist das unschädlich.</div>
  <div class="btns"><button class="b p" data-save>Speichern</button><button class="b" onclick="cmd({cmd:'retractNow'})">Jetzt leer ziehen</button></div>
  <h3>Schlauchvolumen ausmessen</h3>
  <div class="mut">Voraussetzung: Pumpe vorwärts kalibriert.<br>1. „Jetzt leer ziehen“ drücken, bis der Schlauch leer ist.<br>2. „Messung starten“ – die Pumpe füllt den Schlauch.<br>3. Sobald vorne Futter herauskommt: „Futter kommt raus“ drücken.</div>
  <div class="btns"><button class="b g" id="hoseGo" onclick="hoseStart()">Messung starten</button><button class="b r" onclick="hoseStop()">Futter kommt raus</button></div>
  <div class="mut" id="hoseRes"></div>
 </div>
 <div class="card">
  <h2>Pumpen-Einstellungen</h2>
  <div class="row"><label>Geschwindigkeit beim Dosieren</label><div class="in"><input type="number" data-k="pump.speed" min="1" max="100"><span class="unit">%</span></div></div>
  <div class="warnbox">Die Kalibrierung gilt für genau diese Geschwindigkeit. Nach Änderung bitte neu kalibrieren.</div>
  <div class="row"><label>Förderrate vorwärts</label><div class="in"><input type="number" data-k="pump.mlsFwd" min="0" step="0.0001"><span class="unit">ml/s</span></div></div>
  <div class="row"><label>Förderrate rückwärts</label><div class="in"><input type="number" data-k="pump.mlsRev" min="0" step="0.0001"><span class="unit">ml/s</span></div></div>
  <div class="row"><label>Max. Menge pro Dosierung</label><div class="in"><input type="number" data-k="pump.maxDoseMl" min="0.1" step="0.1"><span class="unit">ml</span></div></div>
  <h3>Motor</h3>
  <div class="row"><label>Drehrichtung umkehren</label><input type="checkbox" data-k="pump.invert"></div>
  <div class="row"><label>Bremsmodus (Slow Decay)</label><input type="checkbox" data-k="pump.brake"></div>
  <div class="mut">Nur bei PWM direkt auf IN1/IN2 (kein EN-Pin, z.B. DRV8871, DRV8833). Langsame Drehzahlen werden damit ruhiger und gleichmäßiger.</div>
  <div class="row"><label>Anlaufschwelle (min. PWM)</label><div class="in"><input type="number" data-k="pump.minDuty" min="0" max="99"><span class="unit">%</span></div></div>
  <div class="row"><label>Sanftanlauf 0→100 %</label><div class="in"><input type="number" data-k="pump.rampMs" min="0" max="10000" step="50"><span class="unit">ms</span></div></div>
  <div class="row"><label>PWM-Frequenz</label><div class="in"><input type="number" data-k="pump.freq" min="100" max="40000"><span class="unit">Hz</span></div></div>
  <div class="mut">Für genaue Dosierung Sanftanlauf bei 0 lassen.</div>
  <div class="btns"><button class="b p" data-save>Speichern</button><button class="b" onclick="cmd({cmd:'resetLine'})">Schlauch ist gefüllt</button></div>
 </div>
</div>
</section>

<!-- ============================================================ TEMPERATUR -->
<section id="t-cool" class="ffonly">
<div class="ptitle">Kühlung</div>
<div class="grid">
<div class="card" id="coolCard">
  <h2>Kühlung Kältekammer (Peltier) <span class="badge" id="coolB">aus</span></h2>
  <div class="res"><div class="ringwrap"><svg class="ring" viewBox="0 0 120 120"><circle class="rbg" cx="60" cy="60" r="50"/><circle class="rfg" id="coolRing" cx="60" cy="60" r="50"/></svg><div class="rc"><b id="coolPwr">0 %</b><span class="mut">Leistung</span></div></div>
   <div style="flex:1"><div class="mut">Kältekammer</div><div class="big" id="coolT">–</div><div class="mut">Soll <b id="coolSetV">–</b></div></div></div>
  <div class="row"><label>Kühlung aktiv</label><input type="checkbox" data-k="cool.enabled"></div>
  <div class="row"><label>Solltemperatur Kammer</label><div class="in"><input type="number" data-k="cool.set" step="0.5"><span class="unit">°C</span></div></div>
  <h3>PID</h3>
  <div class="row"><label>Kp (P-Anteil)</label><div class="in"><input type="number" data-k="cool.kp" step="1" min="0"><span class="unit">%/K</span></div></div>
  <div class="row"><label>Ki (I-Anteil)</label><div class="in"><input type="number" data-k="cool.ki" step="0.01" min="0"><span class="unit">%/K·s</span></div></div>
  <div class="row"><label>Kd (D-Anteil)</label><div class="in"><input type="number" data-k="cool.kd" step="1" min="0"><span class="unit">%·s/K</span></div></div>
  <div class="mut">Kp: 1 K über Soll → Kp % Leistung. Ki sorgt dafür, dass die Temperatur genau auf dem Sollwert landet. Langsam: Ki erhöhen. Schwingt: Kp und Ki verkleinern. Aktueller I-Anteil: <b id="pidI">–</b></div>
  <h3>Ein/Aus und PWM proportional</h3>
  <div class="row"><label>Hysterese gesamt</label><div class="in"><input type="number" data-k="cool.hyst" step="0.1" min="0.1"><span class="unit">K</span></div></div>
  <div class="mut">Beispiel: Soll 0 °C, Hysterese 2 K → an über +1 °C, aus unter −1 °C.</div>
  <div class="row"><label>Mindestzeit je Schaltzustand (Ein/Aus)</label><div class="in"><input type="number" data-k="cool.minCycle" step="10" min="0"><span class="unit">s</span></div></div>
  <div class="row"><label>Fühler Kältekammer</label><select data-k="cool.sensor" data-n class="sensSel"></select></div>
  <div class="row"><label>Regelung</label><select data-k="cool.mode" data-n><option value="2">PID mit Teillast-PWM (empfohlen)</option><option value="1">PWM proportional</option><option value="0">Ein/Aus mit Hysterese</option></select></div>
  <div class="row"><label>Volle Leistung ab Soll +</label><div class="in"><input type="number" data-k="cool.band" step="0.5" min="0.5"><span class="unit">K</span></div></div>
  <div class="row"><label>Leistung min / max</label><div class="in"><input type="number" data-k="cool.minPwr" min="0" max="100"><input type="number" data-k="cool.maxPwr" min="1" max="100"><span class="unit">%</span></div></div>
  <div class="mut">PWM proportional: Knapp über dem Soll läuft das Peltier mit Mindestleistung, bei „Soll + Band“ mit voller Leistung. Ein Peltier auf Teillast kühlt effizienter und die Warmseite wird weniger heiß.</div>
  <h3>Schutz</h3>
  <div class="row"><label>Fühler Kühlkörper Warmseite</label><select data-k="cool.hotSensor" data-n id="hotSens"></select></div>
  <div class="row"><label>Peltier aus ab</label><div class="in"><input type="number" data-k="cool.hotMax" step="1"><span class="unit">°C</span></div></div>
  <div class="mut">Das Peltier läuft nur, wenn der Lüfter läuft. Mit Tacho wird die echte Drehzahl geprüft. Wird die Warmseite zu heiß oder fällt ein Fühler aus, schaltet das Peltier ab und der Lüfter läuft auf 100 %. Das Peltier geht wieder an, wenn die Warmseite 10 K abgekühlt ist.</div>
  <h3>Ausgang</h3>
  <div class="row"><label>PWM-Frequenz</label><div class="in"><input type="number" data-k="cool.freq" min="1" max="40000"><span class="unit">Hz</span></div></div>
  <div class="mut">Platine CTRL v2.2 (TC4420 + IRLZ44N): 20000–25000 Hz.</div>
  <div class="row"><label>Ausgang invertieren (Low-aktiv)</label><input type="checkbox" data-k="cool.invert"></div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
 </div>
<div class="card" id="fanCard">
  <h2>Lüfter Warmseite <span class="badge" id="fanB">–</span></h2>
  <div class="res"><div class="ringwrap"><svg class="ring" viewBox="0 0 120 120"><circle class="rbg" cx="60" cy="60" r="50"/><circle class="rfg" id="fanRing" cx="60" cy="60" r="50"/></svg><div class="rc"><b id="fanPct">0 %</b><span class="mut">Drehzahl</span></div></div>
   <div style="flex:1"><div class="mut">Kühlkörper Warmseite</div><div class="big" id="hotT">–</div><div class="mut" id="fanRpm"></div></div></div>
  <svg id="fanChart" viewBox="0 0 320 170" style="width:100%;margin-top:10px"></svg>
  <div class="row"><label>Lüfter automatisch</label><input type="checkbox" data-k="fan.enabled"></div>
  <div class="row"><label>Grunddrehzahl (Dauerbetrieb)</label><div class="in"><input type="number" data-k="fan.base" min="0" max="100" oninput="fanChart()"><span class="unit">%</span></div></div>
  <div class="mut">Lüfterkurve: Temperatur der Warmseite → Drehzahl, mindestens die Grunddrehzahl. Zwischen den Punkten wird gleitend gerechnet. Ein 4-Pin-Lüfter dreht auch bei 0 % noch langsam weiter.</div>
  <div id="fanPts"></div>
  <div class="row"><label>Mindestens, solange Peltier kühlt</label><div class="in"><input type="number" data-k="fan.minCool" min="0" max="100"><span class="unit">%</span></div></div>
  <h3>Ausgang</h3>
  <div class="row"><label>PWM-Frequenz</label><div class="in"><input type="number" data-k="fan.freq" min="1" max="40000"><span class="unit">Hz</span></div></div>
  <div class="mut">4-Pin-PC-Lüfter: 25000 Hz, PWM (blau) an J10 Pin 2.</div>
  <h3>Tacho (optional)</h3>
  <div class="mut">Grünes Kabel an einen freien GPIO (unter „GPIO“ einstellen), 10 kΩ Pull-up auf 3,3 V. Dann prüft die Firmware, ob der Lüfter wirklich dreht.</div>
  <div class="row"><label>Impulse pro Umdrehung</label><input type="number" data-k="fan.pulses" min="1" max="8"></div>
  <div class="row"><label>Peltier nur ab</label><div class="in"><input type="number" data-k="fan.minRpm" min="0" step="50"><span class="unit">U/min</span></div></div>
  <div class="btns"><button class="b p" data-save>Speichern</button><button class="b" onclick="cmd({cmd:'fanTest'})">Lüfter-Test 5 s</button></div>
 </div>
<div class="card">
  <h2><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M10.3 3.9L1.8 18a2 2 0 0 0 1.7 3h17a2 2 0 0 0 1.7-3L13.7 3.9a2 2 0 0 0-3.4 0z"/><path d="M12 9v4M12 17h.01"/></svg>Notfall-Alarm</h2>
  <div class="row"><label>Notfall-Alarm aktiv</label><input type="checkbox" data-k="emerg.enabled"></div>
  <div class="row"><label>Futter zu warm ab</label><div class="in"><input type="number" data-k="emerg.temp" min="-10" max="40" step="0.5"><span class="unit">°C</span></div></div>
  <div class="row"><label>Peltier kühlt nicht: Volllast ohne Wirkung seit</label><div class="in"><input type="number" data-k="emerg.failMin" min="0" max="240" step="1"><span class="unit">min</span></div></div>
  <div class="mut">Notfall bei: Kältekammer ab der eingestellten Temperatur, Übertemperatur der Warmseite, Fühlerfehler, Peltier gesperrt (Lüfter steht) oder wenn das Peltier lange auf Volllast läuft und die Kammer trotzdem mehr als 3 °C über dem Soll bleibt (0 = diese Prüfung aus). Gilt nur bei eingeschalteter Kühlung. Dann: Sirene in der App/Weboberfläche, Benachrichtigung mit Alarmton und – falls angeschlossen – der Summer (Pin unter GPIO).</div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
 </div>
</div>
</section>

<section id="t-ntc" class="ffonly">
<div class="ptitle">Fühler</div>
<div class="grid">
<div class="card">
 <h2>NTC – allgemein</h2>
 <details class="adv"><summary>Schaltplan anzeigen</summary><pre class="sch">A „NTC gegen GND“:
3,3V ─ Festwiderstand ─┬─ GPIO
                       └─ NTC ─ GND

B „NTC gegen 3,3 V“ (Platine CTRL v2.2):
3,3V ─ NTC ─┬─ GPIO
            └─ Festwiderstand ─ GND</pre></details>
 <div class="info">Nur ADC1-Pins verwenden (GPIO 32–39), ADC2 funktioniert bei aktivem WLAN nicht. Festwiderstand ≈ NTC-Widerstand im Arbeitsbereich wählen (bei 10k-NTC im Gefrierbereich z.B. 22k–33k für mehr Auflösung). Optional 100 nF vom GPIO nach GND gegen Rauschen.</div>
 <div class="row"><label>Teilerspannung</label><div class="in"><input type="number" data-k="ntc.vccMv" min="1000" max="5500"><span class="unit">mV</span></div></div>
 <div class="row"><label>Messungen je Durchgang</label><input type="number" data-k="ntc.samples" min="1" max="64"></div>
 <div class="row"><label>Glättung</label><div class="in"><input type="number" data-k="ntc.smooth" min="0" max="60" step="1"><span class="unit">s</span></div></div>
 <div class="row"><label>Sprünge verwerfen ab</label><div class="in"><input type="number" data-k="ntc.maxRate" min="0" max="50" step="0.5"><span class="unit">°C/s</span></div></div>
 <div class="info">Plausibilitätsfilter: Ändert sich ein Fühler schneller als hier eingestellt, kann das nicht echt sein (Wackelkontakt, Kondenswasser, Störung). Der Wert wird verworfen und der letzte gute bleibt stehen. Bleibt der neue Wert 3 s lang, wird er übernommen. Häufen sich verworfene Werte, steht beim Fühler „unruhig“. 0 = aus.</div>
 <div class="mut">Je Durchgang werden die Messungen sortiert und nur die mittlere Hälfte gemittelt (Störspitzen fallen heraus). Die Glättung beruhigt die Anzeige zusätzlich: größer = ruhiger, reagiert aber träger. 0 = aus.</div>
 <div class="btns"><button class="b p" data-save>Speichern</button></div>
</div>
</div>
<div class="grid" id="ntcList"></div>
</section>


<!-- ============================================================ LEDs -->
<section id="t-led">
<div class="ptitle">LEDs</div>
<div class="grid">
 <div class="card">
  <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M9 18h6M10 21h4"/><path d="M12 3a6 6 0 0 0-3.5 10.9c.6.5 1 1.2 1 2.1h5c0-.9.4-1.6 1-2.1A6 6 0 0 0 12 3z"/></svg>LEDs (WS2812B)</h2>
  <div class="row"><label>LED-Art</label><select data-k="led.type" data-n onchange="ledType()"><option value="0">Panels 8×8</option><option value="1">LED-Strip</option></select></div>
  <div class="row" id="ledPnRow"><label>Anzahl Panels</label><input type="number" id="ledPn" min="1" max="16" oninput="ledPn()"></div>
  <div class="row" id="ledCntRow"><label>Anzahl LEDs</label><input type="number" data-k="led.count" min="0" max="1024" oninput="briInfo()"></div>
  <div class="mut" id="ledCntHint"></div>
  <div class="row"><label>Modus</label><select data-k="led.mode" data-n><option value="0">Aus</option><option value="1">Feste Farbe</option><option value="2">Regenbogen</option><option value="3">Atmen</option><option value="4">Statusanzeige</option><option value="5">Temperatur (Fühler 1)</option><option value="6">Welle</option><option value="7">Eisglitzern</option><option value="8">Farbwechsel</option><option value="9">Ozean (Lichtspiel)</option><option value="10">Polarlicht</option><option value="11">Komet</option><option value="12">Sternenhimmel</option><option value="13">Abendrot</option></select></div>
  <canvas id="ledPv" class="ledpv"></canvas>
  <div class="mut" id="ledDesc"></div>
  <div class="row" id="ledColRow"><label>Farbe</label><input type="color" data-k="led.color" data-t="color"></div>
  <div class="row" id="ledSpdRow"><label>Geschwindigkeit <b id="spdV"></b></label><input type="range" data-k="led.speed" min="1" max="10"></div>
  <div class="row" id="ledDenRow"><label>Dichte <b id="denV"></b></label><input type="range" data-k="led.density" min="1" max="10"></div>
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
  <div class="row"><label>Strombegrenzung</label><div class="in"><input type="number" data-k="led.maxMa" min="100" step="100" oninput="briInfo()"><span class="unit">mA</span></div></div>
  <div class="mut">Der 5-V-Wandler (TSR 2-2450N) liefert 2 A für alles zusammen. Die Firmware begrenzt die Helligkeit automatisch.</div>
  <div class="row"><label>Farbreihenfolge</label><select data-k="led.order" data-n><option value="0">GRB (WS2812B)</option><option value="1">RGB</option><option value="2">BRG</option><option value="3">RBG</option><option value="4">GBR</option><option value="5">BGR</option></select></div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
 </div>
</div>
<div class="card ffonly">
 <h2>Ausgang L+/L− (S_LED)</h2>
 <div class="mut">Geschalteter 12-V-Ausgang über Q3, z.B. für eine LED-Leiste. Er ist dimmbar.</div>
 <div class="row"><label>Betrieb</label><select data-k="aux.mode" data-n><option value="0">Aus</option><option value="1">Dauernd an</option><option value="2">Nach Zeitplan</option></select></div>
 <div class="row"><label>Helligkeit</label><div class="in"><input type="number" data-k="aux.pct" min="0" max="100"><span class="unit">%</span></div></div>
 <div class="row"><label>Ein / Aus</label><div class="in"><input type="time" data-k="aux.onMin" data-t="time"><input type="time" data-k="aux.offMin" data-t="time"></div></div>
 <div class="row"><label>PWM-Frequenz</label><div class="in"><input type="number" data-k="aux.freq" min="1" max="40000"><span class="unit">Hz</span></div></div>
 <div class="mut">Aktuell: <b id="auxV">–</b></div>
 <div class="btns"><button class="b p" data-save>Speichern</button></div>
</div>
</section>

<!-- ============================================================ GPIO -->
<section id="t-gpio">
<div class="ptitle">GPIO</div>
<div class="card">
 <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="6" y="6" width="12" height="12" rx="2"/><path d="M9 2v4M15 2v4M9 18v4M15 18v4M2 9h4M2 15h4M18 9h4M18 15h4"/></svg>GPIO-Zuordnung</h2>
 <div class="info">Alle Pins frei wählbar. Nach dem Speichern ist ein Neustart nötig. Nicht verfügbare Pins (Flash 6–11) werden nicht angeboten. GPIO 34–39 sind nur Eingänge.</div>
 <table class="pins">
  <tr><td colspan="2"><b>LED-Panels</b></td></tr>
  <tr><td>WS2812B Daten <span class="ffonly">(J3, R12)</span><span class="plonly">(fest GPIO 23)</span></td><td><select class="pin" data-kind="out" data-k="led.pin"></select></td></tr>
  <tr><td colspan="2"><b>H-Brücke – Rührer</b><span class="plonly"> (DRV8871)</span></td></tr>
  <tr><td>IN1 <span class="ffonly">(J10-6 S_R1)</span></td><td><select class="pin" data-kind="out" data-k="stir.in1"></select></td></tr>
  <tr><td>IN2 <span class="ffonly">(J10-7 S_R2)</span></td><td><select class="pin" data-kind="out" data-k="stir.in2"></select></td></tr>
  <tr class="ffonly"><td>EN / PWM (bei CTRL v2.2: keiner)</td><td><select class="pin" data-kind="out" data-k="stir.en"></select></td></tr>
  <tr><td colspan="2"><b>H-Brücke – Dosierpumpe</b><span class="plonly"> (DRV8871)</span></td></tr>
  <tr><td>IN1 <span class="ffonly">(J10-4 S_P1)</span></td><td><select class="pin" data-kind="out" data-k="pump.in1"></select></td></tr>
  <tr><td>IN2 <span class="ffonly">(J10-5 S_P2)</span></td><td><select class="pin" data-kind="out" data-k="pump.in2"></select></td></tr>
  <tr class="ffonly"><td>EN / PWM (bei CTRL v2.2: keiner)</td><td><select class="pin" data-kind="out" data-k="pump.en"></select></td></tr>
  <tr class="ffonly"><td colspan="2"><b>NTC-Fühler (ADC1)</b></td></tr>
  <tr class="ffonly"><td>NTC 1 (J10-8)</td><td><select class="pin" data-kind="adc" data-k="ntc.sensors.0.pin"></select></td></tr>
  <tr class="ffonly"><td>NTC 2 (J10-9)</td><td><select class="pin" data-kind="adc" data-k="ntc.sensors.1.pin"></select></td></tr>
  <tr class="ffonly"><td>NTC 3</td><td><select class="pin" data-kind="adc" data-k="ntc.sensors.2.pin"></select></td></tr>
  <tr><td colspan="2"><b>Sonstiges</b></td></tr>
  <tr class="ffonly"><td>Peltier (J10-1 S_PELT)</td><td><select class="pin" data-kind="out" data-k="cool.pin"></select></td></tr>
  <tr class="ffonly"><td>Lüfter PWM (J10-2 S_FAN)</td><td><select class="pin" data-kind="out" data-k="fan.pin"></select></td></tr>
  <tr class="ffonly"><td>Lüfter Tacho (optional)</td><td><select class="pin" data-kind="in" data-k="fan.tachoPin"></select></td></tr>
  <tr class="ffonly"><td>Ausgang L+/L− (J10-3 S_LED)</td><td><select class="pin" data-kind="out" data-k="aux.pin"></select></td></tr>
  <tr><td>Taster „Dosieren/Stopp“ (gegen GND)</td><td><select class="pin" data-kind="in" data-k="dose.buttonPin"></select></td></tr>
  <tr class="ffonly"><td>Summer Notfall (aktiver Buzzer)</td><td><select class="pin" data-kind="out" data-k="emerg.pin"></select></td></tr>
 </table>
 <div class="info">Jeder GPIO kann nur einmal vergeben werden. Belegte GPIOs sind in den anderen Feldern ausgegraut („belegt: …“). Um einen GPIO neu zu vergeben, stell ihn zuerst bei der alten Funktion auf „– nicht verwendet –“ oder einen anderen GPIO.</div>
 <div class="pinwarn" id="pinWarn"></div>
 <div class="btns"><button class="b p" onclick="savePins()">Speichern &amp; neu starten</button></div>
</div>
<div class="card plonly">
 <h2>Verdrahtung DRV8871</h2>
 <div class="info"><b>Plankton-Automat:</b> je ein DRV8871 für Dosierpumpe und Rührer. Der DRV8871 hat keinen EN-Pin: die PWM läuft direkt auf IN1/IN2 (Standard 20 kHz, unhörbar).<br><br><b>Anschluss je Modul:</b> IN1/IN2 → die GPIOs oben, GND → GND vom ESP32, VM → Motorspannung (6,5–45 V), OUT1/OUT2 → Motor. Der Strom wird über den ILIM-Widerstand begrenzt (z.B. 30 kΩ ≈ 2,2 A).<br><br><b>Bremsmodus (Slow Decay)</b> in den Motor-Einstellungen ist beim DRV8871 empfohlen: In der PWM-Pause wird der Motor kurzgeschlossen statt frei zu laufen. Die Drehzahl folgt dann fast linear der eingestellten Geschwindigkeit, und der Rührer läuft auch bei 10–20 % ruhig und langsam.<br><br>Masse (GND) von ESP32, DRV8871 und Motorversorgung verbinden!</div>
</div>
<div class="card ffonly">
 <h2>Verdrahtung H-Brücke</h2>
 <div class="info"><b>Platine Frostfutter CTRL v2.2:</b> Beim L293D (U2) liegen die EN-Pins fest auf 5 V, deshalb EN überall „nicht verwendet“. Die PWM läuft direkt auf S_P1/S_P2 bzw. S_R1/S_R2, empfohlen sind 1–5 kHz.<br><br><b>EN leer lassen</b> (–) bei DRV8833, MX1508, BTS7960 (R_EN/L_EN fest auf 3,3 V; RPWM/LPWM = IN1/IN2) oder L298N mit gestecktem ENA/ENB-Jumper: dann wird PWM direkt auf IN1/IN2 ausgegeben.<br><br><b>EN belegen</b> bei einem L293D mit herausgeführten EN-Pins (Pin 1 = EN1,2 / Pin 9 = EN3,4), TB6612FNG (PWMA/PWMB) oder L298N ohne Jumper (ENA/ENB): IN1/IN2 geben die Richtung vor, EN die Geschwindigkeit.<br><br>Masse (GND) von ESP32, H-Brücke und Motorversorgung verbinden!</div>
</div>
</section>

<!-- ============================================================ SYSTEM -->
<section id="t-net">
<div class="ptitle">WLAN &amp; Bluetooth</div>
<div class="grid">
<div class="card">
  <h2><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.7 1.7 0 0 0 .3 1.8l.1.1a2 2 0 1 1-2.8 2.8l-.1-.1a1.7 1.7 0 0 0-1.8-.3 1.7 1.7 0 0 0-1 1.5V21a2 2 0 1 1-4 0v-.1a1.7 1.7 0 0 0-1.1-1.5 1.7 1.7 0 0 0-1.8.3l-.1.1a2 2 0 1 1-2.8-2.8l.1-.1a1.7 1.7 0 0 0 .3-1.8 1.7 1.7 0 0 0-1.5-1H3a2 2 0 1 1 0-4h.1a1.7 1.7 0 0 0 1.5-1.1 1.7 1.7 0 0 0-.3-1.8l-.1-.1a2 2 0 1 1 2.8-2.8l.1.1a1.7 1.7 0 0 0 1.8.3H9a1.7 1.7 0 0 0 1-1.5V3a2 2 0 1 1 4 0v.1a1.7 1.7 0 0 0 1 1.5 1.7 1.7 0 0 0 1.8-.3l.1-.1a2 2 0 1 1 2.8 2.8l-.1.1a1.7 1.7 0 0 0-.3 1.8V9a1.7 1.7 0 0 0 1.5 1H21a2 2 0 1 1 0 4h-.1a1.7 1.7 0 0 0-1.5 1z"/></svg>WLAN</h2>
  <div class="row"><label>WLAN-Name (SSID)</label><input type="text" data-k="wifi.ssid" autocomplete="off"></div>
  <div class="row"><label>WLAN-Passwort</label><input type="password" data-k="wifi.pass" id="wpass" autocomplete="new-password"></div>
  <div class="row"><label>Gerätename (http://name.local)</label><input type="text" data-k="wifi.hostname"></div>
  <div class="row"><label>Passwort Setup-WLAN (min. 8)</label><input type="password" data-k="wifi.apPass" placeholder="unverändert" autocomplete="new-password" readonly onfocus="this.removeAttribute('readonly')"></div>
  <div class="row"><label>Zeitzone (POSIX)</label><input type="text" data-k="wifi.tz"></div>
  <div class="row"><label>NTP-Server</label><input type="text" data-k="wifi.ntp"></div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
  <div class="mut">Ohne WLAN-Verbindung öffnet das Gerät den Access-Point „Frostfutter-XXXX“ (Standardpasswort „frostfutter“), Oberfläche dann unter http://192.168.4.1</div>
 </div>
<div class="card">
  <h2><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M7 7l10 10-5 5V2l5 5L7 17"/></svg>Bluetooth</h2>
  <div class="row"><label>Bluetooth nach dem Start</label><input type="checkbox" data-k="ble.enabled"></div>
  <div class="row"><label>Mit WLAN aus nach</label><div class="in"><input type="number" data-k="ble.wifiSec" min="5" max="600" step="1"><span class="unit">s</span></div></div>
  <div class="row"><label>Ohne WLAN aus nach</label><div class="in"><input type="number" data-k="ble.noWifiSec" min="10" max="600" step="1"><span class="unit">s</span></div></div>
  <div class="kv" id="bleInfo"></div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
  <div class="mut">Bluetooth ist nur kurz nach dem Start an: zum Einrichten des WLANs mit der App. Danach wird es abgeschaltet und sein Speicher freigegeben, damit WLAN und Webserver stabil laufen. Ist die App verbunden, wartet es (höchstens 5 min nach dem Start). Wieder an: nach einem Neustart.</div>
 </div>
</div>
</section>

<section id="t-view">
<div class="ptitle">Ansicht</div>
<div class="grid">
<div class="card">
  <h2><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="4" width="18" height="16" rx="2"/><circle cx="9" cy="10" r="2"/><path d="M21 16l-5-5-9 9"/></svg>Hintergrund</h2>
  <div class="bgprev" id="bgPrev"><span>Kein Bild – Standard-Hintergrund</span></div>
  <div class="row"><label>Abdunkeln <b id="bgDimV"></b></label><input type="range" id="bgDim" min="0" max="90" oninput="bgSet()"></div>
  <div class="row"><label>Weichzeichnen <b id="bgBlurV"></b></label><input type="range" id="bgBlur" min="0" max="20" oninput="bgSet()"></div>
  <div class="row"><label>Luftblasen anzeigen</label><input type="checkbox" id="bgSea" onchange="bgSet()"></div>
  <div class="row"><label>Durchsichtigkeit der Felder <b id="glassV"></b></label><input type="range" id="glass" min="0" max="100" oninput="bgSet()"></div>
  <div class="btns"><label class="b p" style="text-align:center">Bild aus Galerie<input type="file" accept="image/*" style="display:none" onchange="bgPick(this)"></label><button class="b" onclick="bgClear()">Entfernen</button></div>
  <div class="mut">Das Bild wird nur auf diesem Handy bzw. in diesem Browser gespeichert, nicht auf dem Automaten. In der Android-App bekommt auch das Widget auf dem Startbildschirm dieses Bild (mit derselben Abdunkelung).</div>
 </div>
<div class="card" id="appCard" style="display:none">
  <h2><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="5" y="2" width="14" height="20" rx="3"/><rect x="8" y="6" width="8" height="5" rx="1"/></svg>Widget (Startbildschirm)</h2>
  <div class="mut">Auswählen, was das Frostfutter-Widget auf dem Startbildschirm anzeigt.</div>
  <div class="btns"><button class="b p" onclick="FrostfutterApp.widgetSettings()">Widget anpassen</button></div>
 </div>
</div>
</section>

<section id="t-plug">
<div class="ptitle">Steckdosen</div>
<div class="mut" style="margin:-4px 2px 12px">Tipp: In der App kannst du Steckdosen unter <b>Aquarium → Steuerung → Steckdosen</b> verwalten, dann trägt die App sie hier automatisch ein.<br>WLAN-Steckdosen mit <b>Tasmota</b>, <b>Shelly</b> oder <b>Tapo</b> schalten. Mit „Beim Füttern ausschalten“ geht z.B. der Abschäumer bei jeder Fütterung aus und nach der eingestellten Zeit automatisch wieder an. Das macht der Automat selbst, das Handy muss dafür nicht an sein.</div>
<div class="grid"><div class="card" id="mtCard">
 <h2>Wartung – Aquarium sauber machen</h2>
 <div class="pst" id="mtSt">Alle Steckdosen mit „Bei Wartung ausschalten“ gehen aus und nach der eingestellten Zeit automatisch wieder an.</div>
 <div class="row"><label>Wieder an nach</label><div class="in"><input type="number" id="mtMin" data-k="maint.min" min="1" max="1440"><span class="unit">min</span></div></div>
 <div class="btns"><button class="b p" id="mtGo" onclick="maintGo()">Wartung starten</button><button class="b" id="mtEnd" onclick="maintStop()" style="display:none">Wartung beenden</button></div>
</div></div>
<div class="grid" id="plugList"></div>
</section>

<section id="t-range">
<div class="ptitle">Messwerte</div>
<div class="grid">
<div class="card" id="rangeCard">
  <h2><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M3 12h4M17 12h4M7 8h10v8H7z"/></svg>Farbbereiche Weitere Geräte</h2>
  <div class="mut">Die vier Grenzen ergeben fünf Bereiche: <b style="color:var(--bad)">rot</b> unter „Rot unter“, <b style="color:var(--warn)">orange</b> von „Rot unter“ bis „Grün von“, <b style="color:var(--ok)">grün</b> von „Grün von“ bis „Grün bis“, <b style="color:var(--warn)">orange</b> bis „Rot über“, darüber <b style="color:var(--bad)">rot</b>. Rot löst eine Benachrichtigung aus.</div>
  <h3>KH</h3>
  <div class="rbar" id="rbar-kh"></div>
  <div class="row"><label>Rot unter</label><div class="in"><input type="number" data-k="range.khRL" min="0" step="0.1" oninput="rangeBars()"><span class="unit">dKH</span></div></div>
  <div class="row"><label>Grün von</label><div class="in"><input type="number" data-k="range.khL" min="0" step="0.1" oninput="rangeBars()"><span class="unit">dKH</span></div></div>
  <div class="row"><label>Grün bis</label><div class="in"><input type="number" data-k="range.khH" min="0" step="0.1" oninput="rangeBars()"><span class="unit">dKH</span></div></div>
  <div class="row"><label>Rot über</label><div class="in"><input type="number" data-k="range.khRH" min="0" step="0.1" oninput="rangeBars()"><span class="unit">dKH</span></div></div>
  <h3>PO₄</h3>
  <div class="rbar" id="rbar-po"></div>
  <div class="row"><label>Rot unter</label><div class="in"><input type="number" data-k="range.poRL" min="0" step="0.005" oninput="rangeBars()"><span class="unit">mg/l</span></div></div>
  <div class="row"><label>Grün von</label><div class="in"><input type="number" data-k="range.poL" min="0" step="0.005" oninput="rangeBars()"><span class="unit">mg/l</span></div></div>
  <div class="row"><label>Grün bis</label><div class="in"><input type="number" data-k="range.poH" min="0" step="0.005" oninput="rangeBars()"><span class="unit">mg/l</span></div></div>
  <div class="row"><label>Rot über</label><div class="in"><input type="number" data-k="range.poRH" min="0" step="0.005" oninput="rangeBars()"><span class="unit">mg/l</span></div></div>
  <h3 style="text-transform:none">pH</h3>
  <div class="rbar" id="rbar-ph"></div>
  <div class="row"><label>Rot unter</label><div class="in"><input type="number" data-k="range.phRL" min="0" step="0.05" oninput="rangeBars()"><span class="unit">pH</span></div></div>
  <div class="row"><label>Grün von</label><div class="in"><input type="number" data-k="range.phL" min="0" step="0.05" oninput="rangeBars()"><span class="unit">pH</span></div></div>
  <div class="row"><label>Grün bis</label><div class="in"><input type="number" data-k="range.phH" min="0" step="0.05" oninput="rangeBars()"><span class="unit">pH</span></div></div>
  <div class="row"><label>Rot über</label><div class="in"><input type="number" data-k="range.phRH" min="0" step="0.05" oninput="rangeBars()"><span class="unit">pH</span></div></div>
  <div class="btns"><button class="b p" data-save>Speichern</button></div>
 </div>
</div>
</section>

<section id="t-sys">
<div class="ptitle">System</div>
<div class="grid">
<div class="card">
  <h2>Info</h2>
  <div class="kv" id="sysInfo"></div>
  <div class="btns"><button class="b" onclick="cmd({cmd:'reboot'});toast('Neustart...')">Neustart</button><button class="b r" onclick="if(confirm('Alle Einstellungen und Kalibrierungen löschen?'))cmd({cmd:'factory'})">Werkseinstellungen</button></div>
 </div>
<div class="card">
  <h2>Firmware-Update</h2>
  <div class="mut">Neue Firmware kabellos aufspielen: Datei <b>Frostfutter-Firmware-x.y.z.bin</b> (bzw. aus der Arduino IDE: <i>Sketch → Kompilierte Binärdatei exportieren</i> → <code>Frostfutter.ino.bin</code>) wählen und hochladen. Einstellungen und Kalibrierungen bleiben erhalten. Nicht die Datei mit „merged“ im Namen nehmen.</div>
  <div class="row"><input type="file" id="fw" accept=".bin,application/octet-stream"></div>
  <div class="bar"><i id="fwBar"></i></div>
  <div class="mut" id="fwMsg"></div>
  <div id="fwApp" style="display:none;margin-top:12px;padding-top:12px;border-top:1px solid var(--line)"><div class="mut" id="fwAppTxt"></div><div class="btns"><button class="b p" onclick="FrostfutterApp.fwInstall()">Aus der App installieren</button></div></div>
  <div class="btns"><button class="b p" onclick="ota()">Hochladen</button></div>
 </div>
<div class="card">
  <h2>Sicherung</h2>
  <div class="mut">Einstellungen als Datei speichern bzw. wiederherstellen (ohne Passwörter).</div>
  <div class="btns"><button class="b" onclick="exportCfg()">Export</button><label class="b" style="text-align:center">Import<input type="file" accept=".json" style="display:none" onchange="importCfg(this)"></label></div>
 </div>
</div>
</section>

</main>
<nav id="tabs"><button data-tab="hub" class="act"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="2.5" y="5" width="19" height="14" rx="2"/><path d="M2.5 9c2 1.4 4 1.4 6.3 0s4.300-1.400 6.400 0 4.200 1.400 6.300 0"/><path d="M8 15c1.500-2 4-2 5.500 0-1.500 2-4 2-5.500 0zM13.500 15l2-1.300v2.600z"/></svg>Aquarien</button><button data-tab="ctl"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><rect x="3.500" y="3.500" width="7" height="7" rx="2"/><rect x="13.500" y="3.500" width="7" height="7" rx="2"/><rect x="3.500" y="13.500" width="7" height="7" rx="2"/><rect x="13.500" y="13.500" width="7" height="7" rx="2"/></svg>Steuerung</button><button data-tab="home"><svg class="ic" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M6 3h12v6H6zM8 9v9a3 3 0 0 0 3 3h2a3 3 0 0 0 3-3V9"/><path d="M8 14h8"/></svg>Automat</button></nav>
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
let curTab='ctl';
// In der App: „Aquarien“ und Zurück führen zur Aquarien-Seite der App
const inApp=()=>!!(window.FrostfutterApp&&FrostfutterApp.home),toApp=()=>{if(inApp())FrostfutterApp.home()};
const CTX=(()=>{try{return JSON.parse(FrostfutterApp.devCtx())}catch(e){return null}})();
let devType='frostfutter';
const isPl=()=>devType=='plankton';
const DEVN={frostfutter:['Frostfutter','Frostfutter-Automat'],plankton:['Plankton','Plankton-Automat']};
function headUpd(){const n=DEVN[devType];$('#devName').textContent=(CTX&&CTX.name)||n[1];$('#ctlSub').textContent=n[1]+(CTX&&CTX.aq?' · '+CTX.aq:'')}
function applyType(t){if(!DEVN[t]||t==devType)return;devType=t;document.body.classList.toggle('pl',isPl());const n=DEVN[t];
 headUpd();document.title=document.title.replace(/Frostfutter-Automat|Plankton-Automat/,n[1]);
 if(window.DEMO_ICONS&&DEMO_ICONS[t])$('#devIcon').src=DEMO_ICONS[t];
 const lp=$('[data-k="led.pin"]');if(lp)lp.disabled=isPl();mIdx=null;
 if(isPl()&&$('section.act.ffonly'))show('ctl')}
function show(t){if(t=='hub'){toApp();return}if(!$('#t-'+t)||(isPl()&&$('#t-'+t).classList.contains('ffonly')))t='ctl';curTab=t;
 $$('section').forEach(x=>x.classList.toggle('act',x.id=='t-'+t));$$('nav [data-tab]').forEach(x=>x.classList.toggle('act',x.dataset.tab==t||(x.dataset.tab=='ctl'&&!['home','ctl'].includes(t))));
 $('#back').style.display=inApp()||!['home','ctl'].includes(t)?'':'none';history.replaceState(null,'','#'+t);scrollTo(0,0)}
// Zurück: Unterseite -> Steuerung -> (App: Aquarien | Browser: Automat)
function backStep(){const m=$('#kbm');if(m&&m.classList.contains('open')){kbClose();return 1}if(!['home','ctl'].includes(curTab)){show('ctl');return 1}return 0}
function goBack(){if(backStep())return;if(inApp())toApp();else show(curTab=='ctl'?'home':'ctl')}
$$('[data-tab]').forEach(b=>b.onclick=e=>{e.stopPropagation();show(b.dataset.tab)});
if(!inApp())$('nav [data-tab="hub"]').style.display='none';
headUpd();show(location.hash.slice(1)||'ctl');
function feed(){if(S&&S.phase!='idle'){toast('Läuft bereits – „Stopp“ zum Abbrechen');return}cmd({cmd:'dose',ml:+$('#qMl').value})}
function mlLbl(){$('#feedMl').textContent=f(+$('#qMl').value)+' ml'}
function stepMl(d){const e=$('#qMl');e.value=Math.max(0.5,Math.round(((+e.value||0)+d)*10)/10);mlLbl()}
function ring(id,fr){const c=$(id);if(!c)return;const L=2*Math.PI*+c.getAttribute('r');c.style.strokeDasharray=L;c.style.strokeDashoffset=L*(1-Math.max(0,Math.min(1,fr||0)))}
function anim(id,v){const e=$(id);if(!e)return;e.style.animationPlayState=v?'running':'paused';if(v){e.style.animationDuration=(0.3+(100-Math.abs(v))/100*1.5)+'s';e.style.animationDirection=v<0?'reverse':'normal'}}

// ---------------------------------------------------------------- Dynamische Elemente
const NSS=48;
function buildStirSched(){let h='';for(let i=0;i<NSS;i++){const k=`stir.sched.${i}`;h+=`<div class="ssched" id="ss${i}" style="display:none"><div class="ssr"><span class="ssn">${i+1}</span><input type="checkbox" data-k="${k}.enabled" title="aktiv"><input type="time" data-k="${k}.min" data-t="time"><div class="in"><input type="number" data-k="${k}.dur" min="1" max="1440" title="Dauer"><span class="unit">min</span></div><button class="b ssx" title="Entfernen" onclick="ssDel(${i})">✕</button></div><div class="ssr"><div class="in"><input type="number" data-k="${k}.speed" min="0" max="100" title="Geschwindigkeit"><span class="unit">%</span></div><select data-k="${k}.dir" data-n><option value="0">Vorwärts</option><option value="1">Rückwärts</option><option value="2">Wechselnd</option></select></div><div class="days" data-k="${k}.days" data-t="days">${DAYS.map((d,j)=>`<label>${d}<input type="checkbox" data-b="${j}"></label>`).join('')}</div></div>`}$('#stirSchedList').innerHTML=h}
function ssShow(){if(!C||!C.stir||!C.stir.sched)return;let n=0;C.stir.sched.forEach((e,i)=>{const el=$('#ss'+i);if(!el)return;const on=e.enabled||el.dataset.open=='1';el.style.display=on?'':'none';if(on)n++});
 $('#ssCount').textContent=`${C.stir.sched.filter(e=>e.enabled).length} von ${NSS} aktiv`;$('#ssEmpty').style.display=n?'none':''}
function ssAdd(){for(let i=0;i<NSS;i++){const el=$('#ss'+i);if(el.style.display=='none'){el.dataset.open='1';el.style.display='';$(`[data-k="stir.sched.${i}.enabled"]`).checked=true;$('#ssEmpty').style.display='none';el.scrollIntoView({block:'center',behavior:'smooth'});return}}toast(`Alle ${NSS} Zeitfenster sind belegt`)}
function ssDel(i){const el=$('#ss'+i);$(`[data-k="stir.sched.${i}.enabled"]`).checked=false;el.dataset.open='';el.style.display='none'}
function ssFill(){const st=$('#ssfStart').value||'00:00',ev=+$('#ssfEvery').value,du=+$('#ssfDur').value,sp=+$('#ssfSpeed').value,dr=+$('#ssfDir').value;
 if(!(ev>=1&&du>=1)){toast('Abstand und Dauer angeben');return}const [hh,mm]=st.split(':').map(Number);let m=hh*60+mm,list=[];while(m<1440&&list.length<NSS){list.push(m);m+=ev}
 if(!confirm(`${list.length} Zeitfenster anlegen (alle ${ev} min für ${du} min, ab ${st})? Die bisherigen Rührer-Zeitpläne werden ersetzt.`))return;
 const sched=[];for(let i=0;i<NSS;i++)sched.push(i<list.length?{enabled:true,min:list[i],dur:du,speed:sp,dir:dr,days:127}:{enabled:false});
 saveCfg({stir:{sched}});$$('.ssched').forEach(e=>e.dataset.open='')}
function buildSched(){let h='';for(let i=0;i<8;i++){h+=`<div class="sched"><input type="checkbox" data-k="sched.${i}.enabled" title="aktiv"><input type="time" data-k="sched.${i}.min" data-t="time"><div class="in"><input type="number" data-k="sched.${i}.ml" step="0.1" min="0.1"><span class="unit">ml</span></div><div class="days" data-k="sched.${i}.days" data-t="days">${DAYS.map((d,j)=>`<label>${d}<input type="checkbox" data-b="${j}"></label>`).join('')}</div></div>`}$('#schedList').innerHTML=h}
function buildNtc(){let h='',o='';for(let i=0;i<3;i++){const p=`ntc.sensors.${i}.`;o+=`<option value="${i}">Fühler ${i+1}</option>`;
h+=`<div class="card" id="ntc${i}"><h2>Fühler ${i+1} <span class="badge" id="ntcB${i}"></span></h2>
<div class="temp" style="margin-bottom:8px"><div class="v" id="ntcT${i}">–</div><div class="mut" id="ntcI${i}"></div></div>
<div class="row"><label>Aktiv</label><input type="checkbox" data-k="${p}enabled"></div>
<div class="row"><label>Name</label><input type="text" data-k="${p}name" maxlength="19"></div>
<div class="row"><label>Nennwiderstand R25</label><div class="in"><input type="number" data-k="${p}r25" step="1"><span class="unit">Ω</span></div></div>
<div class="row"><label>B-Wert (Beta)</label><div class="in"><input type="number" data-k="${p}beta" step="1"><span class="unit">K</span></div></div>
<div class="row"><label>Festwiderstand</label><div class="in"><input type="number" data-k="${p}rSeries" step="1"><span class="unit">Ω</span></div></div>
<div class="row"><label>Schaltung</label><select data-k="${p}ntcToGnd" data-t="bool"><option value="1">A: NTC gegen GND</option><option value="0">B: NTC gegen 3,3 V (Platine CTRL v2.2)</option></select></div>
<div class="row"><label>Offset</label><div class="in"><input type="number" data-k="${p}offset" step="0.01"><span class="unit">°C</span></div></div>
<div class="row"><label>Alarm</label><input type="checkbox" data-k="${p}alarm"></div>
<div class="row"><label>Alarm unter</label><div class="in"><input type="number" data-k="${p}tMin" step="0.5"><span class="unit">°C</span></div></div>
<div class="row"><label>Alarm über</label><div class="in"><input type="number" data-k="${p}tMax" step="0.5"><span class="unit">°C</span></div></div>
<div class="btns"><button class="b p" data-save>Speichern</button></div>
<details class="adv"><summary>Kalibrieren</summary><div class="info" style="margin-top:12px">Reihenfolge: <b>zuerst</b> die 2-Punkt-Kalibrierung unten, danach – nur falls nötig – den Offset mit einem Punkt feinjustieren. Vor jedem Punkt warten, bis „stabil ✓“ erscheint.</div>
<div class="kv" style="margin-top:8px"><span>Aktuell</span><b id="ptLive${i}">–</b></div>
<h3>Kalibrieren (1 Punkt → Offset)</h3>
<div class="row"><label>Referenztemperatur</label><div class="in"><input type="number" id="ref${i}" step="0.1" placeholder="z.B. 0,0 (Eiswasser)"><span class="unit">°C</span></div></div>
<div class="btns"><button class="b" onclick="ntcCal(${i})">Offset übernehmen</button></div>
<h3>Kalibrieren (2 Punkte → B-Wert &amp; R25)</h3>
<div class="mut">Fühler nacheinander in zwei bekannte Temperaturen bringen (z.B. Eiswasser und warmes Wasser, beide mit Referenzthermometer messen), jeweils warten bis „stabil ✓“ erscheint, Temperatur eintragen und Punkt erfassen. Danach „Berechnen“ – das Ergebnis wird sofort gespeichert und der Offset auf 0 gesetzt.</div>
<div class="row"><div class="in"><input type="number" id="p1t${i}" step="0.1" placeholder="T1 °C"><button class="b" onclick="ntcPt(${i},1)">Punkt 1</button></div></div>
<div class="row"><div class="in"><input type="number" id="p2t${i}" step="0.1" placeholder="T2 °C"><button class="b" onclick="ntcPt(${i},2)">Punkt 2</button></div></div>
<div class="mut" id="ptI${i}"></div>
<div class="btns"><button class="b" onclick="ntcBeta(${i})">B-Wert &amp; R25 berechnen</button></div></details>
</div>`}
$('#ntcList').innerHTML=h;addNeg();$$('.sensSel').forEach(e=>e.innerHTML=o);$('#hotSens').innerHTML='<option value="-1">– keiner –</option>'+o;
 $('#fanPts').innerHTML=[0,1,2,3].map(i=>`<div class="fpt"><span class="mut">P${i+1}</span><input type="number" data-k="fan.curve.${i}.t" step="1" oninput="fanChart()"><span class="unit">°C</span><span class="mut">→</span><input type="number" data-k="fan.curve.${i}.p" min="0" max="100" oninput="fanChart()"><span class="unit">%</span></div>`).join('')}
function buildPins(){$$('select.pin').forEach(s=>{const k=s.dataset.kind;let h='<option value="-1">– nicht verwendet –</option>';GPIOS.forEach(g=>{if(k=='out'&&g>=34)return;if(k=='adc'&&g<32)return;let n=`GPIO ${g}`;if(g>=34)n+=' (nur Eingang)';if(STRAP[g])n+=` ⚠ ${STRAP[g]}`;h+=`<option value="${g}">${n}</option>`});s.innerHTML=h;s.dataset.n='';s.onchange=checkPins})}
function buildPlugs(){let h='';for(let i=0;i<8;i++){const k=`plugs.${i}`;h+=`<div class="card plug" id="pl${i}">
 <h2><span class="pdot" id="pd${i}"></span><span id="pn${i}">Steckdose ${i+1}</span></h2>
 <div class="pst" id="ps${i}">nicht eingerichtet</div>
 <div class="btns pbt"><button class="b p" onclick="plugCmd(${i},1)">Ein</button><button class="b" onclick="plugCmd(${i},0)">Aus</button><button class="b" id="pp${i}" onclick="plugCmd(${i},this.dataset.a==3?3:2)">Pause testen</button></div>
 <div class="row"><label>Aktiv</label><input type="checkbox" data-k="${k}.enabled"></div>
 <div class="row"><label>Name</label><input type="text" data-k="${k}.name" maxlength="24"></div>
 <div class="row"><label>Art</label><select data-k="${k}.type" data-n onchange="plugType(${i})"><option value="0">Tasmota</option><option value="1">Shelly Plus / Gen2 / Gen3</option><option value="2">Shelly (1. Generation)</option><option value="3">Tapo (P100 / P110 / P115)</option></select></div>
 <div class="row"><label>IP-Adresse</label><input type="text" data-k="${k}.host" placeholder="z.B. 192.168.178.70" inputmode="url" autocapitalize="off" spellcheck="false"></div>
 <div class="row prel"><label>Relais</label><div class="in"><input type="number" data-k="${k}.ch" min="0" max="8"><span class="unit">Nr.</span></div></div>
 <div class="row ptap"><label>TP-Link-Konto</label><input type="email" data-k="${k}.user" placeholder="E-Mail (nur bei älterer Tapo-Firmware nötig)" autocapitalize="off" spellcheck="false" autocomplete="off"></div>
 <div class="row ptas"><label>Passwort</label><input type="password" data-k="${k}.pass" placeholder="nur falls in Tasmota gesetzt" autocomplete="off"></div>
 <div class="row"><label>Beim Füttern ausschalten</label><input type="checkbox" data-k="${k}.feedPause"></div>
 <div class="row"><label>Wieder an nach</label><div class="in"><input type="number" data-k="${k}.pauseMin" min="1" max="720"><span class="unit">min</span></div></div>
 <div class="row"><label>Bei Wartung ausschalten</label><input type="checkbox" data-k="${k}.maint"></div>
 <div class="mut">Die Zeit zählt ab dem Ende der Fütterung. Relais: bei Steckdosen mit nur einem Ausgang 1. <span class="pshe">Shelly schaltet sich zusätzlich nach Pause + 15 min selbst wieder ein, falls der Automat ausfällt. Ein Shelly-Passwort darf nicht gesetzt sein.</span></div>
 <div class="btns"><button class="b p" data-save>Speichern</button></div></div>`}$('#plugList').innerHTML=h}
function maintGo(){const m=Math.max(1,Math.min(1440,+$('#mtMin').value||60));saveCfg({maint:{min:m}});cmd({cmd:'maint',min:m});toast('Wartung: Pumpen '+m+' min aus')}
function maintStop(){cmd({cmd:'maint',min:0});toast('Wartung beendet')}
function plugType(i){const t=+$(`[data-k="plugs.${i}.type"]`).value;$(`#pl${i} .ptas`).style.display=t==0||t==3?'':'none';$(`#pl${i} .ptap`).style.display=t==3?'':'none';$(`#pl${i} .prel`).style.display=t==3?'none':'';$(`#pl${i} .pshe`).style.display=t==1||t==2?'':'none';const pw=$(`[data-k="plugs.${i}.pass"]`);if(pw)pw.placeholder=C&&C.plugs&&C.plugs[i]&&C.plugs[i].hasPass?'unverändert (gespeichert)':t==3?'Passwort wie in der Tapo-App':'nur falls in Tasmota gesetzt'}
function plugCmd(i,a){if(C&&C.plugs&&!C.plugs[i].enabled){toast('Erst „Aktiv“ anhaken und speichern');return}cmd({cmd:'plug',i,a});toast(a==1?'Wird eingeschaltet …':a==0?'Wird ausgeschaltet …':a==2?'Pause gestartet':'Pause beendet')}
function plugShow(){const s=S;if(!s||!s.plugs||!C||!C.plugs)return;let on=0,act=0,pz=0;const firstFree=C.plugs.findIndex(c=>!c.enabled);
 s.plugs.forEach((p,i)=>{const c=C.plugs[i],e=$('#ps'+i);if(!e)return;$('#pn'+i).textContent=c.name||('Steckdose '+(i+1));
  const d=$('#pd'+i),b=$('#pp'+i);$('#pl'+i).style.display=c.enabled||i==firstFree?'':'none';if(!c.enabled){e.textContent='nicht eingerichtet';d.className='pdot';b.dataset.a='';b.textContent='Pause testen';return}act++;
  if(p.on==1)on++;if(p.paused)pz++;
  let t=p.on==1?'An':p.on==0?'Aus':(p.err||'nicht erreichbar');if(p.w!=null&&p.on>=0)t+=' · '+f(p.w,1)+' W';
  if(p.maint)t+=' · Wartung';
  else if(p.paused)t+=p.left<0?' · Pause, Fütterung läuft':` · wieder an in ${Math.floor(p.left/60)}:${pad(p.left%60)} min`;
  else if(c.feedPause)t+=` · beim Füttern ${c.pauseMin} min aus`;
  e.textContent=t;d.className='pdot '+(p.on==1?'on':p.on==0?'off':'bad');b.dataset.a=p.paused?3:2;b.textContent=p.paused?'Pause beenden':'Pause testen'});
 const ml=s.maint||0,mt=$('#mtSt');if(mt){mt.textContent=ml>0?`Wartung läuft – Pumpen wieder an in ${Math.floor(ml/60)}:${pad(ml%60)} min`:'Alle Steckdosen mit „Bei Wartung ausschalten“ gehen aus und nach der eingestellten Zeit automatisch wieder an.';$('#mtGo').textContent=ml>0?'Neu starten':'Wartung starten';$('#mtEnd').style.display=ml>0?'':'none';$('#mtCard').classList.toggle('mton',ml>0)}
 cst('plug',ml>0?`Wartung · noch ${Math.ceil(ml/60)} min`:!act?'keine eingerichtet':pz?pz+' pausiert':`${on} von ${act} an`,ml>0||pz?'warn':'')}
buildSched();buildStirSched();buildNtc();buildPins();buildPlugs();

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
 $('#qMl').value=$('#qMl').value||C.dose.defaultMl;mlLbl();
 $$('.calSec').forEach(e=>e.value=C.pump.calSec);
 ledType();checkPins();calInfo();fanChart();ssShow();for(let i=0;i<8;i++)plugType(i)}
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
async function loadCfg(){try{const r=await fetch('/api/config');C=await r.json();fill();rangeBars();if(typeof reefLast!='undefined'&&reefLast)reefUpdate(reefLast)}catch(e){setTimeout(loadCfg,2000)}}

// ---------------------------------------------------------------- Aktionen
const radio=n=>+($(`input[name=${n}]:checked`).value);
function stirStart(){cmd({cmd:'stir',speed:+$('#msSp').value,dir:radio('msDir'),sec:+$('#msSec').value})}
function pumpStart(){cmd({cmd:'pump',speed:+$('#mpSp').value,dir:radio('mpDir'),sec:+$('#mpSec').value})}
let hoseT0=0;
function hoseStart(){if(!(C.pump.mlsFwd>0)){toast('Erst die Pumpe vorwärts kalibrieren');return}hoseT0=Date.now();cmd({cmd:'pump',dir:0,speed:C.pump.speed,sec:0});$('#hoseRes').textContent='Pumpe füllt den Schlauch …'}
function hoseStop(){if(!hoseT0){cmd({cmd:'pumpStop'});return}cmd({cmd:'pumpStop'});cmd({cmd:'resetLine'});const sec=(Date.now()-hoseT0)/1000;hoseT0=0;
 const ml=sec*C.pump.mlsFwd,sug=Math.ceil(ml*1.15*10)/10;$('#hoseMl').value=sug;
 $('#hoseRes').textContent=`Gemessen: ${f(sec,1)} s ≈ ${f(ml,2)} ml Schlauchvolumen. Vorschlag mit Reserve: ${f(sug,1)} ml – jetzt „Speichern“.`}
function fanPts(){return [0,1,2,3].map(i=>({t:+$(`[data-k="fan.curve.${i}.t"]`).value,p:+$(`[data-k="fan.curve.${i}.p"]`).value}))}
function fanChart(){const sv=$('#fanChart');if(!sv)return;const P=fanPts(),t0=Math.min(...P.map(q=>q.t))-10,t1=Math.max(...P.map(q=>q.t))+10,W=320,H=170,L=34,B=24,
 X=t=>L+(t-t0)/(t1-t0)*(W-L-8),Y=p=>H-B-p/100*(H-B-10);
 let g='';for(const p of [0,50,100])g+=`<line x1="${L}" x2="${W-8}" y1="${Y(p)}" y2="${Y(p)}" stroke="rgba(120,220,255,.12)"/><text x="${L-6}" y="${Y(p)+4}" fill="#84a8bc" font-size="11" text-anchor="end">${p}%</text>`;
 for(let t=Math.ceil(t0/10)*10;t<=t1;t+=10)g+=`<text x="${X(t)}" y="${H-6}" fill="#84a8bc" font-size="11" text-anchor="middle">${t}°</text>`;
 const base=+(($('[data-k="fan.base"]')||{}).value||0),pts=[[t0,base],[P[0].t,Math.max(base,0)],...P.map(q=>[q.t,Math.max(base,q.p)]),[t1,Math.max(base,P[3].p)]];
 g+=`<polyline points="${pts.map(([t,p])=>X(t)+','+Y(p)).join(' ')}" fill="none" stroke="url(#gAcc)" stroke-width="3" stroke-linejoin="round"/>`;
 g+=P.map(q=>`<circle cx="${X(q.t)}" cy="${Y(q.p)}" r="4" fill="#35d6ff"/>`).join('');
 if(S&&C&&C.cool.hotSensor>=0){const n=S.ntc[C.cool.hotSensor];if(n&&n.t!=null)g+=`<line x1="${X(n.t)}" x2="${X(n.t)}" y1="10" y2="${H-B}" stroke="#ffc65c" stroke-dasharray="4 4"/><circle cx="${X(n.t)}" cy="${Y(S.fan)}" r="6" fill="#ffc65c" stroke="#02202e" stroke-width="2"/>`}
 sv.innerHTML=g}
function calCard(d){return $(d?'#calR':'#calF')}
function calStart(d){const s=+$('.calSec',calCard(d)).value||30;cmd({cmd:'calStart',dir:d,sec:s})}
function calSave(d){const c=calCard(d),ml=+$('.calMl',c).value;if(!(ml>0)){toast('Gemessene Menge eintragen');return}
 const sec=(S&&S.cal.done&&S.cal.dir==d)?S.cal.sec:+$('.calSec',c).value;cmd({cmd:'calSave',dir:d,ml,sec});$('.calMl',c).value='';setTimeout(loadCfg,800)}
function calInfo(){if(!C)return;const hb=$('#hoseB');if(hb){const on=C.pump.retract&&C.pump.retractMl>0;hb.textContent=on?'aktiv':'aus';hb.className='badge '+(on?'ok':'');}[[0,C.pump.mlsFwd,'#calFB'],[1,C.pump.mlsRev,'#calRB']].forEach(([d,v,b])=>{const c=calCard(d);
 $('.calRes',c).textContent=v>0?`Aktuell: ${f(v,4)} ml/s = ${f(v*60,2)} ml/min (bei ${C.pump.speed} %)`:'Noch nicht kalibriert';
 $(b).textContent=v>0?'kalibriert':'nicht kalibriert';$(b).className='badge '+(v>0?'ok':'warn')})}
function refill(){const v=prompt('Aktueller Füllstand in ml:',C?C.dose.reservoirMl:250);if(v!==null)cmd({cmd:'refill',ml:+v.replace(',','.')})}
function ntcCal(i){const v=$('#ref'+i).value;if(v===''){toast('Referenztemperatur eintragen');return}cmd({cmd:'ntcCal',idx:i,temp:+v});setTimeout(loadCfg,800)}
// Verlauf des Widerstands je Fühler, um "stabil" zu erkennen (Glättung braucht einige Sekunden)
const ntcHist=[[],[],[]];
function ntcTrack(){if(!S||!S.ntc)return;const now=Date.now();S.ntc.forEach((n,i)=>{if(i>2)return;const h=ntcHist[i];if(n.r>0)h.push([now,n.r]);while(h.length&&now-h[0][0]>20000)h.shift();
 const el=$('#ptLive'+i);if(!el)return;if(!n.enabled){el.textContent='deaktiviert';return}if(n.fault||!n.r){el.textContent='Fühlerfehler';return}
 el.innerHTML=`${f(n.t,2)} °C · ${Math.round(n.r).toLocaleString('de-DE')} Ω · `+(ntcStable(i)?'<span style="color:var(--ok)">stabil ✓</span>':'<span style="color:var(--warn)">wird noch stabil …</span>')})}
function ntcStable(i){const h=ntcHist[i];if(h.length<8||h[h.length-1][0]-h[0][0]<12000)return false;const v=h.filter(x=>x[0]>h[h.length-1][0]-12000).map(x=>x[1]),mn=Math.min(...v),mx=Math.max(...v);return (mx-mn)/mn<0.01}
function ntcPt(i,p){const t=$(`#p${p}t${i}`).value,r=S&&S.ntc[i].r;if(t===''||!r){toast('Temperatur eintragen / Fühler prüfen');return}
 if(!ntcStable(i)&&!confirm('Der Messwert ist noch nicht stabil (Fühler braucht nach dem Umsetzen etwa 30–60 s). Trotzdem übernehmen?'))return;
 ntcPts[i]=ntcPts[i]||{};ntcPts[i][p]={t:+t,r};const q=ntcPts[i];$('#ptI'+i).textContent=[1,2].filter(k=>q[k]).map(k=>`P${k}: ${q[k].t} °C ↔ ${q[k].r} Ω`).join('   ')}
function ntcBeta(i){const q=ntcPts[i];if(!q||!q[1]||!q[2]){toast('Erst beide Punkte erfassen');return}
 const T1=q[1].t+273.15,T2=q[2].t+273.15;if(Math.abs(T1-T2)<5){toast('Temperaturen zu nah beieinander (min. 5 K)');return}
 const cold=T1<T2?q[1]:q[2],warm=T1<T2?q[2]:q[1];
 if(warm.r>=cold.r){alert('Beim warmen Punkt ist der Widerstand GRÖSSER als beim kalten – bei einem NTC muss er kleiner sein.\n\nFast immer ist die „Schaltung“ falsch eingestellt. Bei der Platine CTRL v2.2 muss dort „B: NTC gegen 3,3 V“ stehen.\n\nBitte Schaltung umstellen, speichern und beide Punkte neu erfassen.');return}
 const B=Math.log(q[1].r/q[2].r)/(1/T1-1/T2),R25=q[1].r/Math.exp(B*(1/T1-1/298.15));
 if(B<2000||B>6000){alert(`Ergebnis unplausibel: B = ${Math.round(B)} K (üblich 3000–4500 K).\n\nMeist war der Fühler beim Erfassen noch nicht auf Temperatur, oder Festwiderstand/Schaltung stimmen nicht. Bitte Punkte erst bei „stabil ✓“ erfassen. Nichts gespeichert.`);return}
 const c=$('#ntc'+i);$(`[data-k="ntc.sensors.${i}.beta"]`,c).value=Math.round(B);$(`[data-k="ntc.sensors.${i}.r25"]`,c).value=Math.round(R25);$(`[data-k="ntc.sensors.${i}.offset"]`,c).value=0;
 const arr=[];arr[i]={beta:Math.round(B),r25:Math.round(R25),offset:0};saveCfg({ntc:{sensors:arr}});ntcPts[i]={};$('#ptI'+i).textContent='';
 toast(`Gespeichert: B = ${Math.round(B)} K, R25 = ${Math.round(R25)} Ω, Offset 0`)}
function ledIsStrip(){const e=$('[data-k="led.type"]');return e&&e.value=='1'}
function ledType(){const st=ledIsStrip(),c=$('[data-k="led.count"]');$('#ledPnRow').style.display=st?'none':'';$('#ledCntRow').style.display=st?'':'none';
 if(!st){const p=Math.max(1,Math.round((+c.value||64)/64));$('#ledPn').value=p;c.value=p*64}
 $('#ledCntHint').textContent=st?'Anzahl der LEDs auf dem Strip eintragen (steht meist auf der Verpackung, z. B. 60 je Meter). Datenleitung an DIN – Pfeile auf dem Strip zeigen vom Anschluss weg.':'Je Panel 64 LEDs ('+(+c.value)+' LEDs gesamt). Panel 2 an DOUT von Panel 1 anschließen.';briInfo()}
function ledPn(){const p=Math.min(16,Math.max(1,+$('#ledPn').value||1));$('[data-k="led.count"]').value=p*64;ledType()}
function briInfo(){const e=$('[data-k="led.brightness"]');if(!e)return;const b=+e.value,n=+($('[data-k="led.count"]')||{}).value||(C?C.led.count:128);$('#briV').textContent=Math.round(b/2.55)+' %';
 const lim=+(($('[data-k="led.maxMa"]')||{}).value||0),cap=lim?Math.min(255,Math.floor(lim*255/(n*60))):255,eb=Math.min(b,cap),a=n*0.06*eb/255;$('#briA').textContent=`Max. Strom bei Weiß ≈ ${f(a,2)} A (${n} LEDs)`+(b>cap?` – Helligkeit durch Strombegrenzung auf ${Math.round(cap/2.55)} % gedeckelt.`:'.')}
function pinName(s){return s.closest('tr').firstChild.textContent}
function pinOff(s){const m=s.dataset.k.match(/^ntc\.sensors\.(\d)\.pin$/);return m&&C&&C.ntc.sensors[+m[1]]&&!C.ntc.sensors[+m[1]].enabled}
function checkPins(){const used={};let w=[];$$('select.pin').forEach(s=>{const v=+s.value;if(v<0||pinOff(s))return;(used[v]=used[v]||[]).push(pinName(s))});
 $$('select.pin').forEach(s=>{const own=+s.value;[...s.options].forEach(o=>{const g=+o.value;if(o.dataset.t===undefined)o.dataset.t=o.textContent;
  const by=g>=0&&g!==own?(used[g]||[]):[];o.disabled=by.length>0;o.textContent=by.length?`${o.dataset.t} – belegt: ${by[0]}`:o.dataset.t})});
 for(const p in used)if(used[p].length>1)w.push(`GPIO ${p} mehrfach belegt: ${used[p].join(', ')}`);
 $$('select.pin').forEach(s=>{const v=+s.value;if(STRAP[v])w.push(`GPIO ${v}: ${STRAP[v]}-Pin – kann den Start stören`)});
 $('#pinWarn').innerHTML=[...new Set(w)].join('<br>');return w}
function savePins(){const w=checkPins();if(w.some(x=>x.includes('mehrfach'))){alert('Speichern nicht möglich – jeder GPIO darf nur einmal vergeben werden:\n\n'+w.filter(x=>x.includes('mehrfach')).join('\n')+'\n\nStell bei einer Funktion erst „– nicht verwendet –“ oder einen anderen GPIO ein.');return}
 const o={};$$('select.pin').forEach(s=>setP(o,s.dataset.k,+s.value));saveCfg(o);setTimeout(()=>{cmd({cmd:'reboot'});toast('Neustart...')},600)}
function exportCfg(){if(window.FrostfutterApp){FrostfutterApp.share('frostfutter-config.json',JSON.stringify(C,null,1));return}const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(C,null,1)],{type:'application/json'}));a.download='frostfutter-config.json';a.click()}
function importCfg(inp){const fl=inp.files[0];if(!fl)return;fl.text().then(t=>{const o=JSON.parse(t);if(o.wifi){delete o.wifi.pass;delete o.wifi.apPass}saveCfg(o);toast('Importiert')}).catch(()=>toast('Datei ungültig'))}
async function ota(){const fl=$('#fw').files[0];if(!fl){toast('Datei wählen');return}
 // Prüfen: echte App-Firmware beginnt mit 0xE9 (nicht die "merged"-, Bootloader- oder Partitions-Datei)
 const h=new Uint8Array(await fl.slice(0,1).arrayBuffer());
 if(h[0]!==0xE9||/merged|bootloader|partitions/i.test(fl.name)){toast(`Falsche Datei: bitte „${DEVN[devType][0]}.ino.bin“ bzw. „${DEVN[devType][0]}-Firmware-….bin“ wählen`);return}
 if(fl.size>1966080){toast('Datei zu groß für die App-Partition (Minimal SPIFFS)');return}
 {const txt=new TextDecoder('latin1').decode(await fl.arrayBuffer()),m=txt.match(/@@DEVTYPE=([a-z]{2,16})@@/),want=devType;
  const nm=t=>(DEVN[t]||[t])[0];
  if(m&&m[1]!==want){toast(`Falsche Firmware: Die Datei ist für den ${nm(m[1])}-Automaten, das Gerät ist ein ${nm(want)}-Automat.`);$('#fwMsg').textContent='✗ Falsche Firmware für dieses Gerät – nichts übertragen.';return}
  if(!m&&want!=='frostfutter'){toast(`Das ist keine ${nm(want)}-Firmware.`);$('#fwMsg').textContent='✗ Falsche Firmware für dieses Gerät – nichts übertragen.';return}}
 if(S&&S.phase&&S.phase!=='idle'&&!confirm('Der Automat arbeitet gerade. Trotzdem jetzt aktualisieren?'))return;
 const x=new XMLHttpRequest(),fd=new FormData();fd.append('firmware',fl);$('#fwMsg').textContent='Übertrage …';
 x.upload.onprogress=e=>{const p=e.loaded/e.total*100;$('#fwBar').style.width=p+'%';$('#fwMsg').textContent=p<100?`Übertrage … ${Math.round(p)} %`:'Wird geprüft und gespeichert …'};
 x.onload=()=>{const ok=x.status==200;$('#fwMsg').textContent=ok?'✓ Fertig – Automat startet neu, die Seite lädt danach von selbst neu …':'✗ '+x.responseText;toast(x.responseText);if(ok){const t0=Date.now();const w=()=>fetch('/api/status',{cache:'no-store'}).then(r=>{if(r.ok)location.reload();else throw 0}).catch(()=>{if(Date.now()-t0<120000)setTimeout(w,2000);else $('#fwMsg').textContent='Automat antwortet nicht – bitte Seite neu laden.'});setTimeout(w,6000)}};
 x.onerror=()=>{$('#fwMsg').textContent='✗ Upload fehlgeschlagen – WLAN-Verbindung prüfen und nochmal versuchen.';toast('Upload fehlgeschlagen')};x.open('POST','/update');x.send(fd)}

// ---------------------------------------------------------------- Status
// Status der Kacheln auf der Seite „Steuerung“
function cst(t,x,c){const e=$('#cs-'+t);if(e){e.textContent=x;e.className='st '+(c||'')}}
function ctlStatus(){const s=S;if(!s||!C)return;const n0=s.ntc&&s.ntc[C.cool.sensor],bad=s.ntc.some(n=>n.enabled&&(n.fault||n.alarm)),nF=s.ntc.filter(n=>n.enabled).length;
 cst('home',s.phaseText,s.phase!='idle'?'ok':'');cst('dose',C.sched.filter(x=>x.enabled).length+' Zeiten aktiv');
 cst('stir',s.stir?`läuft mit ${Math.abs(s.stir)} %`:'steht',s.stir?'ok':'');cst('pump',C.pump.mlsFwd>0?(s.pump?'läuft':'kalibriert'):'nicht kalibriert',C.pump.mlsFwd>0?(s.pump?'ok':''):'warn');
 cst('cool',s.cool.enabled?`${n0&&n0.t!=null?f(n0.t)+' °C':'–'} · Soll ${f(C.cool.set)} °C`:'aus',s.cool.hotTrip?'bad':'');cst('ntc',bad?'prüfen':nF+' aktiv',bad?'bad':'');
 const lm=$('[data-k="led.mode"] option[value="'+C.led.mode+'"]');cst('led',lm?lm.textContent:'');cst('gpio','Anschlüsse zuordnen');
 cst('range','Grenzen für KH, PO₄, pH');cst('view','Hintergrund');cst('net',s.wifi.sta?s.wifi.ssid:'nicht verbunden',s.wifi.sta?'':'warn');cst('sys','Firmware '+s.fw)}
function mbar(id,v){const e=$(id);if(!e)return;e.style.left=v>=0?'50%':(50+v/2)+'%';e.style.width=Math.abs(v)/2+'%'}
function render(){const s=S;applyType(s.type||'frostfutter');plugShow();emergShow(s.emerg);ntcTrack();$('#conn').classList.add('on');
 $('#clock').textContent=s.timeValid?s.time.slice(11,16):'--:--';
 $('#phT').textContent=s.phaseText+(s.doseMl?` · ${f(s.doseMl)} ml`:'');$('#phB').textContent=s.phaseText;$('#phB').className='badge'+(s.phase!='idle'?' ok':'');
 $('#phBar').style.width=(s.progress*100)+'%';const busy=s.phase!='idle';ring('#feedRing',busy?s.progress:0);$('#feedBtn').classList.toggle('busy',busy);$('#feedLbl').textContent=busy?Math.round(s.progress*100)+' %':'Füttern';
 $('#phInfo').innerHTML=s.phase=='idle'?(s.pendingMl?`Eingereiht: ${f(s.pendingMl)} ml`:'&nbsp;'):(s.remainSec?`noch ${f(s.remainSec,1)} s`:`${f(s.elapsedSec,1)} s`)+(s.pendingMl?` · danach ${f(s.pendingMl)} ml`:'');
 const r=s.res;$('#resV').textContent=f(r.remaining,0);$('#resC').textContent=f(r.capacity,0);const rf=r.capacity?Math.min(1,r.remaining/r.capacity):0;ring('#resRing',rf);$('#resPct').textContent=Math.round(rf*100)+' %';$('#resBox').classList.toggle('low',r.low);$('#resB').textContent=r.low?'niedrig':'OK';$('#resB').className='badge '+(r.low?'warn':'ok');
 $('#today').textContent=f(s.todayMl)+' ml';$('#last').textContent=s.lastDose=='–'?'–':`${s.lastDose} (${f(s.lastMl)} ml)`;$('#next').textContent=s.nextDose;$('#next2').textContent=s.nextDose;$('#total').textContent=s.total;
 let th='',al=[];s.ntc.forEach((n,i)=>{if(!n.enabled)return;const bad=n.fault;th+=`<div class="temp${n.alarm?' al':''}"><svg class="ic"  viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M14 14.8V4a2 2 0 0 0-4 0v10.8a4 4 0 1 0 4 0z"/><path d="M12 9v7"/></svg><div><div class="mut">${n.name}</div><div class="v">${bad?'Fehler':f(n.t)+' °C'}</div>${n.noisy&&!bad?'<div class="mut" style="color:var(--warn)">⚠ unruhig</div>':''}</div></div>`;
  if(n.alarm)al.push(`${n.name}: ${bad?'Fühlerfehler':f(n.t)+' °C'}`);
  $('#ntcT'+i).textContent=bad?'Fühlerfehler':f(n.t,2)+' °C';$('#ntcI'+i).textContent=`ADC ${n.mv??'–'} mV · R ${n.r??'–'} Ω · ohne Offset ${f(n.raw,2)} °C`+(n.spikes?` · ${n.spikes} Sprünge verworfen`:'');
  $('#ntcB'+i).textContent=bad?'Fehler':(n.alarm?'Alarm':(n.noisy?'unruhig':'OK'));$('#ntcB'+i).className='badge '+(bad||n.alarm?'bad':(n.noisy?'warn':'ok'))});
 s.ntc.forEach((n,i)=>{if(!n.enabled){$('#ntcT'+i).textContent='deaktiviert';$('#ntcB'+i).textContent='aus';$('#ntcB'+i).className='badge'}});
 $('#temps').innerHTML=th||'<div class="mut">Keine Fühler aktiv</div>';
 const co=s.cool;$('#thermoS').textContent=C?`Kühlung: ${co.enabled?co.state+(co.pwr?` ${co.pwr} %`:''):'aus'} · Lüfter ${s.fan} %${s.fanRpm>=0?` (${s.fanRpm} U/min)`:''}`:'';
 if(C){const cn=s.ntc[C.cool.sensor];$('#coolT').textContent=cn&&cn.t!=null?f(cn.t)+' °C':'–';$('#coolSetV').textContent=f(C.cool.set)+' °C';
  ring('#coolRing',co.pwr/100);$('#coolPwr').textContent=co.pwr+' %';$('#coolB').textContent=co.enabled?co.state:'aus';
  $('#coolB').className='badge '+(!co.enabled?'':co.hotTrip||co.state.includes('Fehler')?'bad':co.pwr?'ok':'');
  const hn=C.cool.hotSensor>=0?s.ntc[C.cool.hotSensor]:null;$('#hotT').textContent=hn&&hn.t!=null?f(hn.t)+' °C':'–';
  ring('#fanRing',s.fan/100);$('#fanRpm').textContent=s.fanRpm>=0?s.fanRpm+' U/min':'';$('#pidI').textContent=f(co.pidI,1)+' %';$('#auxV').textContent=s.aux+' %';$('#fanPct').textContent=s.fan+' %';$('#fanB').textContent=s.fan?'läuft':'aus';$('#fanB').className='badge '+(s.fan?'ok':'');
  if($('#t-cool').classList.contains('act'))fanChart()}
 $('#alarm').style.display=al.length?'block':'none';$('#alarm').textContent='⚠ Temperaturalarm – '+al.join(' · ');
 [['#stirBar','#stirV',s.stir],['#stirBar2','#stirV2',s.stir],['#pumpBar','#pumpV',s.pump],['#pumpBar2','#pumpV2',s.pump]].forEach(([b,v,x])=>{mbar(b,x);$(v).textContent=(x<0?'◀ ':x>0?'▶ ':'')+Math.abs(x)+' %'});
 anim('#stirIco',s.stir);anim('#stirIco2',s.stir);anim('#pumpIco',s.pump);anim('#pumpIco2',s.pump);
 $('#stirMode').textContent=s.stirManual?'Manuell (übersteuert die Automatik) – „Automatik“ drücken zum Zurückschalten':(s.stirSched>=0?`Zeitplan ${s.stirSched+1} aktiv`:'Automatik aktiv');
 $('#reboot').style.display=s.rebootNeeded?'block':'none';
 if($('#bleInfo')){const bl=s.ble||{};$('#bleInfo').innerHTML=`<span>Status</span><b>${bl.on?(bl.client?'an, App verbunden':'an, aus in '+bl.left+' s'):'aus'}</b>`}
 const w=s.wifi;$('#sysInfo').innerHTML=`<span>Firmware</span><b>${s.fw}</b><span>WLAN</span><b>${w.sta?w.ssid+' ('+w.rssi+' dBm)':'nicht verbunden'}</b><span>IP</span><b>${w.sta?w.ip:'–'}</b>${w.ap?`<span>Setup-AP</span><b>${w.apIp}</b>`:''}<span>Uhrzeit</span><b>${s.timeValid?s.time:'nicht synchronisiert'}</b><span>Laufzeit</span><b>${Math.floor(s.uptime/3600)} h ${pad(Math.floor(s.uptime/60)%60)} min</b><span>Freier RAM</span><b>${Math.round(s.heap/1024)} kB</b>${s.reset!==undefined?`<span>Letzter Neustart</span><b style="${(s.reset||'').startsWith('Brownout')?'color:var(--bad)':''}">${s.reset}</b><span>Starts / Brownouts</span><b>${s.boots} / <span style="${s.brownouts?'color:var(--bad)':''}">${s.brownouts}</span> <a href="#" onclick="cmd({cmd:'resetBootStats'});toast('Zähler zurückgesetzt');return false" style="font-weight:400;font-size:.85em">zurücksetzen</a></b>`:''}`;
 if(s.cal.done){const c=calCard(s.cal.dir);$('.calRes',c).textContent=`Lauf beendet nach ${f(s.cal.sec,1)} s – gemessene Menge eintragen und speichern.`}
 if(lastMsg>=0&&s.msgId!=lastMsg&&s.msg)toast(s.msg);lastMsg=s.msgId;ctlStatus()}
// ---------- LED-Live-Vorschau (gleiche Formeln wie ledsUpdate() in der Firmware)
const LEDH=['Alle LEDs aus.','Eine feste Farbe.','Ein Regenbogen läuft über die Panels.','Die Farbe wird langsam heller und dunkler.','Farbe zeigt den Zustand: grün = OK, gelb = Vorrat niedrig, blau = Pumpe manuell, cyan blinkend = Setup-WLAN.','Farbe nach der Temperatur von Fühler 1: blau = kalt (Untergrenze) bis rot = warm (Obergrenze).','Helle Wellen ziehen in der gewählten Farbe über die Panels.','Gedimmte Grundfarbe, einzelne LEDs funkeln eisweiß.','Alle LEDs wechseln gemeinsam langsam durch alle Farben.','Lichtspiel wie Sonnenlicht im Wasser: tiefblau mit wandernden hellen Kaustik-Flecken.','Grüne und violette Schleier ziehen wie Nordlichter über die Panels.','Ein heller Kopf mit Schweif in der gewählten Farbe läuft über alle LEDs.','Dunkles Nachtblau, einzelne Sterne funkeln warmweiß.','Warmer Verlauf von orange (unten) nach violett (oben), der sanft atmet.'];
const COLM=[1,3,6,7,11],SPDM=[2,3,6,7,8,9,10,11,12,13],DENM=[2,6,7,9,10,11,12];
function hsv(h){h=(((h|0)%65536)+65536)%65536/65536*6;const i=Math.floor(h),f=h-i,q=1-f;return[[1,f,0],[q,1,0],[0,1,f],[0,q,1],[f,0,1],[1,0,q]][i%6].map(v=>v*255)}
function ledPix(m,i,n,t,col,sp,dn){const ts=t/1000,dim=(c,f)=>c.map(v=>v*f),mix=(a,b,f)=>a.map((v,j)=>v+(b[j]-v)*Math.min(1,Math.max(0,f)));
 switch(m){case 1:return col;
 case 2:return hsv(Math.floor(t*10*sp)+Math.floor(i*65536*dn/n));
 case 3:return dim(col,.15+.85*(.5+.5*Math.sin(ts*1.6*sp)));
 case 4:{if(!S)return[0,160,0];let c=[0,160,0];if(S.res&&S.res.low)c=[192,128,0];if(S.phase=='manual'||S.phase=='cal')c=[0,64,255];if(S.wifi&&S.wifi.ap)c=(t/1000|0)&1?[0,160,160]:[0,48,48];return c}
 case 5:{const e=S&&S.ntc&&S.ntc[0],k=C&&C.ntc&&C.ntc[0];if(!e||e.fault||e.t==null)return(t/500|0)&1?[128,128,128]:[0,0,0];const lo=k?k.tMin:0,hi=k?k.tMax:10,f=hi>lo?Math.min(1,Math.max(0,(e.t-lo)/(hi-lo))):.5;return hsv(Math.floor(43690*(1-f)))}
 case 6:{const st=ledIsStrip(),r=st?(n>1?(i*8/n)|0:0):((i%64)/8)|0,c=st?i:i%8,f=.1+.9*(.5+.5*Math.sin((r*.9+c*.35)*dn-ts*2.5*sp));return dim(col,f*f)}
 case 7:{const h=Math.imul(i,2654435761)>>>0,ph=((h>>>16)&65535)/65536*6.2832,fr=1.2+((h>>>8)&255)/255*1.5;let x=.5+.5*Math.sin(ts*sp*fr+ph);x=x**(8/dn);const b=dim(col,.25);return[b[0]+(200-b[0])*x,b[1]+(230-b[1])*x,b[2]+(255-b[2])*x]}
 case 8:return hsv(Math.floor(t*4*sp));
 case 9:{const st=ledIsStrip(),r=st?(n>1?(i*8/n)|0:0):((i%64)/8)|0,X=st?i:(i/64|0)*8+i%8,v=Math.sin(X*.55*dn+ts*1.3*sp)+Math.sin(r*.7*dn-ts*1.1*sp)+Math.sin((X+r)*.4*dn+ts*.7*sp);let f=(v+3)/6;f=f*f*f;return mix([0,20,80],[120,220,255],f)}
 case 10:{const st=ledIsStrip(),r=st?(n>1?(i*8/n)|0:0):((i%64)/8)|0,X=st?i:(i/64|0)*8+i%8,b=.5+.5*Math.sin(r*.8+X*.3*dn+ts*1.2*sp+Math.sin(X*.4+ts*sp)),hf=.5+.5*Math.sin(X*.15*dn-ts*.4*sp);return hsv(Math.floor(21845+hf*28000)).map(v=>v*b*b)}
 case 11:{const pos=(ts*8*sp)%n,tail=3+12/dn,d=((pos-i+n)%n+n)%n;if(d<1)return mix(col,[255,255,255],.6);if(d<tail){const f=1-d/tail;return dim(col,f*f)}return[0,0,0]}
 case 12:{const h=Math.imul(i,2654435761)>>>0;let c=[0,2,12];if(((h>>>4)&255)<40*dn){const ph=((h>>>16)&65535)/65536*6.2832,fr=.6+((h>>>8)&255)/255,x=.5+.5*Math.sin(ts*sp*fr+ph);c=mix(c,[255,244,224],.15+.85*x*x*x)}return c}
 case 13:{const st=ledIsStrip(),r=st?(n>1?i*7/(n-1):0):((i%64)/8)|0,f=Math.min(1,Math.max(0,r/7+.25*Math.sin(ts*.3*sp+(st?0:(i/64|0)*.8))));return mix([255,120,20],[80,20,120],f)}}
 return[0,0,0]}
let ledLastM=-1;
function ledFrame(){requestAnimationFrame(ledFrame);const cv=$('#ledPv');if(!cv||!$('#t-led').classList.contains('act'))return;
 const g=k=>$(`[data-k="led.${k}"]`),m=+(g('mode').value||0),sp=+(g('speed').value||5)/5,dn=+(g('density').value||5)/5,hex=(g('color').value||'#0060ff').slice(1),col=[0,2,4].map(o=>parseInt(hex.substr(o,2),16));
 if(m!==ledLastM){ledLastM=m;$('#ledDesc').textContent=LEDH[m]||'';$('#ledColRow').style.display=COLM.includes(m)?'':'none';$('#ledSpdRow').style.display=SPDM.includes(m)?'':'none';$('#ledDenRow').style.display=DENM.includes(m)?'':'none'}
 $('#spdV').textContent=g('speed').value;$('#denV').textContent=g('density').value;
 const n=Math.max(1,+(g('count').value||128)),st=ledIsStrip(),pn=Math.min(4,Math.ceil(n/64)),sc=Math.min(n,30),sr=Math.min(6,Math.ceil(n/sc)),dpr=devicePixelRatio||1,W=cv.clientWidth,cell=st?W/(sc+1):W/(pn*8+(pn-1)*1.2+1),H=st?cell*(sr+1):cell*9;
 if(cv.width!==Math.round(W*dpr)||cv.height!==Math.round(H*dpr)){cv.width=Math.round(W*dpr);cv.height=Math.round(H*dpr);cv.style.height=H+'px'}
 const x=cv.getContext('2d');x.setTransform(dpr,0,0,dpr,0,0);x.clearRect(0,0,W,H);
 const lim=+(g('maxMa').value||0),cap=lim?Math.min(255,Math.floor(lim*255/(n*60))):255,eb=Math.min(+g('brightness').value,cap),vb=eb?.5+.5*Math.sqrt(eb/255):0;
 const t=performance.now(),doseFx=g('doseFx').checked,alarmFx=g('alarmFx').checked,ph=S?S.phase:'idle',dosing=['prestir','settle','pump','retract'].includes(ph);
 for(let i=0;i<Math.min(n,st?sc*sr:pn*64);i++){let c;
  if(S&&S.alarm&&alarmFx)c=(t/500|0)&1?[255,0,0]:[0,0,0];
  else if(dosing&&doseFx)c=ph=='pump'?(i<Math.round((S.progress||0)*n)?[0,128,255]:[0,8,20]):ph=='retract'?[64,0,64]:hsv(Math.floor(t*40)+Math.floor(i*65536*2/n));
  else c=ledPix(m,i,n,t,col,sp,dn);
  const p=i/64|0,cx=st?cell*(1+i%sc):cell*(1+p*9.2+(i%8)),cy=st?cell*(1+(i/sc|0)):cell*(1+((i%64)/8|0)),rr=cell*.36;
  x.fillStyle='#0b1824';x.beginPath();x.arc(cx,cy,rr,0,7);x.fill();const mx=Math.max(c[0],c[1],c[2])/255;
  if(mx>.02&&vb){const l=Math.sqrt(mx)*vb,rgb=c.map(v=>Math.round(v/mx*l)).join(',');x.shadowColor=`rgba(${rgb},${l})`;x.shadowBlur=cell*.7*l;x.fillStyle=`rgb(${rgb})`;x.beginPath();x.arc(cx,cy,rr,0,7);x.fill();x.shadowBlur=0}}
}
requestAnimationFrame(ledFrame);

// ---------- ±-Knopf für Temperaturfelder (Android-Zahlentastaturen haben oft kein Minus)
var NEGSEL='[id^="ref"],[id^="p1t"],[id^="p2t"],[data-k$=".offset"],[data-k$=".tMin"],[data-k$=".tMax"],[data-k="cool.set"],[data-k="emerg.temp"]';
function addNeg(){$$(NEGSEL||'[id^="ref"],[id^="p1t"],[id^="p2t"],[data-k$=".offset"],[data-k$=".tMin"],[data-k$=".tMax"],[data-k="cool.set"],[data-k="emerg.temp"]').forEach(e=>{if(e.type!=='number'||e.dataset.neg)return;e.dataset.neg=1;const b=document.createElement('button');b.type='button';b.className='negbtn';b.textContent='±';b.title='Vorzeichen umkehren (Minusgrade)';
 b.onclick=ev=>{ev.preventDefault();ev.stopPropagation();if(e.value===''){e.value='-0';e.dataset.pend='1';e.focus();return}const v=-(+e.value);e.value=v===0?'0':String(v);delete e.dataset.pend;e.dispatchEvent(new Event('input',{bubbles:true}))};
 e.addEventListener('input',()=>{if(e.dataset.pend&&e.value!==''&&+e.value>0){delete e.dataset.pend;e.value=String(-(+e.value))}});
 e.addEventListener('change',()=>{if(e.value!=='')e.value=String(+e.value)});
 e.insertAdjacentElement('afterend',b)})}
addNeg();

// ---------- Suche im Mehr-Menü: findet Karten und Einstellungen und springt hin
let mIdx=null;
function mBuild(){mIdx=[];$$('main section').forEach(sec=>{const t=sec.id.slice(2);if(t=='home'||t=='ctl'||(isPl()&&sec.classList.contains('ffonly')))return;const pt=($('.ptitle',sec)||{}).textContent||'';
 $$('.card',sec).forEach(c=>{const h=$('h2',c);if(!h||c.offsetParent===null&&c.style.display=='none'||(isPl()?c.classList.contains('ffonly'):c.classList.contains('plonly')))return;const ht=[...h.childNodes].filter(n=>n.nodeType==3).map(n=>n.textContent).join('').trim();mIdx.push({t:ht,s:pt,tab:t,el:c});
  $$('.row>label,h3,summary',c).forEach(l=>{const x=l.textContent.trim();if(x)mIdx.push({t:x,s:pt+' › '+ht,tab:t,el:l.closest('.row')||l})})})})}
function mFind(q){const r=$('#mRes');q=q.trim().toLowerCase();if(!q){r.innerHTML='';$('#more').classList.remove('searching');return}if(!mIdx)mBuild();$('#more').classList.add('searching');
 const hits=mIdx.filter(e=>e.t.toLowerCase().includes(q)).slice(0,8);
 r.innerHTML=hits.length?'':'<div class="mut" style="padding:6px">Nichts gefunden</div>';
 hits.forEach(e=>{const b=document.createElement('button');b.className='mhit';b.innerHTML=`<b>${escH(e.t)}</b><small>${escH(e.s)}</small>`;
  b.onclick=ev=>{ev.stopPropagation();$('#mSearch').value='';mFind('');show(e.tab);const d=e.el.closest('details');if(d)d.open=true;
   setTimeout(()=>{e.el.scrollIntoView({block:'center',behavior:'smooth'});e.el.classList.add('flash');setTimeout(()=>e.el.classList.remove('flash'),1800)},80)};r.appendChild(b)})}

// ---------- ⋮-Menüs der Übersicht: direkt zu den passenden Einstellungen springen
const GOTO={res:'[data-k="dose.reservoirMl"]',sched:'#schedList',dose:'[data-k="dose.preStirSec"]',t1:'#ntcT0',t2:'#ntcT1',ntc:'#ntcList',cool:'[data-k="cool.enabled"]',
 fan:'[data-k="fan.base"]',emerg:'[data-k="emerg.enabled"]',range:'#t-range .card',stir:'[data-k="stir.mode"]',stirsched:'#stirSchedList',pump:'#t-pump .card',led:'#t-led .card'};
const KBM={feed:['Füttern',[['Dosierung & Vorrühren','dose'],['Fütterungszeiten','sched']]],
 res:['Futtervorrat',[['Behälter & Warnschwelle','res'],['Fütterungszeiten','sched']]],
 temp:['Temperaturen',[['Fühler & Kalibrierung','ntc'],['Kühlung (Peltier)','cool'],['Lüfter','fan'],['Notfall-Alarm','emerg']]],
 reef:['Weitere Geräte',[['Farbbereiche KH / PO₄ / pH','range']]],
 drive:['Antriebe',[['Rührer Automatik','stir'],['Rührer-Zeitplan','stirsched'],['Pumpe kalibrieren','pump']]]};
function goTo(k){const sel=GOTO[k]||k;const el=$(sel);if(!el)return;const sec=el.closest('section');if(sec)show(sec.id.slice(2));const d=el.closest('details');if(d)d.open=true;
 const tgt=el.closest('.row')||el.closest('.card')||el;setTimeout(()=>{tgt.scrollIntoView({block:'center',behavior:'smooth'});tgt.classList.add('flash');setTimeout(()=>tgt.classList.remove('flash'),1800)},120)}
function kbOpen(ev,k){ev.stopPropagation();const m=$('#kbm'),def=KBM[k];if(!def)return;
 m.innerHTML=`<div class="kbt">${def[0]} – Einstellungen</div>`+def[1].map(([t,g])=>`<button onclick="kbClose();goTo('${g}')">${t}</button>`).join('');
 m.classList.add('open');kbY=scrollY;const b=ev.currentTarget.getBoundingClientRect(),w=m.offsetWidth,h=m.offsetHeight;
 m.style.left=Math.max(8,Math.min(innerWidth-w-8,b.right-w))+'px';m.style.top=(b.bottom+h+8>innerHeight?Math.max(8,b.top-h-4):b.bottom+4)+'px'}
function kbClose(){$('#kbm').classList.remove('open')}
let kbY=0;document.addEventListener('click',kbClose);addEventListener('scroll',()=>{if(Math.abs(scrollY-kbY)>40)kbClose()},{passive:true});
// ---------- Notfall: Banner und Sirene (solange die Seite offen ist)
let emAud=null,emOsc=null,emTimer=null,emMuted=false;
function emergSound(on){if(on&&!emTimer){try{emAud=emAud||new (window.AudioContext||window.webkitAudioContext)();emAud.resume&&emAud.resume();
  const g=emAud.createGain();g.gain.value=.25;g.connect(emAud.destination);emOsc=emAud.createOscillator();emOsc.type='square';emOsc.connect(g);emOsc.start();
  let hi=0;emTimer=setInterval(()=>{hi^=1;emOsc.frequency.setValueAtTime(hi?1040:740,emAud.currentTime)},420)}catch(e){}}
 if(!on&&emTimer){clearInterval(emTimer);emTimer=null;try{emOsc.stop()}catch(e){}emOsc=null}}
function emergShow(e){const on=!!(e&&e.on);$('#emerg').style.display=on?'':'none';if(!on){emMuted=false;emergSound(false);return}
 $('#emergT').textContent=e.text;$('#emergBtn').style.display=e.ack||emMuted?'none':'';emergSound(!e.ack&&!emMuted)}
function emergMute(){emMuted=true;emergSound(false);$('#emergBtn').style.display='none';cmd({cmd:'emergAck'})}
document.addEventListener('click',()=>{if(emAud&&emAud.state=='suspended')emAud.resume()});
// ---------- Eigenes Hintergrundbild (nur lokal im Browser gespeichert)
const lsg=k=>{try{return localStorage.getItem(k)}catch(e){return null}},lss=(k,v)=>{try{v==null?localStorage.removeItem(k):localStorage.setItem(k,v);return true}catch(e){return false}};
let bgU=null,bgK='';
function bgApply(full){const d=full===false?null:lsg('ffBg'),dim=+(lsg('ffBgDim')??55),blur=+(lsg('ffBgBlur')??0),sea=lsg('ffBgSea')!=='0',el=$('#bgimg'),gl=+(lsg('ffGlass')??45),ga=(100-gl)/100,rs=document.documentElement.style;
 rs.setProperty('--glass',`rgba(14,46,66,${ga})`);rs.setProperty('--glass2',`rgba(8,30,45,${Math.min(1,ga*1.27)})`);rs.setProperty('--gblur',Math.round(28*ga)+'px');rs.setProperty('--ga',ga);
 if($('#glass')){$('#glass').value=gl;$('#glassV').textContent=gl+' %'}
 if(full!==false){el.style.display=d?'':'none';if(!d&&bgU){URL.revokeObjectURL(bgU);bgU=null;bgK=''}}
 if(d){const k=d.length+d.slice(-40);if(k!=bgK){bgK=k;if(bgU)URL.revokeObjectURL(bgU);try{const b=atob(d.slice(d.indexOf(',')+1)),a=new Uint8Array(b.length);for(let i=0;i<b.length;i++)a[i]=b.charCodeAt(i);bgU=URL.createObjectURL(new Blob([a],{type:'image/jpeg'}))}catch(e){bgU=null}}
  el.firstChild.style.backgroundImage=`url(${bgU||d})`;el.firstChild.style.filter=blur?`blur(${blur}px)`:'';el.lastChild.style.background=`rgba(2,13,22,${dim/100})`}
 const sv=$('#sea');if(sv)sv.style.display=sea?'':'none';
 const pv=$('#bgPrev');if(pv&&full!==false){pv.classList.toggle('has',!!d);pv.style.backgroundImage=d?`linear-gradient(rgba(2,13,22,${dim/100}),rgba(2,13,22,${dim/100})),url(${bgU||d})`:''}
 if($('#bgDim')){$('#bgDim').value=dim;$('#bgBlur').value=blur;$('#bgSea').checked=sea;$('#bgDimV').textContent=dim+' %';$('#bgBlurV').textContent=blur?blur+' px':'aus'}
 // Widget auf dem Startbildschirm bekommt dasselbe Hintergrundbild (nur in der Android-App)
 const A=window.FrostfutterApp;if(A&&A.widgetBg){try{const sig=d?d.length+':'+d.slice(-40):'-',opt=dim+'/'+blur;
  if(sig!==lsg('ffWSig')){A.widgetBg(d||'',dim,blur);lss('ffWSig',sig);lss('ffWOpt',opt)}else if(opt!==lsg('ffWOpt')){A.widgetBg(null,dim,blur);lss('ffWOpt',opt)}}catch(e){}}}
function bgSet(){lss('ffGlass',$('#glass').value);lss('ffBgDim',$('#bgDim').value);lss('ffBgBlur',$('#bgBlur').value);lss('ffBgSea',$('#bgSea').checked?'1':'0');bgApply()}
function bgClear(){lss('ffBg',null);bgApply();toast('Standard-Hintergrund')}
function bgPick(inp){const f=inp.files&&inp.files[0];inp.value='';if(!f)return;const img=new Image();
 img.onload=()=>{const M=2560,k=Math.min(1,M/Math.max(img.width,img.height)),cv=document.createElement('canvas');cv.width=Math.round(img.width*k);cv.height=Math.round(img.height*k);
  {const cx=cv.getContext('2d');cx.imageSmoothingQuality='high';cx.drawImage(img,0,0,cv.width,cv.height)}URL.revokeObjectURL(img.src);let q=.92,d=cv.toDataURL('image/jpeg',q);while(d.length>3.6e6&&q>.4){q-=.08;d=cv.toDataURL('image/jpeg',q)}
  let ok=lss('ffBg',d);while(!ok&&q>.4){q-=.12;d=cv.toDataURL('image/jpeg',q);ok=lss('ffBg',d)}
  if(ok){bgApply();toast('Hintergrund gesetzt')}else toast('Bild zu groß für den Speicher des Browsers')};
 img.onerror=()=>toast('Bild konnte nicht geladen werden');img.src=URL.createObjectURL(f)}
// Erst die Seite zeigen, dann das (große) eigene Hintergrundbild laden
bgApply(false);requestAnimationFrame(()=>setTimeout(()=>bgApply(),20));
if(window.FrostfutterApp&&FrostfutterApp.widgetSettings)$('#appCard').style.display='';
// ---- Weitere Geräte (ReefManager/MultiMate), Werte liefert die App
const RA=(window.FrostfutterApp&&FrostfutterApp.reef)?FrostfutterApp:window.ffReefDemo;
const escH=t=>String(t).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'})[c]);
let reefLast=null;
function reefUpdate(j){reefLast=j;const a=((j&&j.devices)||[]).filter(d=>!CTX||!CTX.reef||CTX.reef.includes(d.url));$('#reefCard').style.display=a.length?'':'none';if(!a.length)return;let h='',w=0;
 a.forEach(d=>{const it=d.ok?(d.items&&d.items.length?d.items:[{l:'Weboberfläche',v:'öffnen'}]):[{l:'',v:'offline'}];
  it.forEach(x=>{const lv=reefLv(x);if(x.warn||lv>0)w++;h+=`<div class="temp rtile${x.warn?' al':''}${lv>=0?' lv'+lv:''}${d.ok?'':' off'}" data-u="${escH(d.url)}" onclick="reefOpen(this.dataset.u)"><div class="mut">${escH(d.name)}${x.l?' · '+escH(x.l):''}</div><div class="v">${escH(x.v)}${x.warn?' ⚠':''}</div></div>`})});
 $('#reefT').innerHTML=h;$('#reefB').textContent=w?'prüfen':'';$('#reefB').className='badge'+(w?' warn':'');
 $('#reefS').textContent=j.time?'Stand '+new Date(j.time).toLocaleTimeString('de-DE',{hour:'2-digit',minute:'2-digit'})+' · Antippen öffnet die Weboberfläche':''}
// Farbstufe: -1 neutral, 0 grün, 1 orange, 2 rot (Grenzen aus der Konfiguration)
function reefLv(x){const g=typeof C!='undefined'&&C&&C.range;if(!g||typeof x.n!='number')return -1;const p=x.k=='kh'?'kh':x.k=='po4'?'po':x.k=='ph'?'ph':null;if(!p||g[p+'L']==null)return -1;
 const n=x.n;if(n<g[p+'RL']||n>g[p+'RH'])return 2;if(n<g[p+'L']||n>g[p+'H'])return 1;return 0}
function rangeBars(){const fm=v=>String(v).replace('.',',');['kh','po','ph'].forEach(p=>{const el=$('#rbar-'+p);if(!el)return;const v=['RL','L','H','RH'].map(k=>$(`[data-k="range.${p}${k}"]`).value);
 el.innerHTML='<div class="rseg"><i class="r"></i><i class="o"></i><i class="g"></i><i class="o"></i><i class="r"></i></div><div class="rlab">'+v.map((x,i)=>`<span style="left:${(i+1)*20}%">${fm(x)}</span>`).join('')+'</div>'})}
function reefOpen(u){if(RA&&RA.openUrl)RA.openUrl(u)}
if(RA){$('#rangeCard').style.display='';try{reefUpdate(JSON.parse(RA.reef()))}catch(e){}RA.reefRefresh();setInterval(()=>{if(!document.hidden)RA.reefRefresh()},60000)}

if(window.FrostfutterApp&&FrostfutterApp.fwVersion&&FrostfutterApp.fwVersion()){$('#fwApp').style.display='';$('#fwAppTxt').innerHTML=`In der App enthalten: Firmware <b>${FrostfutterApp.fwVersion()}</b>`}

let failCount=0;
async function poll(){try{const r=await fetch('/api/status',{cache:'no-store'});S=await r.json();failCount=0;render()}catch(e){if(++failCount>2)$('#conn').classList.remove('on')}setTimeout(poll,1000)}
// Einstellungen und Status gleichzeitig holen (spart eine Runde zum Automaten)
{const first=fetch('/api/status',{cache:'no-store'}).then(r=>r.json()).catch(()=>null);loadCfg().then(async()=>{const s0=await first;if(s0){S=s0;try{render()}catch(e){}}setTimeout(poll,s0?1000:0)})}
</script>
</body></html>)HTML";
