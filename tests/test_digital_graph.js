/* Node.js regression tests for the browser's digital-edge presentation.
   No Arduino libraries or network required. */
const fs=require('fs');
const vm=require('vm');
const assert=require('assert');
const source=fs.readFileSync(__dirname+'/../WebPage.html','utf8');
function extract(name){
  const start=source.indexOf('function '+name+'(');
  assert(start>=0,'Missing '+name);
  let depth=0, opened=false;
  for(let i=source.indexOf('{',start);i<source.length;++i){
    if(source[i]==='{'){opened=true;++depth;}
    if(source[i]==='}' && --depth===0)return source.slice(start,i+1);
  }
  throw Error('Unclosed '+name);
}
const state={
 liveDigitalEvents:[],lastEventSequence:0,lastDigitalGeneration:null,
 lastDigitalDeviceNowMs:null,digitalEventGap:false,digitalEventGaps:[],eventsOverwritten:0,
 digitalInitialSamples:{6:null,7:null},
 digitalEvents:[],historyMode:false,importedMonitorMode:false,liveLayoutEpochMs:0,MAX_RECENT_LIVE_EDGES:12000,
 useExtendedLive:()=>false,updateDigitalEdgeInfo:()=>{},
 data:{ids:[7],rows:[]},statusData:{sampleMs:250,trigger:{state:0}},
 deviceNowMs:100000,offset:0,plotWindowMs:()=>100000,
 valueAt:(r,id)=>r[1],convert:(c,v)=>v,unit:()=>'',fmt:v=>String(v),
 axisTime:t=>String(t),formatDuration:t=>String(t),
 $:()=>null,cursorOne:null,cursorTwo:null
};
const context=vm.createContext(state);
vm.runInContext(extract('rememberDigitalBaselines')+'\n'+extract('mergeDigitalEvents')+'\n'+extract('drawPlot'),context);
const orange='#ff9900';
function render(edges,rows=[]){
  state.data={ids:[7],rows};
  state.digitalEvents=edges;
  const strokes=[];
  const current=[];
  const ctx={
    strokeStyle:'',fillStyle:'',lineWidth:1,font:'',textBaseline:'',textAlign:'',
    beginPath(){current.length=0;},moveTo(x,y){current.push(['M',x,y]);},
    lineTo(x,y){current.push(['L',x,y]);},
    stroke(){if(this.strokeStyle===orange)strokes.push(current.map(x=>x.slice()));},
    clearRect(){},fillText(){},setLineDash(){},save(){},restore(){},
  };
  const canvas={width:1120,height:360,getContext(){return ctx;}};
  state.deviceNowMs=100000;
  vm.runInContext('drawPlot(__canvas,[__selected],"lanes")',
    vm.createContext({...state,drawPlot:context.drawPlot,__canvas:canvas,
      __selected:{id:7,type:6,name:'D3',color:orange}}));
  return strokes[0]||[];
}
// Analog ring reset is NOT a digital stream reset.
context.mergeDigitalEvents({generation:1,deviceNowMs:100000,reset:true,
 events:[{seq:1,t:10000,id:7,level:1,us:0},{seq:2,t:11000,id:7,level:0,us:0}]},true);
context.mergeDigitalEvents({generation:1,deviceNowMs:101000,reset:true,
 events:[{seq:3,t:70000,id:6,level:1,us:0},{seq:4,t:71000,id:6,level:0,us:0}]},false);
assert.equal(state.liveDigitalEvents.length,4,'A pulse on D2 must preserve previous D3 edges');
assert.equal(state.liveDigitalEvents.filter(x=>x.id===7).length,2);
// Changing only the ANALOG record layout increments generation, but must
// not discard D2/D3 events already received by the browser.
context.mergeDigitalEvents({generation:2,deviceNowMs:102000,
 events:[{seq:5,t:90000,id:6,level:1,us:0}]},false);
assert.equal(state.liveDigitalEvents.length,5,
  'Analog generation change must preserve previously received digital edges');
// A real reset, reboot or D2/D3 configuration change is explicitly signalled.
context.mergeDigitalEvents({generation:3,deviceNowMs:103000,
 events:[{seq:6,t:91000,id:6,level:0,us:0}]},true);
assert.equal(state.liveDigitalEvents.length,1,
  'Explicit digital reset must still discard stale edges');
// If only a falling edge is known, do NOT paint the whole past ON.
const fall=render([{seq:8,t:30000,id:7,level:0,us:0}],[]);
assert(fall.length>0);
assert(fall[0][1]>92,'No fabricated ON level at left when first edge is falling');
// A pulse on the OTHER input must not change the D3 trace.
const rows=Array.from({length:101},(_,i)=>[i*1000,0]);
const base=[{seq:1,t:10000,id:7,level:1,us:0},{seq:2,t:10100,id:7,level:0,us:100}];
assert.deepEqual(render(base,rows),render(base.concat([
  {seq:3,t:80000,id:6,level:1,us:0},
  {seq:4,t:80050,id:6,level:0,us:0}]),rows),
  'New edges on D2 cannot rewrite D3 history');
// A known lost interval must create a visible gap, not an imaginary ON span.
state.digitalEventGaps=[{start:20000,end:30000}];
const withGap=render(base.concat([{seq:6,t:40000,id:7,level:0,us:0}]),rows);
assert(withGap.filter(p=>p[0]==='M').length>=2,'Missing edges must break the line');
state.digitalEventGaps=[];
console.log('PASS digital edge isolation, rolling history, unknown interval, initial state and explicit reset and analog-generation preservation');
// The FIRST rising edge must not erase already observed OFF readings.
const knownPulse=[{seq:1,t:25000,id:7,level:1,us:0},
                  {seq:2,t:30000,id:7,level:0,us:0}];
const knownOff=render(knownPulse,[[0,0],[10000,0],[20000,0],[35000,0]]);
assert.equal(knownOff[0][0],'M');
assert.equal(knownOff[0][1],92,'OFF baseline before first rising edge must remain visible');
// A bare rising edge without earlier samples cannot invent the past.
const onlyEdges=render(knownPulse,[]);
assert(onlyEdges[0][1]>92,'No extrapolation before first edge without data');
// Contradictory samples before the first rising edge are not trusted as
// baseline; the trace begins at the first trustworthy transition instead.
const contrary=render(knownPulse,[[0,1],[10000,1],[20000,1],[35000,1]]);
assert(contrary[0][1]>92,'Contradictory pre-edge samples must not rewrite the prior line');
assert.deepEqual(onlyEdges,contrary,'Contradictory prior data should not change the edge-driven portion');
// The corresponding falling edge can retain a HIGH baseline if actual
// observations before it were HIGH; without those samples it cannot.
const firstFall=[{seq:9,t:25000,id:7,level:0,us:0}];
const knownHigh=render(firstFall,[[0,1],[10000,1],[20000,1],[35000,0]]);
assert.equal(knownHigh[0][1],92,'Measured HIGH baseline preceding falling edge should remain');
console.log('PASS first edge preserves confirmed pre-event level; unknown and contradictions stay blank');

// Regression: the first known OFF sample remains available even after
// the tiny Arduino RAM ring has rotated out that sample.
state.data={ids:[7],rows:[]};
vm.runInContext('rememberDigitalBaselines({ids:[7],rows:[[1000,0],[2000,0]]},true)',context);
assert.equal(state.digitalInitialSamples[7].t,1000);
const retained=render(knownPulse,[]);
assert.equal(retained[0][0],'M');
assert(retained[0][1] > 92 && retained[0][1] < onlyEdges[0][1],
  'First sampled OFF state must survive later ADC-ring rotation');
// A real reset invalidates the remembered baseline.
vm.runInContext('rememberDigitalBaselines({ids:[],rows:[]},true)',context);
assert.equal(state.digitalInitialSamples[7],null);
// A known edge gap blocks use of the previously remembered baseline.
state.digitalInitialSamples[7]={t:1000,level:0};
state.digitalEventGaps=[{start:5000,end:15000}];
const afterGap=render([{seq:3,t:25000,id:7,level:1,us:0}],[]);
assert(afterGap.some(p=>p[0]==='M') &&
  afterGap.filter(p=>p[0]==='M').every(p=>p[1]>92),
  'Must not extend a sample across a lost-events interval');
state.digitalEventGaps=[];
console.log('PASS digital initial sample preserved through ADC ring rotation, reset and event gap');

// RC5g: analog layout changes create a NEW display epoch for all signals.
// A D3 pulse recorded before the epoch must not reappear in the new view.
state.liveLayoutEpochMs=40000;
const previousAndNew=[{seq:1,t:25000,id:7,level:1,us:0},
  {seq:2,t:30000,id:7,level:0,us:0},
  {seq:3,t:60000,id:7,level:1,us:0},
  {seq:4,t:65000,id:7,level:0,us:0}];
const epochRows=[[10000,0],[20000,0],[40000,0],[45000,0],[50000,0],[66000,0]];
const epochStroke=render(previousAndNew,epochRows);
assert(epochStroke.length>1,'Expected digital trace after new epoch');
assert(epochStroke.every(p=>p[1]>=92+(40000/100000)*(1120-92-19)-0.01),
  'RC5g must never draw old D3 pulses before a new analog layout epoch');
const noNewEdges=render(previousAndNew.slice(0,2),epochRows);
assert(noNewEdges.length>0 && noNewEdges.every(p=>p[1]>=92+(40000/100000)*(1120-92-19)-0.01),
  'RC5g known OFF level should start at or after new epoch');
state.liveLayoutEpochMs=0;
console.log('PASS RC5g shared presentation epoch: analog+digital restart together');
