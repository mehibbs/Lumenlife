// Node-only diagnostic. Build the current engine before running this file.
const fs=require('node:fs'),assert=require('node:assert/strict');
const mod=new WebAssembly.Module(fs.readFileSync(process.argv[2]||__dirname+'/src/engine.wasm'));
const init=(count=30)=>{const w=new WebAssembly.Instance(mod).exports;w.init(91,count);return w};
const header=w=>new Int32Array(w.memory.buffer,w.ptr(),16);
const bytes=w=>new Uint8Array(w.memory.buffer,w.ptr(),w.bytes());
const field=w=>new Float32Array(w.memory.buffer,w.ptr()+w.fertility(),96);
const HZ=16;

// Light changes only after the crossing and its cinematic handover.
const w=init(),copy=init(),h=header(w);
w.advance(HZ*180);
while(h[12]===0&&h[0]<500*HZ)w.advance(1);
assert.ok(h[12]>0);
w.advance(HZ*12);
assert.equal(w.daylight(),1);
for(let i=0;i<360*HZ;i++){
  const expected=.115+.885*(.5+.5*Math.cos(i*Math.PI*2/(HZ*360)));
  assert.ok(Math.abs(w.daylight()-expected)<.000001);
  if(i===170*HZ){
    bytes(copy).set(bytes(w));
    assert.equal(copy.daylight(),w.daylight());
  }
  w.advance(1);
}
assert.equal(w.daylight(),1);
copy.advance(190*HZ);
assert.deepEqual(bytes(w),bytes(copy));

// Two isolated founders see the same world at the same tick. Moving only
// the first landing timestamp gives one world daylight and one midnight.
function probe(midnight,distance=137,pulse=1){
  const a=init(2),k=header(a);
  k[0]=500*HZ-1;k[12]=(500-12-(midnight?180:0))*HZ;
  new Int32Array(a.memory.buffer,a.ptr()+a.lights(),4*320).fill(0);
  field(a).fill(.5);
  const body=i=>new Float32Array(a.memory.buffer,a.ptr()+a.body()+a.stride()*i,62);
  for(let i=0;i<2;i++){
    new Int32Array(a.memory.buffer,body(i).byteOffset,5)[4]=k[0]-1;
    body(i).set([300+distance*i,300],16);
    body(i)[33]=0; // Minimum sight radius 132, daylight signal radius 120.
  }
  new Float32Array(a.memory.buffer,body(1).byteOffset+a.calls(),4)[3]=pulse;
  a.advance(1);
  return {policy:body(0).slice(56,60),growth:field(a).slice()};
}
const day=probe(false),night=probe(true);
assert.deepEqual(day.policy,probe(false,137,-1).policy);
assert.notDeepEqual(night.policy,probe(true,137,-1).policy);
assert.deepEqual(probe(true,151,1).policy,probe(true,151,-1).policy);
assert.ok(night.growth.some((v,i)=>v>day.growth[i]));
assert.ok(night.growth.some((v,i)=>v<day.growth[i]));
assert.ok(night.growth.every(v=>v>=0&&v<=1));
console.log('Passed daylight clock, midnight restore, food redistribution and both-band range tests.');
