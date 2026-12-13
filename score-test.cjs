// World score, replay and export regressions. Run with node score-test.cjs.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const read=file=>fs.readFileSync(__dirname+'/'+file);
vm.runInThisContext(['random','names','evolution'].map(key=>String(read('src/'+key+'.js'))).join('\n')
  .replace('WASM_BASE64',read('src/engine.wasm').toString('base64'))
  .replace('SHORE_BYTES',read('src/v2.wasm').toString('base64')).replace('LEGACY_BYTES',read('src/v1.wasm').toString('base64')));
assert.deepEqual(WorldScore.grade(0,[0,0,0,0,0],0),[0,0,0]);
assert.deepEqual(WorldScore.grade(25,[5,5,5,5,5],6),[35,30,35]);
assert.deepEqual(WorldScore.grade(24,[24,0,0,0,0],1),[35,0,0]);

function verify(t){
  const w=t.view,s=t.flourishing();
  assert.equal(s.phase,w.h[12]?'On shore':'At sea');
  assert.equal(s.parts.reduce((sum,p)=>sum+p.value,0),s.score);
  assert(s.score>=0&&s.score<=s.best.score&&s.best.score<=100);
  assert(s.rows.every(([tick],i)=>tick>=t.first&&tick<=w.tick&&(!i||tick>s.rows[i-1][0])));
  for(const record of [s.records.sea,s.records.shore,s.best,s.phaseBest,s.recent]){
    if(record)assert(record.t>=s.since&&record.t<=w.tick);
  }
  if(!w.h[12])assert.equal(s.records.shore,null);
  const available=s.rows.filter(([tick])=>!w.h[12]||tick>=w.h[12]);
  const peak=available.reduce((p,[tick,score])=>!p||score>p.score?{t:tick,score}:p,null);
  assert.deepEqual(s.recent,peak);
  return s;
}
function roundTrip(t,w=t.view,binary=false){
  const pack=t.pack(w,binary);
  const copy=Timeline.unpack(binary?structuredClone(pack):JSON.parse(JSON.stringify(pack)));
  assert.equal(check(copy.live.data),check(w.data));
  assert.deepEqual(verify(copy).records,t.flourishing(w.tick).records);
  return copy;
}
const initial=new Timeline(91,'Opal Deep');
roundTrip(initial);
roundTrip(initial.fork(1,'First frame'));
initial.advance(225*HZ);
const landing=initial.live.h[12];
assert(landing&&landing%HZ,'Need a crossing between full seconds');
const liveHash=check(initial.live.data);
initial.seek(landing-1);
assert.equal(verify(initial).phase,'At sea');
roundTrip(initial);
roundTrip(initial.fork(81,'Before landfall'));
initial.seek(landing);
const first=verify(initial);
assert.equal(first.recent.t,landing);
assert.equal(first.phaseBest.t,landing);
const exact=new Timeline(91);
exact.advance(landing);
assert.deepEqual(verify(exact),first);
roundTrip(initial);
const fork=initial.fork(82,'On shore');
assert.deepEqual(verify(fork).records,first.records);
roundTrip(fork);
assert.equal(check(initial.live.data),liveHash);

// Autosaving during a rewind must retain live records, while exporting the
// displayed snapshot must not reveal any subsequent peaks.
const t=new Timeline(91);
t.advance(825*HZ);
const latest=verify(t),stamp=check(t.live.data);
assert(latest.records.sea.t<t.first);
t.seek(t.first+7);
const earliest=verify(t);
assert.notDeepEqual(earliest.records,latest.records);
const prior=roundTrip(t);
assert.deepEqual(verify(prior).records,earliest.records);
const autosave=roundTrip(t,t.live,true);
assert.deepEqual(verify(autosave),latest);
assert.equal(check(t.live.data),stamp);
const branch=t.fork(83,'Early branch');
roundTrip(branch);
branch.advance(320*HZ);roundTrip(branch);
const saved=t.pack(t.live,true);
const preScore={...saved};delete preScore.scores;
const imported=Timeline.unpack(preScore);
assert.equal(verify(imported).since,preScore.first);
assert.equal(check(imported.live.data),stamp);
roundTrip(imported);
for(const invalid of [{since:-1},{since:saved.first+1},
  {since:0,sea:{t:0,score:101}},{since:0,sea:{t:saved.first,score:33}},
  {since:0,shore:{t:saved.first+1,score:30}},{since:0,shore:{t:0,score:30}}]){
  assert.throws(()=>Timeline.unpack({...saved,scores:invalid}),/Invalid score history|Invalid world record/);
}
const old=Timeline.unpack(JSON.parse(read('examples/First-Edition.lumen')));
assert(old.upgraded);
assert.equal(verify(old).since,old.live.tick);
roundTrip(old);
console.log('World score passed at startup, landfall, fork, replay expiry, autosave and legacy import.');
