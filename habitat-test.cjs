// Run with node habitat-test.cjs after compiling the integrated engine.
const fs = require('node:fs');
const assert = require('node:assert/strict');
const wasm = new WebAssembly.Module(fs.readFileSync(process.argv[2] || __dirname+'/src/engine.wasm'));
const make = n => {
  const w = new WebAssembly.Instance(wasm).exports;
  w.init(6194,n);
  return w;
};
const field = w => new Float32Array(w.memory.buffer,w.ptr()+w.fertility(),96);
const bytes = w => new Uint8Array(w.memory.buffer,w.ptr(),w.bytes());
const total = w => field(w).reduce((x,y)=>x+y,0);

// Put a solo light or a shared core between the required number of founders.
// One tick is short enough to exclude the one-second recovery pass.
for (const [type, cost] of [[1,.12],[2,.28]]) {
  const w=make(type);
  const lights=new Int32Array(w.memory.buffer,w.ptr()+w.lights(),4*320);
  const coords=new Float32Array(lights.buffer,lights.byteOffset,lights.length);
  lights.fill(0);
  field(w).fill(.9);
  coords[0]=720;coords[1]=468;lights[2]=type;
  for(let i=0;i<type;i++){
    const a=new Float32Array(w.memory.buffer,w.ptr()+w.body()+i*w.stride(),18);
    a[16]=720+(type===1?0:i?10:-10);a[17]=468;
  }
  const start=total(w);
  w.advance(1);
  assert.equal(lights[2],0);
  assert.ok(Math.abs(start-total(w)-cost)<1e-5);
  assert.equal(field(w)[0],Math.fround(.9));
}
const w=make(60), copy=make(60);
let prev=field(w).slice();
for (let j=0;j<30;j++) {
  w.advance(16*10);
  assert.equal(w.valid(),1);
  assert.ok(field(w).every(f=>f>=0&&f<=1));
  assert.ok(field(w).some((f,i)=>Math.abs(f-prev[i])>.01));
  prev=field(w).slice();
}
bytes(copy).set(bytes(w));
w.advance(16*120);copy.advance(16*120);
assert.deepEqual(bytes(w),bytes(copy));
field(copy)[0]=NaN;
assert.equal(copy.valid(),0);
console.log('Passed local depletion, moving sources, replay continuity and field validation.');
