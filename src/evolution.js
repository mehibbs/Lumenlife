// Typed, read-only projections of the simulation's exported memory.
const HZ=16, W=1800, H=1170, LOG=384, ROLL=300*HZ, INTERVAL=10*HZ;
const COLORS=['#52eafa','#b693ff','#ff83a8','#ffbf68','#68f2ad'];
const ACT=['Turn','Thrust','Exchange','Light'];
const TRAITS=['Speed','Senses','Size','Learning','Imitation','Land affinity'];
const TINT=[183,263,341,36,151];
function to64(bytes){
  let text='';
  for(let i=0;i<bytes.length;i+=24576)text+=String.fromCharCode(...bytes.subarray(i,i+24576));
  return btoa(text);
}
function from64(s){const str=atob(s),a=new Uint8Array(str.length);for(let i=0;i<a.length;i++)a[i]=str.charCodeAt(i);return a;}
function check(bytes){let n=2166136261;for(let i=0;i<bytes.length;i++)n=Math.imul(n^bytes[i],16777619);return n>>>0}
const engineCode=from64('WASM_BASE64');
const schema=check(engineCode);
const engineModule=new WebAssembly.Module(engineCode);
const oldCode=from64("LEGACY_BYTES");
const shoreCode=from64("SHORE_BYTES");
function landPairs(g){return 2+Math.floor(3*(.65*g[5]+.35*g[2]))}
function buildBody(a,former=false){
  if(!former)return a;
  if(!a.n[1])return null;
  const f=a.f.slice(0,136),n=a.n.slice(0,136);
  n[0]=a.n[1];n[2]=a.n[45];n[3]--;n[1]=0;
  f[24]=a.f[46];f[20]=85;f[21]=-.35;f[23]=0;f[31]=0;
  const g=a.ancestral;
  return {n,f,id:n[0],g,ancestral:g,clan:n[2],colour:COLORS[n[2]],name:nameOf(n[0]),motor:[0,0,0,0],calls:[0,0,0,0],
    pairs:landPairs(g),onLand:a.onLand,groundBlend:a.groundBlend,walkCycle:a.walkCycle,steps:0,landAge:0};
}
class Engine {
  constructor(seed,module=engineModule){
    this.seed=seed;
    const api=this.api=new WebAssembly.Instance(module).exports;
    api.init(seed,30);
    const buf=api.memory.buffer,p=api.ptr();
    this.data=new Uint8Array(buf,p,api.bytes());
    this.h=new Int32Array(buf,p,16);
    this.topo=new Uint8Array(buf,api.terrain(),181*118);
    this.traces=new Float32Array(buf,p+api.traces(),60*39*2);
    this.energyStock=new Int32Array(buf,p+api.stock(),2);
    this.zI=new Int32Array(buf,p+api.zones(),20);this.zF=new Float32Array(buf,p+api.zones(),20);
    this.field=new Float32Array(buf,p+api.fertility(),96);
    this.lightI=new Int32Array(buf,p+api.lights(),320*4);
    this.lightF=new Float32Array(buf,p+api.lights(),320*4);
    this.eventI=new Int32Array(buf,p+api.events(),LOG*9);
    this.eventF=new Float32Array(buf,p+api.events(),LOG*9);
    const landIndex=api.landAge()/4;
    this.slots=Array.from({length:256},(_,i)=>{
      const base=p+api.body()+api.stride()*i;
      const f=new Float32Array(buf,base,api.stride()/4),n=new Int32Array(buf,base,f.length);
      const read=(off,count)=>new Float32Array(buf,base+off,count);
      const mind=api.neural?{hidden:read(api.hidden(),420),born:read(api.bornHidden(),420),policy:read(api.policy(),168),
        initial:read(api.policy()-672,168),memory:read(api.memoryState(),10),inputs:read(api.experience(),42),
        stats:read(api.neural(),6),get tick(){return n[api.think()/4]-6}}:null;
      return {f,n,mind,motor:new Float32Array(buf,base+api.motors(),4),g:f.subarray(32,38),ancestral:f.subarray(38,44),times:n.subarray(44,50),
        prior:f.subarray(50,56),prob:f.subarray(56,62),calls:new Float32Array(buf,base+api.calls(),4),
        get pairs(){return landPairs(this.g)},get onLand(){return !!n[48]},get groundBlend(){return f[22]},get steps(){return Math.floor(f[47]*2)},
        get walkCycle(){return f[47]},get landAge(){return n[landIndex]/HZ},get landBorn(){return !!n[49]},get parentBody(){return buildBody(this,true)},
        get id(){return n[0]},get clan(){return n[2]},get x(){return f[16]},get y(){return f[17]},
        get colour(){return COLORS[n[2]]},get name(){return nameOf(n[0],seed)},get fullName(){return nameOf(n[0],seed)+' '+CLANS[n[2]]}};
    });
  }
  get tick(){return this.h[0]}
  get zones(){
    const list=[];
    for(let k=0;k<20;k+=5){
      if(this.zI[k]&&this.tick<this.zI[k+2])list.push({kind:this.zI[k],start:this.zI[k+1],end:this.zI[k+2],x:this.zF[k+3],y:this.zF[k+4]});
    }
    return list;
  }
  get count(){return this.h[1]}
  get clanCounts(){let v=[0,0,0,0,0];for(let i=0;i<this.count;i++)v[this.slots[i].clan]++;return v}
  get life(){return this.slots.slice(0,this.count)}
  get(id){if(id)for(let i=0;i<this.count;i++)if(this.slots[i].id===id)return this.slots[i];return null}
  events(since=this.h[11]-LOG){
    const result=[],n=this.eventI,f=this.eventF;
    for(let k=Math.max(0,since,this.h[11]-LOG);k<this.h[11];k++){
      let j=(k%LOG)*9;
      result.push({k,t:n[j],type:n[j+1],a:n[j+2],ca:n[j+3],b:n[j+4],cb:n[j+5],extra:n[j+6],x:f[j+7],y:f[j+8]});
    }
    return result;
  }
  copy(){return this.data.slice()}
  // Empty slots are always zeroed in the engine. Omitting them makes
  // replay storage proportional to the size of the living population.
  snapshot(reuse){
    const api=this.api,bodyEnd=api.body()+api.stride()*this.count;
    const size=bodyEnd+this.data.length-api.lights();
    const bytes=reuse?.length===size?reuse:new Uint8Array(size);
    bytes.set(this.data.subarray(0,bodyEnd));
    bytes.set(this.data.subarray(api.lights()),bodyEnd);
    return bytes;
  }
  load(bytes){
    if(bytes.length===this.data.length)this.data.set(bytes);
    else{
      const api=this.api,n=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength).getInt32(4,true);
      const bodyEnd=api.body()+api.stride()*n;
      if(n<0||n>256||bytes.length!==bodyEnd+this.data.length-api.lights())throw Error('Incompatible world');
      const tail=api.body()+api.stride()*this.count;
      if(tail>bodyEnd)this.data.fill(0,bodyEnd,tail);
      this.data.set(bytes.subarray(0,bodyEnd));
      this.data.set(bytes.subarray(bodyEnd),api.lights());
    }
    if(!this.api.valid())throw Error('Corrupted world');
  }
  advance(n){if(n>0)this.api.advance(n)}
}
// A few measurements of memorable individuals survive the rolling replay.
// Store only immutable birth traits and event facts, never references to
// slots, which can be occupied by a different animal after a single tick.
class WorldHistory {
  constructor(from=0,rows=[]){
    this.from=from;
    this.rows=rows.slice();
  }
  at(tick){
    const latest=new Map();
    for(const row of this.rows)if(row.t<=tick)latest.set(row.key,row);
    return [...latest.values()];
  }
  trim(first){
    // Keep the previous record holder until nobody can rewind to its reign.
    this.rows=this.at(first).concat(this.rows.filter(row=>row.t>first));
  }
  static change(row){
    let trait=0,delta=0;
    for(let i=0;i<6;i++){
      const gap=Math.round(row.genes[i]*100)-Math.round(row.parent[i]*100);
      if(Math.abs(gap)>Math.abs(delta)){trait=i;delta=gap}
    }
    return {trait,delta};
  }
  observe(timeline,e){
    if(e.t<this.from||![1,2,6,10,13,17].includes(e.type))return;
    const key=e.type===1&&e.extra>1?24:e.type;
    if(key!==2&&key!==24&&this.rows.some(v=>v.key===key))return;
    const w=timeline.live;
    // A founding event names the whole population. The lowest founder ID
    // keeps its representative stable when the slots are compacted.
    let a=null;
    if(e.type===1){
      for(const b of w.life)if(!b.n[1]&&(!a||b.id<a.id))a=b;
    }else a=w.get(e.a);
    if(!a&&e.a&&e.t>=timeline.first&&!timeline.isPast){
      // A fast advance may already have lost the animal. Recover the body
      // from the closest bookmark without moving the live simulation.
      const until=e.type===2||e.type===13||e.type===17?e.t:Math.max(timeline.first,e.t-1);
      const frame=timeline.frames.slice().reverse().find(v=>v.t<=until);
      if(frame){
        timeline.past.load(frame.bytes);timeline.replayTo(until);
        a=timeline.past.get(e.a);
      }
    }
    if(!a)return;
    const entry={key,t:e.t,id:a.id,clan:a.clan,gen:a.n[3],hue:a.f[24],dry:+(e.type===10||e.type!==6&&a.landBorn),
      x:e.x,y:e.y,b:e.b,cb:e.cb,extra:e.extra,genes:Array.from(a.g),parent:Array.from(a.ancestral)};
    if(key!==2||!this.rows.some(v=>v.key===2))this.rows.push(entry);
    if(key!==2)return;
    const score=Math.abs(WorldHistory.change(entry).delta);
    if(score){
      const holder=this.rows.findLast(v=>v.key===20);
      if(!holder||score>Math.abs(WorldHistory.change(holder).delta))this.rows.push({...entry,key:20});
    }
    // First parent-to-child change into each possible number of leg pairs.
    const pairs=landPairs(entry.genes),kind=19+pairs;
    if(pairs!==landPairs(entry.parent)&&!this.rows.some(v=>v.key===kind))this.rows.push({...entry,key:kind});
  }
  pack(until){
    // Only the record at the oldest bookmark is serialized. Recent entries
    // are recreated by the same verified simulation replay as the world.
    return {from:this.from,rows:this.at(until).map(v=>[v.key,v.t,v.id,v.clan,v.gen,v.hue,v.dry,
      v.x,v.y,v.b,v.cb,v.extra,...v.genes,...v.parent])};
  }
  static read(data,world){
    const tick=world.tick;
    if(data===undefined)return new WorldHistory(tick);
    const index=(n,lo,hi)=>Number.isInteger(n)&&n>=lo&&n<=hi;
    const fail=()=>{throw Error('Invalid world history')};
    if(!data||!index(data.from,0,tick)||!Array.isArray(data.rows)||data.rows.length>11)fail();
    const seen=new Set();
    const rows=data.rows.map(row=>{
      if(!Array.isArray(row)||row.length!==24||!row.every(Number.isFinite))fail();
      const [key,t,id,clan,gen,hue,dry,x,y,b,cb,extra]=row;
      if(![1,2,6,10,13,17,20,21,22,23,24].includes(key)||seen.has(key)||!index(t,data.from,tick)||
        !index(id,1,world.h[2])||!index(clan,0,4)||!index(gen,1,world.h[10])||Math.abs(hue)>24||
        !index(dry,0,1)||x<0||x>W||y<0||y>H||!index(b,0,world.h[2])||!index(cb,0,4)||
        !index(extra,0,world.h[2])||row.slice(12).some(x=>x<0||x>1))fail();
      if((key===10||key===17)&&!index(extra,2,4))fail();
      seen.add(key);
      return {key,t,id,clan,gen,hue,dry,x,y,b,cb,extra,genes:row.slice(12,18),parent:row.slice(18)};
    });
    return new WorldHistory(data.from,rows);
  }
}
// The live state is never modified while inspecting the past. A second instance
// re-simulates only the gap from the closest exact checkpoint.
// The score belongs to the world. All inputs come from a single world
// snapshot, including after a reseed. A record is immutable so that each
// replay sample can retain the records that were known at the time.
class WorldScore {
  static fresh(since=0){return {since,sea:null,shore:null}}
  static restore(source,w){
    if(source==null)return this.fresh(w.tick);
    const {since}=source;
    if(!Number.isInteger(since)||since<0||since>w.tick)throw Error('Invalid score history');
    const result=this.fresh(since);
    for(const phase of ['sea','shore']){
      const row=source[phase];if(row==null)continue;
      const {t,score}=row;
      if(!Number.isInteger(t)||t<since||t>w.tick||!Number.isInteger(score)||score<0||score>100||
         (phase==='shore')!==!!(w.h[12]&&t>=w.h[12]))throw Error('Invalid world record');
      result[phase]={t,score};
    }
    return result;
  }
  static grade(count,families,meanGeneration){
    const abundance=Math.round(35*Math.min(1,count/24));
    // Normalise the Simpson index against five equally abundant families.
    const spread=count?1-families.reduce((s,n)=>s+(n/count)**2,0):0;
    const variety=Math.round(30*Math.min(1,count/10)*clamp(spread/.8,0,1));
    const depth=Math.round(35*Math.min(1,count/8)*clamp((meanGeneration-1)/5,0,1));
    return [abundance,variety,depth];
  }
  static parts(values){
    return [
      {name:'Abundance',value:values[0],max:35,hint:'Up to 35 points for 24 living Lumes.'},
      {name:'Lineage variety',value:values[1],max:30,hint:'Five evenly represented lineages score highest. Below 10 Lumes, this contribution shrinks.'},
      {name:'Continuity',value:values[2],max:35,hint:'The average living generation earns full credit at 6. Below 8 Lumes, this contribution shrinks.'}
    ];
  }
}
class Timeline {
  constructor(seed=4846,name='Aurelia',module=engineModule){
    this.name=name;this.seed=seed;
    this.live=new Engine(seed,module);this.past=new Engine(seed,module);
    this.isPast=false;this.ops=[];this.frames=[];this.samples=[];this.log=[];this.nextEvent=0;
    this.history=new WorldHistory();this.scoreRecord=WorldScore.fresh();
    this.mark();this.observe();
  }
  get view(){return this.isPast?this.past:this.live}
  get first(){return Math.max(this.live.tick-ROLL,this.frames[0].t)}
  mark(){
    const bytes=this.live.snapshot(this.frames.length>=32?this.frames.shift().bytes:null);
    this.frames.push({t:this.live.tick,bytes,records:this.scoreRecord});
    if(this.frames.length>=32)this.history.trim(this.frames[0].t);
    while(this.ops.length&&this.ops[0][0]<=this.frames[0].t)this.ops.shift();
  }
  cast(kind,x,y){
    if(this.isPast||!Number.isInteger(kind)||!Number.isFinite(x+y))return false;
    const w=this.live;
    if(!w.api.influence(kind,x,y))return false;
    const f=this.frames.at(-1);
    if(f.t===w.tick)f.bytes=w.snapshot(f.bytes);
    if(this.frames[0].t!==w.tick)this.ops.push([w.tick,kind,x,y]);
    this.observe();return true;
  }
  replayTo(tick){
    const w=this.past,from=w.tick;
    for(const [t,k,x,y] of this.ops){
      if(t<=from||t>tick)continue;
      w.advance(t-w.tick);w.api.influence(k,x,y);
    }
    w.advance(tick-w.tick);
  }
  sample(w=this.live){
    const stats=[w.tick,w.count,...w.clanCounts];
    const mean=[0,0,0,0,0,0];
    let sum=0;
    for(const a of w.life){
      sum+=a.n[3];
      for(let j=0;j<6;j++)mean[j]+=a.g[j]/w.count;
    }
    const row=[...stats,...mean,w.h[10]];
    const values=WorldScore.grade(w.count,stats.slice(2),sum/(w.count||1));
    const score=values[0]+values[1]+values[2],phase=w.h[12]?'shore':'sea';
    const record=this.scoreRecord[phase];
    if(!record||score>record.score){
      this.scoreRecord={...this.scoreRecord,[phase]:{score,t:w.tick}};
    }
    row.rating={score,phase,values,records:this.scoreRecord};
    if(this.samples.at(-1)?.[0]===w.tick)this.samples.pop();
    this.samples.push(row);
    if(this.samples.length>305)this.samples.shift();
  }
  flourishing(tick=this.view.tick){
    const rows=[];
    let current,sea=null,shore=null;
    for(const sample of this.samples){
      const t=sample[0];if(t>tick)break;
      current=sample.rating;
      if(t<this.first)continue;
      const {score,phase}=current;
      rows.push([t,score]);
      if(phase==='shore'){if(!shore||score>shore.score)shore={t,score}}
      else if(!sea||score>sea.score)sea={t,score};
    }
    const {phase,score,values,records}=current||this.samples[0].rating;
    const a=records.sea,b=records.shore;
    const best=!b||a&&a.score>=b.score?a:b;
    return {score,best,recent:phase==='shore'?shore:sea,rows,parts:WorldScore.parts(values),
      since:records.since,phase:phase==='sea'?'At sea':'On shore',phaseBest:records[phase],records};
  }
  observe(capture=true){
    const w=this.live,events=w.events(this.nextEvent);
    this.log.push(...events);this.nextEvent=w.h[11];
    if(capture)for(const e of events)this.history.observe(this,e);
    if(this.log.length>4800)this.log.splice(0,this.log.length-4800);
    while(this.log.length && this.log[0].t<this.first)this.log.shift();
    if(!w.tick)this.sample();
  }
  advance(n){
    if(this.isPast){
      this.replayTo(Math.min(this.live.tick,this.past.tick+n));
      if(this.past.tick>=this.live.tick)this.isPast=false;
      return;
    }
    while(n>0){
      const part=Math.min(n,HZ-this.live.tick%HZ);
      const before=this.live.h[12];
      this.live.advance(part);n-=part;
      const firstStep=this.live.h[12];
      if(!before&&firstStep&&firstStep%HZ){
        // A phase begins at contact even when a fast-forward or restore
        // crosses it between one-second samples. Read the exact same tick.
        if(this.live.tick===firstStep)this.sample();
        else{
          this.seek(firstStep);
          try{this.sample(this.view)}finally{this.isPast=false}
        }
      }
      if(!(this.live.tick%HZ))this.sample();
      if(!(this.live.tick%INTERVAL))this.mark();
      if(!(this.live.tick%(HZ*10)))this.observe();
    }
    this.observe();
  }
  seek(tick){
    tick=clamp(Math.round(tick),this.first,this.live.tick);
    if(tick===this.live.tick){this.isPast=false;return}
    let k=this.frames.length-1;
    while(k>0 && this.frames[k].t>tick)k--;
    const frame=this.frames[k];
    if(!this.isPast || this.past.tick>tick || this.past.tick<frame.t)this.past.load(frame.bytes);
    this.replayTo(tick);this.isPast=true;
  }
  fork(key,name){
    const t=new Timeline(this.seed,name);
    t.live.load(this.view.copy());t.live.api.reseed(key);
    t.history=new WorldHistory(this.history.from,this.history.at(this.view.tick));
    t.scoreRecord=this.flourishing(this.view.tick).records;
    t.frames=[];t.log=[];t.samples=[];t.nextEvent=0;t.mark();t.observe(false);
    if(t.live.tick)t.sample();
    return t;
  }
  pack(at=this.live,binary=false){
    const frame=this.frames[0],now=at.data;
    return {format:'lumen-3',ops:this.ops.filter(row=>row[0]>frame.t&&row[0]<=at.tick),schema,seed:this.seed,name:this.name,tick:at.tick,first:frame.t,
      history:this.history.pack(frame.t),scores:frame.records,origin:binary?frame.bytes.slice():to64(frame.bytes),checksum:check(frame.bytes),last:check(now)};
  }
  static upgradeFrom(old,seed,name,records,history){
    // First replay the previous engine to the saved tick. Relocate only
    // the live slots. Preserve their existing weights, memories and RNG.
    const t=new Timeline(seed,name),w=t.live,api=w.api,src=old.api;
    if(src.body()!==api.body()||src.stride()>api.stride()||old.count<0||old.count>256)throw Error('Legacy layout');
    w.data.fill(0);w.data.set(old.data.subarray(0,src.body()));
    for(let i=0;i<old.count;i++){
      const start=src.body()+i*src.stride();
      w.data.set(old.data.subarray(start,start+src.stride()),api.body()+i*api.stride());
    }
    w.data.set(old.data.subarray(src.lights()),api.lights());
    if(src.stock)api.upgradeBrain();else api.upgrade();
    if(!api.valid())throw Error('Upgrade failed');
    t.history=history?new WorldHistory(history.from,history.at(w.tick)):new WorldHistory(w.tick);
    t.scoreRecord=records||WorldScore.fresh(w.tick);
    t.frames=[];t.samples=[];t.log=[];t.nextEvent=0;t.mark();t.observe(!w.tick&&!history);
    if(w.tick)t.sample();
    t.upgraded=true;return t;
  }
  static unpack(obj){
    const legacy=obj?.format==='lumen-1'&&obj.schema===check(oldCode);
    const previous=obj?.format==='lumen-2'&&obj.schema===check(shoreCode);
    if(!obj || (!legacy&&!previous&&(obj.format!=='lumen-3'||obj.schema!==schema))||!Number.isInteger(obj.seed)||typeof obj.name!=='string'||
        !Number.isInteger(obj.tick)||!Number.isInteger(obj.first)||obj.first<0||obj.tick<obj.first||
        obj.tick-obj.first>INTERVAL*32||!(obj.origin instanceof Uint8Array || typeof obj.origin==='string')||obj.origin.length>4100000)throw Error('Save format mismatch');
    const data=obj.origin instanceof Uint8Array?obj.origin:from64(obj.origin);if(check(data)!==obj.checksum)throw Error('Damaged snapshot');
    const name=obj.name.replace(/[^\p{L}\p{N} ._-]/gu,'').slice(0,32)||'Aurelia';
    if(legacy){
      const old=new WebAssembly.Instance(new WebAssembly.Module(oldCode)).exports;
      old.init(obj.seed,30);if(old.bytes()!==data.length)throw Error('Legacy format');
      const v=new Uint8Array(old.memory.buffer,old.ptr(),old.bytes());v.set(data);
      const header=new Int32Array(v.buffer,v.byteOffset,2);
      if(!old.valid()||header[0]!==obj.first)throw Error('Legacy state');
      old.advance(obj.tick-obj.first);if(check(v)!==obj.last)throw Error('Cannot read legacy world');
      return Timeline.upgradeFrom({api:old,data:v,count:header[1]},obj.seed,name);
    }
    const t=new Timeline(obj.seed,name,previous?new WebAssembly.Module(shoreCode):engineModule);
    t.live.load(data);
    if(t.live.tick!==obj.first)throw Error('Bad timestamp');
    t.history=WorldHistory.read(obj.history,t.live);
    t.scoreRecord=WorldScore.restore(obj.scores,t.live);
    t.frames=[];t.log=[];t.samples=[];t.nextEvent=0;t.mark();t.observe(!t.live.tick&&obj.history===undefined);if(t.live.tick)t.sample();
    if(!Array.isArray(obj.ops)||obj.ops.length>32)throw Error('Missing timeline');
    for(const row of obj.ops){
      if(!Array.isArray(row)||row.length!==4||!row.every(Number.isFinite)||!Number.isInteger(row[0])||row[0]<=obj.first||row[0]<t.live.tick||row[0]>obj.tick)throw Error('Bad event');
      t.advance(row[0]-t.live.tick);
      if(!t.cast(row[1],row[2],row[3]))throw Error('Invalid influence');
    }
    t.advance(obj.tick-t.live.tick);
    if(check(t.live.data)!==obj.last)throw Error('World verification failed');
    if(previous)return Timeline.upgradeFrom(t.live,t.seed,t.name,t.scoreRecord,t.history);
    return t;
  }
}
