const assert=require('node:assert/strict');
const fs=require('node:fs'),vm=require('node:vm'),crypto=require('node:crypto');
const {TextEncoder,TextDecoder}=require('node:util');
const downloads=[];
const nodes={pass:{value:'Esseci-Test-2026'}};
let lastBlob;
const document={
 getElementById(id){return nodes[id]??={disabled:false,files:[]}},
 createElement(){return {click(){downloads.push([this.download,lastBlob])}}}
};
const code=fs.readFileSync('tools/Clef-PacMan-hors-ligne.html','utf8').match(/<script>([\s\S]*?)<\/script>/)[1];
vm.runInNewContext(code,{document,crypto:crypto.webcrypto,TextEncoder,TextDecoder,Uint8Array,DataView,
 atob,btoa,Blob,URL:{createObjectURL(b){lastBlob=b;return 'blob:demo'},revokeObjectURL(){}},
 setTimeout:()=>{},confirm:()=>true});
(async()=>{
 await nodes.generate.onclick();
 assert.match(nodes.status.textContent,/Télécharge/);
 nodes.secret.onclick();nodes.public.onclick();
 const secret=downloads[0][1],pub=await downloads[1][1].text();
 const firmware=Buffer.concat([Buffer.from([0xe9]),Buffer.from('PCW1-RELEASE=10\x00')]);
 document.getElementById('keyfile').files=[secret];document.getElementById('fw').files=[new Blob([firmware])];
 nodes.pass.value='pas le bon mot de passe';
 await nodes.sign.onclick();
 assert.match(nodes.status.textContent,/Mot de passe incorrect/);
 assert.equal(downloads.length,2);
 nodes.pass.value='Esseci-Test-2026';
 await nodes.sign.onclick();
 assert.match(nodes.status.textContent,/version 10/);
 const raw=Buffer.from(await downloads[2][1].arrayBuffer()),len=raw.readUInt16LE(44);
 assert.equal(raw.readUInt32LE(4),10);
 assert(crypto.verify('sha256',raw.subarray(0,44),pub,raw.subarray(46,46+len)));
 assert(raw.subarray(46+len).equals(firmware));
 console.log('Assistant hors ligne : clé chiffrée, refus mauvais mot de passe, paquet signé vérifié.');
})().catch(err=>{console.error(err);process.exitCode=1;});
