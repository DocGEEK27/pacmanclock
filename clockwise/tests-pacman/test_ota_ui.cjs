const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const page=fs.readFileSync('firmware/lib/cw-commons/SettingsWebPage.h','utf8');
const script=[...page.matchAll(/<script>([\s\S]*?)<\/script>/g)].at(-1)[1];
const next=()=>new Promise(resolve=>setImmediate(resolve));
const tested={release:12,phase:'idle',target:0,written:0,total:0,trial:false,verified:false,reset:1};
const signedFile=(release=13,magic=0x50435731)=>{
 const head=new DataView(new ArrayBuffer(12));
 head.setUint32(0,magic);
 head.setUint32(4,release,true);
 return {size:1032000,slice(){return {arrayBuffer:async()=>head.buffer};}};
};
async function demo(mode,success=true){
 const calls=[],nodes={},timers=new Map(),storage=new Map();let seq=0,now=1,request,state={...tested};
 function node(id){
  return nodes[id]??={hidden:true,disabled:false,style:{},handlers:{},files:[],
   removeAttribute(name){delete this[name];},addEventListener(name,fn){this.handlers[name]=fn}};
 }
 const fetch=async (url,option)=>{
  calls.push([url,option]);
  if(url==='/firmware/progress'&&!state)throw Error('offline');
  return {ok:url==='/firmware/status'||url==='/firmware/progress'||success,headers:{get:()=>12},
    json:async()=>state,text:async()=>url==='/firmware/status'?mode:'Résultat'};
 };
 class XMLHttpRequest {
  constructor(){this.upload={};this.headers={};request=this;}
  open(method,url){this.method=method;this.url=url;}
  setRequestHeader(k,v){this.headers[k]=v;}
  send(body){this.body=body;}
 }
 vm.runInNewContext(script,{document:{getElementById:node},fetch,XMLHttpRequest,AbortController,
  setTimeout:(f,ms)=>{timers.set(++seq,{f,ms});return seq;},clearTimeout:id=>timers.delete(id),
  Date:{now:()=>now},sessionStorage:{getItem:k=>storage.get(k),setItem:(k,v)=>storage.set(k,v),removeItem:k=>storage.delete(k)}});
 await next();
 return {calls,nodes,req:()=>request,storage, async status(s,elapsed=1000){
   state=s;now+=elapsed;
   const item=[...timers].find(([,v])=>[850,2200].includes(v.ms));
   assert(item,'missing status interval');
   timers.delete(item[0]);
   await item[1].f();
 }};
}
(async()=>{
 let r=await demo('disabled');
 assert.equal(r.nodes.firmwareUpdate.hidden,true);
 r=await demo('enabled');
 assert.equal(r.nodes.firmwareUpdate.hidden,false);
 assert.equal(r.nodes.otaAutoRow.hidden,true);
 await r.nodes.installFirmware.handlers.click();
 assert.equal(r.req(),undefined);
 r.nodes.firmwareFile.files=[signedFile(13,0)];
 await r.nodes.installFirmware.handlers.click();
 assert.match(r.nodes.otaResult.textContent,/n’est pas/);
 r.nodes.firmwareFile.files=[signedFile(12)];
 await r.nodes.installFirmware.handlers.click();
 assert.match(r.nodes.otaResult.textContent,/plus récent/);
 r.nodes.firmwareFile.files=[signedFile()];
 await r.nodes.installFirmware.handlers.click();
 let req=r.req();
 assert.equal(req.url,'/firmware');
 assert.equal(req.headers['X-Pacman-Update'],'1');
 assert.equal(r.nodes.installFirmware.disabled,true);
 req.upload.onprogress({lengthComputable:true,loaded:300,total:1000});
 assert.equal(r.nodes.otaProgress.value,30);
 assert.match(r.nodes.otaResult.textContent,/Envoi/);
 await r.status({...tested,phase:'signature',target:13});
 assert.match(r.nodes.otaResult.textContent,/signature/);
 await r.status({...tested,phase:'write',target:13,written:640,total:1000});
 assert.equal(r.nodes.otaProgress.value,64);
 req.upload.onprogress({lengthComputable:true,loaded:1000,total:1000});
 assert.equal(r.nodes.otaProgress.value,64);
 await r.status({...tested,phase:'verify',target:13,written:1000,total:1000});
 assert.match(r.nodes.otaResult.textContent,/Vérification finale/);
 req.status=202;req.onload();
 assert.doesNotMatch(r.nodes.otaResult.textContent,/installée/);
 await r.status(null);
 assert.match(r.nodes.otaResult.textContent,/Reconnexion/);
 await r.status({...tested,release:13,trial:true});
 assert.match(r.nodes.otaResult.textContent,/Contrôle du démarrage/);
 await r.status({...tested,release:13,verified:true});
 assert.match(r.nodes.otaResult.textContent,/Version 13 installée/);
 assert.equal(r.nodes.installFirmware.disabled,false);
 assert.equal(r.nodes.otaProgress.value,100);
 r=await demo('enabled');
 r.nodes.firmwareFile.files=[signedFile()];
 await r.nodes.installFirmware.handlers.click();
 await r.status({...tested,phase:'write',target:13,written:85,total:100});
 r.req().onerror();
 await r.status({...tested,phase:'link_error',target:13,written:85,total:100});
 assert.match(r.nodes.otaResult.textContent,/interrompu/);
 assert.equal(r.nodes.installFirmware.disabled,false);
 r=await demo('enabled');
 r.nodes.firmwareFile.files=[signedFile()];
 await r.nodes.installFirmware.handlers.click();
 r.req().status=202;r.req().onload();
 await r.status({...tested},30000);
 assert.match(r.nodes.otaResult.textContent,/non confirmée.*version 12/);
 r=await demo('enabled');
 r.nodes.firmwareFile.files=[signedFile()];
 await r.nodes.installFirmware.handlers.click();
 r.req().status=202;r.req().onload();
 await r.status({...tested,release:13,verified:false},131000);
 assert.match(r.nodes.otaResult.textContent,/non confirmée/);
 r=await demo('auto-off',false);
 r.nodes.otaAuto.checked=true;
 await r.nodes.otaAuto.handlers.change();
 assert.ok(r.calls.some(c=>c[0]==='/firmware/auto?enabled=1'));
 assert.equal(r.nodes.otaAuto.checked,false);
 console.log('OTA UI : refus du mauvais fichier, % envoi et écriture distincts, signature, redémarrage, validation réelle, déconnexion et ancienne version testés.');
})().catch(err=>{console.error(err);process.exitCode=1;});
