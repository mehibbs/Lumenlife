// Run with Node 18+ against the exact .wasm shipped in the game. This test
// does not use the test-only controller probe or any renderer state.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const wasm=new WebAssembly.Module(fs.readFileSync(path.join(__dirname,'../src/engine.wasm')));
const start=(seed=304,n=30)=>{const api=new WebAssembly.Instance(wasm).exports;api.init(seed,n);return api};
const data=w=>new Uint8Array(w.memory.buffer,w.ptr(),w.bytes());
const header=w=>new Int32Array(w.memory.buffer,w.ptr(),16);
const event=(w,i)=>new Int32Array(w.memory.buffer,w.ptr()+w.events()+(i%384)*36,7);
function body(w,i){
  const addr=w.ptr()+w.body()+i*w.stride(),buf=w.memory.buffer;
  const n=new Int32Array(buf,addr,w.stride()/4),f=new Float32Array(buf,addr,w.stride()/4);
  const at=(off,len)=>new Float32Array(buf,addr+off,len);
  return {n,f,now:at(w.hidden(),420),birth:at(w.bornHidden(),420),stats:at(w.neural(),6),
    policy:at(w.policy(),168),base:at(w.policy()-168*4,168),x:at(w.experience(),42),
    h:at(w.memoryState(),10),get think(){return n[w.think()/4]}};
}
function find(w,id){
  for(let i=0;i<header(w)[1];i++){const a=body(w,i);if(a.n[0]===id)return a;}
}
const close=(a,b,eps=2e-6)=>assert(Math.abs(a-b)<eps,[a,b].join(' ≠ '));
const sat=z=>z/Math.sqrt(1+z*z);
function predict(x,hid,head){
  function dot(w,j,x){let s=0;for(let i=0;i<42;i++)s+=w[j*42+i]*x[i];return s}
  const a=Array.from(x);
  for(let j=0;j<10;j++)a[32+j]+=(.18+.055*j)*(sat(dot(hid,j,x))-a[32+j]);
  return {memory:a.slice(32),means:Array.from({length:4},(_,k)=>sat(dot(head,k,a)))};
}
function dist(a,b,which=()=>true){
  let sum=0;for(let i=0;i<a.length;i++)if(which(i%42))sum+=Math.abs(a[i]-b[i]);return sum;
}
assert(!Object.hasOwn(start(),'trial'),'test exports must stay out of the game');

// Counterfactual twins. The only changed input is a scalar energy return,
// invisible to sensory receptors. The PRNG, memory and sensory values match.
{
  const w=start(),twin=start();w.advance(18);data(twin).set(data(w));
  const a=find(w,1),b=find(twin,1);
  b.f[25]+=5;
  const dt=a.think-header(w)[0];w.advance(dt);twin.advance(dt);
  assert.equal(header(w)[14],header(twin)[14]);
  assert.deepEqual(a.x,b.x);assert.deepEqual(a.birth,b.birth);
  assert.deepEqual(a.f.slice(50,54),b.f.slice(50,54));
  close(b.stats[1]-a.stats[1],5);
  const sensory=dist(a.now,b.now,i=>i<32),recurrent=dist(a.now,b.now,i=>i>=32);
  assert(sensory>1e-5&&recurrent>1e-5);
  const isolated=dist(predict(a.x,a.now,a.policy).means,predict(a.x,b.now,a.policy).means);
  assert(isolated>1e-6);
  console.log('Matched observations, reward +5',{sensory,recurrent,isolated});
  b.now[17]=NaN;assert.equal(twin.valid(),0);
}

// Alter one learned hidden-to-hidden weight immediately before birth.
// Offspring receive a portion of that change. Last memories and signal
// history stay with the parent. Compare identical mutation draws.
{
  const w=start(),twin=start();
  let proven=false;
  for(let i=0;i<2500&&!proven;i++){
    const log=header(w)[11];
    if(i%16===0)data(twin).set(data(w)); // recover at most 15 steps below
    w.advance(1);
    for(let e=log;e<header(w)[11];e++){
      const [tick,type,id,,pid]=event(w,e);if(type!==2)continue;
      twin.advance(tick-1-header(twin)[0]);
      const p=find(twin,pid),a=find(w,id);
      if(!p||!a||p.think<=tick)continue;
      const j=32;
      const delta=p.now[j]<0?.1:-.1;
      p.now[j]+=delta;twin.advance(1);
      const b=find(twin,id);
      assert.equal(header(w)[14],header(twin)[14]);
      assert.deepEqual(a.base,b.base);
      const transfer=(b.birth[j]-a.birth[j])/delta;
      close(transfer,.986*.52);
      assert.equal(a.stats[0],0);assert(a.stats[5]>0);
      assert(a.h.every(x=>x===0)&&a.x.every(x=>x===0));
      console.log('Controlled hidden inheritance',{tick,pid,id,transfer});
      proven=true;break;
    }
  }
  assert(proven);
}

// Quantify how much a real decision would differ with only its hidden
// matrix reset. No edited parameters are written to these playing worlds.
{
  const w=start(),copy=start();
  let total=0,count=0,drift=0,changed=0;
  for(const seed of [1,17,91,304,1524,3204,4846,8128]){
    w.init(seed,30);copy.init(seed,30);
    for(let sample=0;sample<24;sample++){
      w.advance(16*20);assert.equal(w.valid(),1);
      for(let i=0;i<header(w)[1];i++){
        const a=body(w,i);if(a.stats[0]<2)continue;
        const current=predict(a.x,a.now,a.policy),prior=predict(a.x,a.birth,a.base);
        for(let j=0;j<10;j++)close(a.h[j],current.memory[j]);
        for(let k=0;k<4;k++){close(a.f[56+k],current.means[k]);close(a.f[50+k],prior.means[k]);}
        close(dist(a.now,a.birth),a.stats[3],.0002);
        close(dist(a.policy,a.base),a.stats[4],.0002);
        const effect=dist(current.means,predict(a.x,a.birth,a.policy).means)/4;
        if(effect>1e-5)changed++;
        drift+=dist(a.now,a.birth,i=>i>=32)/100;
        total+=effect;count++;
      }
    }
    data(copy).set(data(w));w.advance(537);copy.advance(96);copy.advance(441);
    assert.deepEqual(data(w),data(copy));
  }
  assert(count>500&&changed/count>.80&&total/count>.001);
  console.log('Live neural checks',{count,changed,meanHiddenEffect:total/count,meanRecurrentDrift:drift/count});
}
