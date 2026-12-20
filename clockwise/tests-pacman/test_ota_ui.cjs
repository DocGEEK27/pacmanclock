const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const page=fs.readFileSync('firmware/lib/cw-commons/SettingsWebPage.h','utf8');
const script=[...page.matchAll(/<script>([\s\S]*?)<\/script>/g)].at(-1)[1];
async function demo(mode,success=true){
 const calls=[],nodes={};
 function node(id){
  return nodes[id]??={hidden:true,disabled:false,style:{},handlers:{},files:[],
   addEventListener(name,fn){this.handlers[name]=fn}};
 }
 const fetch=async (url,option)=>{
  calls.push([url,option]);
  return {ok:url==='/firmware/status'||success,text:async()=>url==='/firmware/status'?mode:'Résultat'};
 };
 vm.runInNewContext(script,{document:{getElementById:node},fetch});
 await new Promise(resolve=>setImmediate(resolve));
 return {calls,nodes};
}
(async()=>{
 let r=await demo('disabled');
 assert.equal(r.nodes.firmwareUpdate.hidden,true);
 r=await demo('enabled');
 assert.equal(r.nodes.firmwareUpdate.hidden,false);
 assert.equal(r.nodes.otaAutoRow.hidden,true);
 await r.nodes.installFirmware.handlers.click();
 assert.equal(r.calls.length,1);
 r.nodes.firmwareFile.files=[{size:1310849}];
 await r.nodes.installFirmware.handlers.click();
 assert.equal(r.calls.length,1);
 r.nodes.firmwareFile.files=[{size:1200}];
 await r.nodes.installFirmware.handlers.click();
 assert.equal(r.calls[1][0],'/firmware');
 assert.equal(r.calls[1][1].headers['X-Pacman-Update'],'1');
 assert.equal(r.nodes.installFirmware.disabled,true);
 r=await demo('auto-off',false);
 assert.equal(r.nodes.otaAuto.checked,false);
 r.nodes.otaAuto.checked=true;
 await r.nodes.otaAuto.handlers.change();
 assert.equal(r.calls[1][0],'/firmware/auto?enabled=1');
 assert.equal(r.nodes.otaAuto.checked,false);
 r=await demo('auto-on');
 assert.equal(r.nodes.otaAuto.checked,true);
 await r.nodes.otaAuto.handlers.change();
 console.log('OTA UI : indisponible, upload local, taille, activation et erreur vérifiés.');
})().catch(err=>{console.error(err);process.exitCode=1;});
