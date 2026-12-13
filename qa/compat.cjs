// Run with Node 18+ from an unpacked 3.0 source release. No build required.
'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const read=f=>fs.readFileSync(__dirname+'/../'+f);
const code=f=>read('src/'+f+'.wasm').toString('base64');
vm.runInThisContext(['random','names','evolution','mind'].map(f=>read('src/'+f+'.js').toString()).join('\n')
  .replace('WASM_BASE64',code('engine')).replace('SHORE_BYTES',code('v2')).replace('LEGACY_BYTES',code('v1')));
const state=api=>new Uint8Array(api.memory.buffer,api.ptr(),api.bytes());
const same=(a,b,what)=>assert(Buffer.from(a).equals(Buffer.from(b)),what);
const open=(name,seed)=>{
  const api=new WebAssembly.Instance(new WebAssembly.Module(read('src/'+name+'.wasm'))).exports;
  api.init(seed,30);
  return api;
};
function oldFixture(){
  // A full-sized 2.1 save is mostly empty slots. Rebuild the first frame
  // with its original binary and compare against the 2.1 writer's hashes.
  // The frame includes one early bloom. A further six operations follow,
  // including two on the same tick. Metadata here was captured in 2.1.
  const w=open('v2',91);
  w.advance(209);assert(w.influence(1,44.3434,700));w.advance(1440-209);
  assert.equal(check(state(w)),3447176160);
  return {format:'lumen-2',schema:4170231756,seed:91,name:'Opal Paired',tick:6454,first:1440,
    origin:Buffer.from(state(w)).toString('base64'),checksum:3447176160,last:3084174958,
    scores:{since:0,sea:{score:67,t:1440},shore:null},
    ops:[[3502,2,1000,555.99],[3600,1,465,250],[3600,3,900,219],[5220,1,1700,1100],
      [5585,2,1190.221,18],[6104,3,855,101]]};
}
function oldReader(data,version){
  const api=open(version,data.seed),bytes=state(api);
  bytes.set(Buffer.from(data.origin,'base64'));
  assert.equal(check(bytes),data.checksum);assert(api.valid());
  let prev=data.first;
  for(const [at,kind,x,y] of data.ops||[]){
    api.advance(at-prev);assert(api.influence(kind,x,y));prev=at;
  }
  api.advance(data.tick-prev);assert.equal(check(bytes),data.last);assert(api.valid());
  return api;
}
function roundTrip(t,at=t.live){
  for(const local of [false,true]){
    const saved=t.pack(at,local);
    assert.equal(saved.format,'lumen-3');
    const copy=Timeline.unpack(local?structuredClone(saved):JSON.parse(JSON.stringify(saved)));
    same(copy.live.data,at.data,'saved simulation bytes');
    assert.deepEqual(copy.history.at(at.tick),t.history.at(at.tick));
    assert.deepEqual(copy.flourishing().records,t.flourishing(at.tick).records);
    const expected=open('engine',t.seed);state(expected).set(at.data);expected.advance(91);
    copy.advance(14);copy.advance(77);
    same(state(expected),copy.live.data,'resumed with same RNG and recurrent state');
  }
}
function verifyMigration(data,version){
  const old=oldReader(data,version),bytes=state(old),t=Timeline.unpack(data);
  const w=t.live,api=w.api;
  assert(t.upgraded);assert.equal(w.tick,data.tick);assert.equal(t.first,w.tick);
  same(w.data.subarray(0,api.body()),bytes.subarray(0,old.body()),'world header');
  for(let i=0;i<w.count;i++){
    const from=old.body()+old.stride()*i,now=api.body()+api.stride()*i;
    // v1 upgrades stance, ancestor and walking fields. Compare all bytes
    // from the neural block on. v2 preserves the entire historical slot.
    const off=version==='v1'?api.hidden():0;
    same(w.data.subarray(now+off,now+old.stride()),bytes.subarray(from+off,from+old.stride()),'slot '+i);
    const mind=w.slots[i].mind;
    assert.deepEqual(mind.hidden,mind.born);
    assert(mind.stats.every(v=>v===0)&&mind.inputs.every(v=>v===0));
  }
  same(w.data.subarray(api.lights(),api.lights()+bytes.length-old.lights()),bytes.subarray(old.lights()),'ecology');
  if(version==='v1')assert.equal(w.energyStock[0],3);
  assert.throws(()=>Timeline.unpack({...data,last:data.last^1}));
  if(data.name==='Opal Paired'){
    assert.equal(w.count,19);assert.equal(w.h[12],3323);
    assert.deepEqual(t.flourishing().records,{since:0,sea:{score:68,t:2704},shore:{score:74,t:6304}});
    assert.throws(()=>Timeline.unpack({...data,ops:data.ops.slice(1)}));
  }
  roundTrip(t);t.advance(115);
  assert(w.life.some(a=>a.mind.stats[3]>0&&a.mind.stats[4]>0));
  roundTrip(t);
  console.log(version,data.name,'saved tick',data.tick,'verified');
}
verifyMigration(JSON.parse(read('examples/First-Edition.lumen')),'v1');
verifyMigration(oldFixture(),'v2');
for(const file of process.argv.slice(2))verifyMigration(JSON.parse(fs.readFileSync(file)),'v2');

// Reuse the same replay engine across population changes, all the way
// to an empty world. Inactive slots are included in the exact comparison.
const dest=new Engine(127),source=new Engine(127);
for(const count of [256,2,136,9,1,255,30,0,30]){
  source.api.init(127,count||1);
  if(!count){source.slots[0].f[20]=-1000;source.advance(1);assert.equal(source.count,0)}
  const bytes=source.snapshot();
  assert.equal(bytes.length,source.data.length-(256-count)*source.api.stride());
  dest.load(bytes);same(dest.data,source.data,'compact replay at n='+count);
  source.advance(81);dest.advance(81);
  same(dest.data,source.data,'post-load advance at n='+count);
}
const t=new Timeline(306,'Archive');
t.advance(3199);assert(t.cast(1,250,910));
t.advance(1);assert(t.cast(2,228,977));assert(t.cast(3,488,80));
t.advance(2295);assert(t.cast(1,445,559));t.advance(61);
const live=t.live.copy();roundTrip(t);
for(const at of [t.first,3199,3200,3201,5483,5400,5520]){
  t.seek(at);assert(t.isPast);assert.equal(t.view.tick,at);
  const past=t.view.copy();roundTrip(t,t.view);
  const a=t.view.life.find(b=>b.mind.stats[0]>4);assert(a);
  const rows=new NeuralTape(t,a.id).rows;
  assert(rows.length>=1&&rows.length<=48);
  const ref=Timeline.unpack(t.pack());
  for(const row of rows){
    const now=NeuralTape.response(row),birth=NeuralTape.response(row,-1,true);
    for(let k=0;k<4;k++){
      assert(Math.abs(now.out[k]-row.prob[k])<2e-6);
      assert(Math.abs(birth.out[k]-row.prior[k])<2e-6);
    }
    for(let group=0;group<8;group++)assert(NeuralTape.response(row,group).out.every(Number.isFinite));
    if(row.tick<ref.first)continue;
    ref.seek(row.tick);
    assert.deepEqual(row,NeuralTape.snapshot(ref.view.get(a.id)));
  }
  same(t.live.data,live,'mind view left live intact');same(t.view.data,past,'mind view left replay intact');
}
const branch=t.fork(778,'Branch');roundTrip(branch);
same(branch.live.data.subarray(64),t.view.data.subarray(64),'branch keeps learned values');
assert.notEqual(branch.live.h[14],t.view.h[14]);
console.log('Compact snapshots, rewind, decision probes and branch passed');
