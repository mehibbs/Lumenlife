// Compare the complete native and WebAssembly state in memory, including
// each weight, hidden activation, experience tape, RNG state and event.
const fs=require('fs'),path=require('path'),cp=require('child_process'),assert=require('assert/strict');
const exec=process.argv[3]||path.resolve(__dirname,'../Intermediate/Native/Check.exe');
const moduleFile=process.argv[2]||path.join(__dirname,'engine-3.wasm');
const wasm=new WebAssembly.Module(fs.readFileSync(moduleFile));
const ticks=[0,1,6,7,96,701,1500,2880,3404,3452,3500,3600,8480,9600,19200];
const seeds=[306,101,91,304,1,1524,4846,4294967295];
let pass=0;
for(const seed of seeds){
 const a=new WebAssembly.Instance(wasm).exports;
 a.init(seed,30);
 const bytes=Buffer.from(a.memory.buffer,a.ptr(),a.bytes());
 const state=cp.execFileSync(exec,[seed,...ticks].map(String),{maxBuffer:bytes.length*ticks.length+2048});
 assert.equal(state.length,bytes.length*ticks.length);
 let from=0;
 for(const [i,t] of ticks.entries()){
    a.advance(t-from);from=t;
    const native=state.subarray(i*bytes.length,(i+1)*bytes.length);
    if(!bytes.equals(native)){
      const pos=bytes.findIndex((v,j)=>v!==native[j]);
      const slot=Math.floor((pos-a.body())/a.stride());
      const local=pos-a.body()-slot*a.stride();
      console.error({seed,t,pos,slot,local,reference:bytes.subarray(pos,pos+16).toString('hex'),actual:native.subarray(pos,pos+16).toString('hex')});
      process.exitCode=1;break;
    }
    pass++;
    if(seed===306&&t===3500){
       assert.equal(native.readInt32LE(48),3500);
       let hash=2166136261;
       for(const v of native)hash=Math.imul(hash^v,16777619);
       assert.equal(hash>>>0,883618809);
    }
 }
}
console.log(pass+' / '+seeds.length*ticks.length+' complete native snapshots equal the WebAssembly engine.');
