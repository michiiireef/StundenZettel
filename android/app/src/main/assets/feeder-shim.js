// Wird von der App vor die Seite des Futterautomaten gesetzt (assets/feeder-shim.js).
// Zeigt sofort den zuletzt gespeicherten Stand und ersetzt ihn, sobald das Gerät antwortet.
(function(){
 var of=window.fetch.bind(window),K='ffc:',first={},once={},live={},D=document,t0=Date.now();
 var ST='/api/status',CF='/api/config',liveCb=[],text={};
 function get(p){try{return localStorage.getItem(K+p)}catch(e){return null}}
 function put(p,t){try{localStorage.setItem(K+p,t)}catch(e){}}
 function resp(t){return new Response(t,{status:200,headers:{'Content-Type':'application/json'}})}
 var hadS=get(ST)!=null;
 if(hadS){D.documentElement.classList.add('ffstale');
  var st=D.createElement('style');st.textContent='.ffstale #conn{background:#ffb84d!important;box-shadow:0 0 8px #ffb84d!important}#ffst{position:fixed;left:50%;transform:translateX(-50%);bottom:calc(84px + env(safe-area-inset-bottom));z-index:60;background:rgba(20,30,40,.94);color:#ffd27a;font-size:12.5px;padding:6px 12px;border-radius:14px;white-space:nowrap}';D.head.appendChild(st);
  setTimeout(bar,900);setTimeout(bar,6000)}
 function bar(){if(live[ST])return;var e=D.getElementById('ffst');if(!e){e=D.createElement('div');e.id='ffst';(D.body||D.documentElement).appendChild(e)}
  e.textContent=Date.now()-t0<5500?'Letzter Stand · wird aktualisiert …':'Gerät antwortet nicht · letzter Stand'}
 // Alter Stand: nichts als laufend zeigen und keine Alarm-Sirene aus der Vergangenheit
 function old(t){try{var s=JSON.parse(t);s.emerg=null;s.phase='idle';s.phaseText='wird aktualisiert …';s.progress=0;s.pendingMl=0;s.doseMl=0;s.stir=0;s.pump=0;s.msg='';s.msgId=-1;if(s.cal)s.cal.done=false;return JSON.stringify(s)}catch(e){return null}}
 function got(p,t){var was=live[p],prev=text[p];
  try{var o=JSON.parse(t);if(!o||typeof o!='object'||(p==ST&&!o.phase))return}catch(e){return}
  live[p]=1;text[p]=t;if(p==CF||!was||Date.now()-(got.t||0)>10000){if(p==ST)got.t=Date.now();put(p,t)}
  if(p==ST&&!was){D.documentElement.classList.remove('ffstale');var b=D.getElementById('ffst');if(b)b.remove();
   liveCb.splice(0).forEach(function(f){f()});
   if(prev!=null)try{lastMsg=-1;S=JSON.parse(t);render()}catch(e){}
   try{var a=window.FrostfutterApp;if(a&&a.pageFw&&o.fw&&o.fw!=window.FF_PAGE_FW)a.pageFw(o.fw)}catch(e){}}
  // Einstellungen haben sich seit dem letzten Mal geändert: Formular mit den echten Werten füllen
  if(p==CF&&!was&&prev!=null&&prev!=t){once[CF]=t;try{loadCfg()}catch(e){}}}
 function real(p,o){return of(p,o).then(function(r){if(r.ok)r.clone().text().then(function(t){got(p,t)}).catch(function(){});return r})}
 function retry(p){if(!live[p])setTimeout(function(){if(!live[p])real(p,{cache:'no-store'}).then(function(){setTimeout(function(){retry(p)},300)},function(){retry(p)})},1500)}
 window.fetch=function(u,o){
  var p=String(u),m=(o&&o.method||'GET').toUpperCase();
  if(m=='GET'&&(p==ST||p==CF)){
   if(once[p]!=null){var x=once[p];once[p]=null;return Promise.resolve(resp(x))}
   if(!first[p]){first[p]=1;var c=get(p);if(c&&p==ST)c=old(c);
    if(c){text[p]=c;real(p,o).then(function(r){if(!r.ok)retry(p)},function(){retry(p)});return Promise.resolve(resp(c))}}
   return real(p,o)}
  // Speichern erst mit den echten Einstellungen, sonst würden alte Werte zurückgeschrieben
  if(m=='POST'&&p==CF&&!live[CF])return Promise.reject(new Error('Einstellungen noch nicht geladen'));
  // Befehle warten, bis das Gerät geantwortet hat
  if(m=='POST'&&p=='/api/cmd'&&hadS&&!live[ST])return new Promise(function(ok,no){var t=setTimeout(function(){no(new Error('Keine Verbindung'));ok=null},4000);
   liveCb.push(function(){if(ok){clearTimeout(t);of(u,o).then(ok,no)}})});
  return of(u,o)};
})();
