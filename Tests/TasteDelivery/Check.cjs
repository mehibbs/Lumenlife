// Synthetic scheduler and failure cases. All wall intervals below are
// invented test inputs. This program has no launch or timing path.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {read,write,sha,json}=require('../FormsDelivery/Common.cjs');
const {plan,capture,analyse,report}=require('./Report.cjs');
const {hashes,key,endpoints,prior}=require('./Reference.cjs');
const {verify,saves}=require('./Live.cjs');
const out=process.argv[2],file=(...parts)=>path.join(out,...parts);
fs.mkdirSync(out);
const save=(name,obj)=>fs.writeFileSync(name,JSON.stringify(obj));
const schedule=plan(),binary='B'.repeat(64),probe='C'.repeat(64),cook='D'.repeat(64),head='a'.repeat(40);
assert.equal(schedule.frames.length,64);
assert.deepEqual(schedule.live.map(j=>j.seconds),[30,30,30,30,30,30,30,30,30,30,300]);
for(let cell=1;cell<=8;cell++){
    const list=schedule.frames.filter(j=>j.cell===cell);
    assert(['01100110','10011001'].includes(list.map(j=>j.arm).join('')));
    for(const j of list)assert.equal(j.options.includes('-LumeTaste'),j.rule===112);
}
const state={world:1,tide:2,memory:0,rules:1221723141,body:3,lights:4,blueprint:5,taste:6,history:7};
const initial=[],rows=[];
for(const seed of [91932,91638])for(const mode of ['Blueprint','Taste']){
    const active=mode==='Taste';
    initial.push({seed,mode,tick:9600,pop:10,lives:42,rng:300,...state,
        rules:active?state.rules:655854939,taste:active?state.taste:0});
    for(const r of prior.filter(p=>+p.seed===seed)){
        rows.push(active?{...r,mode,...state}:{...r,taste:0});
    }
}
write(file('Openings.csv'),initial);
const csv=file('Endpoints.csv');
write(csv,rows.slice(1));
assert.throws(()=>endpoints(out));
for(const [i,k] of [[0,'world'],[3,'history'],[6,'taste'],[8,'taste'],[15,'rules']]){
    const original=rows[i][k];
    rows[i][k]=original==0?1:0;
    write(csv,rows);
    assert.throws(()=>endpoints(out));
    rows[i][k]=original;
}
write(csv,rows);
const {table,openings}=endpoints(out);
save(file('Plan.json'),schedule);
const inputs=Object.fromEntries(['Plan.json','Endpoints.csv','Openings.csv'].map(k=>[k,sha(file(k))]));
save(file('Seal.json'),{head,shipping:binary,cook,inputs});
save(file('Probe.json'),{head,original:binary,shipping:probe,cook});
for(const phase of ['Frames','Live']){
    fs.mkdirSync(file(phase));
    save(file(phase,'Host.json'),{power:'synthetic'});
}
let sequence=0;
function receipt(job,attempt,overlap,dir,sha256,names){
    const files=Object.fromEntries(names.map(k=>[k,sha(path.join(dir,'Saved',k))]));
    save(path.join(dir,'Load.json'),{id:job.id,options:job.options,attempt,sequence:++sequence,
        sha256,exitCode:0,polls:3,overlap,maxPrivate:2,peakWS:1,files,power:'synthetic',endPower:'synthetic'});
}
function fixed(job,attempt,overlap){
    const dir=file('Frames',job.id+'-'+attempt),saved=path.join(dir,'Saved');
    fs.mkdirSync(saved,{recursive:true});
    const ref=table.get(key(job)),ms=10+job.arm,rate=(720000/(719*ms+40)).toFixed(2);
    const [scale,tier]=job.speed===10?[75,2]:job.speed===3?[87,1]:[100,0];
    const log='LUMEN_TIMING '+rate+' fps avg, p50 '+ms+'.00 p95 '+ms+'.00 p99 '+ms+'.00 ms, >33ms 1 of 720'+
        ' | live '+job.speed+'x | population '+ref.min+'..'+ref.max+' | tick '+ref.tick+' | state '+ref.world+
        ' | quality '+scale+'% tier '+tier+' | tide '+ref.tide+' profile auto | shore '+job.rule+
        ' rules '+ref.rules+' body '+ref.body+' lights '+ref.lights+' | blueprint '+ref.blueprint+
        (job.arm?' | taste '+ref.taste:'');
    fs.writeFileSync(path.join(saved,'Performance.txt'),log);
    write(path.join(saved,'Performance.csv'),Array.from({length:720},(_,frame)=>({frame,ms:(frame===719?40:ms).toFixed(4)})));
    receipt(job,attempt,overlap,dir,binary,['Performance.csv','Performance.txt']);
}
for(let j=0;j<64;j+=2){
    if(!j){fixed(schedule.frames[0],1,1);fixed(schedule.frames[1],1,0);}
    for(const n of [j,j+1])fixed(schedule.frames[n],j?1:2,0);
}
const job=schedule.frames.find(j=>j.rule===112&&j.speed===10);
const dir=file('Frames',job.id+'-1'),log=path.join(dir,'Saved/Performance.txt');
const original=fs.readFileSync(log,'utf8'),loadFile=path.join(dir,'Load.json'),meta=json(loadFile);
function replace(value){
    fs.writeFileSync(log,value);
    meta.files['Performance.txt']=sha(log);
    save(loadFile,meta);
}
for(const part of [' | taste 6','blueprint 5','shore 112','rules 1221723141','tide ','tick ','quality 75','p95 11.00']){
    replace(original.replace(part,''));
    assert.throws(()=>capture(job,dir,1,binary,table));
}
replace(original);
assert.throws(()=>capture(job,dir,1,probe,table),/binary/);
fs.appendFileSync(log,' ');
assert.throws(()=>capture(job,dir,1,binary,table),/changed/);
replace(original);
report('sample',out,job.id,'1');

function fixture(seconds,stall=false){
    const empty=Object.fromEntries(hashes.map(k=>[k,'']));
    const length=seconds*160+1+(stall?200:0);
    const native=Array.from({length},(_,j)=>({
        tick:9600+j,pop:10,lives:42,rng:300+j,decisions:4*j,sequence:2166136261+j,held:1,
        hauls:+!!j,effects:0,meals:0,...(!j||j===length-1?state:empty)}));
    let steps=0;
    const frames=Array.from({length:seconds*8-(stall?1:0)},(_,frame)=>{
        const gap=stall&&frame===5;
        steps+=gap?240:20;
        const {tick,pop,held,rng,decisions,sequence}=native[steps];
        return {frame,raw:gap?.4:.125,dt:gap?.25:.125,step:gap?1.5:.125,wall:gap?1.5:.125,
            cursor:tick,tick,pop,held,rng,steps,decisions,sequence};
    });
    const row=(event,n,ms)=>({event,seed:91638,rule:112,tick:n.tick,pop:10,lives:42,rng:n.rng,...state,
        width:1920,height:1080,scale:75,tier:2,contextBytes:2837384,workingSet:1,privateBytes:1,ms});
    return {native,frames,states:[row('start',native[0],0),row('warm',native[0],700),
        row('finish',native.at(-1),seconds*1000+(stall?1250:0))]};
}
const test=fixture(30,true),opening=openings.get('91638/Taste');
const check=()=>verify(schedule.live[0],test.states,test.frames,test.native,[],opening);
assert.equal(check().recovered,1);
for(const [row,k] of [[test.states[1],'taste'],[test.states[2],'blueprint'],[test.states[0],'history'],
    [test.frames[5],'step'],[test.frames[7],'cursor'],[test.frames[6],'sequence'],[test.native[5],'tick']]){
    const v=row[k];
    row[k]++;
    assert.throws(check);
    row[k]=v;
}
test.frames[0].wall+=.01;
test.states[2].ms+=10;
assert.equal(check().pass,0);
sequence=0;
const normal=fixture(30),long=fixture(300);
function window(job,attempt,overlap){
    const folder=file('Live',job.id+'-'+attempt),saved=path.join(folder,'Saved');
    fs.mkdirSync(saved,{recursive:true});
    const {states,native,frames}=job.seconds===300?long:normal;
    if(job.seconds===300){
        fs.mkdirSync(path.join(saved,'ProofWorlds112'));
        for(const tick of [28800,48000]){
            const bytes=Buffer.alloc(2607084);
            bytes.writeInt32LE(tick);
            let checksum=2166136261;
            for(const b of bytes)checksum=Math.imul(checksum^b,16777619);
            const name=path.join(saved,'ProofWorlds112','Lumenlife-112TasteAuto-91638-'+tick+'-0-12345678-87654321.lumen');
            const data={format:'lumen-11.2',schema:112001,seed:91638,rules:112,hz:16,tick,focus:0,
                rulesHash:state.rules,bodyHash:3,lightsHash:4,blueprintHash:5,tasteHash:6,tide:2,social:0,
                origin:bytes.toString('base64'),checksum:checksum>>>0};
            save(name,{...data,schema:111001});
            assert.throws(()=>saves(folder),/identity/);
            save(name,data);
            Object.assign(native[tick-9600],state,{world:data.checksum});
        }
        const altered=saves(folder);
        altered[0].taste++;
        assert.throws(()=>verify(job,states,frames,native,altered,opening),/taste/);
    }
    write(path.join(folder,'Native.csv'),native);
    fs.writeFileSync(path.join(folder,'Native.sha256'),sha(path.join(folder,'Native.csv')));
    write(path.join(saved,'LiveState.csv'),states);
    write(path.join(saved,'LiveFrames.csv'),frames);
    fs.writeFileSync(path.join(saved,'LiveDone.txt'),'LUMEN_TASTE_112');
    receipt(job,attempt,overlap,folder,probe,['LiveState.csv','LiveFrames.csv','LiveDone.txt']);
}
window(schedule.live[0],1,1);
for(const job of schedule.live)window(job,job.window===1?2:1,0);
assert(report('report',out));
const result=json(file('Report.json'));
assert(result.complete&&!result.needsReview&&result.fixed.observed===66&&result.live.observed===12);
assert(result.fixed.summary.every(r=>r.pairedP95ChangePct===10&&r.above33===4&&r.above33_333===4));
const fixedRows=read(file('Frames.csv')).map(r=>Object.fromEntries(Object.entries(r).map(([k,v])=>[k,Number.isFinite(+v)?+v:v])));
assert.deepEqual(fixedRows.slice(0,4).map(r=>r.accepted),[0,0,1,1]);
for(const r of fixedRows)if(r.arm&&r.cell===1)r.p95=11.01;
assert(analyse(fixedRows).summary[0].over10);
const {audit}=require('./Archive.cjs');
audit(out,'both',binary,probe);
assert.throws(()=>audit(out,'frames',probe));
console.log('PASS synthetic schedule, hash domains, live decisions, autosaves, retries, 10% and one-tick boundaries');
