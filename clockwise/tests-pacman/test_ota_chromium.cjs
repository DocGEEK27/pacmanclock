const assert=require('node:assert/strict');
const fs=require('node:fs');
const {chromium}=require('playwright');
const source=fs.readFileSync('firmware/lib/cw-commons/SettingsWebPage.h','utf8');
const pageTemplate=source.match(/R"CWSETTINGS\(([\s\S]*?)\)CWSETTINGS"/)[1];
const base={phase:'idle',release:12,target:0,written:0,total:0,trial:false,verified:false,reset:1};
const signed=Buffer.alloc(50000);
signed.write('PCW1',0);signed.writeUInt32LE(13,4);
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM_PATH||undefined,headless:true,args:['--no-sandbox','--disable-dev-shm-usage']});
 try{
  const page=await browser.newPage();
  let state={...base}, online=true, reply;
  const errors=[];
  page.on('pageerror',e=>errors.push(String(e)));
  await page.route('http://clock-test.invalid/**',async route=>{
   const request=route.request(),path=new URL(request.url()).pathname;
   if(path==='/')return route.fulfill({contentType:'text/html; charset=utf-8',body:pageTemplate});
   if(path==='/firmware/status')return route.fulfill({body:'enabled',headers:{'X-Pacman-Release':'12'}});
   if(path==='/firmware/progress')return online?route.fulfill({json:state}):route.abort('connectionclosed');
   if(path==='/get')return route.fulfill({status:200,body:''});
   if(path==='/firmware'){
    assert.equal(request.method(),'POST');
    assert.equal(request.headers()['x-pacman-update'],'1');
    assert.equal(request.headers()['content-type'],'application/octet-stream');
    assert.deepEqual(request.postDataBuffer(),signed);
    state={...base,phase:'write',target:13,total:50000,written:21000};
    const outcome=await new Promise(r=>reply=r);
    return outcome===202?route.fulfill({status:202,body:'Reboot'}):route.abort('connectionclosed');
   }
   return route.fulfill({status:404});
  });
  const result=async rg=>page.waitForFunction(([pattern,flags])=>new RegExp(pattern,flags).test(document.getElementById('otaResult').textContent),[rg.source,rg.flags]);
  const start=async()=>{
   await page.goto('http://clock-test.invalid/');
   await page.locator('#installFirmware').waitFor();
   await page.locator('#firmwareFile').setInputFiles({name:'test.cwota',mimeType:'application/octet-stream',buffer:signed});
   await page.locator('#installFirmware').click();
   await result(/Écriture sur l’horloge.*42 %/);
   assert.equal(await page.locator('#otaProgress').evaluate(p=>p.value),42);
  };
  await start();
  state={...state,phase:'verify',written:50000};
  await result(/Vérification finale/);
  state={...state,phase:'reboot'};
  reply(202);
  await result(/redémarrage/i);
  online=false;
  await result(/Reconnexion/);
  state={...base,release:13,trial:true};
  online=true;
  await result(/Contrôle du démarrage/);
  state={...base,release:13,verified:true};
  await result(/Version 13 installée et démarrage confirmé/);
  state={...base};
  await start();
  reply(0);
  state={...state,phase:'link_error'};
  await result(/version actuelle est conservée/);
  assert.equal(await page.locator('#installFirmware').isEnabled(),true);
  assert.deepEqual(errors,[]);
  console.log('Chromium : vraie page locale hors ligne, XHR, écriture 42 %, coupure, attente de démarrage, confirmation v13 et erreur récupérable.');
 }finally{await browser.close();}
})().catch(err=>{console.error(err);process.exitCode=1;});
