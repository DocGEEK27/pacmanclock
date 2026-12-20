#pragma once

static const char SETTINGS_PAGE[] PROGMEM = R"CWSETTINGS(
<!doctype html>
<html lang="fr" data-theme="dark"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Horloge Pac-Man · Réglages</title>
<style>
:root{color-scheme:dark;--base:#0c1323;--panel:#17233a;--ink:#f3f6ff;--muted:#b3c4db;--line:#364566;--yellow:#ffda29}
*{box-sizing:border-box}body{margin:0;background:var(--base);color:var(--ink);font:16px/1.5 system-ui,sans-serif}main{max-width:980px;margin:auto;padding:36px 20px 50px}h1,h2{line-height:1.15;margin:0 0 12px}h1{font-size:clamp(28px,6vw,48px)}h2{font-size:21px}p{margin:6px 0 14px}small,.muted{color:var(--muted)}.chip{display:inline-block;border:1px solid var(--line);border-radius:16px;padding:3px 11px;font-size:13px;margin:0 0 15px}.grid{display:grid;grid-template-columns:1.35fr 1fr;gap:18px}.box{background:var(--panel);border:1px solid var(--line);padding:20px;border-radius:16px;margin:0 0 15px}.settings{display:grid;grid-template-columns:1fr 1fr;gap:14px}.wide{grid-column:1/-1}label{display:block;font-weight:650}select,input,button{font:inherit}select,input[type=text]{min-width:0;width:100%;margin:5px 0 3px;padding:9px;border:1px solid var(--line);border-radius:8px;background:#0d192f;color:var(--ink)}input[type=range]{width:100%;accent-color:var(--yellow)}button{border:none;background:var(--yellow);color:#152030;padding:9px 16px;border-radius:8px;font-weight:700;cursor:pointer}button:disabled{opacity:.55;cursor:default}summary{cursor:pointer;font-weight:700}.screen{background:#05080f;border:4px solid #26458b;text-align:center;border-radius:12px;padding:24px 12px;font-family:ui-monospace,monospace}.time{font-size:clamp(31px,6vw,48px);font-weight:900;color:var(--yellow)}.date{font-size:20px;font-weight:800;color:#b8f1ff}.calendar{padding:10px 0 0}.pending{color:#ffe478;font-weight:650}.ok{color:#a7f2c5}.warning{color:#facfa4}.adv{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin:14px 0 0}.tile{background:#0d192f;padding:12px;border-radius:9px}.tile b{display:block}
@media(max-width:670px){main{padding-top:22px}.grid{grid-template-columns:1fr}.settings,.adv{grid-template-columns:1fr}}
</style>
<style>
:root{--surface-alt:#0d192f;--subtle:#b3c4db;--positive:#a7f2c5;--alert:#facfa4;--await:#ffe478;--accent:#ffda29;--accent-ink:#152030;--focus:#ffda29}
:root[data-theme=light]{color-scheme:light;--base:#edf2fa;--panel:#fff;--ink:#131f37;--muted:#465570;--line:#a9b8ce;--surface-alt:#f4f7fc;--positive:#16643c;--alert:#7d3b0d;--await:#715100;--accent:#ffda29;--accent-ink:#171f2d;--focus:#254eab}
@media(prefers-color-scheme:light){
:root[data-theme=system]{color-scheme:light;--base:#edf2fa;--panel:#fff;--ink:#131f37;--muted:#465570;--line:#a9b8ce;--surface-alt:#f4f7fc;--positive:#16643c;--alert:#7d3b0d;--await:#715100;--accent:#ffda29;--accent-ink:#171f2d;--focus:#254eab}}
:root{scrollbar-color:var(--line) var(--base)} select,input[type=text],.tile{background:var(--surface-alt)}
button{background:var(--accent);color:var(--accent-ink)} .pending{color:var(--await)}.ok{color:var(--positive)}.warning{color:var(--alert)}
:focus-visible{outline:3px solid var(--focus);outline-offset:3px}
.top{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:flex-start;gap:14px}
.theme{width:min(190px,100%);font-size:14px;color:var(--muted)}
.theme select{font-weight:650}
@media(max-width:670px){.top{gap:4px}.theme{width:auto;min-width:145px;margin-bottom:12px}}
</style>
<style>
fieldset{border:0;padding:0;margin:0;min-width:0} input[type=number]{min-width:0;width:100%;margin:5px 0 3px;padding:9px;border:1px solid var(--line);border-radius:8px;background:var(--surface-alt);color:var(--ink)} .tile label{margin:8px 0}.secondary{background:var(--surface-alt);color:var(--ink);border:1px solid var(--line)}.sensor{margin-top:12px}.period{height:20px;font-size:15px;color:var(--yellow);font-weight:800}.error{color:var(--alert);font-weight:700}
#otaProgress{display:block;width:min(100%,36rem);height:14px;margin:12px 0 6px;accent-color:var(--accent)}
#status{position:relative} .toast{position:sticky;bottom:10px;padding:8px;background:var(--panel)}[hidden]{display:none!important}
</style><main>
<header class="top"><div><span class="chip" id="firmware">Lecture du firmware…</span><h1>Horloge Pac-Man</h1><p class="muted">Réglages de l’horloge sur le réseau local.</p></div>
<label class="theme">Apparence<select id="theme"><option value="dark">Sombre</option><option value="light">Clair</option><option value="system">Système</option></select></label></header>
<p id="connection" role="status" class="muted">Connexion à l’horloge…</p>
<button type="button" class="secondary" id="retry" hidden>Relire les réglages</button>
<div class="grid">
<section class="box" aria-labelledby="titre"><h2 id="titre">Réglages d’affichage</h2>
<form id="basic"><fieldset id="basicFields" disabled><div class="settings">
<label>Format de date<select id="order"><option value="0">Jour/mois · 19/12</option><option value="1">Mois/jour · 12/19</option></select></label>
<label>Format de l’heure<select id="hour"><option value="1">24 h · 22:55</option><option value="0">12 h · 10:55 PM</option></select></label>
<label class="wide">Fuseau horaire <input type="text" id="zone" list="zones" maxlength="80" required placeholder="Europe/Paris"><datalist id="zones"><option value="Europe/Paris"><option value="Europe/London"><option value="America/New_York"><option value="America/Los_Angeles"><option value="UTC"></datalist></label>
<label class="wide">Luminosité <output id="pct" for="bright"></output><input id="bright" type="range" min="0" max="255" value="32"></label>
</div>
<p id="notice" class="warning" hidden>À 0, l’écran peut s’éteindre après le redémarrage.</p>
<button id="saveBasic" type="submit" disabled>Enregistrer l’affichage</button>
</fieldset></form>
</section>
<section class="box" aria-labelledby="ap"><h2 id="ap">Aperçu de l’affichage</h2>
<div class="screen" id="screen"><div class="period" id="period"></div><div class="time" id="showHour">--:--</div><div class="calendar"><div class="date" id="showDate">--/--</div><div class="date" id="year">----</div></div></div>
<p class="muted"><small id="previewInfo">Calculé avec l’heure de ton navigateur. L’aperçu ne modifie pas la matrice.</small></p>
</section>
</div>
<details class="box"><summary>Réglages avancés</summary>
<form id="advanced"><fieldset id="advFields" disabled><div class="adv">
<div class="tile"><b>Matrice</b>
<label>Rotation <select id="rotation"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select></label>
<label>Pilote <select id="driver"><option value="0">SHIFTREG</option><option value="1">FM6124</option><option value="2">FM6126A</option><option value="3">ICN2038S</option><option value="4">MBI5124</option><option value="5">DP3246</option></select></label>
<label>Vitesse I²S <select id="speed"><option value="8000000">8 MHz</option><option value="16000000">16 MHz</option><option value="20000000">20 MHz</option></select></label>
<label>Broche E <input id="epin" type="number" min="0" max="32" required></label>
<label class="check"><input id="swapBG" type="checkbox"> Permuter bleu et vert</label>
<label class="check"><input id="swapBR" type="checkbox"> Permuter bleu et rouge</label></div>
<div class="tile"><b>Fuseau et synchronisation</b>
<label>Serveur NTP <input id="ntp" type="text" maxlength="100" required></label>
<label>Règle POSIX du fuseau <input id="posix" type="text" maxlength="100"></label>
<small>Optionnel. Une règle POSIX permet d’utiliser le fuseau sans recherche externe. Pour une synchro sans Internet, configure ici un serveur NTP de ton réseau.</small></div>
</div>
<details class="tile sensor"><summary>Capteur de luminosité (LDR)</summary>
<div class="adv"><label>Seuil bas <input id="autoMin" type="number" min="0" max="4095" required></label>
<label>Seuil haut <input id="autoMax" type="number" min="0" max="4095" required></label>
<label>Broche du capteur <input id="ldr" type="number" min="0" max="39" required></label></div>
<p><small>Seuil haut à 0 : mode automatique désactivé. Sinon, le seuil haut doit dépasser le seuil bas.</small></p>
<button type="button" class="secondary" id="readLdr">Lire le capteur</button> <output id="ldrValue"></output></details>
<p><button id="saveAdv" type="submit" disabled>Enregistrer les options avancées</button></p></fieldset></form>
</details>
<section class="box"><h2>État de l’horloge</h2>
<p id="diagnostics" class="muted">En attente du firmware…</p>
<p id="status" role="status" class="muted">Aucune modification.</p>
<p id="restartHint" class="warning" hidden>Des réglages enregistrés prendront effet après redémarrage.</p>
<button id="restart" class="secondary" type="button" disabled>Redémarrer l’horloge</button>
</section>
<section class="box" id="firmwareUpdate" hidden><h2>Mise à jour du firmware</h2>
<p>Choisis un paquet signé pour l’horloge Pac-Man ESP32. L’horloge redémarre si le fichier est accepté.</p>
<input id="firmwareFile" type="file" accept=".cwota">
<button id="installFirmware" type="button">Installer le paquet</button>
<label id="otaAutoRow" hidden><input id="otaAuto" type="checkbox"> Installer automatiquement les nouvelles versions signées</label>
<p id="otaVersion" class="muted"></p>
<progress id="otaProgress" max="100" hidden aria-label="Progression de la mise à jour"></progress>
<p id="otaResult" role="status" aria-live="polite"></p>
<p id="otaDetails" class="muted"></p></section>
</main>
<script>
const $=id=>document.getElementById(id);
const supportedThemes = ['dark','light','system'];
let theme = 'dark';
try {
 const remembered = localStorage.getItem('clockwise-preview-theme');
 if(supportedThemes.includes(remembered)) theme = remembered;
} catch {}
function setTheme(value,remember=false){
 if(!supportedThemes.includes(value)) value='dark';
 document.documentElement.dataset.theme=value;
 $('theme').value=value;
 if(remember) {try {localStorage.setItem('clockwise-preview-theme',value)} catch {}}
}
setTheme(theme);
$('theme').addEventListener('change',()=>setTheme($('theme').value,true));
const basic=['order','hour','zone','bright'];
const adv=['rotation','driver','speed','epin','swapBG','swapBR','ntp','posix','autoMin','autoMax','ldr'];
const all=[...basic,...adv];
const bindings={order:'pacmanMonthFirst',hour:'use24hFormat',zone:'timeZone',bright:'displayBright',rotation:'displayRotation',driver:'driver',speed:'i2cSpeed',epin:'E_pin',swapBG:'swapBlueGreen',swapBR:'swapBlueRed',ntp:'ntpServer',posix:'manualPosix',autoMin:'autoBrightMin',autoMax:'autoBrightMax',ldr:'ldrPin'};
const checks=new Set(['swapBG','swapBR']);
const restartKeys=new Set(all.filter(id=>!['order','hour'].includes(id)));
let stored={},ready=false,busy=false,restartPending=false,confirmStatus=false;
const value=id=>checks.has(id)?String(Number($(id).checked)):$(id).value.trim();
const dirty=ids=>ids.filter(id=>value(id)!==stored[id]);
function message(t,mode='muted'){
 $('status').className=mode; $('status').textContent=t;
 // Mobile: expose save result next to the button via a short live status.
 if(mode==='ok'||mode==='error') $('connection').textContent=t;
}
function buttons(){
 $('basicFields').disabled=!ready||busy; $('advFields').disabled=!ready||busy;
 $('saveBasic').disabled=!ready||busy||!dirty(basic).length;
 $('saveAdv').disabled=!ready||busy||!dirty(adv).length;
 $('restart').disabled=!ready||busy;
 $('retry').disabled=busy;
 $('restartHint').hidden=!restartPending;
}
function preview(){
 const h12=value('hour')==='0';
 try {
  const parts=Object.fromEntries(new Intl.DateTimeFormat('en-GB',{timeZone:value('zone'),year:'numeric',month:'2-digit',day:'2-digit',hour:'2-digit',minute:'2-digit',hourCycle:h12?'h12':'h23'}).formatToParts(new Date()).map(x=>[x.type,x.value]));
  $('showHour').textContent=parts.hour+':'+parts.minute;
  $('period').textContent=h12?parts.dayPeriod.toUpperCase():'';
  $('showDate').textContent=value('order')==='1'?parts.month+'/'+parts.day:parts.day+'/'+parts.month;
  $('year').textContent=parts.year;
  $('previewInfo').textContent='Calculé avec l’heure de ton navigateur. L’aperçu ne modifie pas la matrice.';
 } catch {
  $('showHour').textContent='--:--'; $('period').textContent='';
  $('showDate').textContent='--/--'; $('year').textContent='----';
  $('previewInfo').textContent='Ce fuseau ne peut pas être prévisualisé par ton navigateur.';
 }
 const raw=Number(value('bright'));
 $('pct').textContent=Math.round(raw*100/255)+' %';
 $('screen').style.opacity=raw===0?'0':String(.35+.65*raw/255);
 $('notice').hidden=raw!==0;
}
async function request(path,method='GET'){
 const abort=new AbortController();
 const timeout=setTimeout(()=>abort.abort(),3500);
 try{
  const r=await fetch(path,{method,signal:abort.signal,cache:'no-store'});
  if(!r.ok||r.status!==204) throw new Error('HTTP '+r.status);
  return r.headers;
 }finally{clearTimeout(timeout)}
}
function reading(headers,id){
 return headers.get('X-'+bindings[id]);
}
async function load(){
 busy=true;buttons();$('connection').textContent='Lecture des réglages…';
 try{
  const h=await request('/get');
  const next=Object.fromEntries(all.map(id=>[id,reading(h,id)]));
  if(all.some(id=>next[id]===null))throw new Error('Réponse incomplète');
  stored=next;
  for(const id of all){
   if(checks.has(id))$(id).checked=stored[id]==='1';
   else $(id).value=stored[id];
  }
  $('firmware').textContent='Firmware '+(h.get('X-CW_FW_NAME')||'Clockwise')+' · '+(h.get('X-CW_FW_VERSION')||'version inconnue');
  const synced=h.get('X-CW_NTP_READY');
  const ntp=synced==='1'?'Synchronisation NTP active':synced==='0'?'Synchronisation NTP non confirmée':'État NTP indisponible';
  const wifi=h.get('X-wifiSsid');
  $('diagnostics').textContent=ntp+(wifi?' · Wi-Fi : '+wifi:'');
  ready=true;$('retry').hidden=true;$('connection').textContent='Horloge joignable sur le réseau local.';
  preview();
 }catch {
  ready=false;$('retry').hidden=false;
  $('connection').textContent='Impossible de lire l’horloge sur le réseau local.';
 }finally{busy=false;buttons()}
}
function changed(){
 preview();buttons();
 if(ready)message(dirty(all).length?'Modifications non enregistrées.':'Aucune modification.','muted');
}
async function save(e,ids){
 e.preventDefault();
 if(!ready||busy)return;
 const changes=dirty(ids);
 if(!changes.length)return;
 if(changes.includes('zone')&&!/^[A-Za-z0-9_+/-]+$/.test(value('zone')))
  return message('Fuseau attendu, par exemple Europe/Paris.','error');
 if(changes.includes('ntp')&&!/^[A-Za-z0-9_.:-]+$/.test(value('ntp')))
  return message('Entre un nom ou une adresse de serveur NTP valide.','error');
 if(changes.includes('posix')&&!/^[A-Za-z0-9+<>.,:/_-]*$/.test(value('posix')))
  return message('La règle POSIX contient un caractère non accepté.','error');
 if(ids===adv&&+value('autoMax')>0&&+value('autoMax')<=+value('autoMin'))
  return message('Le seuil haut doit être supérieur au seuil bas.','error');
 if(changes.includes('bright')&&value('bright')==='0'&&!confirm('Enregistrer 0 % ? La matrice s’éteindra au redémarrage. Tu pourras rétablir la luminosité depuis cette page.'))return;
 const requests=[];
 for(const id of changes){
  if(id==='autoMin'||id==='autoMax'){
   if(!requests.some(r=>r.key==='autoBright'))
    requests.push({key:'autoBright',wanted:value('autoMin').padStart(4,'0')+','+value('autoMax').padStart(4,'0'),fields:['autoMin','autoMax']});
  }else requests.push({key:bindings[id],wanted:value(id),fields:[id]});
 }
 const intended=Object.fromEntries(changes.map(id=>[id,value(id)]));
 busy=true;buttons();message('Enregistrement…');
 let uncertain=false;
 for(const r of requests){
  try{await request('/set?'+r.key+'='+encodeURIComponent(r.wanted),'POST')}
  catch{uncertain=true;break}
 }
 try {
  const result=await request('/get');
  const checked=changes.filter(id=>{
   const got=reading(result,id);
   if(got===null)return false;
   stored[id]=got;return got===intended[id];
  });
  if(checked.some(id=>restartKeys.has(id)))restartPending=true;
  if(checked.length!==changes.length)message('Vérification partielle : '+checked.length+' réglage(s) confirmé(s) sur '+changes.length+'. Vérifie les valeurs restantes.','error');
  else message(changes.some(id=>restartKeys.has(id))?'Enregistré. Redémarrage nécessaire pour les réglages concernés.':'Enregistré et appliqué sans redémarrage.','ok');
 }catch{message(uncertain?'Connexion perdue. Résultat de l’enregistrement non vérifié.':'Réglages envoyés. Confirmation de l’enregistrement indisponible.','error')}
 finally{busy=false;buttons()}
}
for(const id of all)$(id).addEventListener('input',changed);
$('basic').addEventListener('submit',e=>save(e,basic));
$('advanced').addEventListener('submit',e=>save(e,adv));
$('retry').addEventListener('click',load);
$('restart').addEventListener('click',async ()=>{
 if(dirty(all).length&&!confirm('Des modifications ne sont pas enregistrées. Redémarrer sans les appliquer ?'))return;
 if(!dirty(all).length&&!confirm('Redémarrer l’horloge maintenant ?'))return;
 busy=true;buttons();
 try{await request('/restart','POST');ready=false;restartPending=false;message('Redémarrage demandé. Relis les réglages quand l’horloge est revenue.','ok');$('retry').hidden=false}
 catch{message('Redémarrage non confirmé. Vérifie l’horloge.','error')}
 finally{busy=false;buttons()}
});
$('readLdr').addEventListener('click',async ()=>{
 const pin=Number(value('ldr'));
 if(!value('ldr')||!Number.isInteger(pin)||pin<0||pin>39)return;
 try{const h=await request('/read?pin='+pin);$('ldrValue').textContent=h.get('X-pin')??'Lecture indisponible.'}
 catch{$('ldrValue').textContent='Lecture indisponible.'}
});
load();
setInterval(()=>{if(ready)preview()},15000);
</script>
<script>
(() => {
 const panel=document.getElementById('firmwareUpdate');
 if(!panel)return;
 const input=document.getElementById('firmwareFile'),button=document.getElementById('installFirmware'),feedback=document.getElementById('otaResult');
 const autoRow=document.getElementById('otaAutoRow'),auto=document.getElementById('otaAuto');
 fetch('/firmware/status',{cache:'no-store'}).then(async r=>{
   if(!r.ok)return '';
   const version=r.headers?.get('X-Pacman-Release');
   if(version&&/^\d+$/.test(version))document.getElementById('otaVersion').textContent='Version Pac-Man : '+version;
   return r.text();
 }).then(v=>{
   const mode=v.trim();
   panel.hidden=!['enabled','auto-on','auto-off'].includes(mode);
   autoRow.hidden=!mode.startsWith('auto-');
   autoRow.style.display=autoRow.hidden?'none':'';
   auto.checked=mode==='auto-on';
 }).catch(()=>{});
 auto.addEventListener('change',async ()=>{
   const next=auto.checked;
   auto.disabled=true;
   try {
     const r=await fetch('/firmware/auto?enabled='+(next?'1':'0'),{method:'POST',headers:{'X-Pacman-Update':'1'}});
     if(!r.ok)throw Error('refus');
     feedback.textContent=next?'Installation automatique activée.':'Installation automatique désactivée.';
   } catch(_){auto.checked=!next;feedback.textContent='Réglage non enregistré.';}
   finally{auto.disabled=false;}
 });
 const progress=document.getElementById('otaProgress'), diagnostic=document.getElementById('otaDetails');
 const phases={
   header:'Connexion et lecture du paquet…', signature:'Vérification de la signature…',
   prepare:'Préparation de la partition inactive…', write:'Écriture sur l’horloge',
   verify:'Vérification finale de l’image…', reboot:'Écriture validée : redémarrage en cours…',
 };
 const errors={
   refused:'Paquet refusé. La version actuelle est conservée.',
   link_error:'Transfert interrompu. La version actuelle est conservée.',
   flash_error:'Écriture refusée ou incomplète. La version actuelle est conservée.',
   busy:'Une autre mise à jour ou une validation de démarrage est déjà en cours.',
 };
 const key='pacman-ota-expected-v12';
 let job=null,busy=false,running=0,last=null,lastReply=0;
 try{
   const saved=JSON.parse(sessionStorage.getItem(key)||'null');
   if(saved&&Number.isInteger(saved.version)&&Date.now()-saved.started<250000)
     job={version:saved.version,started:saved.started,reply:0,waiting:true,sent:100,observed:true};
 }catch(_){}
 const setBar=(n)=>{
   progress.hidden=false;
   if(n===null)progress.removeAttribute('value');
   else progress.value=Math.min(100,Math.max(0,n));
 };
 const note=(message)=>{ if(feedback.textContent!==message)feedback.textContent=message; };
 function end(message,installed=false){
   note(message);
   if(installed)setBar(100);else progress.hidden=true;
   job=null;
   input.disabled=button.disabled=false;
   try{ sessionStorage.removeItem(key); }catch(_){}
 }
 function applyStatus(v){
   running=v.release;
   const versionNode=document.getElementById('otaVersion');
   versionNode.textContent='Version Pac-Man : '+running;
   diagnostic.textContent='État : '+v.phase+' · version active '+running+(v.target?' · cible '+v.target:'')+
     (v.total?' · '+v.written+' / '+v.total+' octets écrits':'')+' · code de démarrage '+v.reset;
   if(phases[v.phase]){
     if(job)job.observed=true;
     input.disabled=button.disabled=true;
     if(v.target&&!job)job={version:v.target,started:Date.now(),reply:0,waiting:true,sent:100,observed:true};
     if(v.phase==='write'&&v.total){
       const pc=Math.min(100,Math.floor(v.written*100/v.total));
       setBar(pc); note(phases.write+' : '+pc+' %');
     }else{
       setBar(null);
       note(phases[v.phase]);
     }
     return;
   }
   if(job&&running===job.version){
     if(v.verified){end('Version '+running+' installée et démarrage confirmé.',true);return;}
     if(Date.now()-job.started>130000){
       end('Version '+running+' démarrée, mais validation de démarrage non confirmée.');return;
     }
     setBar(null);note('Nouvelle version démarrée. Contrôle du démarrage en cours…');return;
   }
   if(job&&job.observed&&errors[v.phase]){
     end(errors[v.phase]);return;
   }
   if(!job){input.disabled=button.disabled=busy;return;}
   if(job.waiting&&Date.now()-job.started>25000&&!v.trial){
     end('Installation non confirmée. L’horloge répond en version '+running+'.');
   }
 }
 async function poll(){
   const control=new AbortController();
   const timeout=setTimeout(()=>control.abort(),2500);
   try{
     const r=await fetch('/firmware/progress',{cache:'no-store',signal:control.signal});
     if(!r.ok)throw Error('status');
     const v=await r.json();
     if(!Number.isInteger(v.release))throw Error('version');
     last=v; lastReply=Date.now(); applyStatus(v);
   }catch(_){
     if(job&&Date.now()-job.started>250000){
       end('Impossible de confirmer le démarrage. Ne coupe pas l’alimentation ; vérifie la version à la reconnexion.');
     }else if(job&&job.waiting){
       setBar(null); note('Horloge momentanément indisponible. Reconnexion et vérification de la version…');
     }
   }finally{
     clearTimeout(timeout);
     setTimeout(poll,job?850:2200);
   }
 }
 poll();
 button.addEventListener('click',async ()=>{
   if(job||busy||(last&&phases[last.phase]))return;
   const file=input.files[0];
   if(!file || file.size<47 || file.size>1310848){note('Choisis un paquet .cwota signé de taille valide.');return;}
   busy=true;
   input.disabled=button.disabled=true;
   try{
     const header=new DataView(await file.slice(0,12).arrayBuffer());
     if(header.getUint32(0)!==0x50435731)throw Error('Ce fichier n’est pas un paquet .cwota.');
     const version=header.getUint32(4,true);
     if(!version||(running&&version<=running))throw Error('Choisis un paquet plus récent que la version active.');
     job={version,started:Date.now(),reply:0,waiting:false,sent:0};
     try{ sessionStorage.setItem(key,JSON.stringify({version,started:job.started})); }catch(_){}
     const xhr=new XMLHttpRequest();
     xhr.open('POST','/firmware');
     xhr.timeout=125000;
     xhr.setRequestHeader('Content-Type','application/octet-stream');
     xhr.setRequestHeader('X-Pacman-Update','1');
     xhr.upload.onprogress=e=>{
       if(!job||job.version!==version||!e.lengthComputable)return;
       const pc=Math.floor(100*e.loaded/e.total);
       job.sent=pc;
       if(last&&Date.now()-lastReply<3000&&phases[last.phase]&&last.phase!=='header')return;
       if(pc>=100){setBar(null);note('Fichier envoyé. Vérification et écriture par l’horloge…');}
       else {setBar(pc);note('Envoi depuis le navigateur : '+pc+' %');}
     };
     xhr.onload=()=>{
       if(!job||job.version!==version)return;
       job.reply=xhr.status;
       if(xhr.status!==202){end(xhr.responseText||'Installation refusée (HTTP '+xhr.status+').');return;}
       job.started=Date.now();
       job.waiting=true;setBar(null);note('Écriture validée. J’attends le redémarrage de la version '+version+'…');
     };
     xhr.onerror=xhr.ontimeout=()=>{
       if(!job||job.version!==version)return;
       job.started=Date.now();
       job.waiting=true; setBar(null);note('Connexion interrompue. Vérification de la version avant toute nouvelle tentative…');
     };
     setBar(0);note('Envoi du paquet signé. Ne coupe pas l’alimentation.');
     xhr.send(file);
   }catch(e){end(e.message||'Impossible de lire le paquet.');}
   finally{busy=false;}
 });
})();
</script></html>
)CWSETTINGS";
