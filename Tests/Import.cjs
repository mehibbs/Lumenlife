// Run after Scripts/BuildCore.ps1 -Test. Requires Node 18+ and no npm modules.
// node Tests/Import.cjs [path/to/export.lumen ...]
// Outside the development tree, set LUMEN3_SRC to the trusted 3.0 src folder.
// This only reads local files. Each snapshot and continuation lives in memory.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const cp = require('node:child_process');
const vm = require('node:vm');
const assert = require('node:assert/strict');

const native = path.resolve(__dirname, '../Intermediate/Native/Check.exe');
const src = path.resolve(process.env.LUMEN3_SRC || path.join(__dirname, '../../../v3/src'));
const clock = fs.readFileSync(path.join(__dirname, '../Source/Lumenlife/LumeClock.cpp'), 'utf8');
const ref = file => fs.readFileSync(path.join(src, file));
if (!fs.existsSync(path.join(src, 'evolution.js'))) {
  throw Error('Set LUMEN3_SRC to the src folder from the Lumenlife 3.0 source archive.');
}
const engine = ref('engine.wasm');
assert(engine.equals(fs.readFileSync(path.join(__dirname, 'engine-3.wasm'))), '3.0 engine version differs');
const js = ['random','names','evolution'].map(key => ref(key+'.js').toString()).join('\n')
  .replace('WASM_BASE64', engine.toString('base64'))
  .replace('LEGACY_BYTES', ref('v1.wasm').toString('base64'))
  .replace('SHORE_BYTES', ref('v2.wasm').toString('base64'));
const {Timeline, schema} = vm.runInNewContext(js + '\n;({Timeline,schema})', {atob,btoa,Math}, {filename:'3.0/src/evolution.js'});
const api = new WebAssembly.Instance(new WebAssembly.Module(engine)).exports;
const size = api.bytes();

// Reuse the actual C++ format string to catch drift in the export contract.
// The optional file argument checks the real serialized result too.
const literal = clock.match(/FString\s+Json\s*=\s*FString::Printf\s*\(\s*TEXT\s*\(\s*("(?:[^"\\]|\\.)*")\s*\)/);
assert(literal, 'Expected JSON template in FLumeClock::Export');
const template = JSON.parse(literal[1]);
function serialize(seed, tick, data) {
  let hash = 2166136261;
  for (const b of data) hash = Math.imul(hash ^ b, 16777619);
  const name = seed === 306 ? 'Opal Deep' : seed === 101 ? 'Sapphire' : 'Sea '+seed;
  const args = [seed, name, tick, tick, data.toString('base64'), hash>>>0, hash>>>0];
  const text = template.replace(/%[dus]/g, () => String(args.shift()));
  assert.equal(args.length,0);
  return text;
}
function same(data, truth, tick) {
  assert.equal(data.length, size);
  assert(truth.equals(Buffer.from(data)), '3.0 and native states diverged at tick '+tick);
}
function verify(seed, tick, file) {
  assert(Number.isInteger(seed) && seed>=0 && seed<=0xffffffff);
  assert(Number.isInteger(tick) && tick>=0 && tick<=1999999000);
  const ticks = [tick,tick+1,tick+6,tick+160,tick+480];
  const bytes = cp.execFileSync(native, [seed,...ticks].map(String), {
    maxBuffer:size*ticks.length+2048,timeout:60000,windowsHide:true
  });
  assert.equal(bytes.length,size*ticks.length);
  const snapshot = i => bytes.subarray(size*i, size*(i+1));
  const text = file || serialize(seed,tick,snapshot(0));
  assert(Buffer.byteLength(text)<=4200000, '3.0 file size limit');
  const obj = JSON.parse(text);
  assert.equal(obj.format,'lumen-3');
  assert.equal(obj.schema,schema);
  assert.equal(obj.first,tick);
  assert.deepEqual(obj.ops,[]);
  assert.equal(obj.checksum,obj.last);
  assert.equal(obj.origin.length,Math.ceil(size/3)*4);
  const t = Timeline.unpack(obj);
  assert.equal(t.name,obj.name);
  assert.equal(t.first,tick);
  assert.equal(t.view.tick,tick);
  same(t.live.data,snapshot(0),tick);
  if (seed===306 && tick===3500) {
    assert.equal(obj.last,883618809);
    const a=t.live.get(48);
    assert.equal(a.fullName,'Hal Bloom');
    assert.equal(a.pairs,3);
    assert.equal(a.onLand,true);
    assert.equal(a.mind.stats[0],119);
    assert.equal(t.live.h[12],3500);
  }
  for (let j=1;j<ticks.length;j++) {
    t.advance(ticks[j]-ticks[j-1]);
    same(t.live.data,snapshot(j),ticks[j]);
  }
  t.seek(tick);
  same(t.view.data,snapshot(0),tick);
  same(t.live.data,snapshot(4),ticks[4]);
  const restored = Timeline.unpack(JSON.parse(JSON.stringify(t.pack())));
  same(restored.live.data,snapshot(4),ticks[4]);
  assert.throws(()=>Timeline.unpack({...obj,checksum:(obj.checksum+1)>>>0}),/Damaged snapshot/);
  console.log('PASS',file?'UE file':'C++ template','seed',seed,'tick',tick,'through',ticks[4],Buffer.byteLength(text),'bytes, hash',obj.last);
}
for(const [seed,tick] of [[306,3500],[306,3404],[101,8480],[1,0],[4294967295,7201]]) verify(seed,tick);
for (const file of process.argv.slice(2)) {
  assert(fs.statSync(file).size<=4200000);
  const text = fs.readFileSync(file,'utf8').replace(/^\uFEFF/,'');
  const obj = JSON.parse(text);
  verify(obj.seed,obj.tick,text);
}
