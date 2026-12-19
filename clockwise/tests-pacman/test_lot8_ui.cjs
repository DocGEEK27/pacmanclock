const fs=require('node:fs'),vm=require('node:vm'),a=require('node:assert/strict');
const h=fs.readFileSync(require('node:path').join(__dirname,'../firmware/lib/cw-commons/SettingsWebPage.h'),'utf8');
a.doesNotMatch(h,/https?:\/\/|@import|<link /);
a.match(h,/system-ui,sans-serif/);a.match(h,/ui-monospace,monospace/);a.match(h,/prefers-color-scheme:light/);
const ids=[...h.matchAll(/\bid="([^"]+)"/g)].map(x=>x[1]);
const nodes=Object.fromEntries(ids.map(id=>[id,{value:'',className:'',style:{},addEventListener(key,fn){this[key]=fn}}]));
const prefs={pacmanMonthFirst:'0',use24hFormat:'1',timeZone:'Europe/Paris',displayBright:'32',displayRotation:'0',driver:'0',i2cSpeed:'8000000',E_pin:'18',swapBlueGreen:'0',swapBlueRed:'0',ntpServer:'time.google.com',manualPosix:'',autoBrightMin:'0',autoBrightMax:'0',ldrPin:'35',CW_FW_NAME:'PacmanClock_lot8',CW_FW_VERSION:'1.4.3',CW_NTP_READY:'0',wifiSsid:'Maison'};
const calls=[];let failGet=false,rejectKey='',denied=false;
const memory=new Map(), html={dataset:{}}, timers=new Set();
const mockFetch=async (path,options)=>{
 a.match(path,/^\/(get|set|read|restart)(\?|$)/);calls.push([options.method,path]);
 const [route,q]=path.split('?');
 if(route==='/get'){
  if(failGet)throw Error('offline LAN');
  return response(Object.fromEntries(Object.entries(prefs).map(([k,v])=>['x-'+k.toLowerCase(),v])));
 }
 if(route==='/read')return response({'x-pin':'1234'});
 if(route==='/restart')return response({});
 const i=q.indexOf('='), key=q.slice(0,i),val=decodeURIComponent(q.slice(i+1));
 if(key===rejectKey)return {ok:false,status:500};
 if(key==='autoBright'){
  const [lo,hi]=val.split(','); prefs.autoBrightMin=String(+lo);prefs.autoBrightMax=String(+hi);
 }else prefs[key]=val;
 return response({});
};
function response(headers){return {ok:true,status:204,headers:{get:key=>headers[key.toLowerCase()]??null}}}
const ctx=vm.createContext({
 document:{documentElement:html,getElementById:id=>{a.ok(nodes[id],id);return nodes[id]}},
 fetch:mockFetch, AbortController, setTimeout:(f,n)=>{const x=setTimeout(f,n);timers.add(x);return x}, clearTimeout, setInterval:()=>0,
 localStorage:{getItem:k=>memory.get(k),setItem:(k,v)=>memory.set(k,v)},confirm:()=>!denied
});
vm.runInContext(h.match(/<script>([\s\S]*?)<\/script>/)[1],ctx);
(async()=>{
 await new Promise(r=>setImmediate(r));
 a.equal(html.dataset.theme,'dark');a.equal(nodes.diagnostics.textContent,'Synchronisation NTP non confirmée · Wi-Fi : Maison');
 a.match(nodes.firmware.textContent,/PacmanClock_lot8/);a.equal(nodes.saveBasic.disabled,true);
 const getCount=calls.length;nodes.theme.value='light';nodes.theme.change();a.equal(html.dataset.theme,'light');
 nodes.theme.value='system';nodes.theme.change();a.equal(html.dataset.theme,'system');a.equal(calls.length,getCount);
 const e={preventDefault(){}};
 nodes.order.value='1';nodes.order.input(); await nodes.basic.submit(e);
 a.equal(prefs.pacmanMonthFirst,'1');a.match(nodes.status.textContent,/sans redémarrage/);a.equal(nodes.restartHint.hidden,true);
 nodes.hour.value='0';nodes.hour.input();await nodes.basic.submit(e);a.equal(prefs.use24hFormat,'0');a.match(nodes.period.textContent,/AM|PM/);
 nodes.zone.value='America/New_York';nodes.zone.input();await nodes.basic.submit(e);
 a.equal(prefs.timeZone,'America/New_York');a.match(calls.at(-2)[1],/America%2FNew_York/);a.equal(nodes.restartHint.hidden,false);
 nodes.bright.value='0';nodes.bright.input(); denied=true;const c=calls.length;await nodes.basic.submit(e);a.equal(calls.length,c);denied=false;
 nodes.bright.value='32';nodes.bright.input();
 nodes.autoMin.value='100';nodes.autoMax.value='80';nodes.autoMax.input();await nodes.advanced.submit(e);a.match(nodes.status.textContent,/seuil haut/);
 nodes.autoMax.value='4000';nodes.autoMax.input();await nodes.advanced.submit(e);a.equal(prefs.autoBrightMax,'4000');a.match(calls.at(-2)[1],/0100%2C4000/);
 nodes.posix.value='<+02>-2';nodes.posix.input();await nodes.advanced.submit(e);a.equal(prefs.manualPosix,'<+02>-2');
 await nodes.readLdr.click();a.equal(nodes.ldrValue.textContent,'1234');
 rejectKey='pacmanMonthFirst';nodes.order.value='0'; nodes.order.input(); await nodes.basic.submit(e);
 a.match(nodes.status.textContent,/partielle/);a.equal(nodes.saveBasic.disabled,false);a.equal(prefs.pacmanMonthFirst,'1');
 failGet=true;await nodes.retry.click();a.equal(nodes.basicFields.disabled,true);a.equal(nodes.retry.hidden,false);
 failGet=false;await nodes.retry.click();a.equal(nodes.basicFields.disabled,false);a.equal(nodes.order.value,'1');
 console.log('Page testée avec un serveur local simulé : thèmes, récupération, sauvegarde relue, échec partiel, garde-fous et mode hors Internet.');
})().catch(err=>{console.error(err);process.exitCode=1;}).finally(()=>timers.forEach(clearTimeout));
