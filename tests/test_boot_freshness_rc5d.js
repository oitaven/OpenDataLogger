const fs=require('fs');
const vm=require('vm');
const assert=require('assert');
const src=fs.readFileSync(__dirname+'/../WebPage.html','utf8');
function extract(name){
  const start=src.indexOf('function '+name+'(');
  assert(start>=0, 'Missing '+name);
  let depth=0,open=false;
  for(let i=src.indexOf('{',start);i<src.length;i++){
    if(src[i]==='{'){depth++;open=true;}
    if(src[i]==='}' && --depth===0)return src.slice(start,i+1);
  }
  throw new Error('Unclosed '+name);
}
const el={textContent:''};
let now=100000;
const obj={
  $:name=> name==='webFreshness'?el:null,
  historyMode:false,importedMonitorMode:false,
  lastPacketReceivedAt:99000,
  statusData:{sampleMs:250},
  Date:{now:()=>now},Math
};
const context=vm.createContext(obj);
vm.runInContext(extract('updateWebFreshness'),context);
context.updateWebFreshness();
assert.equal(el.textContent,'','Recent successful data response must stay quiet');
now=104000;
context.updateWebFreshness();
assert(el.textContent.includes('sem resposta de dados há 5 s'),'Stale data must be reported');
context.historyMode=true;
context.updateWebFreshness();
assert.equal(el.textContent,'','History view must not warn about a static graph');
context.historyMode=false;
context.statusData.sampleMs=10000;
now=110000;
context.updateWebFreshness();
assert.equal(el.textContent,'','A 10-second sampling rate must not warn too early');
now=125000;
context.updateWebFreshness();
assert(el.textContent.includes('sem resposta de dados'),'A long stall must still be reported');
console.log('PASS browser data-age indication at short/long rates, history and active acquisition');
