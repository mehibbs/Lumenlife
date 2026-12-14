// Offline audit. Clock misses remain in the report. Only a recorded host
// overlap permits another attempt at a window.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const crypto=require('node:crypto');
const digest=file=>crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex').toUpperCase();
const text=file=>fs.readFileSync(file,'utf8').trim();
const hashFields=['world','tide','memory','rules','body','lights','history'];
const same=(a,b,fields)=>fields.forEach(key=>assert.equal(a[key],b[key],key+' mismatch at '+a.tick));
const validHash=s=>assert.match(s,/^[0-9A-F]{64}$/);
const rounded=x=>+x.toFixed(7);
function read(file){
    const [head,...rows]=text(file).split(/\r?\n/),keys=head.split(',');
    assert(rows.length&&keys.length===new Set(keys).size,file);
    return rows.map(line=>{
        const cols=line.split(',');
        assert.equal(cols.length,keys.length,file);
        return Object.fromEntries(keys.map((key,i)=>{
            const v=cols[i];
            if(['event','options','build','sha256'].includes(key))return [key,v];
            if(v===''&&hashFields.includes(key))return [key,null];
            assert(/^\d+(\.\d+)?$/.test(v)&&Number.isFinite(+v),'invalid '+key+' in '+file);
            return [key,+v];
        }));
    });
}
function write(file,rows){
    assert(rows.length,'empty '+file);
    const keys=Object.keys(rows[0]);
    fs.writeFileSync(file,[keys.join(','),...rows.map(r=>keys.map(k=>r[k]).join(','))].join('\n')+'\n');
}
function expected(rounds,readback,body=false){
    assert.equal(typeof body,'boolean');
    const rules=body?[3,4,100,101]:[3,4,100];
    assert(Number.isInteger(rounds)&&rounds>=1&&rounds<=4&&typeof readback==='boolean');
    const all=[];
    function window(round,seed,rule){
        const mode=rule===4?' -LumeSocial':rule===100?' -LumeWorkingShore':rule===101?' -LumeLoad':'';
        return {name:[round,seed,rule].join('-'),seed,rule,first:seed===71028?21438:9600,build:'Live100',
            options:'-LumeBench -LumeLive -LumePace10 -LumeLiveCheck -LumeSeed='+seed+mode+
                (seed===709?' -LumeReadback100':'')};
    }
    for(let i=1;i<=rounds;i++){
        const list=rules.map(r=>window(i,91638,r));
        list.push(window(i,71028,100));
        all.push(...(i%2?list:list.reverse()));
    }
    if(readback)for(const r of rules)all.push(window(0,709,r));
    return all;
}
function checkState(job,states,native){
    const map=new Map(native.map(n=>[n.tick,n]));
    assert.equal(map.size,native.length,'duplicate native tick');
    const readback=job.seed===709;
    const end=states.at(-1).tick;
    const events=[['start',job.first],['warm',job.first]];
    if(readback){
        events.push(['save',9600],['restore',9600],['seek',115200],['save',115200],['restore',115200]);
        for(let i=0;i<9;i++)events.push([i?'rewind':'firstRewind',115199],['return',115200]);
        if(job.rule===100||job.rule===101)events.push(['copy159',115200]);
        events.push(['continue',116080]);
        assert.deepEqual(native.map(n=>n.tick),[9600,115199,115200,116080]);
    }else events.push(['finish',end]);
    assert.deepEqual(states.map(s=>[s.event,s.tick]),events,'operation order or endpoint');
    for(const s of states){
        const n=map.get(s.tick);
        assert(n&&s.seed===job.seed&&s.rule===job.rule,'wrong seed, rule or native endpoint');
        same(s,n,['pop','lives','rng',...hashFields]);
        for(const k of ['rng',...hashFields])assert(Number.isInteger(s[k])&&s[k]>=0&&s[k]<=4294967295,k);
        assert.equal(s.memory!==0,job.rule===4);
        for(const k of ['rules','body','lights'])assert.equal(s[k]!==0,[100,101].includes(job.rule),k);
        assert(s.pop<=256&&s.lives>=s.pop&&s.contextBytes>0&&s.rowBytes>0&&s.workingSet>0&&s.privateBytes>0);
        assert(s.ringBytes>=32*(s.contextBytes+53660)&&s.ledgerBytes>=s.lives*s.rowBytes&&s.portraitBytes>=0,'allocation');
        assert(Number.isFinite(s.ms)&&s.ms>=0);
    }
}
function checkClock(job,frames,native,end){
    const first=job.first,last=end.tick;
    assert(frames.length>0&&frames.length<=8192&&last===frames.at(-1).tick,'incomplete frames');
    assert.equal(native.length,last-first+1,'incomplete native ticks');
    let raw=0,dt=0,step=0,wall=0,maxError=0,clamps=0,hauls=0,effects=0,examples=0;
    const ms=[],population=[],held=[];
    native.forEach((n,i)=>{
        assert.equal(n.tick,first+i,'native order');
        assert(n.pop<=256&&n.held<=n.pop&&n.hauls<=192&&n.effects<=320);
        hauls+=n.hauls;effects+=n.effects;examples+=n.example;
    });
    assert.equal(examples,+(job.seed===71028),'worked encounter');
    if(job.seed===71028)assert.equal(native[23838-first]?.example,1,'worked tick');
    frames.forEach((f,i)=>{
        assert.equal(f.frame,i,'frame order');
        assert(f.raw>0&&f.dt>0&&f.wall>0&&Math.abs(f.dt-Math.max(.0001,Math.min(.25,f.raw)))<1e-8,'invalid dt');
        // Older traces predate stall recovery. Always keep the raw engine
        // delta, the presentation cap and real wall time independently.
        const expectedStep=i&&f.dt>=.25&&f.wall>.25&&f.wall<=2?Math.fround(f.wall):f.dt;
        if('step' in f)assert(Math.abs(f.step-expectedStep)<1e-7,'incorrect stall recovery');
        raw+=f.raw;dt+=f.dt;step+=f.step??f.dt;wall+=f.wall;clamps+=+(f.raw!==f.dt);
        const n=native[f.tick-first];
        assert(n&&f.tick===Math.floor(f.cursor)&&f.steps===f.tick-first,'missing step');
        assert(Math.abs(f.cursor-first-160*step)<1e-5,'cursor drift');
        maxError=Math.max(maxError,Math.abs(f.steps-160*('step' in f?step:raw)));
        same(f,n,['pop','held','rng','decisions','sequence']);
        ms.push(f.wall*1000);population.push(f.pop);held.push(f.held);
    });
    assert(Math.min(dt,raw,wall)>=30-1e-8&&wall<=45,'short live window');
    assert(Math.abs(end.ms-wall*1000)<.0001,'wall interval sum');
    const ticks=last-first,gameError=ticks-160*raw,wallError=ticks-160*wall;
    const ok=maxError<=1.000001&&Math.abs(wallError)<=1.000001;
    ms.sort((a,b)=>a-b);
    const pct=p=>rounded(ms[Math.floor(p*ms.length)]);
    return {first,last,ticks,frames:frames.length,raw:rounded(raw),dt:rounded(dt),wall:rounded(wall),
        ticksPerGameSecond:rounded(ticks/raw),ticksPerWallSecond:rounded(ticks/wall),
        gameError:rounded(gameError),wallError:rounded(wallError),step:rounded(step),maxStepError:rounded(maxError),clamps,
        decisions:frames.at(-1).decisions,sequence:frames.at(-1).sequence,
        minPop:Math.min(...population),maxPop:Math.max(...population),maxHeld:Math.max(...held),hauls,effects,
        meanMs:rounded(1000*wall/ms.length),p50:pct(.50),p95:pct(.95),p99:pct(.99),
        above33:ms.filter(v=>v>33).length,above33_333:ms.filter(v=>v>33.333).length,pass:+ok};
}
function checkFiles(dir,job,build){
    const readback=job.seed===709;
    assert.equal(text(path.join(dir,'Saved/LiveDone.txt')),'LUMEN_LIVE_100');
    assert(!fs.existsSync(path.join(dir,'Saved/LiveFailure.txt')),'probe reported a failure');
    const files=fs.readdirSync(dir,{recursive:true}).filter(f=>/\.lumen(?:\.part)?$/i.test(f));
    assert.equal(files.length,readback?2:0,'unexpected saves');
    const pending=new Set([9600,115200]);
    for(const name of files){
        const save=JSON.parse(text(path.join(dir,name)));
        assert([100001,101001,102001,103001,104001,105001,106001,110001,111001,112001,120001,121001,122001,123001,124001,125001,126001,127001,128001,129001].includes(save.schema),'unknown save schema');
        assert.equal(path.basename(path.dirname(name)),'ProofWorlds'+Math.floor(save.schema/1000));
        assert(save.seed===709&&save.rules===job.rule&&pending.delete(save.tick),'readback save');
    }
    const [load,...rest]=read(path.join(dir,'Load.csv'));
    assert(!rest.length&&load.sha256===build.probe&&load.build===job.build&&load.options===job.options,'launch identity');
    assert(load.polls>=2&&load.overlap<=load.polls&&load.peakWS>0&&load.maxPrivate>0,'monitor');
    return load;
}
function report(out){
    const session=JSON.parse(text(path.join(out,'LiveSession.json')));
    const {build,plan,jobs}=session;
    for(const k of ['probe','reader','original'])validHash(build[k]);
    assert.notEqual(build.probe,build.original);
    assert.deepEqual(plan,expected(session.rounds,session.readback,session.body),'window plan');
    const summary=[],operations=[];
    let index=0;
    for(const window of plan){
        for(let attempt=1;attempt<=3;attempt++){
            const job=jobs[index++];
            assert(job&&job.name===window.name&&job.attempt===attempt&&job.run===window.name+'-'+attempt,'run order');
            const dir=path.join(out,job.run);
            const load=checkFiles(dir,window,build);
            assert.equal(digest(path.join(dir,'Native.csv')),job.native,'independent replay changed');
            const native=read(path.join(dir,'Native.csv')),states=read(path.join(dir,'Saved/LiveState.csv'));
            checkState(window,states,native);
            const head={run:job.run,accepted:+!load.overlap,polls:load.polls,overlap:load.overlap,
                peakWS:load.peakWS,maxPrivate:load.maxPrivate};
            for(const state of states)operations.push({...head,...state});
            if(window.seed!==709){
                const frames=read(path.join(dir,'Saved/LiveFrames.csv'));
                const end=states.at(-1);
                const clock=checkClock(window,frames,native,end);
                summary.push({...head,seed:window.seed,rule:window.rule,...clock,rng:end.rng,
                    ...Object.fromEntries(hashFields.map(k=>[k,end[k]])),ringBytes:end.ringBytes,ledgerBytes:end.ledgerBytes});
            }
            if(!load.overlap)break;
            assert(attempt<3,'no clean attempt');
        }
    }
    assert.equal(index,jobs.length,'unexpected trials');
    write(path.join(out,'LiveSummary.csv'),summary);
    write(path.join(out,'LiveOperations.csv'),operations);
    for(const r of summary)console.log(r.run,r.accepted?'clean':'overlap',r.ticks,'ticks,',r.wall,
        'wall seconds,',r.ticksPerWallSecond,'ticks/s,',r.decisions,'decisions,',r.pass?'PASS':'MISS');
    assert(summary.every(r=>!r.accepted||r.pass),'one-tick tolerance exceeded, inspect LiveSummary.csv');
    console.log('PASS native checkpoints, live decisions, elapsed clocks and save isolation');
}
function selfTest(){
    const plan=expected(2,true);
    assert.equal(plan.length,11);
    const expanded=expected(2,true,true);
    assert.equal(expanded.length,14);
    assert.deepEqual(expanded.filter(w=>w.rule===101).map(w=>w.name),['1-91638-101','2-91638-101','0-709-101']);
    assert(expanded.filter(w=>w.rule===101).every(w=>w.options.endsWith('-LumeLoad')||w.options.endsWith('-LumeLoad -LumeReadback100')));
    const job=plan[3],first=job.first;
    const native=Array.from({length:4801},(_,i)=>({tick:first+i,pop:40,lives:50,rng:42,held:5,
        hauls:4,effects:1,example:+(i===2400),decisions:7*i,sequence:i,
        world:21,tide:22,memory:0,rules:23,body:24,lights:25,history:26}));
    const frames=Array.from({length:240},(_,frame)=>{
        const n=native[20*(frame+1)];
        return {...n,frame,raw:.125,dt:.125,wall:.125,cursor:n.tick,steps:n.tick-first};
    });
    const state=(n,event,ms)=>({...n,event,ms,seed:job.seed,rule:job.rule,contextBytes:2832256,rowBytes:88,
        ringBytes:93000000,ledgerBytes:90112,portraitBytes:40960,workingSet:800000000,privateBytes:900000000});
    const events=[state(native[0],'start',0),state(native[0],'warm',900),state(native.at(-1),'finish',30000)];
    const verify=()=>{checkState(job,events,native);return checkClock(job,frames,native,events[2]);};
    assert.equal(verify().pass,1);
    for(const [entry,key] of [[frames[2],'decisions'],[frames[1],'sequence'],[frames[3],'steps'],[frames[9],'rng'],
        [frames[3],'pop'],[frames[10],'cursor'],[native[2400],'example'],...hashFields.map(k=>[events[2],k])]){
        entry[key]++;assert.throws(verify);entry[key]--;
    }
    frames[0].wall+=.01;events[2].ms+=10;
    assert.equal(verify().pass,0);
    frames[0].wall-=.01;events[2].ms-=10;
    // Replace twelve 125 ms frames by one genuine 1.5 s gap. Unreal
    // supplied 400 ms to the game. The observer used 250 ms for the HUD.
    frames.splice(1,11);
    frames.forEach((f,i)=>{f.frame=i;f.step=f.dt;});
    Object.assign(frames[1],{raw:.4,dt:.25,step:1.5,wall:1.5});
    // Extend the fixture so even the clamped clock covers 30 seconds.
    for(let j=1;j<=12;j++){
        for(let k=0;k<20;k++){
            const i=native.length;
            native.push({...native.at(-1),tick:first+i,decisions:i*7,sequence:i});
        }
        const n=native.at(-1);
        frames.push({...n,frame:frames.length,raw:.125,dt:.125,step:.125,wall:.125,cursor:n.tick,steps:n.tick-first});
    }
    events[2]=state(native.at(-1),'finish',31500);
    assert.equal(verify().pass,1);
    frames[1].step=.25;
    assert.throws(verify,/incorrect stall recovery/);
    frames[1].step=1.5;
    frames.pop();assert.throws(verify);
    console.log('PASS synthetic 30 s schedule, step, decision order, hash, population, contact and wall-drift checks');
}
if(process.argv[2]==='--self-test')selfTest();
else report(process.argv[2]);
