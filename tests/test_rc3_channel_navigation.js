// Regressao rc3: navegacao livre com gravacao SD, erro persistente e dados nao aplicados.
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(__dirname+'/../WebPage.html','utf8');
assert(html.includes('id="channelNotice"') && html.includes('SD_RECORDING_ACTIVE'));
const nav=html.slice(html.indexOf("let currentTab = 'monitor';"),html.indexOf('function updateWebFreshness()'));
const notice={textContent:''},banner={textContent:''};
const ids=['monitor','channels','analysis','sessions','system'];
const elements=Object.fromEntries(ids.map(n=>[n,{id:'tab-'+n,classList:{toggle(){}}}]));
const buttons=ids.map(n=>({getAttribute:()=>`showTab('${n}')`,classList:{toggle(){}}}));
let result='deferred',applyCalls=0,renderCalls=0;
const ctx=vm.createContext({
  statusData:{channels:[{id:6}]},channelChanged:()=>true,
  $:id=>id==='tabPendingInfo'?notice:id==='channelNotice'?banner:null,
  applyModifiedChannels:async()=>{applyCalls++;if(result==='deferred')banner.textContent='Gravação SD activa';return result},
  updatePendingChannelIndicator:()=>{notice.textContent='Canais: alterações por aplicar'},
  document:{querySelectorAll:s=>s==='.tab'?Object.values(elements):buttons},
  requestAnimationFrame:cb=>setImmediate(()=>cb(1)),setTimeout:fn=>setImmediate(fn),
  scheduleLiveDraw:()=>{renderCalls++},refreshSdStatus:()=>{},updateMemoryCapacity:()=>{},
  updateDiagnostics:()=>{},renderAdvanced:()=>{},loadAlarmLog:()=>{},renderCycleAnalysis:()=>{},
  renderSessionInfo:()=>{},refreshSdFiles:()=>{},
});
vm.runInContext(nav,ctx);
(async()=>{
  vm.runInContext('currentTab="channels"',ctx);
  await vm.runInContext('showTab("sessions")',ctx);
  assert.equal(vm.runInContext('currentTab',ctx),'sessions');
  assert.equal(banner.textContent,'Gravação SD activa');
  assert.equal(applyCalls,1);
  assert.equal(notice.textContent,'Canais: alterações por aplicar');
  vm.runInContext('currentTab="channels"',ctx);
  result=false;
  await vm.runInContext('showTab("monitor")',ctx);
  assert.equal(vm.runInContext('currentTab',ctx),'channels');
  result=true;
  await vm.runInContext('showTab("monitor")',ctx);
  assert.equal(vm.runInContext('currentTab',ctx),'monitor');
  assert.ok(renderCalls>=1);
  console.log('PASS rc3: SD deferred navigation, persistent warning, error gating, success');
})().catch(err=>{console.error(err);process.exit(1)});
