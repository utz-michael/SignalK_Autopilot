#pragma once
const char INDEX_HTML[] PROGMEM = R"rawliteral(<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no"><meta name="theme-color" content="#1e2327">
<title>Autopilot</title>
<style>
:root{--bg:#1e2327;--pn:#2a3238;--ln:#3b464e;--tx:#e8edf0;--mu:#8a98a3;--ac:#2ec4ff;--ok:#38d27a;--wa:#ffb020;--er:#ff4d4f}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;user-select:none}
html,body{margin:0;background:var(--bg);color:var(--tx);font-family:system-ui,-apple-system,sans-serif;min-height:100%}
#app{max-width:480px;margin:0 auto;padding:10px;display:flex;flex-direction:column;gap:10px}
.top{display:flex;justify-content:space-between;align-items:center}
.pill{padding:5px 16px;border-radius:99px;font-weight:700;letter-spacing:.1em;background:var(--ln)}
.pill.auto{background:var(--ok);color:#06210f}
.st{color:var(--mu);font-size:13px}.dot{display:inline-block;width:10px;height:10px;border-radius:50%;background:var(--er);margin:0 10px 0 4px}.dot.on{background:var(--ok)}
.gear{background:none;border:0;color:var(--mu);font-size:22px;padding:0 4px}
.al{background:var(--er);color:#fff;font-weight:700;padding:10px;border-radius:10px;text-align:center;animation:bl 1s infinite}
@keyframes bl{50%{opacity:.55}}
svg{display:block;width:100%}
.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.box{background:var(--pn);border-radius:10px;padding:8px;text-align:center}
.box small{display:block;color:var(--mu);font-size:11px;letter-spacing:.08em}.box b{font-size:20px}
.row{display:grid;grid-template-columns:1fr 1fr 1.5fr 1fr 1fr;gap:8px}
button.b{height:64px;border:0;border-radius:12px;background:var(--pn);color:var(--tx);font-size:18px;font-weight:700}
button.b:active{background:var(--ln)}button.b:disabled{opacity:.3}
button.m{background:var(--ok);color:#06210f;font-size:20px}button.m.s{background:var(--er);color:#fff}
#off{position:fixed;inset:0;background:#000c;display:flex;align-items:center;justify-content:center;font-size:20px;font-weight:700;color:var(--wa)}
#cfg label{display:flex;justify-content:space-between;align-items:center;margin:6px 0;font-size:14px;gap:8px}
#cfg input{width:9em;background:var(--pn);border:1px solid var(--ln);color:var(--tx);border-radius:6px;padding:6px}
#cfg input[type=checkbox]{width:auto}
.bar{display:flex;gap:8px;margin:10px 0;flex-wrap:wrap}.bar button{flex:1;min-width:30%}
[hidden]{display:none!important}
</style></head><body><div id="app">
<div class="top"><span id="pill" class="pill">STANDBY</span>
<span class="st">Signal K<span id="sk" class="dot"></span><button class="gear" onclick="toggleConfig()">&#9881;</button></span></div>

<div id="main" style="display:flex;flex-direction:column;gap:10px">
<div class="st" id="ready"></div>
<div id="al" class="al" hidden></div>
<svg id="dial" viewBox="-170 -170 340 340">
<circle r="140" fill="#242b30" stroke="#3b464e" stroke-width="3"/>
<g id="card"><g id="ticks"></g><g id="tg"><rect x="-7" y="-146" width="14" height="16" rx="3" fill="#2ec4ff"/></g></g>
<path d="M0,-146 L-10,-168 H10 Z" fill="#ffb020"/>
<text y="-30" text-anchor="middle" font-size="14" fill="#8a98a3" letter-spacing="2">MAG</text>
<text id="hd" y="22" text-anchor="middle" font-size="58" font-weight="700" fill="#e8edf0">---</text>
<text id="tv" y="56" text-anchor="middle" font-size="20" font-weight="700" fill="#2ec4ff"></text>
</svg>
<svg viewBox="-150 -24 300 48">
<rect x="-140" y="-7" width="140" height="14" fill="#ff4d4f33"/><rect x="0" y="-7" width="140" height="14" fill="#38d27a33"/>
<g stroke="#8a98a3" stroke-width="1.5"><line x1="-140" y1="-9" x2="-140" y2="9"/><line x1="-70" y1="-9" x2="-70" y2="9"/><line x1="0" y1="-11" x2="0" y2="11" stroke="#e8edf0" stroke-width="2.5"/><line x1="70" y1="-9" x2="70" y2="9"/><line x1="140" y1="-9" x2="140" y2="9"/></g>
<g id="rc"><path d="M0,5 L-6,19 H6 Z" fill="#2ec4ff"/></g>
<g id="rn"><path d="M0,-5 L-8,-21 H8 Z" fill="#e8edf0"/></g>
</svg>
<div class="stats"><div class="box"><small>RUDER</small><b id="rv">-</b></div><div class="box"><small>SOG km/h</small><b id="sg">-</b></div><div class="box"><small>ROT &deg;/s</small><b id="rt">-</b></div></div>
<div class="row">
<button class="b a" onclick="c('adj',-10)">&#9664;&#9664;10</button><button class="b a" onclick="c('adj',-1)">&#9664;1</button>
<button id="mb" class="b m" onclick="toggleAuto()" disabled>AUTO</button>
<button class="b a" onclick="c('adj',1)">1&#9654;</button><button class="b a" onclick="c('adj',10)">10&#9654;&#9654;</button>
</div>
<section class="box">
<b>Messfahrt · 9–12 km/h</b>
<small>120 s in AUTO · Kurs halten · Fenster offen lassen</small>
<progress id="progress" max="120" value="0" style="width:100%;accent-color:var(--ac)"></progress>
<div id="result" aria-live="polite">Start bei gültiger ROT möglich</div>
<div class="bar"><button class="b" id="trial" disabled onclick="startTrial()">Start</button>
<button class="b" id="csv" disabled onclick="exportTrial()">CSV</button></div>
<small>Nur Auswertung · Keine automatische Übernahme</small>
</section>
</div>

<div id="cfg" hidden>
<div id="mechanics" class="box" aria-live="polite"></div>
<div class="bar"><button class="b" onclick="stopJog()">STOP / Alarm quittieren</button></div>
<b>Ruder-Test (nur Standby, gedr&uuml;ckt halten)</b>
<div class="bar"><button class="b" id="jm">&#9664; Backbord</button><button class="b" id="jp">Steuerbord &#9654;</button></div>
<b>Konfiguration</b><div id="f"></div>
<div class="bar"><button class="b" onclick="save()">Speichern</button><button class="b" onclick="if(confirm('Neustart?'))post('/api/reboot')">Neustart</button><button class="b" onclick="toggleConfig()">Zur&uuml;ck</button></div>
<span id="m" class="st"></span>
</div></div>
<dialog id="unlock" style="border:1px solid var(--ln);border-radius:16px;background:var(--pn);color:var(--tx)">
<form method="dialog"><label>Bediencode vom ESP · USB: keys<br>
<input type="password" id="code" autocomplete="off" autofocus style="padding:10px;font-size:16px;user-select:text;max-width:100%"></label>
<div class="bar"><button class="b m" value="ok">Weiter</button><button class="b" value="cancel">Abbrechen</button></div>
</form></dialog>
<div id="off" hidden>ESP nicht erreichbar</div>
<script>
const $=i=>document.getElementById(i),w180=a=>((a+180)%360+360)%360-180,pad=n=>String(Math.round(n)%360).padStart(3,'0');
let au=false,cont=null,disp=0,fails=0;
(()=>{let g='';for(let a=0;a<360;a+=5){const L=a%30==0,M=a%10==0,r=L?118:M?124:129;
g+=`<line y1="-${r}" y2="-136" transform="rotate(${a})" stroke="${L?'#e8edf0':'#6b7a85'}" stroke-width="${L?3:1.5}"/>`;
if(L){const t=a==0?'N':a==90?'E':a==180?'S':a==270?'W':a/10;
g+=`<text transform="rotate(${a}) translate(0,-98)" text-anchor="middle" dominant-baseline="middle" font-size="${a%90?16:24}" fill="${a?'#e8edf0':'#ff6b6b'}">${t}</text>`}}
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

let key='';
async function api(url,options={}){
 if(!key){
   const dialog=$('unlock');
   if(dialog.open)throw Error('Anmeldung läuft');
   dialog.returnValue='';dialog.showModal();
   await new Promise(resolve=>dialog.addEventListener('close',resolve,{once:true}));
   if(dialog.returnValue==='ok')key=$('code').value.trim();
   $('code').value='';
 }
 if(!key)throw Error('Kein Bediencode');
 const response=await fetch(url,{...options,headers:{'X-Autopilot-Key':key}});
 if(response.status===401){key='';alert('Bediencode falsch')}
 if(!response.ok)throw Error(await response.text());
 return response;
}
function post(u){return api(u,{method:'POST'}).catch(e=>{ $('m').textContent=e.message })}
function c(k,v){post('/api/cmd?c='+k+(v?'&v='+v:'')).then(poll)}
function toggleAuto(){
 if(au)fetch('/api/cmd?c=standby',{method:'POST'}).then(poll);
 else c('engage')
}
function render(s){
 au=s.state=='auto';
 const info=s.calibrated
    ? 'Grenzen: '+s.limitHz+' Hz · '+s.rate.toFixed(2)+'°/s · Sollbereich −'+s.portLim.toFixed(1)+'° bis +'+s.stbdLim.toFixed(1)+'° · Abschaltung −'+s.safePort.toFixed(1)+'° / +'+s.safeStbd.toFixed(1)+'° · Reserve '+s.reserve.toFixed(1)+'°'
    : 'Mechanik prüfen und bestätigen · AUTO und Rudertest gesperrt';
 $('mechanics').textContent=info+(s.alarm?' · '+s.alarm:'');
 $('jm').disabled=$('jp').disabled=!!s.alarm || !s.calibrated || !s.sk || s.rudder===null;
 if(au && !$('cfg').hidden && $('unlock').open)$('unlock').close();
 if(au){$('cfg').hidden=true;$('main').hidden=false}
 $('ready').textContent=s.block||'AUTO bereit · 9–12 km/h';
 $('mb').disabled=!au&&!!s.block;
 sample(s);
 $('pill').textContent=au?'AUTO':'STANDBY';$('pill').className='pill'+(au?' auto':'');
 $('sk').className='dot'+(s.sk?' on':'');
 $('al').hidden=!s.alarm;$('al').textContent=s.alarm||'';
 if(s.heading!==null){if(cont===null){cont=s.heading;disp=cont}else cont+=w180(s.heading-cont);$('hd').textContent=pad(s.heading)+'\u00b0'}else $('hd').textContent='---';
 $('tg').setAttribute('transform','rotate('+s.target+')');$('tg').style.display=au?'':'none';
 $('tv').textContent=au?'SOLL '+pad(s.target)+'\u00b0':'';
 const cl=x=>Math.max(-30,Math.min(30,x))*140/30;
 if(s.rudder!==null){$('rn').setAttribute('transform','translate('+cl(s.rudder)+',0)');$('rv').textContent=(s.rudder>=0?'S ':'P ')+Math.abs(s.rudder).toFixed(1)+'\u00b0'}else $('rv').textContent='-';
 $('rc').style.display=au?'':'none';$('rc').setAttribute('transform','translate('+cl(s.rudderCmd)+',0)');
 $('sg').textContent=s.sog===null?'-':s.sog.toFixed(1);$('rt').textContent=s.rot===null?'-':s.rot.toFixed(1);
 $('mb').textContent=au?'STANDBY':'AUTO';$('mb').className='b m'+(au?' s':'');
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
  if(++fails>=2)$('off').hidden=false
 }finally{clearTimeout(timer);polling=false}
}
setInterval(poll,400);poll();
function toggleConfig(){if(au)return;cancelJog();const h=$('cfg').hidden;$('cfg').hidden=!h;$('main').hidden=h;if(h)load().catch(e=>{$('m').textContent=e.message;toggleConfig()})}
async function load(){const a=await (await api('/api/config')).json(),f=$('f');f.innerHTML='';
 for(const x of a){
   if(x.key==='stepsdeg'){
     const help=document.createElement('p');help.className='st';
     help.textContent='OMC Cobra · 30° je Seite und 62 STEP/° sind Annahmen. Beide Anschläge positiv ab Mitte eintragen (max. 30°). Mikroschritte berücksichtigen. Spiel und Verzögerung messen (−1 = unbekannt). Erst nach Prüfung bestätigen.';
     f.appendChild(help)
   }
   const l=document.createElement('label');l.textContent=x.label;const i=document.createElement('input');i.name=x.key;
 if(x.type=='b'){i.type='checkbox';i.checked=x.value=='1'}else{i.type=x.secret?'password':'text';i.value=x.value;
   if(x.type==='f'||x.type==='i'){i.inputMode='decimal';i.oninput=()=>{i.value=i.value.replace(',','.')}}
   if(x.secret)i.placeholder='(unver\u00e4ndert)'}
 if(['stepsdeg','portend','stbdend','lashdeg','delayms'].includes(x.key)){
   i.addEventListener('input',()=>{f.querySelector('[name=omccheck]').checked=false})
 }
 l.appendChild(i);f.appendChild(l)}}
async function save(){const p=new URLSearchParams(),sent={};
 for(const i of document.querySelectorAll('#f input')){const v=i.type=='checkbox'?(i.checked?'1':'0'):i.value;p.append(i.name,v);if(i.type!='password')sent[i.name]=v}
 let ok=false;
 try{const r=await api('/api/config',{method:'POST',body:p});
  if(r.ok){await load();ok=true;
   for(const i of document.querySelectorAll('#f input')){if(i.name in sent){const a=i.type=='checkbox'?(i.checked?'1':'0'):i.value,b=sent[i.name];if(a!==b&&!(a!==''&&Number(a)===Number(b)))ok=false}}}}catch(e){$('m').textContent=e.message;return}
 $('m').textContent=ok?'Gespeichert':'FEHLER: Werte nicht \u00fcbernommen';setTimeout(()=>$('m').textContent='',4000)}
let cancelJog=()=>{};
function stopJog(){
 cancelJog();
 fetch('/api/cmd?c=standby',{method:'POST'}).then(poll).catch(()=>{$('m').textContent='Stopp nicht bestätigt'});
}
function jog(id,d){
 let t,busy=false;
 const b=$(id),st=()=>clearInterval(t);
 async function go(){
   if(busy || !key || au || b.disabled || $('cfg').hidden || document.hidden){if(b.disabled)st();return}
   busy=true;
   try{await api('/api/cmd?c=jog&v='+d,{method:'POST'})}catch(e){st();$('m').textContent=e.message}finally{busy=false}
 }
 b.onpointerdown=()=>{if(!key || b.disabled)return;cancelJog();cancelJog=st;go();t=setInterval(go,250)};window.addEventListener('blur',st);document.addEventListener('visibilitychange',st);b.onpointerup=b.onpointerleave=b.onpointercancel=st}
jog('jm',-1);jog('jp',1);
</script></body></html>)rawliteral";
