// Simulierter ESP32 für die Demo: ersetzt fetch('/api/...') und den Firmware-Upload.
{
const T0=Date.now(),now=()=>Date.now();
const cfg={wifi:{ssid:'MeinWLAN',pass:'',hasPass:true,hostname:'frostfutter',apPass:'',tz:'CET-1CEST,M3.5.0,M10.5.0/3',ntp:'pool.ntp.org'},
 ble:{enabled:true,wifiSec:10,noWifiSec:60},
 stir:{in1:25,in2:26,en:-1,invert:false,freq:2000,minDuty:30,rampMs:800,mode:2,speed:60,dir:2,altSec:10,onSec:30,offSec:600,sched:Array.from({length:48},(_,i)=>({enabled:i==20||i==36,min:i*30,dur:5,speed:50,dir:2,days:127}))},
 pump:{in1:18,in2:19,en:-1,invert:false,freq:2000,minDuty:25,rampMs:0,speed:100,mlsFwd:0.4,mlsRev:0.38,calSec:30,retract:true,retractMl:3,maxDoseMl:50},
 dose:{preStirSec:6,preStirSpeed:80,preStirDir:0,settleSec:1,stirDuring:true,defaultMl:2,reservoirMl:250,warnMl:30,buttonPin:-1},
 sched:[480,720,1080,1260,1320,1380,1400,1420].map((m,i)=>({enabled:i<3,min:m,ml:i==1?1.5:2,days:127})),
 ntc:{vccMv:3300,samples:32,smooth:5,maxRate:5,sensors:[0,1,2].map(i=>({enabled:i<2,name:['Kältekammer','Kühlkörper warm','NTC 3'][i],pin:[34,35,32][i],r25:10000,beta:3950,rSeries:10000,ntcToGnd:false,offset:0,alarm:i<2,tMin:i==1?-10:-15,tMax:i==1?60:8}))},
 cool:{enabled:true,pin:16,mode:2,sensor:0,set:0,hyst:2,band:3,minPwr:30,maxPwr:100,freq:20000,invert:false,hotSensor:1,hotMax:60,kp:30,ki:0.05,kd:0,minCycle:60},
 fan:{enabled:true,pin:17,freq:25000,invert:false,minCool:60,base:60,tachoPin:-1,pulses:2,minRpm:200,curve:[{t:30,p:60},{t:40,p:70},{t:50,p:85},{t:60,p:100}]},
 aux:{pin:4,mode:2,pct:80,freq:1000,onMin:480,offMin:1320},
 led:{pin:23,count:128,type:0,brightness:40,mode:4,color:0x0060FF,speed:5,density:5,order:0,doseFx:true,alarmFx:true,maxMa:1200,sched:false,onMin:480,offMin:1320},
 range:{khRL:6.3,khL:7.3,khH:7.6,khRH:8.6,poRL:0.01,poL:0.03,poH:0.08,poRH:0.15,phRL:7.8,phL:8.0,phH:8.3,phRH:8.5},
 emerg:{enabled:true,temp:8,failMin:20,pin:-1},
 plugs:[{enabled:true,name:'Abschäumer',type:1,host:'192.168.1.70',ch:1,pass:'',hasPass:false,feedPause:true,pauseMin:30,maint:true},{enabled:false,name:'Steckdose 2',type:0,host:'',ch:1,pass:'',hasPass:false,feedPause:false,pauseMin:30,maint:true},{enabled:false,name:'Steckdose 3',type:0,host:'',ch:1,pass:'',hasPass:false,feedPause:false,pauseMin:30,maint:true},{enabled:false,name:'Steckdose 4',type:0,host:'',ch:1,pass:'',hasPass:false,feedPause:false,pauseMin:30,maint:true},{enabled:false,name:'Steckdose 5',type:0,host:'',ch:1,pass:'',hasPass:false,feedPause:false,pauseMin:30,maint:true},{enabled:false,name:'Steckdose 6',type:0,host:'',ch:1,pass:'',hasPass:false,feedPause:false,pauseMin:30,maint:true},{enabled:false,name:'Steckdose 7',type:0,host:'',ch:1,pass:'',hasPass:false,feedPause:false,pauseMin:30,maint:true},{enabled:false,name:'Steckdose 8',type:0,host:'',ch:1,pass:'',hasPass:false,feedPause:false,pauseMin:30,maint:true}],
 maint:{min:60}};
let MT=0;
// Demo-Steckdosen: Zustand und Pause (wie plugs.cpp)
const PL=[0,1,2,3,4,5,6,7].map(()=>({on:1,paused:false,at:0}));
function plugTick(){if(MT&&now()>=MT){MT=0;PL.forEach(p=>{if(p.m){p.m=false;if(!p.paused)p.on=1}})}const feeding=st.ph!='idle'||st.pending>0;PL.forEach((p,i)=>{if(!p.paused)return;if(feeding){p.at=0;return}if(!p.at)p.at=now()+cfg.plugs[i].pauseMin*60000;else if(now()>=p.at){p.paused=false;if(!p.m)p.on=1}})}
function plugFeed(){PL.forEach((p,i)=>{const c=cfg.plugs[i];if(!c.enabled||!c.feedPause)return;p.paused=true;p.at=0;p.on=0})}
// Demo-Gerät umschaltbar: Frostfutter- oder Plankton-Automat
const DEMO_PL=(()=>{try{return localStorage.getItem('ffDemoType')==='plankton'}catch(e){return false}})();
window.demoSetType=t=>{try{localStorage.setItem('ffDemoType',t)}catch(e){}location.reload()};
cfg.stir.brake=false;cfg.pump.brake=false;
if(DEMO_PL){Object.assign(cfg.wifi,{hostname:'plankton'});cfg.cool.enabled=false;cfg.cool.pin=-1;cfg.fan.enabled=false;cfg.fan.pin=-1;cfg.aux.pin=-1;cfg.aux.mode=0;cfg.emerg.enabled=false;
 cfg.ntc.sensors.forEach(n=>{n.enabled=false;n.alarm=false;n.pin=-1});
 Object.assign(cfg.stir,{freq:20000,minDuty:10,brake:true,speed:30,offSec:300});Object.assign(cfg.pump,{freq:20000,minDuty:15,brake:true,maxDoseMl:100});
 Object.assign(cfg.dose,{preStirSpeed:40,preStirSec:15,defaultMl:5,reservoirMl:500,warnMl:50})}
const TXT={idle:'Bereit',prestir:'Rühren vor Dosierung',settle:'Beruhigen',pump:'Dosieren',retract:'Rücksaugen',manual:'Pumpe manuell',cal:'Kalibrierlauf'};
const st={ph:'idle',t0:0,dur:0,ml:0,dir:1,speed:100,pending:0,stir:0,pump:0,mstir:null,remaining:183,retracted:3,today:4,total:57,last:Date.now()-5*3600e3,lastMl:2,cal:{done:false,dir:0,sec:0},msg:'',msgId:0,reboot:false,trueT:[6,24,20],coolOn:false,coolPwr:0,hotTrip:false,fan:0,fanTest:0};
const note=m=>{st.msg=m;st.msgId++};
const enter=(p,ms)=>{st.ph=p;st.t0=now();st.dur=ms};
const startPump=()=>{enter('pump',(st.ml+st.retracted)/cfg.pump.mlsFwd*1000)};
function startDose(ml,src){if(!(ml>0))return;if(cfg.pump.mlsFwd<=0){note('Pumpe vorwärts ist nicht kalibriert – Dosierung abgebrochen');return}
 if(ml>cfg.pump.maxDoseMl){ml=cfg.pump.maxDoseMl;note('Menge auf Maximum begrenzt')}
 if(st.ph!='idle'){st.pending+=ml;note(`Dosierung eingereiht (${ml.toFixed(1)} ml)`);return}
 st.ml=ml;if(cfg.dose.preStirSec>0)enter('prestir',cfg.dose.preStirSec*1000);else if(cfg.dose.settleSec>0)enter('settle',cfg.dose.settleSec*1000);else startPump();
 plugFeed();note(`Dosierung gestartet: ${ml.toFixed(1)} ml (${src})`)}
function retract(){const p=cfg.pump,r=p.mlsRev>0?p.mlsRev:p.mlsFwd;if(!p.retract||!(p.retractMl>0)||!(r>0))return false;enter('retract',p.retractMl/r*1000);st.retracted=p.retractMl;return true}
function finish(){st.ph='idle';if(st.pending>0){const m=st.pending;st.pending=0;startDose(m,'Warteschlange')}}
const sgn=(dir,sp)=>dir==1?-sp:dir==2?((now()/1000/cfg.stir.altSec|0)%2?-sp:sp):sp;
function tick(){const el=now()-st.t0;
 if(st.ph!='idle'&&!(st.ph=='manual'&&st.dur==0)&&el>=st.dur){
  if(st.ph=='prestir'){cfg.dose.settleSec>0?enter('settle',cfg.dose.settleSec*1000):startPump()}
  else if(st.ph=='settle')startPump();
  else if(st.ph=='pump'){st.retracted=0;st.remaining=Math.max(0,st.remaining-st.ml);st.today+=st.ml;st.total++;st.last=now();st.lastMl=st.ml;note(`Dosiert: ${st.ml.toFixed(1)} ml`);
   if(!retract())finish()}
  else if(st.ph=='cal'){st.cal={done:true,dir:st.dir>0?0:1,sec:el/1000};note('Kalibrierlauf fertig – gepumpte Menge messen und eintragen');finish()}
  else finish()}
 if(st.ph=='manual'&&st.dur==0&&el>600000)finish();
 // Rührer
 let t=0;const d=cfg.dose;
 if(st.ph=='prestir'||(d.stirDuring&&(st.ph=='pump'||st.ph=='retract')))t=sgn(d.preStirDir,d.preStirSpeed);
 else if(st.ph=='settle')t=0;
 else if(st.mstir&&!(st.mstir.until&&now()>st.mstir.until))t=sgn(st.mstir.dir,st.mstir.speed);
 else{st.mstir=null;const s=cfg.stir;if(s.mode==1)t=sgn(s.dir,s.speed);else if(s.mode==2){const c=s.onSec+s.offSec,p=((now()-T0)/1000|0)%c;t=p<s.onSec?sgn(s.dir,s.speed):0}}
 const step=cfg.stir.rampMs?100*0.2/(cfg.stir.rampMs/1000):200;st.stir+=Math.max(-step,Math.min(step,t-st.stir));
 st.pump=st.ph=='pump'?cfg.pump.speed:st.ph=='retract'?-cfg.pump.speed:(st.ph=='manual'||st.ph=='cal')?st.dir*st.speed:0}
setInterval(tick,200);
function fanCurve(t){const c=cfg.fan.curve;if(t<c[0].t)return 0;for(let i=0;i<3;i++){const a=c[i],b=c[i+1];if(t<=b.t)return b.t<=a.t?b.p:Math.round(a.p+(b.p-a.p)*(t-a.t)/(b.t-a.t))}return c[3].p}
setInterval(()=>{const c=cfg.cool,T=st.trueT,amb=22;
 // Regelung wie in der Firmware
 const hs=c.hotSensor>=0?T[c.hotSensor]:null;if(hs!=null){if(hs>=c.hotMax)st.hotTrip=true;else if(hs<c.hotMax-10)st.hotTrip=false}
 let pwr=0,state='aus';const bt=T[c.sensor];
 if(c.enabled){if(st.hotTrip)state='Übertemperatur heiße Seite';else{const h=c.hyst/2;if(bt>c.set+h)st.coolOn=true;else if(bt<c.set-h)st.coolOn=false;
  if(c.mode==2){const e=bt-c.set,dT=st.lastBt==null?0:(bt-st.lastBt)/0.5;st.lastBt=bt;st.pidI=Math.min(c.maxPwr,Math.max(0,(st.pidI||0)+c.ki*e*0.5*4));pwr=Math.min(c.maxPwr,Math.max(0,c.kp*e+st.pidI+c.kd*dT));if(pwr<1)pwr=0}
  else if(st.coolOn)pwr=c.mode==0?100:c.minPwr+(c.maxPwr-c.minPwr)*Math.min(1,Math.max(0,(bt-(c.set-h))/c.band));
  if(c.mode==2)st.coolOn=pwr>0;state=pwr>0?'kühlt':'Soll erreicht'}}
 st.coolPwr=Math.round(pwr);st.coolState=state;
 let fp=0;if(st.fanTest>now())fp=100;else if(cfg.fan.enabled){fp=cfg.fan.base;if(hs!=null)fp=Math.max(fp,fanCurve(hs));if(st.coolPwr>0&&fp<cfg.fan.minCool)fp=cfg.fan.minCool;if(st.hotTrip)fp=100}st.fan=fp;
 // Physik (vereinfacht)
 const P=st.coolPwr/100,F=st.fan/100,hotTarget=amb+P*55*(1-0.55*F)+3;
 T[1]+=(hotTarget-T[1])*0.06;
 const eff=Math.max(0,1-(T[1]-35)/60);
 T[0]+=(amb-T[0])*0.003-P*eff*0.35},500);
function ntcRead(i){const c=cfg.ntc.sensors[i],T=st.trueT[i]+Math.sin(now()/9000+i)*0.15+(Math.random()-.5)*.05,v=cfg.ntc.vccMv;
 if(!c.enabled)return{name:c.name,enabled:false,fault:true,alarm:false};
 const R=10000*Math.exp(3950*(1/(T+273.15)-1/298.15)),mv=c.ntcToGnd?v*R/(R+c.rSeries):v*c.rSeries/(R+c.rSeries);
 const r=c.ntcToGnd?c.rSeries*mv/(v-mv):c.rSeries*(v-mv)/mv,raw=1/(1/298.15+Math.log(r/c.r25)/c.beta)-273.15,tt=raw+c.offset;
 return{name:c.name,enabled:true,t:Math.round(tt*10)/10,raw:Math.round(raw*100)/100,r:Math.round(r),mv:Math.round(mv),fault:false,alarm:c.alarm&&(tt<c.tMin||tt>c.tMax)}}
const p2=n=>String(n).padStart(2,'0');
function fmt(d,full){return full?`${p2(d.getDate())}.${p2(d.getMonth()+1)}.${d.getFullYear()} ${p2(d.getHours())}:${p2(d.getMinutes())}:${p2(d.getSeconds())}`:`${p2(d.getDate())}.${p2(d.getMonth()+1)}. ${p2(d.getHours())}:${p2(d.getMinutes())}`}
function nextDose(){const d=new Date(),nm=d.getHours()*60+d.getMinutes(),today=(d.getDay()+6)%7,WD=['Mo','Di','Mi','Do','Fr','Sa','So'];
 for(let k=0;k<8;k++){const wd=(today+k)%7;let best=null;cfg.sched.forEach(s=>{if(!s.enabled||!(s.days&(1<<wd))||(k==0&&s.min<=nm))return;if(!best||s.min<best.min)best=s});
  if(best)return`${k==0?'Heute':k==1?'Morgen':WD[wd]} ${p2(best.min/60|0)}:${p2(best.min%60)} – ${best.ml.toFixed(1)} ml`}return'keine geplant'}
let lastKey=-1;setInterval(()=>{const d=new Date(),m=d.getHours()*60+d.getMinutes(),k=m;if(k==lastKey)return;lastKey=k;const b=1<<((d.getDay()+6)%7);cfg.sched.forEach((s,i)=>{if(s.enabled&&s.min==m&&(s.days&b))startDose(s.ml,'Zeitplan '+(i+1))})},1000);
function status(){const ntc=[0,1,2].map(ntcRead),el=now()-st.t0,busy=st.ph!='idle',dosing=['prestir','settle','pump','retract'].includes(st.ph);
 return{time:fmt(new Date(),1),timeValid:true,uptime:(now()-T0)/1000+86400|0,heap:187000,fw:'1.0.0 (Demo)',type:DEMO_PL?'plankton':'frostfutter',reset:'Strom eingeschaltet',boots:7,brownouts:0,
 ble:(()=>{const up=(Date.now()-T0)/1000,l=Math.round(cfg.ble.wifiSec-up);return {on:cfg.ble.enabled&&l>0,left:Math.max(0,l),client:false}})(),
 wifi:{ap:false,sta:true,ip:'192.168.1.50',apIp:'0.0.0.0',rssi:-58,ssid:cfg.wifi.ssid||'–'},
 phase:st.ph,phaseText:TXT[st.ph],progress:busy&&st.dur?Math.min(1,el/st.dur):0,remainSec:busy&&st.dur?Math.max(0,(st.dur-el)/1000):0,elapsedSec:busy?el/1000:0,
 doseMl:dosing?st.ml:0,pendingMl:st.pending,stir:Math.round(st.stir),stirReady:true,stirManual:!!st.mstir,stirSched:-1,pump:st.pump,pumpReady:true,
 ntc,cool:{enabled:cfg.cool.enabled,pwr:st.coolPwr,state:st.coolState||'aus',hotTrip:st.hotTrip,pidI:Math.round((st.pidI||0)*10)/10},fan:st.fan,fanRpm:-1,aux:(()=>{const a=cfg.aux,d=new Date(),m=d.getHours()*60+d.getMinutes(),w=a.onMin<=a.offMin?m>=a.onMin&&m<a.offMin:m>=a.onMin||m<a.offMin;return a.mode==1||(a.mode==2&&w)?a.pct:0})(),res:{remaining:Math.round(st.remaining*10)/10,capacity:cfg.dose.reservoirMl,low:cfg.dose.reservoirMl>0&&st.remaining<cfg.dose.warnMl,retracted:st.retracted},
 todayMl:Math.round(st.today*10)/10,total:st.total,lastDose:fmt(new Date(st.last)),lastMl:st.lastMl,nextDose:nextDose(),cal:st.cal,
 plugs:(plugTick(),PL.map((p,i)=>({name:cfg.plugs[i].name,enabled:cfg.plugs[i].enabled,host:cfg.plugs[i].host,ch:cfg.plugs[i].ch,on:cfg.plugs[i].enabled?p.on:-1,w:cfg.plugs[i].enabled&&cfg.plugs[i].type&&p.on?18.4:undefined,paused:p.paused,maint:!!p.m,left:p.paused?(p.at?Math.max(0,Math.round((p.at-now())/1000)):-1):undefined}))),
 maint:MT?Math.max(0,Math.round((MT-now())/1000)):0,
 alarm:ntc.some(n=>n.alarm)||st.hotTrip,msg:st.msg,msgId:st.msgId,rebootNeeded:st.reboot}}
function merge(t,s){for(const k in s){const v=s[k];if(v===null)continue;if(typeof v=='object'){if(t[k]==null)t[k]=Array.isArray(v)?[]:{};merge(t[k],v)}else t[k]=v}}
const PINKEYS=['in1','in2','en','pin','buttonPin','freq'];
function setCfg(o){const before=JSON.stringify(cfg);if(o.wifi){if(!o.wifi.pass)delete o.wifi.pass;delete o.wifi.apPass}merge(cfg,o);
 const pinChanged=JSON.stringify(o).match(/"(in1|in2|en|pin|buttonPin|freq|ssid|hostname)"/)&&before!=JSON.stringify(cfg);if(pinChanged)st.reboot=true;
 note(st.reboot?'Gespeichert – Neustart nötig, damit Pins/WLAN übernommen werden':'Gespeichert')}
function cmd(c){const d=cfg;switch(c.cmd){
 case'dose':startDose(c.ml??d.dose.defaultMl,'manuell');break;
 case'maint':{const m=c.min??cfg.maint.min;if(!m){MT=0;PL.forEach(p=>{if(p.m){p.m=false;if(!p.paused)p.on=1}});note('Wartung beendet – Pumpen wieder an')}else{MT=now()+m*60000;PL.forEach((p,i)=>{if(cfg.plugs[i].enabled&&cfg.plugs[i].maint){p.m=true;p.on=0}});note('Wartung: Pumpen '+m+' min aus')}break}
 case'plug':{const p=PL[c.i];if(!p)break;if(c.a==2){p.paused=true;p.at=0;p.on=0}else if(c.a==3||(c.a==1&&p.paused)){p.paused=false;p.on=1}else{p.paused=false;p.on=c.a}break}
 case'abort':if(st.ph!='idle')note('Abgebrochen');st.ph='idle';st.pending=0;st.mstir=null;break;
 case'stir':st.mstir={speed:c.speed,dir:c.dir,until:c.sec>0?now()+c.sec*1000:0};break;
 case'stirStop':st.mstir={speed:0,dir:0,until:0};break;
 case'stirAuto':st.mstir=null;break;
 case'pump':if(st.ph!='idle'){note('Pumpe ist beschäftigt');break}st.dir=c.dir==1?-1:1;st.speed=c.speed;enter('manual',c.sec*1000);break;
 case'pumpStop':if(st.ph=='manual'||st.ph=='cal')finish();break;
 case'calStart':if(st.ph!='idle'){note('Pumpe ist beschäftigt');break}d.pump.calSec=c.sec;st.dir=c.dir==1?-1:1;st.speed=d.pump.speed;st.cal.done=false;enter('cal',c.sec*1000);note(`Kalibrierlauf ${c.dir?'rückwärts':'vorwärts'} gestartet`);break;
 case'calSave':{const m=c.ml/c.sec;if(c.dir==0)d.pump.mlsFwd=m;else d.pump.mlsRev=m;st.cal.done=false;note(`Kalibrierung ${c.dir?'rückwärts':'vorwärts'} gespeichert: ${m.toFixed(4)} ml/s`);break}
 case'ntcCal':{const n=ntcRead(c.idx);if(!n.enabled){note('Fühler liefert keinen Wert');break}d.ntc.sensors[c.idx].offset=c.temp-n.raw;note(`Offset Fühler ${c.idx+1}: ${(c.temp-n.raw).toFixed(2)} °C`);break}
 case'refill':st.remaining=c.ml??d.dose.reservoirMl;note(`Füllstand gesetzt: ${st.remaining.toFixed(0)} ml`);break;
 case'retractNow':if(st.ph!='idle'){note('Pumpe ist beschäftigt');break}{const e=cfg.pump.retract;cfg.pump.retract=true;retract();cfg.pump.retract=e}break;
 case'resetLine':st.retracted=0;break;
 case'resetStats':st.today=0;st.total=0;break;
 case'fanTest':st.fanTest=now()+5000;break;
 case'ledTest':note('LED-Test läuft (in der Demo ohne Panels)');break;
 case'reboot':st.reboot=false;note('Neustart (simuliert)');break;
 case'factory':note('Werkseinstellungen (in der Demo ohne Wirkung)');break}}
const json=o=>new Response(JSON.stringify(o),{headers:{'Content-Type':'application/json'}});
const realFetch=window.fetch.bind(window);
window.fetch=async(url,opt={})=>{const u=String(url);await new Promise(r=>setTimeout(r,60));
 if(u.startsWith('/api/status'))return json(status());
 if(u=='/api/config'&&(!opt.method||opt.method=='GET'))return json(JSON.parse(JSON.stringify({...cfg,wifi:{...cfg.wifi,pass:''}})));
 if(u=='/api/config'){setCfg(JSON.parse(opt.body));return json({ok:true})}
 if(u=='/api/cmd'){cmd(JSON.parse(opt.body));return json({ok:true})}
 return realFetch(url,opt)};
// In der Demo gibt es keine Browser-Dialoge
window.prompt=(q,def)=>String(def);window.confirm=()=>true;
const RX=XMLHttpRequest.prototype;RX.open=function(){};RX.send=function(){const x=this;let p=0;const iv=setInterval(()=>{p+=20;x.upload.onprogress&&x.upload.onprogress({loaded:p,total:100});if(p>=100){clearInterval(iv);Object.defineProperty(x,'responseText',{value:'Demo: Firmware-Update simuliert'});Object.defineProperty(x,'status',{value:200});x.onload&&x.onload()}},150)};
}

// Demo: Weitere Geräte (in der echten App kommen die Werte von den ReefManager-Geräten)
window.ffReefDemo={reef:()=>JSON.stringify({time:Date.now(),devices:[
 {name:'KHFicker',url:'http://192.168.178.92',ok:true,kind:'multimate',items:[{l:'KH',k:'kh',n:7.45,v:'7,45 dKH'},{l:'pH',k:'ph',n:8.21,v:'8,21'},{l:'PO₄',k:'po4',n:0.11,v:'0,110 mg/l'},{l:'Reagenz',v:'18 %',warn:true}]},
 {name:'ReefManager',url:'http://192.168.178.91',ok:true,kind:'reefmanager',items:[{l:'Becken',v:'25,4 °C'},{l:'pH',v:'8,18'}]},
 {name:'LED',url:'http://192.168.178.93',ok:true,kind:'web',items:[]}]}),
 devices:()=>JSON.stringify([{name:'KHFicker',url:'http://192.168.178.92',kind:'multimate'},{name:'ReefManager',url:'http://192.168.178.91',kind:'reefmanager'},{name:'LED',url:'http://192.168.178.93',kind:'web'}]),
 reefRefresh(){},openUrl(){toast('Demo: öffnet die Weboberfläche des Geräts')}};
