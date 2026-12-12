const {readFileSync}=require('fs'),path=require('path'),assert=require('assert/strict');
const moduleW=new WebAssembly.Module(readFileSync(path.resolve(__dirname,'../src/engine.wasm')));
const seed=304;
function start(){const w=new WebAssembly.Instance(moduleW).exports;w.init(seed,30);return w}
function state(w){return new Uint8Array(w.memory.buffer,w.ptr(),w.bytes())}
function info(w){return new Int32Array(w.memory.buffer,w.ptr(),16)}
function records(w,n){
 let ret=[],l=info(w)[11];
 for(let i=n;i<l;i++)ret.push(new Int32Array(w.memory.buffer,w.ptr()+w.events()+36*(i%384),7));
 return ret;
}
function locate(w,id){
 for(let i=0;i<info(w)[1];i++){
   const p=w.ptr()+w.body()+i*w.stride();
   if(new Int32Array(w.memory.buffer,p,1)[0]!==id)continue;
   const u=new Int32Array(w.memory.buffer,p,w.stride()/4),v=new Float32Array(w.memory.buffer,p,w.stride()/4);
   const motor=w.motors()/4,brain=motor-2*w.features()-10-2*4*w.features();
   return {u,v,offs:brain,birth:brain-4*w.features(),shown:motor+4,think:motor+8};
 }
}
// Engine ABI for this test: 32 sensors plus 10 hidden memory features per
// motor channel. Offsets are deduced from the exported motor array location.
// Mutations below happen only inside independent throwaway test instances.
// In the first comparison, adjust only the observed energetic reward.
{
  const original=start(), control=start();
  original.advance(18);
  state(control).set(state(original));
  let a=locate(original,1),b=locate(control,1);
  b.v[25]+=5;
  const dt=a.u[a.think]-info(original)[0];
  original.advance(dt);control.advance(dt);
  assert.equal(info(original)[14],info(control)[14]);
  assert(Math.abs(a.v[56]-b.v[56])>.000001);
  assert.equal(a.v[50],b.v[50]);
  console.log('Only experienced energy reward varied', {tick:info(original)[0], learned:a.v[56], control:b.v[56], birth:a.v[50]});
}
const w=start(),clone=start(),temp=start(),wbuf=state(w),cbuf=state(clone),tbuf=state(temp);
let taught=new Set(),contact=false,genetics=false;
for(let i=0;i<12000;i++){
 cbuf.set(wbuf);let n=info(w)[11];w.advance(1);
 for(let [tick,type,a,ca,b] of records(w,n)){
   if(type===6){
      const student=locate(w,a);if(!student ||!student.u[1] ||student.u[1]===b)continue;
      taught.add(a);
      if(contact)continue;
      tbuf.set(cbuf);
      let teacher=locate(temp,b);
      const j=teacher.shown, orig=teacher.v[j];teacher.v[j]=orig>.01?-.9:.9;
      temp.advance(1);
      const alt=locate(temp,a);assert(alt);
      assert.equal(info(w)[14],info(temp)[14]);
      assert(Math.abs(student.v[56]-alt.v[56])>.000001);
      console.log('Same sensory inputs and exploration, only observed turn varied', {tick,student:a,mentor:b,parent:student.u[1],orig,alternative:teacher.v[j],response:student.v[56],control:alt.v[56]});
      contact=true;
   }
   if(type===2 && taught.has(b) && !genetics){
      tbuf.set(cbuf);
      const parent=locate(temp,b),actual=locate(w,a);if(!parent||!actual||parent.u[parent.think]<=tick)continue;
      const coeff=parent.offs,delta=parent.v[coeff]>0?-.1:.1;
      parent.v[coeff]+=delta;
      temp.advance(1);
      const control=locate(temp,a);if(!control)continue;
      assert.equal(info(w)[14],info(temp)[14]);
      const ratio=(control.v[control.birth]-actual.v[actual.birth])/delta;
      assert(Math.abs(ratio-.97*.68)<.00001);
      console.log('Same mutation draw, only parent learned turn bias varied', {tick,parent:b,offspring:a,ratio});
      genetics=true;
   }
 }
 if(contact && genetics)break;
}
assert(contact&&genetics);


