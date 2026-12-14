// Deterministic synthetic data. Nothing here runs a clock or a game.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {sha,plan,read,write}=require('./Common.cjs');
const {endpoints,capture,analyse}=require('./Frames.cjs');
const {verify,checkSaves}=require('./Live.cjs');
const {report}=require('./Report.cjs');
const out=process.argv[2],file=(...args)=>path.join(out,...args);
fs.mkdirSync(out);
const save=(name,obj)=>fs.writeFileSync(name,JSON.stringify(obj));
const p=plan(),binary='B'.repeat(64),probe='C'.repeat(64);
assert.equal(p.frames.length,64);
assert.deepEqual(p.live.map(r=>r.seconds),[30,30,30,30,30,30,30,30,30,30,300]);
for(let cell=1;cell<=8;cell++){
    const list=p.frames.filter(r=>r.cell===cell);
    assert(['01100110','10011001'].includes(list.map(r=>r.arm).join('')));
    for(const r of list){
        assert.equal(r.rule===110,r.options.includes('-LumeEndlessForms'));
        assert.equal(r.rule===100,r.options.includes('-LumeWorkingShore'));
    }
}
const old=read(path.join(__dirname,'../../Notes/Data/10.7/Frames/Endpoints.csv')).filter(r=>r.mode==='Working');
const data=old.flatMap(r=>[{...r,blueprint:0,history:43},{...r,mode:'Blueprint',rules:655854939,blueprint:55,history:66}]);
const endpointFile=file('Endpoints.csv');
write(endpointFile,data.slice(1));
assert.throws(()=>endpoints(endpointFile));
write(endpointFile,data);
const map=endpoints(endpointFile);
save(file('Plan.json'),p);
const seal={head:'f'.repeat(40),shipping:binary,cook:'D'.repeat(64),inputs:{
    'Endpoints.csv':sha(endpointFile),'Plan.json':sha(file('Plan.json'))}};
save(file('Seal.json'),seal);
save(file('Probe.json'),{original:binary,shipping:probe,head:seal.head,cook:seal.cook});
for(const kind of ['Frames','Live']){
    fs.mkdirSync(file(kind));
    save(file(kind,'Host.json'),{power:'fixture'});
}
let sequence=0;
function load(job,attempt,overlap,dir,digest,names){
    const files=Object.fromEntries(names.map(n=>[n,sha(path.join(dir,'Saved',n))]));
    save(path.join(dir,'Load.json'),{options:job.options,id:job.id,attempt,sequence:++sequence,
        sha256:digest,exitCode:0,polls:3,overlap,maxPrivate:2,peakWS:1,files,power:'fixture',endPower:'fixture'});
}

function fixed(job,attempt,overlap){
    const dir=file('Frames',job.id+'-'+attempt);
    fs.mkdirSync(path.join(dir,'Saved'),{recursive:true});
    const ref=map.get([job.seed,job.mode,job.speed].join('/'));
    const [scale,tier]=job.speed===10?[75,2]:job.speed===3?[87,1]:[100,0];
    const ms=10+job.arm,rate=(720000/(719*ms+40)).toFixed(2);
    const summary='LUMEN_TIMING '+rate+' fps avg, p50 '+ms+'.00 p95 '+ms+'.00 p99 '+ms+'.00 ms, >33ms 1 of 720'+
        ' | live '+job.speed+'x | population '+ref.min+'..'+ref.max+' | tick '+ref.tick+' | state '+ref.world+
        ' | quality '+scale+'% tier '+tier+' | tide '+ref.tide+' profile auto | shore '+job.rule+
        ' rules '+ref.rules+' body '+ref.body+' lights '+ref.lights+(job.arm?' | blueprint 55':'');
    fs.writeFileSync(path.join(dir,'Saved/Performance.txt'),summary);
    write(path.join(dir,'Saved/Performance.csv'),Array.from({length:720},(_,frame)=>({
        frame,ms:(frame===719?40:ms).toFixed(4)})));
    load(job,attempt,overlap,dir,binary,['Performance.csv','Performance.txt']);
}
for(let j=0;j<p.frames.length;j+=2){
    if(!j){fixed(p.frames[0],1,1);fixed(p.frames[1],1,0);}
    fixed(p.frames[j],j?1:2,0);fixed(p.frames[j+1],j?1:2,0);
}
const target=p.frames.find(r=>r.speed===10&&r.rule===110);
const run=file('Frames',target.id+'-1'),log=path.join(run,'Saved/Performance.txt');
const original=fs.readFileSync(log,'utf8'),jobFile=path.join(run,'Load.json');
const receipt=JSON.parse(fs.readFileSync(jobFile));
const parse=()=>capture(target,run,1,binary,map);
function replace(value){
    fs.writeFileSync(log,value);
    receipt.files['Performance.txt']=sha(log);
    save(jobFile,receipt);
}
for(const fault of ['blueprint 55','shore 110','rules 655854939','body ','lights ','state ','tide ','quality 75','tier 2','tick ','population ','p95 11.00']){
    replace(original.replace(fault,fault+'1'));assert.throws(parse);
}
replace(original);
fs.appendFileSync(log,' ');
assert.throws(parse,/changed/);
replace(original);
assert.throws(()=>capture(target,run,1,probe,map),/binary/);

const identity={seed:91638,rule:110,width:1920,height:1080,scale:75,tier:2,contextBytes:1,workingSet:1,privateBytes:1};
const hashes={world:1,tide:2,memory:0,rules:655854939,body:3,lights:4,blueprint:5,history:6};
function fixture(seconds,stall=false){
    const native=Array.from({length:seconds*160+1+(stall?200:0)},(_,j)=>({
        tick:9600+j,pop:10,lives:42,rng:300+j,held:1,hauls:1,effects:0,decisions:4*j,sequence:j+2,...hashes}));
    let steps=0;
    const frames=Array.from({length:seconds*8-(stall?1:0)},(_,frame)=>{
        const gap=stall&&frame===5;
        steps+=gap?240:20;
        const {tick,pop,held,rng,decisions,sequence}=native[steps];
        return {frame,raw:gap?.4:.125,dt:gap?.25:.125,step:gap?1.5:.125,wall:gap?1.5:.125,cursor:tick,tick,pop,held,rng,steps,decisions,sequence};
    });
    const state=(event,n,ms)=>({event,...identity,tick:n.tick,pop:n.pop,lives:n.lives,rng:n.rng,...hashes,ms});
    return {frames,native,states:[state('start',native[0],0),state('warm',native[0],700),
        state('finish',native.at(-1),seconds*1000+(stall?1250:0))]};
}
const test=fixture(30,true);
const check=()=>verify(p.live[0],test.states,test.frames,test.native);
assert.equal(check().recovered,1);
for(const [row,k] of [[test.states[2],'blueprint'],[test.states[1],'history'],[test.frames[5],'step'],
    [test.frames[7],'cursor'],[test.frames[4],'rng'],[test.frames[6],'sequence'],[test.native[5],'tick']]){
    const old=row[k];row[k]++;assert.throws(check);row[k]=old;
}
test.frames[0].wall+=.01;test.states[2].ms+=10;
assert.equal(check().pass,0);
sequence=0;
const normal=fixture(30),sustained=fixture(300);
function window(job,attempt,overlap){
    const dir=file('Live',job.id+'-'+attempt),saved=path.join(dir,'Saved');
    fs.mkdirSync(saved,{recursive:true});
    const {states,frames,native}=job.seconds===30?normal:sustained;
    write(path.join(dir,'Native.csv'),native);
    fs.writeFileSync(path.join(dir,'Native.sha256'),sha(path.join(dir,'Native.csv')));
    write(path.join(saved,'LiveState.csv'),states);
    write(path.join(saved,'LiveFrames.csv'),frames);
    fs.writeFileSync(path.join(saved,'LiveDone.txt'),'LUMEN_FORMS_110');
    load(job,attempt,overlap,dir,probe,['LiveFrames.csv','LiveState.csv','LiveDone.txt']);
    if(job.seconds===300){
        fs.mkdirSync(path.join(saved,'ProofWorlds112'));
        for(const tick of [28800,48000]){
            const bytes=Buffer.alloc(4);bytes.writeInt32LE(tick);
            let checksum=2166136261;
            for(const b of bytes)checksum=Math.imul(checksum^b,16777619);
            save(path.join(saved,'ProofWorlds112','Lumenlife-112FormsAuto-'+tick+'.lumen'),
                {schema:112001,seed:91638,rules:110,hz:16,tick,blueprintHash:5,rulesHash:655854939,
                    origin:bytes.toString('base64'),checksum:checksum>>>0});
        }
        assert.throws(()=>checkSaves(dir,{autosaves:''}),/schedule/);
    }
}
window(p.live[0],1,1);
for(const job of p.live)window(job,job.window===1?2:1,0);
assert(report('report',out));
const result=JSON.parse(fs.readFileSync(file('Report.json')));
assert(result.complete&&!result.needsReview);
assert.equal(result.fixed.observed,66);
assert.equal(result.live.observed,12);
assert(result.fixed.summary.every(r=>r.pairedP95ChangePct===10&&r.above33===4&&r.above33_333===4));
const rows=read(file('Frames.csv')).map(r=>Object.fromEntries(Object.entries(r).map(([k,v])=>[k,+v||(+v===0?0:v)])));
assert.deepEqual(rows.slice(0,4).map(r=>r.accepted),[0,0,1,1]);
for(const r of rows)if(r.arm&&r.cell===1)r.p95=11.01;
assert(analyse(rows).summary[0].over10);
console.log('PASS synthetic paired and sustained windows, retries, 10% boundary, save isolation, hash and clock rejection');
