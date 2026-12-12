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
class Engine {
  constructor(seed){
    this.seed=seed;
    const api=this.api=new WebAssembly.Instance(engineModule).exports;
    api.init(seed,30);
    const buf=api.memory.buffer,p=api.ptr();
    this.data=new Uint8Array(buf,p,api.bytes());
    this.h=new Int32Array(buf,p,16);
    this.topo=new Uint8Array(buf,api.terrain(),181*118);
    this.traces=new Float32Array(buf,p+api.traces(),60*39*2);
    this.field=new Float32Array(buf,p+api.fertility(),96);
    this.lightI=new Int32Array(buf,p+api.lights(),320*4);
    this.lightF=new Float32Array(buf,p+api.lights(),320*4);
    this.eventI=new Int32Array(buf,p+api.events(),LOG*9);
    this.eventF=new Float32Array(buf,p+api.events(),LOG*9);
    this.slots=Array.from({length:256},(_,i)=>{
      const base=p+api.body()+api.stride()*i;
      const f=new Float32Array(buf,base,api.stride()/4),n=new Int32Array(buf,base,f.length);
      return {f,n,motor:new Float32Array(buf,base+api.motors(),4),g:f.subarray(32,38),ancestral:f.subarray(38,44),times:n.subarray(44,50),
        prior:f.subarray(50,56),prob:f.subarray(56,62),calls:new Float32Array(buf,base+api.calls(),4),
        get id(){return n[0]},get clan(){return n[2]},get x(){return f[16]},get y(){return f[17]},
        get colour(){return COLORS[n[2]]},get name(){return nameOf(n[0],seed)},get fullName(){return nameOf(n[0],seed)+' '+CLANS[n[2]]}};
    });
  }
  get tick(){return this.h[0]}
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
  load(bytes){
    if(bytes.length!==this.data.length)throw Error('Incompatible world');
    this.data.set(bytes);
    if(!this.api.valid())throw Error('Corrupted world');
  }
  advance(n){if(n>0)this.api.advance(n)}
}
// The live state is never modified while inspecting the past. A second instance
// re-simulates only the gap from the closest exact checkpoint.
class Timeline {
  constructor(seed=4846,name='Aurelia'){
    this.name=name;this.seed=seed;
    this.live=new Engine(seed);this.past=new Engine(seed);
    this.isPast=false;this.frames=[];this.samples=[];this.log=[];this.nextEvent=0;
    this.mark();this.observe();
  }
  get view(){return this.isPast?this.past:this.live}
  get first(){return Math.max(this.live.tick-ROLL,this.frames[0].t)}
  mark(){
    const bytes=this.frames.length>=32?this.frames.shift().bytes:new Uint8Array(this.live.data.length);
    bytes.set(this.live.data);this.frames.push({t:this.live.tick,bytes});
  }
  sample(){
    const w=this.live;const stats=[w.tick,w.count,...w.clanCounts];
    const mean=[0,0,0,0,0,0];
    for(const a of w.life)for(let j=0;j<6;j++)mean[j]+=a.g[j]/(w.count||1);
    this.samples.push([...stats,...mean,w.h[10]]);
    if(this.samples.length>305)this.samples.shift();
  }
  observe(){
    const w=this.live;this.log.push(...w.events(this.nextEvent));this.nextEvent=w.h[11];
    if(this.log.length>4800)this.log.splice(0,this.log.length-4800);
    while(this.log.length && this.log[0].t<this.first)this.log.shift();
    if(!w.tick)this.sample();
  }
  advance(n){
    if(this.isPast){
      this.past.advance(Math.min(this.live.tick-this.past.tick,n));
      if(this.past.tick>=this.live.tick)this.isPast=false;
      return;
    }
    while(n>0){
      const part=Math.min(n,HZ-this.live.tick%HZ);
      this.live.advance(part);n-=part;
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
    this.past.advance(tick-this.past.tick);this.isPast=true;
  }
  fork(key,name){
    const t=new Timeline(this.seed,name);
    t.live.load(this.view.copy());t.live.api.reseed(key);
    t.frames=[];t.log=[];t.samples=[];t.nextEvent=0;t.mark();t.observe();
    if(t.live.tick)t.sample();
    return t;
  }
  pack(at=this.live,binary=false){
    const frame=this.frames[0],now=at.data;
    return {format:'lumen-1',schema,seed:this.seed,name:this.name,tick:at.tick,first:frame.t,
      origin:binary?frame.bytes.slice():to64(frame.bytes),checksum:check(frame.bytes),last:check(now)};
  }
  static unpack(obj){
    if(!obj || obj.format!=='lumen-1'||obj.schema!==schema||!Number.isInteger(obj.seed)||typeof obj.name!=='string'||
        !Number.isInteger(obj.tick)||!Number.isInteger(obj.first)||obj.first<0||obj.tick<obj.first||
        obj.tick-obj.first>INTERVAL*32||!(obj.origin instanceof Uint8Array || typeof obj.origin==='string')||obj.origin.length>2100000)throw Error('Save format mismatch');
    const data=obj.origin instanceof Uint8Array?obj.origin:from64(obj.origin);if(check(data)!==obj.checksum)throw Error('Damaged snapshot');
    const t=new Timeline(obj.seed,obj.name.replace(/[^\p{L}\p{N} ._-]/gu,'').slice(0,32)||'Aurelia');
    t.live.load(data);
    if(t.live.tick!==obj.first)throw Error('Bad timestamp');
    t.frames=[];t.log=[];t.samples=[];t.nextEvent=0;t.mark();t.observe();if(t.live.tick)t.sample();
    t.advance(obj.tick-obj.first);
    if(check(t.live.data)!==obj.last)throw Error('World verification failed');
    return t;
  }
}
