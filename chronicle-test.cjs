const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const read=n=>fs.readFileSync(__dirname+'/src/'+n);
vm.runInThisContext(['random.js','names.js','evolution.js'].map(n=>read(n).toString()).join('\n')
  .replace('WASM_BASE64',read('engine.wasm').toString('base64')).replace('SHORE_BYTES',read('v2.wasm').toString('base64')).replace('LEGACY_BYTES',read('v1.wasm').toString('base64')));
const rows=(t,until=t.view.tick)=>t.history.at(until).sort((a,b)=>a.key-b.key);
const comparable=t=>[check(t.view.data),rows(t)];
const test=t=>{
  const data=t.pack(t.view);
  assert.ok(JSON.stringify(data).length<2400000);
  assert.ok(data.history.rows.length<=11);
  const restored=Timeline.unpack(JSON.parse(JSON.stringify(data)));
  assert.deepEqual(comparable(t),comparable(restored));
  for(const ratio of [0,.10,.56,.99,1]){
    const tick=Math.round(t.first+(t.view.tick-t.first)*ratio);
    assert.deepEqual(rows(restored,tick),rows(t,tick));
  }
  return data;
};
for(const seed of [1,91,304,4846]){
  const t=new Timeline(seed),other=new Timeline(seed);
  t.advance(244*HZ);
  const early=comparable(t);
  t.advance(286*HZ);
  const data=test(t);
  for(let i=0;i<530*HZ;i+=7)other.advance(Math.min(7,530*HZ-i));
  assert.deepEqual(comparable(other),comparable(t));
  t.seek(244*HZ);
  assert.deepEqual(comparable(t),early);
  test(t);
  const fork=t.fork(98243,'Branch');
  assert.deepEqual(rows(fork),early[1]);
  test(fork);
  fork.advance(550*HZ);test(fork);
  t.seek(t.live.tick);
  const prior={...data};delete prior.history;
  const noHistory=Timeline.unpack(prior);
  assert.equal(check(noHistory.live.data),check(t.live.data));
  assert.equal(noHistory.history.from,prior.first);
  for(const input of ['unsafe',NaN,-1,2e14]){
    const bad=structuredClone(data);bad.history.rows[0][3]=input;
    assert.throws(()=>Timeline.unpack(bad),/Invalid world history/);
  }
  for(let n=0;n<42;n++){t.cast((n%3)+1,13*n+4,273);t.advance(60*HZ)}
  const late=test(t);
  assert.ok(rows(t).some(v=>v.key===10&&v.t<t.first));
  console.log('World',seed,'at',t.live.tick/HZ,'seconds ·',rows(t).length,'records ·',JSON.stringify(late.history).length,'bytes');
}
console.log('Historical records passed including replay, branches, old saves, malformed input, nudges and fast-forward.');
