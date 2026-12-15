/* Exercise the exact browser ODLB v2 decoder, preserving legacy flags. */
const assert=require('assert');
const fs=require('fs');const vm=require('vm');
const html=fs.readFileSync(__dirname+'/../WebPage.html','utf8');
const start=html.indexOf('function decodeBinary(buffer)');
const end=html.indexOf('async function fetchFastPacket(',start);
assert(start>=0&&end>start,'missing browser decoder');
const context=vm.createContext({DataView,Uint8Array,String,Array,Error});
vm.runInContext(html.slice(start,end),context);
function packet(flags){
 const a=new Uint8Array(64);a.set([79,68,76,66]);a[4]=2;a[34]=4;
 a[62]=flags;a[63]=19;return a.buffer;
}
const result=context.decodeBinary(packet(0xc0|4|1));
assert.equal(result.digitalLiveValid,true);
assert.equal(result.digitalLiveLevels[0],1);
assert.equal(result.digitalLiveLevels[1],0);
assert.equal(result.adaptiveFlags&3,1,'Must preserve adaptive-enabled bit');
assert.equal(result.adaptiveSeqByte,19);
const legacy=context.decodeBinary(packet(1));
assert.equal(legacy.digitalLiveValid,false,'Older v2 must not fake digital live bits');
console.log('PASS RC2g binary live state flags and backward compatible ODLB v2');
