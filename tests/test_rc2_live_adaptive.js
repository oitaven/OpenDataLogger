const fs=require('fs');
const assert=require('assert');
const vm=require('vm');
const html=fs.readFileSync(require('path').join(__dirname,'..','WebPage.html'),'utf8');
const js=html.match(/<script>([\s\S]*?)<\/script>/)[1];
function extract(name,next){
  const from=js.indexOf(name);
  assert(from>=0,'missing '+name);
  return js.slice(from,js.indexOf(next,from));
}
const fn=vm.runInNewContext('('+extract('function decodeBinary(', '\nasync function fetchFastPacket(').trim()+')');
const buffer=new ArrayBuffer(64);
const d=new DataView(buffer);for(const [i,c] of [...'ODLB'].entries())d.setUint8(i,c.charCodeAt(0));
d.setUint8(4,2);d.setUint8(6,0);d.setUint16(34,4,true);
d.setUint32(12,250,true);d.setUint8(62,3);d.setUint8(63,7);
const packet=fn(buffer);
assert.equal(packet.sampleMs,250);
assert.equal(packet.adaptiveFlags,3);
assert.equal(packet.adaptiveSeqByte,7);
// Verify the browser-side policy handles this without extra network polling.
assert(js.includes('a.enabled=!!(packet.adaptiveFlags&1)'));
assert(js.includes('a.burst=!!(packet.adaptiveFlags&2)'));
assert(js.includes('updateAdaptiveLiveStatus();'));
assert(js.includes('if(streamRebooted){'));
assert(js.includes('restoreClockFromBrowser()'));
const sync=extract('async function restoreClockFromBrowser()', '\nasync function applyAdaptive()');
const context={statusData:{clockSource:0,epoch:0,clockMillis:0},lastClockRetryAt:0,
  renderNetwork:()=>{},api:async ()=>({epoch:1795896000,clockMillis:12000,clockSource:2}),Date,
};
const restore=vm.runInNewContext('('+sync.trim()+')',context);
(async()=>{
 await restore();
 assert.equal(context.statusData.clockSource,2);
 assert.equal(context.statusData.epoch,1795896000);
 console.log('PASS RC2 ODLB v2 adaptive status bytes and one-shot browser time recovery');
})().catch(err=>{console.error(err);process.exit(1)});
