// Paired real ecosystems with and without lifetime weight updates. This
// builds an isolated instrumented copy of the game. No shipped code is changed.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),
  {execFileSync}=require('node:child_process');
const requested=process.argv[2]||'zig',src=path.join(__dirname,'../src');
const compiler=/[\\/]/.test(requested)?path.resolve(requested):requested;
const build=fs.mkdtempSync(path.join(__dirname,'field-build-'));
const read=(n)=>fs.readFileSync(path.join(src,n),'utf8');
function patch(s,from,to){
  assert.equal(s.split(from).length,2,'Source changed, review '+from);
  return s.replace(from,()=>to);
}
// Insert counters outside World. The controller's physics, imitation
// opportunity draws, memories, eligibility and motor sampling still run.
function compile(){
  for(const name of fs.readdirSync(src).filter(n=>n.endsWith('.h')&&n!=='brain.h'))
    fs.copyFileSync(path.join(src,name),path.join(build,name));
  let c=read('engine.c'),b=read('brain.h');
  c=patch(c,'static World s;','static World s;\nstatic int train,solo,exposure;');
  c=patch(c,'a->meals++;','a->meals++;solo++;');
  c=patch(c,'for(int i=0;i<s.n;i++)move(&s.life[i]);','exposure+=s.n;for(int i=0;i<s.n;i++)move(&s.life[i]);');
  c+='\nAPI(treatment) void treatment(int mode){train=mode;solo=exposure=0;}\n'+
    'API(consumed) int consumed(void){return solo;}\nAPI(personTicks) int personTicks(void){return exposure;}\n';
  b=patch(b,'learn_hidden(a,.75f*rate*delta);','if(train)learn_hidden(a,.75f*rate*delta);');
  for(const line of ['a->value[i]=limit(a->value[i]+.022f*delta*a->trace[i],-2,2);',
    'w[i]=limit(w[i]+rate*delta*el[i]+.0003f*(a->base[k][i]-w[i]),-2,2);',
    'w[i]=limit(w[i]+.044f*err*a->gene[4]*norm*f[i],-2,2);']){
    b=patch(b,line,'if(train)'+line);
  }
  fs.writeFileSync(path.join(build,'brain.h'),b);fs.writeFileSync(path.join(build,'engine.c'),c);
  const run=args=>execFileSync(compiler,args,{cwd:__dirname,stdio:'inherit',
    env:{...process.env,ZIG_GLOBAL_CACHE_DIR:path.join(build,'cache')}});
  const object=path.join(build,'field.o'),binary=path.join(build,'field.wasm');
  run(['-cc1','-triple','wasm32-unknown-unknown','-emit-obj','-target-feature','+bulk-memory',
    '-ffreestanding','-fno-builtin','-O3','-ffp-contract=off','-Wall','-Wextra','-o',object,'-x','c',path.join(build,'engine.c')]);
  run(['wasm-ld','--no-entry','--export-memory','--strip-all','-o',binary,object]);
  return new WebAssembly.Module(fs.readFileSync(binary));
}
const instance=mod=>new WebAssembly.Instance(mod).exports;
const pair=compile(),active=instance(pair),frozen=instance(pair);
const game=instance(new WebAssembly.Module(fs.readFileSync(path.join(src,'engine.wasm'))));
const data=w=>new Uint8Array(w.memory.buffer,w.ptr(),w.bytes());
const h=w=>new Int32Array(w.memory.buffer,w.ptr(),16);
const match=(a,b)=>assert(Buffer.compare(data(a),data(b))===0,'Game state mismatch');
const checkpoints=[120,600];
function metrics(w){
  const v=h(w),n=v[1],families=Array(5).fill(0);
  for(let i=0;i<n;i++){
    const addr=w.ptr()+w.body()+w.stride()*i;
    const body=new Int32Array(w.memory.buffer,addr,4);families[body[2]]++;
    if(w===frozen){
      const f=(off,len)=>new Float32Array(w.memory.buffer,addr+off,len);
      assert.deepEqual(f(w.hidden(),420),f(w.bornHidden(),420));
      assert.deepEqual(f(w.policy(),168),f(w.policy()-168*4,168));
      assert(f(w.memoryState()-(10+32)*8,42).every(x=>x===0));
    }
  }
  assert.equal(w.valid(),1);
  const exposure=w.personTicks()/16;
  return {births:v[4],solo:w.consumed(),pairs:v[6],
    soloPer100:w.consumed()*100/exposure,alive:n,families:families.filter(Boolean).length,
    generation:v[10],extinct:+(v[3]>1||!n)};
}
const rows=[];
for(let seed=1001;seed<=1064;seed++){
  active.init(seed,30);frozen.init(seed,30);active.treatment(1);frozen.treatment(0);
  match(active,frozen);
  if(seed<=1003)game.init(seed,30);
  for(const time of checkpoints){
    const ticks=16*time-h(active)[0];
    active.advance(ticks);frozen.advance(ticks);
    if(seed<=1003){game.advance(ticks);match(active,game);}
    rows.push({seed,time,active:metrics(active),frozen:metrics(frozen)});
  }
}
const mean=v=>v.reduce((sum,x)=>sum+x,0)/v.length,round=x=>+x.toFixed(3);
for(const time of checkpoints){
  console.log('Simulation seconds',time);
  const samples=rows.filter(row=>row.time===time);
  console.table(Object.keys(rows[0].active).map(metric=>{
    const a=samples.map(row=>row.active[metric]),b=samples.map(row=>row.frozen[metric]);
    const diff=a.map((v,i)=>v-b[i]),d=mean(diff);
    const se=Math.sqrt(mean(diff.map(x=>(x-d)**2))/(diff.length-1));
    return {metric,active:round(mean(a)),frozen:round(mean(b)),delta:round(d),
      lo95:round(d-2*se),hi95:round(d+2*se),above:diff.filter(x=>x>0).length,below:diff.filter(x=>x<0).length};
  }));
}
const columns=Object.keys(rows[0].active);
const csv=[['seed','seconds','condition',...columns].join(',')];
for(const row of rows)for(const condition of ['active','frozen']){
  csv.push([row.seed,row.time,condition,...columns.map(key=>row[condition][key])].join(','));
}
const result=csv.join('\n')+'\n',reference=path.join(__dirname,'field-results.csv');
fs.writeFileSync(path.join(build,'field-results.csv'),result);
console.log('Experiment saved in',build);
if(fs.existsSync(reference)){
  const baseline=fs.readFileSync(reference,'utf8').replaceAll('\r\n','\n');
  assert(result===baseline,'Results changed from original run. Compare the two CSVs.');
  console.log('All paired measurements match the reference CSV.');
}
