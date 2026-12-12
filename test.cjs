const fs=require('fs'), assert=require('assert/strict');
const wasm = new WebAssembly.Module(fs.readFileSync(__dirname+'/src/engine.wasm'));
const open=()=>new WebAssembly.Instance(wasm).exports;
let w=open();
const state = w=>new Uint8Array(w.memory.buffer,w.ptr(),w.bytes());
function info(w){
 const h=new Int32Array(w.memory.buffer,w.ptr(),16);
 const clans=[0,0,0,0,0];let shore=0,diff=0;
 for(let i=0;i<h[1];i++){
   let p=w.ptr()+w.body()+i*w.stride();
   let b=new Int32Array(w.memory.buffer,p,65);
   clans[b[2]]++;shore+=!!b[14];
   const f=new Float32Array(w.memory.buffer,p,65);
   for(let k=0;k<4;k++)diff+=Math.abs(f[50+k]-f[56+k]);
 }
 if(h[0]===480)assert.ok(diff>.001,'No learned response shift');
 return [h[0]/16,h[1],h[10],...h.slice(4,10),clans.join('/'),(diff/(4*(h[1]||1))).toFixed(3),shore,h[3]].join('\t');
}
console.log('bytes',w.bytes(),w.stride());
for(let seed of [1524,3204,4846]){
 w.init(seed,30);
 console.log('sec pop gen births deaths pairs raids gifts lessons | clans | Δpolicy | ashore | epoch');
 let t=performance.now();
 for(let i=0;i<=60;i++){
   if(i) w.advance(30*16);
   assert.equal(w.valid(),1);
   if(i<=4||i%10===0) console.log(info(w));
 }
 console.log('1800 simulation seconds in '+(performance.now()-t).toFixed(1)+' ms');
}
let clone=open();clone.init(4846,30);
state(clone).set(state(w));
w.advance(800);clone.advance(800);assert.deepEqual(state(w),state(clone));console.log('Resume deterministic');
for(let size of [60,128,256]){
 let t=performance.now();
 for(let i=1;i<=10;i++){w.init(i,size);w.advance(16*15)}
 let dur=performance.now()-t;
 console.log(size,'founders, 10 x 15 s,',dur.toFixed(2),'ms,',(150000/dur).toFixed(2)+'x realtime, engine only');
}
