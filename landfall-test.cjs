// Clock-boundary changes, exact branching, old saves, shore legs and cinematic time.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const read=f=>fs.readFileSync(__dirname+'/'+f),text=f=>read('src/'+f+'.js').toString();
vm.runInThisContext([text('random'),text('names'),text('evolution')
 .replace('WASM_BASE64',read('src/engine.wasm').toString('base64'))
 .replace('SHORE_BYTES',read('src/v2.wasm').toString('base64')).replace('LEGACY_BYTES',read('src/v1.wasm').toString('base64')),text('crossing')].join('\n'));
const old=Timeline.unpack(JSON.parse(read('examples/First-Edition.lumen')));
assert(old.upgraded);assert.equal(old.live.tick,8480);assert.equal(old.live.energyStock[0],3);
assert.equal(old.first,old.live.tick);old.advance(58);
assert.equal(check(Timeline.unpack(old.pack()).live.data),check(old.live.data));
const w=new Timeline(306,'River');
for(const at of [0,159,160,161,319,320,321,480,481,4942]){
 const t=new Timeline(17,'Test');t.advance(at);
 assert(!t.cast(1,-1,30));assert(!t.cast(0,34,22));
 assert(t.cast(1,131.345,199));assert(t.cast(2,871,700));assert(t.cast(3,250,215));assert(!t.cast(1,76,310));
 const before=check(t.live.data);
 assert.equal(Timeline.unpack(t.pack()).live.zones.length,3);
 t.advance(28*HZ);assert.equal(t.live.energyStock[0],1);
 assert.equal(t.live.zones.length,0);
 const later=check(t.live.data);
 t.seek(at);assert.equal(check(t.view.data),before);assert(!t.cast(1,180,148));
 const branch=t.fork(13215,'Future');assert(branch.cast(2,700,520)===false);
 assert.equal(check(t.live.data),later);
 const replay=Timeline.unpack(t.pack(t.view));assert.equal(check(replay.live.data),before);
 replay.advance(28*HZ);assert.equal(check(replay.live.data),later);
}
w.advance(225*HZ);const evt=w.log.find(e=>e.type===10);assert.equal(evt.a,48);
const first=w.live.get(evt.a);assert(first.onLand&&first.steps>0&&first.pairs===3&&first.parentBody.pairs===2);
const film=Object.assign(Object.create(Landfall.prototype),{event:evt,span:21.6,startTick:evt.t-6*HZ});
let prev=-Infinity;
for(let i=0;i<=216;i++){const tick=film.at(i*.1);assert(tick>=prev&&tick<=evt.t);prev=tick}
assert.equal(film.at(21.6),evt.t);
const sample=new Timeline(101,'Sapphire');sample.advance(530*HZ);
const json=JSON.stringify(sample.pack());assert(json.length<2400000);
assert.equal(check(Timeline.unpack(JSON.parse(json)).live.data),check(sample.live.data));
if(process.argv.includes('--examples')){
 fs.writeFileSync(__dirname+'/examples/Sapphire.lumen',json);
 fs.writeFileSync(__dirname+'/examples/Opal-Deep.lumen',JSON.stringify(w.pack()));
}
console.log('Ten same-tick nudge boundaries, replay, fork, pre-Landfall save, film and example tests passed.');
if(process.argv.includes('--worlds')){
 let count=0,dead=0,wet=0;const eng=new Engine(1);
 for(let seed=1;seed<=200;seed++){
   eng.api.init(seed,30);eng.advance(179*HZ);
   while(!eng.h[12]&&eng.tick<600*HZ)eng.advance(HZ);
   const e=eng.events().find(v=>v.type===10);assert(e);
   eng.api.init(seed,30);eng.advance(e.t);const a=eng.get(e.a);
   assert(a&&a.onLand);count++;
   eng.advance(88);const b=eng.get(e.a);if(!b)dead++;else if(!b.onLand)wet++;
 }
 console.log({pioneersOnLandAtHandoff:count,deadAfterAnother5_5Seconds:dead,swimmingAgainAfter5_5Seconds:wet});
}
