// Run with node signals-test.cjs after compiling the engine.
const fs = require('node:fs'), assert = require('node:assert/strict');
const mod = new WebAssembly.Module(fs.readFileSync(__dirname+'/src/engine.wasm'));
function start(seed,n) {
  const w = new WebAssembly.Instance(mod).exports;
  w.init(seed,n);
  return w;
}
const base=(w,i)=>w.ptr()+w.body()+i*w.stride();
const calls=(w,i)=>new Float32Array(w.memory.buffer,base(w,i)+w.calls(),4);
const body=(w,i)=>new Float32Array(w.memory.buffer,base(w,i),62);

// Compare receivers with matched food, position, genes and PRNG state. Swapping
// signs keeps the sender's energy cost the same. The effect should be local.
function probe(seed,pulse,distance){
  const w=start(seed,2);
  body(w,0).set([300,300],16);
  body(w,1).set([300+distance,300],16);
  // Freeze the emitter's next decision so only the receiver can change its controls.
  new Int32Array(w.memory.buffer,base(w,1)+w.calls()-15*4,1)[0]=16;
  calls(w,1)[3]=pulse;
  w.advance(1);
  return {policy:body(w,0).slice(56,62),energy:body(w,1)[20]};
}
let responses=0;
for(let seed=1;seed<=32;seed++){
  const a=probe(seed,1,56),b=probe(seed,-1,56);
  assert.equal(a.energy,b.energy);
  assert.ok(a.energy<probe(seed,0,56).energy);
  assert.deepEqual(probe(seed,1,500).policy,probe(seed,-1,500).policy);
  if(a.policy.some((p,i)=>p!==b.policy[i]))responses++;
}
assert.ok(responses>0,'No receiver responded to a nearby pulse');

const w=start(1524,60),known=new Map();
let births=0,positive=0,negative=0;
for(let t=0;t<180;t++){
  const n=new Int32Array(w.memory.buffer,w.ptr(),2)[1];
  for(let i=0;i<n;i++){
    const [id,parent]=new Int32Array(w.memory.buffer,base(w,i),2);
    const p=calls(w,i);
    assert.ok(p.every(x=>x>=-1 && x<=1));
    if(!known.has(id)){
      if(parent){
        const old=known.get(parent);
        assert.ok(old && old.every((x,k)=>Math.abs(x-p[k])<=.13501));
        births++;
      }
      known.set(id,p.slice(0,3));
    }
    positive+=p[3]>.1; negative+=p[3]<-.1;
  }
  w.advance(16);
}
assert.ok(births && positive && negative);
console.log('Signals passed',{responses,births,positive,negative});
