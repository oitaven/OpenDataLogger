const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(__dirname+'/../WebPage.html','utf8');
const nav=html.slice(html.indexOf("let currentTab = 'monitor';"),html.indexOf('function updateWebFreshness()'));
assert(nav.includes('queuedTabName'));
const notice={textContent:''};
const tabs=['monitor','channels','analysis','sessions','system'];
const els={};
for(const name of tabs)els[name]={id:'tab-'+name,classList:{toggle(){}}};
const buttons=tabs.map(name=>({getAttribute:()=>`showTab('${name}')`,classList:{toggle(){}}}));
let resolveApply;let calls=0;
const ctx=vm.createContext({
  statusData:{channels:[{id:6}]},channelChanged:()=>true,
  $:id=>id==='tabPendingInfo'?notice:null,
  applyModifiedChannels:async()=>{calls++;return await new Promise(resolve=>resolveApply=resolve)},
  updatePendingChannelIndicator:()=>{notice.textContent=''},
  document:{querySelectorAll:sel=>sel==='.tab'?Object.values(els):buttons},
  requestAnimationFrame:cb=>setImmediate(()=>cb(1)),
  setTimeout:(fn)=>setImmediate(fn),
  scheduleLiveDraw:()=>{},refreshSdStatus:()=>{},updateMemoryCapacity:()=>{},
  updateDiagnostics:()=>{},renderAdvanced:()=>{},loadAlarmLog:()=>{},renderCycleAnalysis:()=>{},
  renderSessionInfo:()=>{},refreshSdFiles:()=>{},
});
vm.runInContext(nav,ctx);
(async()=>{
 vm.runInContext('currentTab="channels"',ctx);
 const a=vm.runInContext('showTab("monitor")',ctx);
 await new Promise(resolve=>setImmediate(resolve));
 assert.equal(notice.textContent,'A guardar alterações dos canais…');
 assert.equal(calls,1);
 await vm.runInContext('showTab("sessions")',ctx);
 resolveApply(true);
 await a;
 await new Promise(resolve=>setImmediate(resolve));
 assert.equal(vm.runInContext('currentTab',ctx),'sessions');
 assert.equal(vm.runInContext('tabSwitching',ctx),false);
 assert.equal(notice.textContent,'');
 console.log('PASS nav queues last click, explains pending save, then opens requested tab');
})().catch(err=>{console.error(err);process.exit(1)});
