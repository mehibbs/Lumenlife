// Streaming reinforcement test against the same C algorithm as the live game.
// Build neural/probe.wasm using neural/build-probe.ps1 before running.
'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const api=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(path.join(__dirname,'probe.wasm')))).exports;
const body=api.ptr()+api.body(),mem=api.memory.buffer;
const f=(offset,len)=>new Float32Array(mem,body+offset,len);
const pref=f(56*4,4),metrics=f(api.neural(),6);
const hidden=f(api.hidden(),420),sensors=f(api.experience(),4*42);

// Compare the implementation's policy-independent memory derivative with
// numerical finite differences. This checks every sensory and recurrent
// edge, including the carry path through the leaky hidden unit.
function testGradient(){
  api.init(88,1);
  for(let i=0;i<7;i++)api.trial(7,-1,.4+i/20,0);
  const analytic=new Float32Array(mem,api.gradient(),420);
  const w=Array.from(hidden);
  function probe(){
    let m=sensors.slice(3*42+32);
    for(let d=3;d>=0;d--){
      const v=[...sensors.slice(42*d,42*d+32),...m];
      m=Array.from(m,(prev,j)=>{
        let z=0;for(let i=0;i<42;i++)z+=v[i]*w[42*j+i];
        return prev+(.18+.055*j)*(z/Math.sqrt(1+z*z)-prev);
      });
    }
    return m.reduce((sum,x,j)=>sum+x*(j-4.5)*.13,0);
  }
  let max=0,n=0;
  for(let i=0;i<w.length;i++){
    const save=w[i],eps=1e-5;
    w[i]=save-eps;const lo=probe();
    w[i]=save+eps;const hi=probe();w[i]=save;
    const numerical=(hi-lo)/(2*eps);
    if(Math.abs(numerical)>1e-7)n++;
    max=Math.max(max,Math.abs(analytic[i]-numerical));
  }
  console.log('Four-step recurrent gradient', {nonzero:n,maxError:max});
  assert(max<1e-6&&n===420);
}

// In this isolated task the world supplies arbitrary signs, a channel and
// delayed scalar energy as the only feedback. The actor never sees a target.
// Both polarities use identical genes, cues and exploration draws. Alternating
// the required polarity cancels any inherited turn bias in the aggregate.
function run(seed,sign,frozen,gap,delay,trials,scale){
  api.init(seed,1);
  let rng=(seed^0x53d2452)>>>0;
  const cue=()=>{rng^=rng<<13;rng^=rng>>>17;rng^=rng<<5;return rng>0?1:-1};
  const rewards=Array(delay+1).fill(0);
  const channel=2+seed%30;
  function next(value){
    const action=api.trial(frozen,channel,value,rewards.shift());
    rewards.push(0);return action;
  }
  let sum=0,positive=0,samples=0,actual=0;
  for(let t=0;t<trials;t++){
    const c=cue(),goal=c*sign;
    let y=next(c);
    for(let d=0;d<gap;d++)y=next(0);
    rewards[delay]=scale*goal*y;
    if(t>=Math.floor(trials*.75)){
      sum+=goal*pref[0];
      positive+=goal*pref[0]>0;
      actual+=goal*y>0;
      samples++;
    }
  }
  if(frozen&1)assert.equal(metrics[4],0);else assert(metrics[4]>0);
  if(frozen&2)assert.equal(metrics[3],0);else assert(metrics[3]>0);
  assert.equal(api.valid(),1);
  return [sum/samples,positive/samples,actual/samples];
}
function mean(v){return v.reduce((a,b)=>a+b,0)/v.length}
function assay(gap,delay,trials,scale,seeds){
  const rows=[];
  for(const frozen of [7,1,2,0]){
    const effects=[],hit=[],actual=[];
    for(let seed=1;seed<=seeds;seed++){
      const a=run(seed,1,frozen,gap,delay,trials,scale);
      const b=run(seed,-1,frozen,gap,delay,trials,scale);
      effects.push((a[0]+b[0])*.5);
      hit.push((a[1]+b[1])*.5);
      actual.push((a[2]+b[2])*.5);
    }
    const effect=mean(effects);
    const se=Math.sqrt(mean(effects.map(x=>(x-effect)**2))/(seeds-1));
    rows.push({mode:({7:'Frozen',1:'Hidden + critic',2:'Readout + critic',0:'All'})[frozen],
      alignment:+effect.toFixed(5),se:+se.toFixed(5),alignedPct:+(100*mean(hit)).toFixed(2),
      actionPct:+(100*mean(actual)).toFixed(2)});
  }
  console.log({gap,delay,trials,scale,seeds});console.table(rows);
  assert.equal(rows[0].alignment,0);
  // The hidden matrix can change decisions even with all actor readout
  // weights frozen. These checks do not assume a win over readout-only.
  for(const i of [1,2,3])assert(rows[i].alignment>3*rows[i].se);
  return rows;
}
testGradient();
assay(0,2,480,11,64);
assay(1,0,240,11,64);
