// Run with node traces-test.cjs after compilation. All tests use isolated worlds.
const fs=require('node:fs'), assert=require('node:assert/strict');
const wasm=new WebAssembly.Module(fs.readFileSync(process.argv[2]||__dirname+'/src/engine.wasm'));
function make(seed=1,n=1){
  const w=new WebAssembly.Instance(wasm).exports;
  w.init(seed,n);
  return w;
}
const state=w=>new Uint8Array(w.memory.buffer,w.ptr(),w.bytes());
const field=w=>new Float32Array(w.memory.buffer,w.ptr()+w.traces(),60*39*2);
const body=w=>new Float32Array(w.memory.buffer,w.ptr()+w.body(),w.stride()/4);
const center=10*60+10, band=60*39;

// A point source at the centre of a cell leaves a local trace in just one band.
for(const sign of [1,-1]){
  const w=make();
  body(w).set([315,315],16);
  new Float32Array(w.memory.buffer,w.ptr()+w.body()+w.calls(),4)[3]=sign*.8;
  w.advance(1);
  const t=field(w);
  assert.equal(t.filter(v=>v>1e-5).length,1);
  assert.ok(t[center+(sign<0?band:0)]>0);
}

// With no emitters, an impulse diffuses symmetrically, independently of
// the other band. Neither axis wraps at the boundary.
const blank=make();
const h=new Int32Array(blank.memory.buffer,blank.ptr(),14);
h[1]=0;h[13]=9999;
const t=field(blank);
t[center]=1;t[band]=1;
blank.advance(4);
for(const offset of [-1,1,60,-60])assert.equal(t[center+offset],Math.fround(.024));
assert.equal(t[center-60+1],0);
assert.equal(t[band+59],0);
assert.equal(t[band+38*60],0);
blank.advance(16*5-4);
const sum=x=>x.reduce((v,y)=>v+y,0);
for(const start of [0,band])assert.ok(Math.abs(sum(t.slice(start,start+band))-.5)<.01);
blank.advance(16*120);
assert.equal(sum(t),0);

// Compare otherwise identical brains with forward, remote and absent light.
function policy(seed,offset){
  const w=make(seed);
  body(w).set([315,315,0,0,85,0],16);
  if(offset!==null)field(w)[center+offset]=1;
  w.advance(1);
  return body(w).slice(56,60);
}
const reactions=[0,0,0,0];
for(let seed=1;seed<=48;seed++){
  const before=policy(seed,null);
  assert.deepEqual(before,policy(seed,20));
  const variations=[1-60,1+60,band+1-60,band+1+60].map(offset=>policy(seed,offset));
  for(let k=0;k<4;k++)if(variations[k].some((v,i)=>v!==before[i]))reactions[k]++;
}
assert.ok(reactions.every(n=>n>0));

// Replay from a nonempty state also checks that scratch is fully overwritten.
const w=make(107,30),copy=make(107,30);
w.advance(443);
assert.ok(sum(field(w))>0);
state(copy).set(state(w));
w.advance(16*120);copy.advance(16*120);
assert.equal(w.valid(),1);assert.deepEqual(state(w),state(copy));
for(const value of [NaN,-1,1.01,Infinity]){
  field(copy)[band]=value;assert.equal(copy.valid(),0);
}
console.log('Afterglow tests passed. Receptor responses in 48 first ticks:',reactions);
