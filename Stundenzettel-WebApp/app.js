/* Stundenzettel – Arbeitszeit mit Stundenlohn, Urlaub, AZK und Feiertagen erfassen, als PDF exportieren.
   Daten liegen im Browser (localStorage); als Claude-Artifact zusätzlich privat pro Person in der
   Artifact-Datenbank; in der Android-App speichert die App selbst (WebView-Speicher). */
{
const $ = id => document.getElementById(id);
const LS_KEY = 'stundenzettel.v2', LS_OLD = 'stundenzettel.v1';
const MONATE = ['Januar','Februar','März','April','Mai','Juni','Juli','August','September','Oktober','November','Dezember'];
const MON_K = ['Jan','Feb','Mär','Apr','Mai','Jun','Jul','Aug','Sep','Okt','Nov','Dez'];
const WT = ['So','Mo','Di','Mi','Do','Fr','Sa'];
const TYP = {arbeit:'Arbeit', urlaub:'Urlaub', halburlaub:'½ Urlaub', azk:'AZK', krank:'Krank', feiertag:'Feiertag'};
const LAENDER = {'':'Nur bundesweite', BW:'Baden-Württemberg', BY:'Bayern', BE:'Berlin', BB:'Brandenburg', HB:'Bremen', HH:'Hamburg',
  HE:'Hessen', MV:'Mecklenburg-Vorpommern', NI:'Niedersachsen', NW:'Nordrhein-Westfalen', RP:'Rheinland-Pfalz', SL:'Saarland',
  SN:'Sachsen', ST:'Sachsen-Anhalt', SH:'Schleswig-Holstein', TH:'Thüringen'};
const DEFAULTS = {name:'', pnr:'', firma:'', lohn:0, lastLohn:null, soll:8, urlaub:30, von:'09:00', bis:'17:00', pause:0, start:0, land:'', workdays:[1,2,3,4,5]};

/* ---------- Hilfen ---------- */
const pad = n => String(n).padStart(2,'0');
const key = (y,m,d) => `${y}-${pad(m+1)}-${pad(d)}`;
const parse = k => { const [y,m,d] = k.split('-').map(Number); return new Date(y, m-1, d); };
const dKey = dt => key(dt.getFullYear(), dt.getMonth(), dt.getDate());
const addDays = (k, n) => { const d = parse(k); d.setDate(d.getDate()+n); return dKey(d); };
const todayKey = () => dKey(new Date());
const monthKey = k => k.slice(0,7);
const tmin = t => /^\d\d:\d\d$/.test(t || '') ? +t.slice(0,2)*60 + +t.slice(3) : null;
const mtime = m => `${pad(Math.floor(((m % 1440) + 1440) % 1440 / 60))}:${pad(((m % 60) + 60) % 60)}`;
const hm = m => { m = Math.round(m); const s = m < 0 ? '-' : ''; m = Math.abs(m); return `${s}${Math.floor(m/60)}:${pad(m%60)}`; };
const hmS = m => (m > 0 ? '+' : '') + hm(m);
const eur = n => n.toLocaleString('de-DE', {minimumFractionDigits:2, maximumFractionDigits:2});
const num = n => n.toLocaleString('de-DE', {maximumFractionDigits:2});
const days2 = n => String(Math.round(n*2)/2).replace('.', ',');
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const parseNum = s => { const v = parseFloat(String(s ?? '').replace(/\s|€/g,'').replace(',', '.')); return isFinite(v) ? v : 0; };
const uid = () => Date.now().toString(36) + Math.random().toString(36).slice(2, 7);
function isoWeek(dt){
  const d = new Date(Date.UTC(dt.getFullYear(), dt.getMonth(), dt.getDate()));
  const day = d.getUTCDay() || 7; d.setUTCDate(d.getUTCDate() + 4 - day);
  return Math.ceil(((d - Date.UTC(d.getUTCFullYear(), 0, 1)) / 864e5 + 1) / 7);
}

/* ---------- Feiertage (bundesweit + je Bundesland) ---------- */
const holCache = {};
function easter(y){
  const a=y%19,b=Math.floor(y/100),c=y%100,d=Math.floor(b/4),e=b%4,f=Math.floor((b+8)/25),g=Math.floor((b-f+1)/3),
        h=(19*a+b-d-g+15)%30,i=Math.floor(c/4),k=c%4,l=(32+2*e+2*i-h-k)%7,m=Math.floor((a+11*h+22*l)/451),
        mo=Math.floor((h+l-7*m+114)/31),da=((h+l-7*m+114)%31)+1;
  return key(y, mo-1, da);
}
function holidays(y, land){
  const ck = y + land;
  if (holCache[ck]) return holCache[ck];
  const e = easter(y), E = n => addDays(e, n), has = list => list.split(',').includes(land);
  const h = {
    [key(y,0,1)]:'Neujahr', [E(-2)]:'Karfreitag', [E(1)]:'Ostermontag', [key(y,4,1)]:'Tag der Arbeit',
    [E(39)]:'Christi Himmelfahrt', [E(50)]:'Pfingstmontag', [key(y,9,3)]:'Tag der Deutschen Einheit',
    [key(y,11,25)]:'1. Weihnachtstag', [key(y,11,26)]:'2. Weihnachtstag'
  };
  if (has('BW,BY,ST')) h[key(y,0,6)] = 'Heilige Drei Könige';
  if (has('BE,MV')) h[key(y,2,8)] = 'Frauentag';
  if (has('BB')) { h[e] = 'Ostersonntag'; h[E(49)] = 'Pfingstsonntag'; }
  if (has('BW,BY,HE,NW,RP,SL')) h[E(60)] = 'Fronleichnam';
  if (has('SL,BY')) h[key(y,7,15)] = 'Mariä Himmelfahrt';
  if (has('TH')) h[key(y,8,20)] = 'Weltkindertag';
  if (has('BB,HB,HH,MV,NI,SN,ST,SH,TH')) h[key(y,9,31)] = 'Reformationstag';
  if (has('BW,BY,NW,RP,SL')) h[key(y,10,1)] = 'Allerheiligen';
  if (has('SN')) { const d = new Date(y, 10, 22); while (d.getDay() !== 3) d.setDate(d.getDate()-1); h[dKey(d)] = 'Buß- und Bettag'; }
  return holCache[ck] = h;
}
const holName = k => holidays(+k.slice(0,4), state.settings.land || '')[k] || '';

/* ---------- Zustand ---------- */
let state = loadLocal();
let view = (() => { const t = new Date(); return {y:t.getFullYear(), m:t.getMonth()}; })();
let sel = todayKey();

function migrateDays(days, s){
  // altes Format (ein Eintrag pro Tag ohne Lohn) → Liste von Einträgen
  const out = {};
  for (const [k, v] of Object.entries(days || {})) {
    if (!v || !v.typ || v.typ === 'frei') continue;
    let t1 = v.von, t2 = v.bis, pause = +v.pause || 0;
    if (!tmin(t1) && tmin(t1) !== 0 || !tmin(t2) && tmin(t2) !== 0) {
      if (v.typ === 'arbeit') continue;
      t1 = s.von; t2 = mtime(tmin(s.von) + Math.round((v.typ === 'halburlaub' ? s.soll/2 : s.soll) * 60)); pause = 0;
    }
    const typ = TYP[v.typ] ? v.typ : 'arbeit';
    out[k] = [{id:uid(), d1:k, t1, d2: tmin(t2) < tmin(t1) ? addDays(k,1) : k, t2, pause, lohn:+s.lohn || 0, typ,
      desc:String(v.notiz || ''), note:'', paid: typ !== 'azk'}];
  }
  return out;
}
function loadLocal(){
  try {
    const s = JSON.parse(localStorage.getItem(LS_KEY) || 'null');
    if (s && s.entries) return {settings:{...DEFAULTS, ...s.settings}, entries:s.entries};
    const o = JSON.parse(localStorage.getItem(LS_OLD) || 'null');
    if (o && o.days) { const settings = {...DEFAULTS, ...o.settings}; return {settings, entries:migrateDays(o.days, settings)}; }
  } catch {}
  return {settings:{...DEFAULTS}, entries:{}};
}
function saveLocal(){ try { localStorage.setItem(LS_KEY, JSON.stringify(state)); } catch {} }
function commit(months, settingsChanged){ saveLocal(); remote.queue(months, settingsChanged); render(); }

/* ---------- Berechnungen ---------- */
function mins(e){
  const a = tmin(e.t1), b = tmin(e.t2);
  if (a == null || b == null) return 0;
  let d = (parse(e.d2 || e.d1) - parse(e.d1)) / 864e5 * 1440 + b - a;
  if (d <= 0 && (e.d2 || e.d1) === e.d1) d += 1440;
  return Math.max(0, Math.round(d - (+e.pause || 0)));
}
const amount = e => e.paid ? mins(e) / 60 * (+e.lohn || 0) : 0;
const dayList = k => state.entries[k] || [];

function day(k){
  const list = dayList(k), dt = parse(k), dow = dt.getDay(), s = state.settings;
  const hol = holName(k), isWork = s.workdays.includes(dow);
  let work = 0, urlaubM = 0, krankM = 0, azkM = 0, feierM = 0, pause = 0, money = 0, urlaub = 0, krank = 0;
  for (const e of list) {
    const m = mins(e);
    pause += +e.pause || 0; money += amount(e);
    if (e.typ === 'azk') azkM += m;
    else if (e.typ === 'urlaub' || e.typ === 'halburlaub') { urlaubM += m; if (e.typ === 'halburlaub') work += 0; }
    else if (e.typ === 'krank') krankM += m;
    else if (e.typ === 'feiertag') feierM += m;
    else work += m;
    if (e.typ === 'urlaub') urlaub = Math.max(urlaub, 1);
    if (e.typ === 'halburlaub') urlaub = Math.max(urlaub, .5);
    if (e.typ === 'krank') krank = 1;
  }
  if (!isWork) { urlaub = 0; krank = 0; }
  const hasFeier = list.some(e => e.typ === 'feiertag');
  const soll = list.length && isWork && !hol && !hasFeier ? Math.round((+s.soll || 0) * 60) : 0;
  const ist = work + urlaubM + krankM;              // zählt fürs Arbeitszeitkonto
  const shown = work + urlaubM + krankM + feierM;   // angezeigte Arbeitszeit (ohne AZK)
  return {k, dt, dow, list, hol, isWork, work, urlaubM, krankM, azkM, feierM, pause, money, urlaub, krank, soll, ist, shown,
    saldo: ist - soll, kinds: new Set(list.map(e => e.typ))};
}
function monthDays(y, m){ const n = new Date(y, m+1, 0).getDate(); return Array.from({length:n}, (_, i) => day(key(y, m, i+1))); }
function totals(y, m){
  const days = monthDays(y, m);
  const t = {days, n:0, shown:0, pause:0, money:0, urlaub:0, krank:0, azkM:0, soll:0, ist:0, urlaubM:0, krankM:0, work:0};
  for (const d of days) { t.n += d.list.length; t.shown += d.shown; t.pause += d.pause; t.money += d.money; t.urlaub += d.urlaub;
    t.krank += d.krank; t.azkM += d.azkM; t.soll += d.soll; t.ist += d.ist; t.urlaubM += d.urlaubM; t.krankM += d.krankM; t.work += d.work; }
  const end = key(y, m, days.length), yr = String(y);
  let konto = Math.round((+state.settings.start || 0) * 60), urlaubJahr = 0;
  for (const k of Object.keys(state.entries)) {
    if (k > end || !dayList(k).length) continue;
    const d = day(k); konto += d.saldo;
    if (k.startsWith(yr)) urlaubJahr += d.urlaub;
  }
  t.saldo = t.ist - t.soll; t.konto = konto; t.urlaubJahr = urlaubJahr; t.urlaubRest = (+state.settings.urlaub || 0) - urlaubJahr;
  return t;
}

/* ---------- Darstellung ---------- */
const CUP = '<svg class="ico" viewBox="0 0 24 24" style="width:20px;height:20px;vertical-align:-3px"><path d="M4 8h12v6a5 5 0 0 1-5 5H9a5 5 0 0 1-5-5zM16 10h2a2 2 0 0 1 0 4h-2M7 3v2M11 3v2"/></svg>';
function cellText(d){
  if (!d.list.length) return '';
  const only = d.kinds.size === 1 ? [...d.kinds][0] : '';
  let top = '';
  if (only && only !== 'arbeit') top = `<div class="k k-${only}">${only === 'halburlaub' ? '½ Url.' : TYP[only]}</div>`;
  else if (d.azkM && !d.shown) top = `<div class="k k-azk">AZK</div>`;
  const t = d.shown ? `<div class="t">${hm(d.shown)}</div>` : only === 'azk' ? `<div class="t" style="color:var(--red)">${hm(d.azkM)}</div>` : '';
  const mixed = !only && [...d.kinds].filter(x => x !== 'arbeit').map(x => `<div class="k k-${x}">${x === 'halburlaub' ? '½ Url.' : TYP[x]}</div>`).join('');
  const money = d.money ? `<div class="e">${num(d.money)}</div>` : '';
  return top + t + money + (mixed || '');
}
function render(){
  const T = totals(view.y, view.m), s = state.settings;
  $('month').textContent = `${MON_K[view.m]} ${view.y}`;
  $('sCount').textContent = '#' + T.n;
  $('sPause').innerHTML = `${CUP}${hm(T.pause)}h`;
  $('sHours').textContent = hm(T.shown) + 'h';
  $('sMoney').textContent = '€' + eur(T.money);
  $('sLeft').innerHTML = `AZK-Konto <span class="${T.konto > 0 ? 'pos' : T.konto < 0 ? 'neg' : ''}">${hmS(T.konto)}h</span>`;

  // Kalender
  const first = new Date(view.y, view.m, 1), off = (first.getDay() + 6) % 7, nDays = T.days.length;
  const weeks = Math.ceil((off + nDays) / 7), tk = todayKey();
  let html = '<div class="h">Woche</div>' + ['Mo','Di','Mi','Do','Fr','Sa','So'].map(d => `<div class="h">${d}</div>`).join('');
  for (let w = 0; w < weeks; w++) {
    const start = new Date(view.y, view.m, 1 - off + w*7);
    let wm = 0, we = 0, cells = '';
    for (let i = 0; i < 7; i++) {
      const dt = new Date(start); dt.setDate(start.getDate() + i);
      const k = dKey(dt), inM = dt.getMonth() === view.m;
      if (!inM) { cells += `<div class="dc out ${i > 4 ? 'we' : ''}"><div class="n">${dt.getDate()}</div></div>`; continue; }
      const d = T.days[dt.getDate()-1];
      wm += d.shown; we += d.money;
      const cls = ['dc', i > 4 ? 'we' : '', d.hol ? 'hol' : '', k === sel ? 'sel' : '', k === tk ? 'today' : '',
        ...[...d.kinds].filter(x => ['urlaub','azk','krank'].includes(x)).map(x => 'has-' + x)].join(' ');
      const body = d.list.length ? cellText(d) : (k === sel ? '<div class="plus">+</div>' : '');
      cells += `<div class="${cls}" data-k="${k}" role="button" tabindex="0" aria-label="${dt.getDate()}. ${MONATE[view.m]}${d.hol ? ', ' + d.hol : ''}">
        <div class="n"><span>${dt.getDate()}</span></div>${body}${d.hol ? `<div class="hn">${esc(d.hol)}</div>` : ''}</div>`;
    }
    html += `<div class="wk"><b>${isoWeek(start)}</b>${wm ? `<span>${hm(wm)}</span>` : ''}${we ? `<span>${num(we)}</span>` : ''}</div>` + cells;
  }
  $('cal').innerHTML = html;

  // gewählter Tag
  if (monthKey(sel) !== `${view.y}-${pad(view.m+1)}`) sel = monthKey(tk) === `${view.y}-${pad(view.m+1)}` ? tk : key(view.y, view.m, 1);
  const sd = day(sel);
  $('dayTitle').textContent = `${pad(sd.dt.getDate())}.${pad(sd.dt.getMonth()+1)} ${WT[sd.dow]}.`;
  $('dayHol').textContent = sd.hol ? 'Feiertag: ' + sd.hol : '';
  $('dayItems').innerHTML = (sd.list.length ? sd.list.map(itemHtml).join('') : '')
    + `<button type="button" class="add" data-add="${sel}">+ Zeit hinzufügen</button>`;

  if ($('vList').classList.contains('on')) renderList(T);
  if ($('vStats').classList.contains('on')) renderStats(T);
}
function itemHtml(e){
  const m = mins(e), lab = e.typ !== 'arbeit' ? `<span class="k k-${e.typ}"> · ${TYP[e.typ]}</span>` : '';
  const sub = [e.pause ? `Pause ${e.pause} min` : '', e.desc, e.note].filter(Boolean).map(esc).join(' · ');
  return `<button type="button" class="it t-${e.typ}" data-id="${esc(e.id)}" data-k="${esc(e.d1)}">
    <span class="a">${esc(e.t1)} – ${esc(e.t2)}${e.d2 && e.d2 !== e.d1 ? ' (+1)' : ''}${lab}</span>
    <span class="m">${hm(m)}h</span>
    <span class="b">${sub || (e.paid ? eur(+e.lohn || 0) + ' €/Std.' : 'nicht abrechnungsfähig')}</span>
    <span class="m">${e.paid ? eur(amount(e)) + ' €' : ''}</span></button>`;
}
function renderList(T){
  const days = T.days.filter(d => d.list.length);
  $('vList').innerHTML = days.length ? days.map(d =>
    `<div class="grp"><span>${WT[d.dow]} ${pad(d.dt.getDate())}.${pad(view.m+1)}.${d.hol ? ' · ' + esc(d.hol) : ''}</span><span>${hm(d.shown)}h · ${eur(d.money)} €</span></div>`
    + d.list.map(itemHtml).join('')).join('') : `<p class="empty">Noch keine Einträge im ${MONATE[view.m]}. Tippe im Kalender auf einen Tag und dann auf „+“.</p>`;
}
function renderStats(T){
  const weeks = {};
  for (const d of T.days) { const w = isoWeek(d.dt); weeks[w] = (weeks[w] || 0) + d.shown; }
  const max = Math.max(1, ...Object.values(weeks));
  const lohnAvg = T.shown ? T.money / (T.shown/60) : 0;
  const cls = v => v > 0 ? 'pos' : v < 0 ? 'neg' : '';
  $('vStats').innerHTML = `<div class="stats">
    <div class="card"><h3>${MONATE[view.m]} ${view.y}</h3><div class="big">€${eur(T.money)}</div>
      <div class="kv"><span>Arbeitszeit</span><b>${hm(T.shown)}h</b><span>Pausen</span><b>${hm(T.pause)}h</b>
      <span>Einträge</span><b>${T.n}</b><span>Ø Stundenlohn</span><b>${eur(lohnAvg)} €</b></div></div>
    <div class="card"><h3>Stunden pro Woche</h3><div class="bars">${Object.entries(weeks).map(([w, m]) =>
      `<div class="bar"><span>KW ${w}</span><i style="width:${Math.max(2, m/max*100)}%"></i><span>${hm(m)}h</span></div>`).join('')}</div></div>
    <div class="card"><h3>Urlaub</h3><div class="kv"><span>Urlaubstage im Monat</span><b>${days2(T.urlaub)}</b>
      <span>Genommen ${view.y}</span><b>${days2(T.urlaubJahr)}</b><span>Resturlaub ${view.y}</span><b>${days2(T.urlaubRest)}</b></div></div>
    <div class="card"><h3>Arbeitszeitkonto (AZK)</h3><div class="kv"><span>Soll im Monat</span><b>${hm(T.soll)}h</b>
      <span>Ist im Monat</span><b>${hm(T.ist)}h</b><span>Saldo Monat</span><b class="${cls(T.saldo)}">${hmS(T.saldo)}h</b>
      <span>Abgefeiert (AZK)</span><b class="${T.azkM ? 'neg' : ''}">${hm(T.azkM)}h</b>
      <span>Konto gesamt</span><b class="${cls(T.konto)}">${hmS(T.konto)}h</b></div></div>
    <div class="card"><h3>Krank</h3><div class="kv"><span>Krankheitstage im Monat</span><b>${days2(T.krank)}</b></div></div>
  </div>`;
}

/* ---------- Kalender bedienen ---------- */
$('cal').addEventListener('click', ev => {
  const c = ev.target.closest('.dc[data-k]');
  if (!c) return;
  const k = c.dataset.k;
  if (k === sel) openForm(k); else { sel = k; render(); }
});
$('cal').addEventListener('keydown', ev => {
  if ((ev.key === 'Enter' || ev.key === ' ') && ev.target.matches('.dc[data-k]')) { ev.preventDefault(); ev.target.click(); }
});
document.querySelector('main').addEventListener('click', ev => {
  const it = ev.target.closest('.it'), add = ev.target.closest('[data-add]');
  if (it) { const e = dayList(it.dataset.k).find(x => x.id === it.dataset.id); if (e) openForm(e.d1, e); }
  if (add) openForm(add.dataset.add);
});
let sx = null, sy = 0;
$('cal').addEventListener('touchstart', e => { sx = e.touches[0].clientX; sy = e.touches[0].clientY; }, {passive:true});
$('cal').addEventListener('touchend', e => {
  if (sx == null) return;
  const dx = e.changedTouches[0].clientX - sx, dy = e.changedTouches[0].clientY - sy; sx = null;
  if (Math.abs(dx) > 70 && Math.abs(dy) < 50) go(dx < 0 ? 1 : -1);
}, {passive:true});
const go = d => { view.m += d; if (view.m < 0) { view.m = 11; view.y--; } if (view.m > 11) { view.m = 0; view.y++; } render(); };
addEventListener('keydown', e => {
  if (e.target.closest('input,select,textarea,dialog')) return;
  if (e.key === 'ArrowLeft') go(-1);
  if (e.key === 'ArrowRight') go(1);
});

/* Ansichten */
document.querySelectorAll('.bnav [data-v]').forEach(b => b.onclick = () => {
  document.querySelectorAll('.bnav button').forEach(x => x.classList.toggle('on', x === b));
  document.querySelectorAll('.view').forEach(v => v.classList.toggle('on', v.id === b.dataset.v));
  render(); scrollTo(0, 0);
});

/* Menü */
$('bMenu').onclick = e => { e.stopPropagation(); $('menu').classList.toggle('on'); };
addEventListener('click', e => { if (!e.target.closest('#menu')) $('menu').classList.remove('on'); });
$('menu').addEventListener('click', e => {
  const a = e.target.closest('[data-act]')?.dataset.act; if (!a) return;
  $('menu').classList.remove('on');
  if (a === 'who') openWho();
  if (a === 'range') openRange();
  if (a === 'pdf') makePdf();
  if (a === 'today') { const t = new Date(); view = {y:t.getFullYear(), m:t.getMonth()}; sel = todayKey(); render(); }
  if (a === 'settings') openSettings();
});

/* Monat wählen */
let pickY;
function drawPicker(){
  $('yLabel').textContent = pickY;
  $('mpGrid').innerHTML = MON_K.map((m, i) => `<button type="button" data-m="${i}" class="${pickY === view.y && i === view.m ? 'on' : ''}">${m}</button>`).join('');
}
$('bMonth').onclick = () => { pickY = view.y; drawPicker(); $('dMonth').showModal(); };
$('yPrev').onclick = () => { pickY--; drawPicker(); };
$('yNext').onclick = () => { pickY++; drawPicker(); };
$('mpGrid').onclick = e => { const b = e.target.closest('[data-m]'); if (!b) return; view = {y:pickY, m:+b.dataset.m}; $('dMonth').close(); render(); };
document.querySelectorAll('[data-close]').forEach(b => b.onclick = () => b.closest('dialog').close());

/* ---------- Formular „Zeit hinzufügen“ ---------- */
let editing = null;
const F = id => $(id);
function lohnDefault(){ const s = state.settings; return s.lastLohn != null ? s.lastLohn : s.lohn; }
function fillTimesForTyp(typ){
  const s = state.settings, len = Math.round((typ === 'halburlaub' ? s.soll/2 : s.soll) * 60);
  F('eT1').value = s.von; F('eT2').value = mtime(tmin(s.von) + len); F('eD2').value = F('eD1').value; F('ePause').value = '';
}
function openForm(k, e){
  const s = state.settings;
  editing = e || null;
  $('fTitle').textContent = e ? 'Zeit bearbeiten' : 'Zeit hinzufügen';
  $('fDel').hidden = !e;
  if (e) {
    F('eTyp').value = e.typ; F('eD1').value = e.d1; F('eT1').value = e.t1; F('eD2').value = e.d2 || e.d1; F('eT2').value = e.t2;
    F('ePause').value = e.pause || ''; F('eLohn').value = e.lohn ? String(e.lohn).replace('.', ',') : '';
    F('eDesc').value = e.desc || ''; F('eNote').value = e.note || ''; F('ePaid').checked = !!e.paid;
  } else {
    const last = dayList(k).slice(-1)[0];
    F('eTyp').value = 'arbeit'; F('eD1').value = k; F('eD2').value = k;
    F('eT1').value = last ? last.t2 : s.von; F('eT2').value = last ? mtime(tmin(last.t2) + 60) : s.bis;
    F('ePause').value = s.pause || ''; F('eLohn').value = lohnDefault() ? String(lohnDefault()).replace('.', ',') : '';
    F('eDesc').value = ''; F('eNote').value = ''; F('ePaid').checked = true;
  }
  updForm();
  $('dForm').showModal();
}
function readForm(){
  return {id: editing ? editing.id : uid(), typ:F('eTyp').value, d1:F('eD1').value, t1:F('eT1').value, d2:F('eD2').value || F('eD1').value,
    t2:F('eT2').value, pause:Math.max(0, Math.round(parseNum(F('ePause').value))), lohn:Math.max(0, parseNum(F('eLohn').value)),
    desc:F('eDesc').value.trim(), note:F('eNote').value.trim(), paid:F('ePaid').checked};
}
function updForm(){
  const e = readForm();
  F('eDur').textContent = hm(mins(e));
  F('eSum').textContent = eur(amount(e)) + ' €';
  const hol = e.d1 ? holName(e.d1) : '';
  F('eHint').textContent = [hol ? `Feiertag: ${hol}` : '',
    e.typ === 'azk' ? 'AZK: Die Stunden werden vom Arbeitszeitkonto abgezogen (abgefeiert).' : '',
    e.typ === 'urlaub' || e.typ === 'halburlaub' ? 'Urlaub wird im Kalender und im PDF als „Urlaub“ markiert.' : ''].filter(Boolean).join(' ');
}
$('fEntry').addEventListener('input', updForm);
F('eTyp').addEventListener('change', () => {
  const t = F('eTyp').value;
  if (t !== 'arbeit') fillTimesForTyp(t);
  F('ePaid').checked = t !== 'azk';
  updForm();
});
F('eD1').addEventListener('change', () => { if (!F('eD2').value || F('eD2').value < F('eD1').value) F('eD2').value = F('eD1').value; updForm(); });
function saveEntry(){
  const e = readForm();
  if (!e.d1 || tmin(e.t1) == null || tmin(e.t2) == null) { toast('Bitte Beginn und Ende ausfüllen'); return null; }
  if (e.d2 < e.d1) { toast('Ende liegt vor dem Beginn'); return null; }
  const months = new Set([monthKey(e.d1)]);
  if (editing) { removeEntry(editing); months.add(monthKey(editing.d1)); }
  (state.entries[e.d1] = state.entries[e.d1] || []).push(e);
  state.entries[e.d1].sort((a, b) => a.t1.localeCompare(b.t1));
  if (e.lohn) state.settings.lastLohn = e.lohn;
  sel = e.d1; const d = parse(e.d1); view = {y:d.getFullYear(), m:d.getMonth()};
  commit([...months], true);
  return e;
}
function removeEntry(e){
  const l = dayList(e.d1).filter(x => x.id !== e.id);
  if (l.length) state.entries[e.d1] = l; else delete state.entries[e.d1];
}
$('fSave').onclick = () => { if (saveEntry()) { $('dForm').close(); toast('Gespeichert'); } };
$('fNew').onclick = () => {
  const e = saveEntry(); if (!e) return;
  toast('Gespeichert – nächster Eintrag');
  openForm(e.d1);
};
$('fBack').onclick = () => $('dForm').close();
$('fDel').onclick = () => {
  if (!editing) return;
  if ($('fDel').dataset.armed !== '1') { $('fDel').dataset.armed = '1'; toast('Nochmal tippen zum Löschen'); setTimeout(() => $('fDel').dataset.armed = '', 3000); return; }
  $('fDel').dataset.armed = '';
  const lastDel = editing;
  removeEntry(editing); $('dForm').close(); commit([monthKey(lastDel.d1)]);
  toast('Eintrag gelöscht');
};
$('fEntry').addEventListener('submit', e => { e.preventDefault(); $('fSave').click(); });

/* Android-Zurück-Taste: offenes Fenster schließen statt App beenden */
window.__back = () => {
  const open = [...document.querySelectorAll('dialog[open]')].pop();
  if (open) { open.close(); return true; }
  if ($('menu').classList.contains('on')) { $('menu').classList.remove('on'); return true; }
  return false;
};

/* ---------- Name & Firma ---------- */
function openWho(){
  const s = state.settings;
  $('wName').value = s.name || ''; $('wFirma').value = s.firma || ''; $('wPnr').value = s.pnr || '';
  $('dWho').showModal();
}
$('fWho').addEventListener('submit', ev => {
  ev.preventDefault();
  state.settings = {...state.settings, name:$('wName').value.trim(), firma:$('wFirma').value.trim(), pnr:$('wPnr').value.trim()};
  $('dWho').close(); commit([], true); toast('Name & Firma gespeichert');
});
$('wLater').onclick = () => { $('dWho').close(); try { localStorage.setItem('stz.who', '1'); } catch {} };

/* ---------- Zeitraum ---------- */
function openRange(){ $('rFrom').value = sel; $('rTo').value = sel; $('dRange').showModal(); }
$('rFrom').addEventListener('change', () => { if ($('rTo').value < $('rFrom').value) $('rTo').value = $('rFrom').value; });
$('fRange').addEventListener('submit', ev => {
  ev.preventDefault();
  const from = $('rFrom').value, to = $('rTo').value, typ = $('rTyp').value, s = state.settings;
  if (!from || !to || to < from) return toast('Bitte gültigen Zeitraum wählen');
  const months = new Set(); let n = 0;
  for (let k = from; k <= to && n < 400; k = addDays(k, 1)) {
    if (!typ) { if (state.entries[k]) { delete state.entries[k]; months.add(monthKey(k)); n++; } continue; }
    if (!s.workdays.includes(parse(k).getDay()) || holName(k)) continue;
    const len = Math.round(s.soll * 60);
    const list = dayList(k).filter(e => e.typ === 'arbeit' || e.typ === 'feiertag' ? true : false);
    state.entries[k] = [...list, {id:uid(), typ, d1:k, d2:k, t1:s.von, t2:mtime(tmin(s.von) + len), pause:0,
      lohn:+lohnDefault() || 0, desc:'', note:'', paid: typ !== 'azk'}];
    months.add(monthKey(k)); n++;
  }
  $('dRange').close();
  if (!n) return toast(typ ? 'Keine Arbeitstage im Zeitraum' : 'Keine Einträge im Zeitraum');
  sel = from; const d = parse(from); view = {y:d.getFullYear(), m:d.getMonth()};
  commit([...months]);
  toast(typ ? `${n} Tage als ${TYP[typ]} eingetragen` : `Einträge an ${n} Tagen gelöscht`);
});

/* ---------- Einstellungen ---------- */
$('sLand').innerHTML = Object.entries(LAENDER).map(([k, v]) => `<option value="${k}">${v}</option>`).join('');
function openSettings(){
  const s = state.settings;
  $('sName').value = s.name; $('sPnr').value = s.pnr; $('sFirma').value = s.firma;
  $('sLohn').value = s.lohn ? String(s.lohn).replace('.', ',') : ''; $('sSoll').value = s.soll;
  $('sVon').value = s.von; $('sBis').value = s.bis; $('sPause').value = s.pause; $('sUrlaub').value = s.urlaub;
  $('sStart').value = s.start; $('sLand').value = s.land || '';
  $('sDays').innerHTML = [1,2,3,4,5,6,0].map(d => `<label><input type="checkbox" value="${d}" ${s.workdays.includes(d) ? 'checked' : ''}>${WT[d]}</label>`).join('');
  $('dSet').showModal();
}
$('fSet').addEventListener('submit', ev => {
  ev.preventDefault();
  const lohn = Math.max(0, parseNum($('sLohn').value));
  state.settings = {...state.settings,
    name:$('sName').value.trim(), pnr:$('sPnr').value.trim(), firma:$('sFirma').value.trim(),
    lohn, lastLohn: lohn !== state.settings.lohn ? lohn : state.settings.lastLohn,
    soll:Math.max(0, +$('sSoll').value || 0), von:$('sVon').value || DEFAULTS.von, bis:$('sBis').value || DEFAULTS.bis,
    pause:Math.max(0, +$('sPause').value || 0), urlaub:Math.max(0, +$('sUrlaub').value || 0), start:+$('sStart').value || 0,
    land:$('sLand').value, workdays:[...$('sDays').querySelectorAll('input:checked')].map(i => +i.value)};
  $('dSet').close(); commit([], true); toast('Einstellungen gespeichert');
});
$('bExport').onclick = () => saveFile(`Stundenzettel-Sicherung-${todayKey()}.json`, new Blob([JSON.stringify(state, null, 1)], {type:'application/json'}));
$('bImport').onclick = () => $('fileImport').click();
$('fileImport').addEventListener('change', async ev => {
  const f = ev.target.files[0]; ev.target.value = '';
  if (!f) return;
  try {
    const data = JSON.parse(await f.text());
    const settings = {...DEFAULTS, ...(data && data.settings)};
    const raw = data && data.entries ? data.entries : data && data.days ? migrateDays(data.days, settings) : null;
    if (!raw || typeof raw !== 'object') throw 0;
    const entries = {};
    for (const [k, list] of Object.entries(raw)) {
      if (!/^\d{4}-\d\d-\d\d$/.test(k) || !Array.isArray(list)) continue;
      const clean = list.filter(e => e && typeof e === 'object').map(e => ({id:String(e.id || uid()), typ: TYP[e.typ] ? e.typ : 'arbeit',
        d1:k, d2: /^\d{4}-\d\d-\d\d$/.test(e.d2 || '') ? e.d2 : k, t1:String(e.t1 || ''), t2:String(e.t2 || ''),
        pause:+e.pause || 0, lohn:+e.lohn || 0, desc:String(e.desc || '').slice(0,200), note:String(e.note || '').slice(0,120), paid:!!e.paid}));
      if (clean.length) entries[k] = clean;
    }
    const months = new Set([...Object.keys(state.entries), ...Object.keys(entries)].map(monthKey));
    state = {settings, entries};
    $('dSet').close(); commit([...months], true); toast('Sicherung importiert');
  } catch { toast('Datei konnte nicht gelesen werden'); }
});

/* ---------- Datei speichern ---------- */
const isIOS = /iPhone|iPad|iPod/.test(navigator.userAgent) || (navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1);
const standalone = matchMedia('(display-mode: standalone)').matches || navigator.standalone === true;
async function saveFile(name, blob){
  // iPhone/iPad: Teilen-Menü (In Dateien sichern, Mail, WhatsApp …) – direkt im Klick, ohne vorheriges await
  if (isIOS && !window.AndroidBridge && navigator.canShare) {
    const file = new File([blob], name, {type: name.endsWith('.pdf') ? 'application/pdf' : 'application/json'});
    if (navigator.canShare({files:[file]})) {
      try { await navigator.share({files:[file], title:name}); }
      catch (e) { if (e && e.name !== 'AbortError') toast('Teilen nicht möglich – bitte nochmal versuchen'); }
      return;
    }
  }
  if (window.AndroidBridge && typeof window.AndroidBridge.saveFile === 'function') {
    const b64 = await new Promise((ok, fail) => { const r = new FileReader(); r.onload = () => ok(String(r.result).split(',')[1] || ''); r.onerror = fail; r.readAsDataURL(blob); });
    window.AndroidBridge.saveFile(name, name.endsWith('.pdf') ? 'application/pdf' : 'application/json', b64);
    return;
  }
  const dl = await capDownloads;
  if (dl) {
    try { await dl.save({filename:name, data:blob}); toast('Gespeichert: ' + name); }
    catch (e) {
      if (e && e.code === 'declined') toast('Speichern abgebrochen');
      else if (e && e.code === 'host_unavailable') toast('Bitte im Browser oder am Computer öffnen, um die Datei zu speichern');
      else toast('Speichern hier nicht möglich');
    }
    return;
  }
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob); a.download = name;
  document.body.appendChild(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 4000);
  toast('Datei wird heruntergeladen');
}

/* ---------- PDF ---------- */
$('bPdf').onclick = () => makePdf();
function makePdf(){
  if (!window.jspdf || !window.jspdf.jsPDF) return toast('PDF-Bibliothek lädt noch – bitte gleich nochmal');
  if (typeof new window.jspdf.jsPDF().autoTable !== 'function') return toast('PDF-Tabellen-Modul fehlt');
  // Immer genau EINE Seite: bei vielen Einträgen wird die Schrift schrittweise kleiner
  let r;
  // erst Schrift verkleinern; reicht das nicht, lange Beschreibungen einzeilig mit „…“ kürzen
  outer: for (const cut of [false, true]) for (let fs = 8.2; fs >= 3.4; fs -= 0.3) { r = buildPdf(fs, cut); if (r.ok) break outer; }
  if (!r.ok) r = buildPdf(3.4, true, true);
  const who = (state.settings.name || 'Stundenzettel').replace(/[^\wäöüÄÖÜß -]/g, '').trim().replace(/\s+/g, '_');
  saveFile(`Stundennachweis_${who}_${view.y}-${pad(view.m+1)}.pdf`, r.doc.output('blob'));
}
function buildPdf(fs, cut, force){
  const s = state.settings, T = totals(view.y, view.m);
  const doc = new window.jspdf.jsPDF({unit:'mm', format:'a4'});
  const H = doc.internal.pageSize.getHeight();
  const W = doc.internal.pageSize.getWidth();
  const BLUE = [11,79,138], RED = [193,18,31], GOLD = [138,90,0];
  const FILL = {urlaub:[227,238,248], halburlaub:[227,238,248], azk:[251,230,231], krank:[238,240,243], feiertag:[251,241,220]};

  doc.setFont('helvetica', 'bold'); doc.setFontSize(18); doc.setTextColor(16,19,26);
  doc.text('Stundennachweis', 14, 18);
  doc.setFontSize(12); doc.text(`${MONATE[view.m]} ${view.y}`, W - 14, 18, {align:'right'});
  doc.setFont('helvetica', 'normal'); doc.setFontSize(10);
  const meta = [['Name', s.name || '-'], ['Personalnr.', s.pnr || '-'], ['Firma', s.firma || '-'], ['Bundesland', s.land ? LAENDER[s.land] : 'bundesweite Feiertage']];
  meta.forEach(([l, v], i) => { const x = 14 + (i%2)*95, y = 27 + Math.floor(i/2)*5.5; doc.setTextColor(91,97,112); doc.text(l + ':', x, y); doc.setTextColor(16,19,26); doc.text(String(v), x + 26, y); });

  const body = [];
  for (const d of T.days) {
    const dl = `${pad(d.dt.getDate())}.${pad(view.m+1)}.`;
    if (!d.list.length) { const r = [dl, WT[d.dow], '', '', '', '', d.hol ? 'Feiertag: ' + d.hol : '']; r._d = d; body.push(r); continue; }
    d.list.forEach((e, i) => {
      const m = mins(e), mark = e.typ !== 'arbeit';
      const mid = mark && e.typ !== 'halburlaub'
        ? [{content: TYP[e.typ] + (e.typ === 'feiertag' && d.hol ? ` (${d.hol})` : ''), colSpan:3, styles:{halign:'center', fontStyle:'bold',
            textColor: e.typ === 'urlaub' ? BLUE : e.typ === 'azk' ? RED : e.typ === 'feiertag' ? GOLD : [16,19,26]}}]
        : [e.t1, e.t2 + (e.d2 && e.d2 !== e.d1 ? ' +1' : ''), e.pause ? `${e.pause} min` : ''];
      const art = [e.typ === 'halburlaub' ? '½ Urlaub' : '', e.typ === 'azk' ? `AZK -${hm(m)} Std. (abgefeiert)` : '',
        i === 0 && d.hol && e.typ !== 'feiertag' ? 'Feiertag: ' + d.hol : '', e.desc, e.note].filter(Boolean).join(' · ');
      const r = [i === 0 ? dl : '', i === 0 ? WT[d.dow] : '', ...mid, e.typ === 'azk' ? 'AZK' : hm(m), art];
      r._d = d; r._e = e; body.push(r);
    });
  }

  doc.autoTable({
    startY: 40,
    head: [['Datum', 'Tag', 'Beginn', 'Ende', 'Pause', 'Zeit', 'Kennzeichnung / Beschreibung']],
    body, theme: 'grid',
    styles: {font:'helvetica', fontSize:fs, cellPadding:Math.max(.25, fs*(fs < 6 ? .07 : .115)), lineColor:[221,225,232], lineWidth:.2, textColor:[16,19,26], overflow: cut ? 'ellipsize' : 'linebreak'},
    headStyles: {fillColor:[31,32,36], textColor:255, fontStyle:'bold'},
    columnStyles: {0:{cellWidth:13}, 1:{cellWidth:9}, 2:{cellWidth:15, halign:'center'}, 3:{cellWidth:16, halign:'center'},
      4:{cellWidth:15, halign:'center'}, 5:{cellWidth:15, halign:'right'}, 6:{cellWidth:'auto'}},
    margin: {left:14, right:14, bottom:6},
    didParseCell: c => {
      if (c.section !== 'body') return;
      const r = body[c.row.index], d = r._d, e = r._e;
      if (e && FILL[e.typ]) c.cell.styles.fillColor = FILL[e.typ];
      else if (d.hol) c.cell.styles.fillColor = FILL.feiertag;
      else if (!d.isWork) c.cell.styles.fillColor = [246,247,249];
      if (!e && !d.isWork) c.cell.styles.textColor = [140,145,155];
      if (!e && d.hol && c.column.index === 6) { c.cell.styles.textColor = GOLD; c.cell.styles.fontStyle = 'bold'; }
      if (e && e.typ === 'azk' && (c.column.index === 5 || c.column.index === 6)) { c.cell.styles.textColor = RED; c.cell.styles.fontStyle = 'bold'; }
      if (e && (e.typ === 'urlaub' || e.typ === 'halburlaub') && c.column.index === 6) c.cell.styles.textColor = BLUE;
    }
  });

  if (doc.getNumberOfPages() > 1 && !force) return {ok:false};
  let y = doc.lastAutoTable.finalY + 4;
  const sum = [
    ['Arbeitszeit gesamt', hm(T.shown) + ' Std.', 'Krankheitstage', days2(T.krank)],
    ['davon Urlaub / Krank', `${hm(T.urlaubM)} / ${hm(T.krankM)} Std.`, 'Urlaubstage im Monat', days2(T.urlaub)],
    ['Pausen gesamt', hm(T.pause) + ' Std.', `Urlaub ${view.y} genommen / Rest`, `${days2(T.urlaubJahr)} / ${days2(T.urlaubRest)}`],
    ['AZK abgefeiert', hm(T.azkM) + ' Std.', 'Arbeitszeitkonto gesamt', hmS(T.konto) + ' Std.'],
  ];
  doc.autoTable({
    startY: y, body: sum, theme: 'plain', margin:{left:14, right:14},
    styles:{font:'helvetica', fontSize:Math.min(9, fs + 1), cellPadding:Math.min(1.1, fs*.13), textColor:[16,19,26]},
    columnStyles:{0:{cellWidth:48}, 1:{cellWidth:34, halign:'right', fontStyle:'bold'}, 2:{cellWidth:62, cellPadding:{left:10, top:1.1, bottom:1.1, right:1.1}}, 3:{halign:'right', fontStyle:'bold'}},
    didParseCell: c => { if (c.row.index === 3 && c.column.index <= 1 && T.azkM) c.cell.styles.textColor = RED; }
  });
  y = doc.lastAutoTable.finalY + 3;
  doc.setFontSize(7.5); doc.setTextColor(91,97,112);
  doc.text('AZK = Stunden vom Arbeitszeitkonto abgefeiert. Urlaub blau, AZK rot, Feiertage gelb markiert.', 14, y, {maxWidth: W - 28});

  y = Math.max(y + 13, 272);
  if ((y > 284 || doc.getNumberOfPages() > 1) && !force) return {ok:false};
  doc.setDrawColor(16,19,26); doc.setLineWidth(.3);
  doc.line(14, y, 90, y); doc.line(W - 90, y, W - 14, y);
  doc.setFontSize(8.5); doc.setTextColor(16,19,26);
  doc.text('Datum, Unterschrift Mitarbeiter/in', 14, y + 4); doc.text('Datum, Unterschrift Vorgesetzte/r', W - 90, y + 4);

  doc.setFontSize(7); doc.setTextColor(140,145,155);
  doc.text(`Erstellt am ${new Date().toLocaleDateString('de-DE')}`, W - 14, H - 5, {align:'right'});
  return {ok:true, doc};
}

/* ---------- Hinweis ---------- */
let tt;
function toast(msg){ const t = $('toast'); t.textContent = msg; t.classList.add('on'); clearTimeout(tt); tt = setTimeout(() => t.classList.remove('on'), 2400); }

/* ---------- Claude-Artifact: Downloads + private Datenbank ---------- */
const use = name => (window.claude && typeof window.claude.use === 'function') ? Promise.resolve(window.claude.use(name)).catch(() => null) : Promise.resolve(null);
const capDownloads = use('downloads');
const remote = {
  db:null, col:null, ready:false, dirty:new Set(), timer:null, busy:false,
  queue(months, settings){
    if (!this.ready) return;
    months.forEach(m => this.dirty.add('m-' + m));
    if (settings) this.dirty.add('settings');
    clearTimeout(this.timer); this.timer = setTimeout(() => this.flush(), 700);
  },
  async flush(){
    if (this.busy) { this.timer = setTimeout(() => this.flush(), 400); return; }
    this.busy = true;
    try {
      for (const id of [...this.dirty]) {
        this.dirty.delete(id);
        const m = id.slice(2), entries = {};
        if (id !== 'settings') for (const [k, v] of Object.entries(state.entries)) if (k.startsWith(m)) entries[k] = v;
        await this.db.doc(`${this.col}/${id}`).set(id === 'settings' ? {key:'settings', settings:state.settings} : {key:id, entries});
      }
    } catch { toast('Konto-Speicherung fehlgeschlagen – Daten bleiben in diesem Browser'); }
    this.busy = false;
  }
};
(async () => {
  if (window.AndroidBridge) return;
  const [db, user] = await Promise.all([use('db'), use('user')]);
  if (!db || !user) return;
  let id; try { id = await user.id(); } catch {}
  if (!id) return;
  remote.db = db; remote.col = `data/users/${id}`;
  try {
    const snap = await db.collection(remote.col).get();
    if (snap.metadata && snap.metadata.fromCache && !snap.docs.length) return;
    if (snap.docs.length) {
      let settings = null, entries = {}, oldDays = {};
      for (const d of snap.docs) {
        const v = d.data();
        if (v.key === 'settings' && v.settings) settings = v.settings;
        else if (v.entries) Object.assign(entries, v.entries);
        else if (v.days) Object.assign(oldDays, v.days);
      }
      settings = {...DEFAULTS, ...(settings || state.settings)};
      const migrated = migrateDays(oldDays, settings);
      for (const [k, v] of Object.entries(migrated)) if (!entries[k]) entries[k] = v;
      state = {settings, entries}; saveLocal();
      remote.ready = true;
      if (Object.keys(migrated).length) remote.queue([...new Set(Object.keys(migrated).map(monthKey))], true);
      render();
    } else {
      remote.ready = true;
      const months = [...new Set(Object.keys(state.entries).map(monthKey))];
      if (months.length) remote.queue(months, true);
    }
  } catch {}
})();

// Beim ersten Start nach Name und Firma fragen
try {
  if (!state.settings.name && !state.settings.firma && !localStorage.getItem('stz.who')) setTimeout(() => { if (!state.settings.name && !document.querySelector('dialog[open]')) openWho(); }, 400);
} catch {}

/* ---------- Web-App (iPhone): offline + Home-Bildschirm ---------- */
if ('serviceWorker' in navigator && /^https?:$/.test(location.protocol) && !window.AndroidBridge && window.top === window) {
  addEventListener('load', () => navigator.serviceWorker.register('sw.js').catch(() => {}));
  if (navigator.storage && navigator.storage.persist) navigator.storage.persist().catch(() => {});
}
try {
  if (isIOS && !standalone && window.top === window && !localStorage.getItem('stz.hint')) {
    const h = document.createElement('div');
    h.className = 'a2hs';
    h.innerHTML = '<span>Als App installieren: unten auf <b>Teilen</b> <svg class="ico" viewBox="0 0 24 24" style="width:18px;height:18px;vertical-align:-3px"><path d="M12 3v12M7 8l5-5 5 5M5 12v8h14v-8"/></svg> tippen, dann <b>„Zum Home-Bildschirm“</b>.</span><button type="button" aria-label="Hinweis schließen">✕</button>';
    h.querySelector('button').onclick = () => { h.remove(); try { localStorage.setItem('stz.hint', '1'); } catch {} };
    document.body.appendChild(h);
  }
} catch {}

render();
}
