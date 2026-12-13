// End-to-end fixed-step engine benchmark, including encounters, light,
// nutrients, births, neural inference and learning. Excludes rendering,
// JS history copies and WebView IPC. Run with Node 18+ on an idle host.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const moduleOf=name=>new WebAssembly.Module(fs.readFileSync(path.join(__dirname,'../src',name+'.wasm')));
function start(name){
  const api=new WebAssembly.Instance(moduleOf(name)).exports;
  return {api,h:new Int32Array(api.memory.buffer,api.ptr(),16)};
}
const runs=[start('v2'),start('engine')];
for(const {api} of runs){api.init(19,64);api.advance(2400)}
const quantile=(array,q)=>[...array].sort((a,b)=>a-b)[Math.floor((array.length-1)*q)];
const table=[];
for(const founders of [30,128,256]){
  const metrics=runs.map(()=>({times:[],blocks:[],survivors:[]}));
  for(let seed=1;seed<=10;seed++)for(let j=0;j<2;j++){
    const idx=(seed+j)%2,{api,h}=runs[idx],m=metrics[idx];
    api.init(seed,founders);
    const t0=performance.now();
    for(let k=0;k<15;k++){
      const begin=performance.now();api.advance(16);
      m.blocks.push(performance.now()-begin);
    }
    m.times.push(performance.now()-t0);m.survivors.push(h[1]);assert(api.valid());
  }
  metrics.forEach((m,i)=>table.push({version:i?'3.0':'2.1',founders,
    bytes:runs[i].api.bytes(),medianAlive:quantile(m.survivors,.5),
    medianRealtimeX:Math.round(15000/quantile(m.times,.5)),
    p95msPerSecond:quantile(m.blocks,.95).toFixed(3)}));
}
console.log('Node',process.version,process.platform,process.arch);
console.table(table);
