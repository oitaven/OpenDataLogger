const fs=require('fs');const vm=require('vm');const assert=require('assert');
const src=fs.readFileSync(__dirname+'/../WebPage.html','utf8');
const start=src.indexOf('let sdDeleteBusy=false;');
const end=src.indexOf('async function refreshSdFiles(){',start);
assert(start>=0&&end>start,'missing delete functions');
const elements={sdAdminCode:{value:''},sdActionStatus:{textContent:''},'sd-result-ODL0042.CSV':{textContent:''}};
let confirmations=0,requests=0,responseCode=200,responseBody='{"ok":true,"deleted":1}',catalogBehavior='remove';
const ctx=vm.createContext({
  console, Error, Number, URLSearchParams,
  $:(key)=>elements[key]||null,
  confirm:()=>{confirmations++;return true;},
  fetch:async(uri,opt)=>{
    requests++;assert.strictEqual(uri,'/api/sd/delete');
    assert.strictEqual(opt.method,'POST');
    return {ok:responseCode===200,status:responseCode,text:async()=>responseBody};
  },
  sdStatusCache:{ready:1,logging:0,file:''},
  sdFileTableCache:[{name:'ODL0042.CSV'}],sdFileTableCheckedAt:1,sdStatusCheckedAt:1,
  loadSdFileDetails:async(force)=>{
    assert.strictEqual(force,true);
    ctx.sdFileTableCache=catalogBehavior==='remove'?[]:[{name:'ODL0042.CSV'}];
    return ctx.sdFileTableCache;
  },
  checkRecorderStatus:async()=>{}
});
vm.runInContext(src.slice(start,end),ctx);
(async()=>{
  // Missing admin key must fail BEFORE presenting confirmation.
  await vm.runInContext('deleteSdFile("ODL0042.CSV")',ctx);
  assert.strictEqual(confirmations,0);assert.strictEqual(requests,0);
  assert.match(elements.sdActionStatus.textContent,/Introduz primeiro/);
  // Firmware returns plain-text HTTP 403 rather than JSON; display useful message.
  elements.sdAdminCode.value='123456789012';responseCode=403;responseBody='Codigo invalido';
  await vm.runInContext('deleteSdFile("ODL0042.CSV")',ctx);
  assert.strictEqual(confirmations,1);assert.strictEqual(requests,1);
  assert.match(elements['sd-result-ODL0042.CSV'].textContent,/Código de administração incorreto/);
  // Successful deletion must be confirmed by catalog re-read.
  responseCode=200;responseBody='{"ok":true,"deleted":1,"failed":0}';catalogBehavior='remove';
  await vm.runInContext('deleteSdFile("ODL0042.CSV")',ctx);
  assert.strictEqual(requests,2);
  assert.match(elements.sdActionStatus.textContent,/Eliminado: ODL0042.CSV/);
  // If firmware reports success but file remains, do not lie.
  catalogBehavior='keep';
  await vm.runInContext('deleteSdFile("ODL0042.CSV")',ctx);
  assert.match(elements.sdActionStatus.textContent,/ainda aparece no catálogo/);
  // No card: prevent any destructive POST.
  ctx.sdStatusCache={ready:0,logging:0,file:''};
  const prevRequests=requests,prevConfirms=confirmations;
  await vm.runInContext('deleteSdFile("ODL0042.CSV")',ctx);
  assert.strictEqual(requests,prevRequests);assert.strictEqual(confirmations,prevConfirms);
  console.log('PASS RC5 delete UI: precheck, plain 403, confirmed success, catalogue mismatch, no-card guard');
})().catch(err=>{console.error(err);process.exit(1)});
