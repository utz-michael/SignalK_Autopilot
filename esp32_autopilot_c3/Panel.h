#pragma once
const char INDEX_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#09131e"><title>Autopilot</title>
<style>
:root{color-scheme:dark;--bg:#09131e;--panel:#112131;--line:#294054;--fg:#f4f9ff;--muted:#a9c1d4;--blue:#53d9ff;--green:#51e2ac;--red:#ff6677;--gap:12px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--fg);font:16px system-ui,"DejaVu Sans",sans-serif;font-variant-numeric:tabular-nums;user-select:none}
button,input{font:inherit;color:inherit;border:1px solid #38536a;border-radius:12px}
button{background:#1c354a;min-height:50px;cursor:pointer;font-weight:650;touch-action:manipulation}
button:active{background:#30526b}
button:disabled{opacity:.42;cursor:default}
button:focus-visible,input:focus-visible{outline:3px solid var(--blue)}
#app{max-width:1280px;margin:auto;padding:16px;display:grid;grid-template-rows:auto minmax(0,1fr);gap:var(--gap)}
.top,.brand,.signal,.pair,.heading{display:flex;align-items:center}
.top{min-height:52px}
.brand{font-size:23px;font-weight:700}
.brand svg{color:var(--blue);margin-right:9px}
#pill{font-size:15px;font-weight:750;letter-spacing:1px;background:#283c50;padding:8px 14px;border-radius:8px;margin-left:20px}
#pill.auto{color:var(--green);background:#103c36}
#ready{margin:0 12px;font-size:15px;color:var(--muted)}
.signal{margin-left:auto;white-space:nowrap;color:var(--muted)}
#sk{width:11px;height:11px;border-radius:50%;background:var(--red);margin-right:8px}
#sk.partial{background:#ffcb6b}
#sk.on{background:var(--green)}
#gear{display:grid;place-items:center;margin-left:16px;width:57px;padding:0}
#main{display:grid;grid-template-columns:1.04fr 1fr;grid-template-rows:minmax(0,1fr) clamp(74px,12vh,104px);gap:var(--gap)}
#nav{position:relative;display:grid;grid-template-rows:minmax(0,1fr) auto;overflow:hidden}
.box{background:var(--panel);border:1px solid var(--line);border-radius:18px}
#dialwrap{position:relative;min-height:0}
#dial{position:absolute;inset:0;display:block;width:100%;height:100%;min-height:0}
#al{position:absolute;left:8px;right:8px;bottom:8px;z-index:1;background:#941e36;border:2px solid #ff7e88;padding:14px;text-align:center;border-radius:10px;font-weight:700}
#course{display:grid;grid-template-columns:repeat(2,1fr);border-top:1px solid var(--line);padding:12px 0}
#course div{text-align:center}
#course div+div{border-left:1px solid var(--line)}
#course b{font-size:24px;display:block}
#tv,.cyan{color:var(--blue)}
small,.cap{font-size:13px;font-weight:600;color:var(--muted);letter-spacing:1px;text-transform:uppercase}
#instruments{display:grid;min-height:0;gap:var(--gap);grid-template-rows:auto auto 1fr;min-width:0}
.stats,.bar,.row,.pairGrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:var(--gap)}
.stats .box,#rudder,.trial{padding:clamp(12px,2.4vh,22px)}
.stats b{display:block;font-size:clamp(34px,6.1vh,52px);line-height:1.12;letter-spacing:-1px;margin-top:5px}
.unit{font-size:16px;color:var(--muted);font-weight:500;letter-spacing:0}
.pair,.heading{justify-content:space-between}
.heading{font-size:21px;font-weight:700}
#rv{font-size:25px}
#rudder svg{display:block;width:100%;height:clamp(48px,8vh,76px)}
#rudder small{font-size:12px}
.trial{display:grid;align-content:space-between;gap:9px}
.tag{color:var(--blue);font-size:15px}
#result{max-height:4em;overflow:auto;color:#d7e8f4;font-size:16px;line-height:1.3}
progress{width:100%;height:9px;border:none;border-radius:10px;overflow:hidden;background:#2c4458;accent-color:var(--blue)}
progress::-webkit-progress-bar{background:#2c4458}
progress::-webkit-progress-value{background:var(--blue)}
.note{font-size:13px;color:var(--muted)}
.row{grid-column:1/-1;grid-template-columns:1fr 1fr 1.65fr 1fr 1fr}
.row button{font-size:clamp(21px,3vw,34px);font-weight:700;white-space:nowrap}
.row button span{font-weight:500;color:var(--blue)}
#mb,#save{background:var(--green);color:#06241e;border:0}
#mb.s{background:#e03c50;color:white}
#mb:active,#save:active{filter:brightness(.8)}
#off{position:fixed;inset:0;background:#07101bee;display:grid;place-items:center;font-size:22px;font-weight:bold;color:#ffca66;text-align:center;z-index:5}
#cfg{display:grid;grid-template-rows:auto auto minmax(0,1fr) auto;gap:var(--gap)}
#mechanics{color:var(--muted);line-height:1.5}
#groups{display:grid;grid-template-columns:repeat(6,1fr);gap:6px}
#groups button{padding:5px;font-size:15px}
#groups button[aria-pressed=true]{background:#163e55;color:var(--blue);border-color:var(--blue)}
#pages{padding:16px;overflow:auto;min-height:0}
#pages label{display:flex;align-items:center;justify-content:space-between;min-height:58px;font-size:15px;border-bottom:1px solid var(--line)}
#pages input{width:42%;min-width:104px;min-height:46px;background:#091724;padding:8px;margin-left:8px;user-select:text}
#pages input[type=checkbox]{min-width:0;width:32px;height:32px;accent-color:var(--blue)}
.pairGrid{column-gap:28px;row-gap:2px}
.help{margin:0 0 10px;color:var(--muted);line-height:1.45}
.actions{display:grid;gap:10px;grid-template-columns:1fr auto auto auto;align-items:center}
.actions button{min-width:116px;padding:10px}
#m{color:#ffcb6b}
#jog{text-align:center;padding:15px}
#jog .bar{margin:22px auto;max-width:650px}
#jog button{min-height:74px;font-size:20px;padding:10px;touch-action:none}
#jm{color:#ff98a2}#jp{color:var(--green)}
#stop{width:100%;max-width:650px;background:#892b3c}
#jogValue{font-size:32px;display:block;margin-bottom:12px}
@media(min-width:740px) and (min-height:520px){
 #app{height:100vh;height:100dvh}
}
@media(max-height:680px) and (min-width:740px){
 :root{--gap:8px}
 #app{padding:9px 12px}
 #course{padding:6px 0}
 #course b{font-size:21px}
 .stats .box,#rudder,.trial{padding:10px 14px}
 #rudder svg{height:44px}
 .trial{gap:5px}
 .trial .note{display:none}
 .heading,#rv{font-size:19px}
 .stats b{font-size:32px}
 .stats small{font-size:12px}
 #pages{padding:8px 14px}
 #pages label{min-height:51px}
 #jog{padding:4px}
 #result{font-size:14px}
 #jog .bar{margin:10px auto}
 #jog button{min-height:58px}
}
@media(max-width:739px),(max-height:519px){
 :root{--gap:9px}
 #app{max-width:520px;padding:10px;display:block}
 .top{flex-wrap:wrap;margin-bottom:10px}
 .brand{font-size:17px}.brand svg{display:none}
 #ready{order:6;width:100%;font-size:14px;margin:6px 0 0}
 #pill{margin-left:8px;font-size:12px;padding:6px}
 .signal{font-size:13px}
 #gear{margin-left:8px;width:45px}
 #main{display:flex;flex-direction:column}
 #nav{display:block}
 #al{position:static;margin:8px}
 #dialwrap{height:clamp(218px,36vh,340px)}
 #course{padding:6px 0}
 #course b{font-size:20px}
 #instruments{display:contents}
 .stats,#rudder,.row,.trial{margin-top:9px}
 #main{gap:0}
 #result{max-height:none}
 .stats .box,#rudder,.trial{padding:10px}
 .stats b{font-size:28px}
 #rudder svg{height:44px}
 .heading,#rv{font-size:19px}
 .row{gap:5px;order:2;grid-template-columns:1fr 1fr 1.9fr 1fr 1fr}
 .row button{padding:0;font-size:16px;min-height:62px}
 .row button span{display:none}
 .trial{order:3}
 #groups{grid-template-columns:repeat(3,1fr)}
 .pairGrid{grid-template-columns:1fr}
 .actions{grid-template-columns:repeat(3,1fr)}
 #m{grid-column:1/-1}
 .actions button,.bar button{min-width:0;font-size:14px;padding:4px}
 #pages{padding:10px}
 #groups button{font-size:13px}
 #jog{padding:0}
}
</style></head>
<body><div id="app">
<header class="top">
<div class="brand"><svg width="30" height="30" viewBox="0 0 32 32" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linejoin="round"><circle cx="16" cy="16" r="14" /><path d="M16 6 23 24 16 20 9 24Z" /></svg>Autopilot</div>
<span id="pill">STANDBY</span><span id="ready" role="status">Verbinde …</span>
<div class="signal"><i id="sk"></i><span id="skLabel">Signal K</span></div>
<button id="gear" onclick="toggleConfig()" aria-label="Einstellungen" disabled>
<svg width="27" height="27" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><path d="M3 6h4m4 0h10M3 12h10m4 0h4M3 18h6m4 0h8" /><circle cx="9" cy="6" r="2" /><circle cx="15" cy="12" r="2" /><circle cx="11" cy="18" r="2" /></svg></button>
</header>
<main id="main">
<section class="box" id="nav">
<div id="dialwrap"><svg id="dial" viewBox="-155 -155 310 310">
<circle r="141" fill="#0b1a29" stroke="#30495d" />
<circle r="80" fill="#102337" stroke="#284156" stroke-width=".8" />
<g id="card"><g id="ticks"></g><g id="tg"><path d="M-7 -144H7V-133L0 -127 -7 -133Z" fill="#53d9ff" /></g></g>
<path d="M-9 -151H9L0 -134Z" fill="#ffb747" />
<g text-anchor="middle">
<text y="-31" fill="#a9c1d4" font-size="10" letter-spacing="2">MAGNETKURS</text>
<text id="hd" y="23" fill="#f4f9ff" font-size="49" font-weight="700">---</text>

</g></svg></div>
<div id="course"><div><small>Sollkurs</small><b id="tv">—</b></div><div><small>Abweichung</small><b id="error">—</b></div></div>
<div id="al" role="alert" hidden></div></section>
<div id="instruments">
<div class="stats">
<div class="box"><small>Fahrt · SOG</small><b><span id="sg">—</span> <span class="unit">km/h</span></b></div>
<div class="box"><small>Drehrate · ROT</small><b><span id="rt">—</span> <span class="unit">°/s</span></b></div>
</div>
<section class="box" id="rudder">
<div class="pair"><span class="heading">Ruder</span><b id="rv">—</b><span id="cmd" class="cyan"></span></div>
<svg viewBox="-150 -24 300 48" preserveAspectRatio="none">
<rect x="-140" y="-6" width="140" height="12" rx="3" fill="#87394b" /><rect y="-6" width="140" height="12" rx="3" fill="#19785e" />
<path stroke="#b4c8d6" stroke-width="1.5" d="M-140 -8v16M-93 -8v16M-46.7 -8v16M46.7 -8v16M93 -8v16M140 -8v16M0 -10v20" />
<g id="rc"><path d="M0,5 L-6,19 H6 Z" fill="#53d9ff" /></g>
<g id="rn"><path d="M0,-5 L-7,-21 H7 Z" fill="#fff" /></g></svg>
<div class="pair"><small>30° BB</small><small>0°</small><small>STB 30°</small></div>
</section>
<section class="box trial">
<div class="heading">Messfahrt <span class="tag">9–12 km/h</span></div>
<progress id="progress" max="120" value="0"></progress>
<div id="result" aria-live="polite">120 s · AUTO und gültige Drehrate erforderlich</div>
<div class="bar"><button id="trial" disabled onclick="startTrial()">Start</button><button id="csv" disabled onclick="exportTrial()">CSV</button></div>
<div class="note">Nur Auswertung · Fenster offen lassen</div>
</section></div>
<div class="row">
<button class="a" disabled onclick="c('adj',-10)"><span>‹‹ </span>−10°</button>
<button class="a" disabled onclick="c('adj',-1)"><span>‹ </span>−1°</button>
<button id="mb" onclick="toggleAuto()" disabled>AUTO</button>
<button class="a" disabled onclick="c('adj',1)">+1°<span> ›</span></button>
<button class="a" disabled onclick="c('adj',10)">+10°<span> ››</span></button>
</div>
</main>
<section id="cfg" hidden>
<div><div id="mechanics"></div><small id="rx"></small></div>
<div id="groups"></div>
<div class="box" id="pages"><div id="f"></div>
<div id="jog" hidden>
<b id="jogValue"></b>
<div class="help">Rudertest im Standby · Taste gedrückt halten</div>
<div class="bar"><button id="jm" disabled>‹ Backbord</button><button id="jp" disabled>Steuerbord ›</button></div>
<button id="stop" onclick="stopJog()">STOP / Alarm quittieren</button>
</div></div>
<div class="actions"><span id="m" role="status"></span>
<button onclick="toggleConfig()">Zurück</button>
<button onclick="if(confirm('ESP neu starten?'))post('/api/reboot')">Neustart</button>
<button id="save" onclick="save()" disabled>Speichern</button>
</div></section></div>
<div id="off" hidden>ESP nicht erreichbar · Steuerung am Boot prüfen</div>
<script>

const $=i=>document.getElementById(i),w180=a=>((a+180)%360+360)%360-180,pad=n=>String(Math.round(n)%360).padStart(3,'0');
let au=false,cont=null,disp=0,fails=0;
(()=>{let g='';for(let a=0;a<360;a+=5){const L=a%30==0,M=a%10==0,r=L?118:M?124:129;
g+=`<line y1="-${r}" y2="-136" transform="rotate(${a})" stroke="${L?'#e8edf0':'#6b7a85'}" stroke-width="${L?3:1.5}" />`;
if(L){const t=a==0?'N':a==90?'E':a==180?'S':a==270?'W':a;
g+=`<text transform="rotate(${a}) translate(0,-100)" text-anchor="middle" dominant-baseline="middle" font-size="${a%90?12:19}" fill="${a?'#e8edf0':'#ff6b6b'}">${t}</text>`}}
$('ticks').innerHTML=g})();
(function an(){if(cont!==null){disp+=(cont-disp)*.2;$('card').setAttribute('transform','rotate('+(-disp).toFixed(2)+')')}requestAnimationFrame(an)})();
// Passive Messfahrt. Keine Netzwerk- oder Motorbefehle in der Auswertung.
function analyse(rows) {
 const last=rows[rows.length-1], seconds=last.t/1000;
 const rms=Math.sqrt(rows.reduce((sum,r)=>sum+r.error*r.error,0)/rows.length);
 const summary=seconds.toFixed(0)+' s · RMS '+rms.toFixed(2)+'°';
 const skip=msg=>summary+' · '+msg;
 if(seconds<120 || rows.length<240) return skip('Mindestens 120 s messen');
 if(rows.some(r=>Math.abs(r.error)>15 || r.rudder<=-r.portLim || r.rudder>=r.stbdLim ||
                r.cmd<=-r.portLim || r.cmd>=r.stbdLim || r.target!==last.target))
   return skip('Abweichung, Kurswechsel oder Ruderlimit zu groß');
 // Lokales Giermodell: dROT/dt = a * Ruder - b * ROT + c.
 // Fit und Gegenprobe mit getrennten Zeitabschnitten.
 const data=[];
 for(let i=0;i+5<rows.length;i++){
   let x=0,y=0;
   for(let j=i;j<i+5;j++){
     const dt=(rows[j+1].t-rows[j].t)/1000;
     x+=rows[j].rudder*dt; y+=rows[j].rot*dt;
   }
   const span=(rows[i+5].t-rows[i].t)/1000;
   data.push([x/span,y/span,(rows[i+5].rot-rows[i].rot)/span]);
 }
 const split=Math.floor(data.length*.65), train=data.slice(0,split), test=data.slice(split+5);
 const mean=(arr,fn)=>arr.reduce((s,r)=>s+fn(r),0)/arr.length;
 const mx=mean(train,r=>r[0]), my=mean(train,r=>r[1]), mz=mean(train,r=>r[2]);
 const cov=(i,j)=>mean(train,r=>(r[i]-[mx,my,mz][i])*(r[j]-[mx,my,mz][j]));
 const xx=cov(0,0), yy=cov(1,1), xy=cov(0,1), det=xx*yy-xy*xy;
 if(xx<.25 || yy<.01 || det<.05*xx*yy) return skip('Zu wenig unabhängige Ruderbewegung');
 const a=(cov(0,2)*yy-cov(1,2)*xy)/det, b=(cov(0,2)*xy-cov(1,2)*xx)/det;
 const c=mz-a*mx+b*my;
 const mse=mean(test,([x,y,z])=>(z-a*x+b*y-c)**2);
 if(!(a>0 && a<2 && b>0 && b<3 && mse<.6*mean(test,r=>r[2]**2)))
   return skip('Modell in der Gegenprobe zu ungenau');
 // Nur Simulation. Symmetrische 5°-Störung, zwei angenommene Stellzeiten.
 function score(p,d,lag){
   let cost=0;
   for(const initial of [-5,5]){
     let e=initial,f=0,r=0,w=0,dir=0,slack=0;
     const delay=Math.ceil(last.delayMs/50), commands=[];
     for(let i=0;i<600;i++){
       f+=.05/(last.tau+.05)*(e-f);
       const u=p*Math.sign(f)*Math.max(0,Math.abs(f)-last.db)-d*w;
       if(u<=-last.portLim || u>=last.stbdLim || Math.abs(e)>15) return Infinity;
       commands.push(u);
       const demand=i<delay?0:commands[i-delay];
       const dr=Math.max(-last.rate,Math.min(last.rate,(demand-r)/lag));
       const sign=Math.sign(dr);
       if(sign && dir && sign!==dir)slack=last.lashDeg;
       if(sign)dir=sign;
       const travel=.05*Math.abs(dr), lost=Math.min(slack,travel);
       slack-=lost;
       r+=sign*(travel-lost);
       if(r<=-last.portLim || r>=last.stbdLim)return Infinity;
       w+=.05*(a*r-b*w+c); e-=.05*w;
       cost+=e*e+.5*w*w+.05*dr*dr;
     }
   }
   return cost;
 }
 const base=[.5,1.5].map(l=>score(last.kp,last.kd,l));
 if(!base.every(Number.isFinite)) return skip('Simulation außerhalb der Grenzen');
 let best=.98, candidate='';
 for(const p of [.9,1,1.1]) for(const d of [.9,1,1.1]){
   const kp=last.kp*p,kd=last.kd*d;
   if(kp>20 || kd>50 || kp<.001) continue;
   const ratio=Math.max(...[.5,1.5].map((l,i)=>score(kp,kd,l)/base[i]));
   if(ratio<best){best=ratio;candidate='Simulation: Kp '+kp.toFixed(3)+' · Kd '+kd.toFixed(3)+' (ungeprüft)'}
 }
 return skip(candidate||'Keine robuste Verbesserung im Modell');
}
// Ende Auswertung
let rows=[], recording=false;
function finishTrial(reason){
 recording=false;
 $('trial').textContent='Neue Messfahrt';
 $('csv').disabled=!rows.length;
 $('result').textContent=reason || (rows.length?analyse(rows):'Keine Messwerte');
}
function startTrial(){
 if(recording){finishTrial('Manuell abgebrochen');return}
 if(rows.length && !confirm('Alte Messwerte ersetzen?'))return;
 rows=[];recording=true;$('trial').textContent='Abbrechen';$('csv').disabled=true;
 $('result').textContent='Warte auf Messwerte';
}
function sample(s){
 const ready=au && s.calibrated && s.rate>0 && !s.block && s.rotSensor && [s.sog,s.heading,s.rudder,s.rot].every(Number.isFinite) && s.sog>=9 && s.sog<=12;
 $('trial').disabled=!recording&&!ready;
 if(!recording)return;
 const first=rows[0],prev=rows[rows.length-1];
 if(!ready || (prev && ((s.ms-prev.ms)>>>0)>1000) || (first && s.target!==first.target)){
   finishTrial('Abbruch · AUTO, Sensoren, Kurs oder Verbindung prüfen');return;
 }
 if(prev && ((s.ms-prev.ms)>>>0)<250)return;
 const t=first?((s.ms-first.ms)>>>0):0;
 rows.push({t,ms:s.ms,target:s.target,heading:s.heading,error:w180(s.target-s.heading),sog:s.sog,rot:s.rot,rudder:s.rudder,cmd:s.rudderCmd,kp:s.kp,kd:s.kd,db:s.db,tau:s.tau,lim:s.lim,
    stepsDeg:s.stepsDeg,rudRate:s.rudRate,portEnd:s.portEnd,stbdEnd:s.stbdEnd,
    lashDeg:s.lashDeg,delayMs:s.delayMs,limitHz:s.limitHz,rate:s.rate,
    portLim:s.portLim,stbdLim:s.stbdLim,reserve:s.reserve});
 $('progress').value=t/1000;
 $('result').textContent=Math.floor(t/1000)+' / 120 s · '+rows.length+' Messpunkte';
 if(t>=120000)finishTrial();
}
function exportTrial(){
 if(!rows.length)return;
 const csv=[Object.keys(rows[0]).join(';'),...rows.map(r=>Object.values(r).join(';'))].join('\n');
 const link=document.createElement('a');
 link.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}));
 link.download='Autopilot-'+Date.now()+'.csv';link.click();setTimeout(()=>URL.revokeObjectURL(link.href),3000);
}


async function api(url,options={}){
 const response=await fetch(url,{cache:'no-store',...options});
 if(!response.ok)throw Error(await response.text()||'Fehler '+response.status);
 return response;
}
function post(u){return api(u,{method:'POST'}).catch(e=>{
 if($('cfg').hidden){$('al').textContent=e.message;$('al').hidden=false}
 else $('m').textContent=e.message;
})}
function c(k,v){post('/api/cmd?c='+k+(v?'&v='+v:'')).then(poll)}
function toggleAuto(){c(au?'standby':'engage')}
function render(s){
 au=s.state=='auto';
 const info=s.calibrated
    ? 'Grenzen: '+s.limitHz+' Hz · '+s.rate.toFixed(2)+'°/s · Sollbereich −'+s.portLim.toFixed(1)+'° bis +'+s.stbdLim.toFixed(1)+'° · Abschaltung −'+s.safePort.toFixed(1)+'° / +'+s.safeStbd.toFixed(1)+'° · Reserve '+s.reserve.toFixed(1)+'°'
    : 'Mechanik prüfen und bestätigen · AUTO und Rudertest gesperrt';
 $('mechanics').textContent=info+(s.alarm?' · '+s.alarm:'');
 $('jm').disabled=$('jp').disabled=!!s.alarm || !s.calibrated || !s.sk || s.rudder===null;
 $('gear').disabled=au;
 if(au && !$('cfg').hidden)cancelJog();
 if(au){$('cfg').hidden=true;$('main').hidden=false}
 $('ready').textContent=s.alarm?'Alarm':s.block||(au?'Kurs halten':'AUTO bereit · 9–12 km/h');
 $('mb').disabled=!au&&!!s.block;
 sample(s);
 $('pill').textContent=au?'AUTO':'STANDBY';$('pill').className='pill'+(au?' auto':'');
 const missing=[['Kurs',s.heading],['SOG',s.sog],['Ruder',s.rudder]].filter(([,v])=>!Number.isFinite(v)).map(([k])=>k);
 $('sk').className='dot'+(!s.sk?'':missing.length||!s.subSent?' partial':' on');
 $('skLabel').textContent=!s.sk?'SK getrennt':!s.subSent?'SK Abo-Fehler':missing.length?'Fehlt: '+missing.join(', '):'Signal K';
 const rx=(label,x)=>label+' '+(x?.count||0)+'× / '+(x?.ageMs==null?'–':(x.ageMs/1000).toFixed(1)+' s');
 $('rx').textContent=!s.sk?'Signal K getrennt':[rx('Kurs',s.hdgRx),rx('SOG',s.sogRx),rx('Ruder',s.rudRx),rx('ROT',s.rotRx),'JSON-Fehler '+s.jsonErrors].join(' · ');
 $('al').hidden=!s.alarm;$('al').textContent=s.alarm||'';
 if(s.heading!==null){if(cont===null){cont=s.heading;disp=cont}else cont+=w180(s.heading-cont);$('hd').textContent=pad(s.heading)+'\u00b0'}else $('hd').textContent='---';
 $('tg').setAttribute('transform','rotate('+s.target+')');$('tg').style.display=au?'':'none';
 $('tv').textContent=au?pad(s.target)+'°':'—';
 const err=au&&s.heading!==null?w180(s.target-s.heading):null;
 $('error').textContent=err===null?'—':(err>0?'+':'')+err.toFixed(1)+'°';
 $('cmd').textContent=au?'Soll '+s.rudderCmd.toFixed(1)+'°':'';
 const cl=x=>Math.max(-30,Math.min(30,x))*140/30;
 if(s.rudder!==null){$('rn').setAttribute('transform','translate('+cl(s.rudder)+',0)');$('rv').textContent=(s.rudder>0?'StB ':s.rudder<0?'BB ':'')+Math.abs(s.rudder).toFixed(1)+'\u00b0'}else $('rv').textContent='-';
 $('jogValue').textContent='Ruder '+$('rv').textContent;
 $('rc').style.display=au?'':'none';$('rc').setAttribute('transform','translate('+cl(s.rudderCmd)+',0)');
 $('sg').textContent=s.sog===null?'-':s.sog.toFixed(1);$('rt').textContent=s.rot===null?'-':s.rot.toFixed(1);
 $('mb').textContent=au?'STANDBY':'AUTO';$('mb').className=au?'s':'';
 document.querySelectorAll('.a').forEach(b=>b.disabled=!au);
}
let polling=false;
async function poll(){
 if(polling)return;
 polling=true;
 const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),1200);
 try{
  const response=await fetch('/api/status',{cache:'no-store',signal:controller.signal});
  render(await response.json());fails=0;$('off').hidden=true
 }catch(e){
  if(recording)finishTrial('Verbindung unterbrochen');
  if(++fails>=2){cancelJog();$('off').hidden=false}
 }finally{clearTimeout(timer);polling=false}
}

const groups=[
 ['Mechanik','stepsdeg rudrate portend stbdend lashdeg delayms omccheck','OMC Cobra · 30° je Seite und 62 STEP/° sind Annahmen. Anschläge positiv ab Mitte eintragen. Spiel und Verzögerung messen (−1 = unbekannt). Erst nach Prüfung bestätigen.'],
 ['Regelung','kp kd hdgdb hdgtau rudlim ruddb'],
 ['Motor','kv minhz maxhz accel joghz invmot invrud invrot'],
 ['Grenzen','maxkmh stale maxerr maxerrt'],
 ['Netzwerk','ssid pass host skhost skport sktoken','Bei neuer SSID das WLAN-Passwort, bei neuem Signal-K-Host oder Port das Token erneut eintragen. Leere Felder löschen bei Zielwechsel die zugehörigen Zugangsdaten.'],
 ['Rudertest','']
];
let active=0,loaded=false;
function selectGroup(n){
 cancelJog();active=n;
 const jog=n===groups.length-1;
 $('jog').hidden=!jog;$('f').hidden=jog;
 $('save').disabled=jog||!loaded;
 Array.from($('groups').children).forEach((b,i)=>b.setAttribute('aria-pressed',String(i===n)));
 Array.from($('f').children).forEach((p,i)=>p.hidden=i!==n);
 $('pages').scrollTop=0;
}
groups.forEach(([title],n)=>{
 const b=document.createElement('button');b.textContent=title;
 b.onclick=()=>selectGroup(n);$('groups').appendChild(b)
});
function toggleConfig(){
 if(au)return;
 cancelJog();const open=$('cfg').hidden;
 $('cfg').hidden=!open;$('main').hidden=open;
 $('m').textContent='';
 if(open){
   loaded=false;$('f').textContent='';selectGroup(0);
   load().catch(e=>{$('m').textContent=e.message});
 }
}
async function load(){
 const a=await (await api('/api/config')).json(),f=$('f');
 f.textContent='';
 for(const [,names,help] of groups.slice(0,-1)){
   const page=document.createElement('div');f.appendChild(page);
   if(help){
     const hint=document.createElement('p');hint.className='help';hint.textContent=help;page.appendChild(hint);
   }
   const grid=document.createElement('div');grid.className='pairGrid';page.appendChild(grid);
   for(const name of names.split(' ')){
     const x=a.find(entry=>entry.key===name);
     if(!x)throw Error('Konfiguration neu laden');
     const l=document.createElement('label'),i=document.createElement('input');
     l.textContent=x.label;i.name=x.key;
     if(x.type==='b'){
       i.type='checkbox';i.checked=x.value==='1'
     }else{
       i.type=x.secret?'password':'text';i.value=x.value;
       if(x.type==='f'||x.type==='i'){
         i.inputMode='decimal';i.oninput=()=>{i.value=i.value.replace(',','.')}
       }
       if(x.secret)i.placeholder='(unverändert)'
     }
     if(['stepsdeg','portend','stbdend','lashdeg','delayms'].includes(x.key)){
       i.addEventListener('input',()=>{f.querySelector('[name=omccheck]').checked=false})
     }
     l.appendChild(i);grid.appendChild(l)
   }
 }
 const check=f.querySelector('[name=omccheck]');
 const lash=f.querySelector('[name=lashdeg]'),delay=f.querySelector('[name=delayms]');
 const hint=document.createElement('p');hint.className='help';hint.style.color='#ffcb6b';
 check.parentElement.parentElement.before(hint);
 function updateCheck(){
   const missing=[];
   if(!lash.value.trim()||!(Number(lash.value)>=0))missing.push('Umkehrspiel in °');
   if(!delay.value.trim()||!Number.isInteger(Number(delay.value))||Number(delay.value)<0||Number(delay.value)>3000)missing.push('Verzögerung in ganzen ms (0–3000)');
   check.disabled=missing.length>0;
   if(check.disabled)check.checked=false;
   hint.hidden=!check.disabled;
   hint.textContent='Vor Bestätigung messen und eintragen: '+missing.join(' und ');
 }
 for(const i of [lash,delay])i.addEventListener('input',updateCheck);
 updateCheck();
 loaded=true;selectGroup(active)
}
function fieldValue(i){
 return i.type==='checkbox'?(i.checked?'1':'0'):i.value
}
async function save(){
 if(!loaded)return;
 const body=new URLSearchParams(),sent={};
 for(const i of document.querySelectorAll('#f input')){
   const v=fieldValue(i);body.append(i.name,v);
   if(i.type!=='password')sent[i.name]=v
 }
 $('save').disabled=true;
 try{
   await api('/api/config',{method:'POST',body});
   await load();
   for(const i of document.querySelectorAll('#f input')){
     if(!(i.name in sent))continue;
     const a=fieldValue(i),b=sent[i.name];
     if(a!==b&&!(a!==''&&Number(a)===Number(b)))throw Error('Wert nicht übernommen: '+i.name)
   }
   $('m').textContent='Gespeichert';
   setTimeout(()=>{if($('m').textContent==='Gespeichert')$('m').textContent=''},4000)
 }catch(e){$('m').textContent=e.message}
 finally{$('save').disabled=!loaded||!$('jog').hidden}
}
let cancelJog=()=>{};
function stopJog(){
 cancelJog();
 fetch('/api/cmd?c=standby',{method:'POST'}).then(poll).catch(()=>{$('m').textContent='Stopp nicht bestätigt'});
}
function jog(id,d){
 let t,busy=false;
 const b=$(id),st=()=>clearInterval(t);
 async function go(){
   if(au || b.disabled || $('cfg').hidden || $('jog').hidden || document.hidden){st();return}
   if(busy)return;
   busy=true;
   try{await api('/api/cmd?c=jog&v='+d,{method:'POST'})}catch(e){st();$('m').textContent=e.message}finally{busy=false}
 }
 b.onpointerdown=e=>{
   if(b.disabled || $('jog').hidden || !e.isPrimary || e.button!==0)return;
   cancelJog();cancelJog=st;go();t=setInterval(go,250)
 };
 window.addEventListener('blur',st);document.addEventListener('visibilitychange',st);
 b.onpointerup=b.onpointerleave=b.onpointercancel=b.onlostpointercapture=st
}
jog('jm',-1);jog('jp',1);
setInterval(poll,400);poll();
</script></body></html>)rawliteral";
