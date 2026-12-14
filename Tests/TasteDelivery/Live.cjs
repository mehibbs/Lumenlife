'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {text,json,sha,number,uint,read,write,load,collect}=require('../FormsDelivery/Common.cjs');
const {hashes,trace,same}=require('./Reference.cjs');

// Read back the production save at its own tick. The world checksum alone
// does not cover the two extensions, shore state, or the wild ledger.
function saves(dir){
    const files=fs.readdirSync(dir,{recursive:true}).filter(name=>/\.lumen(?:\.part)?$/i.test(name));
    const rows=files.map(name=>{
        assert.equal(path.dirname(name),path.join('Saved','ProofWorlds112'),'unexpected save folder');
        const leaf=path.basename(name);
        const data=json(path.join(dir,name));
        assert(data.format==='lumen-11.2'&&data.schema===112001&&data.rules===112&&data.seed===91638&&data.hz===16,
            'autosave identity');
        assert(leaf.startsWith('Lumenlife-112TasteAuto-91638-'+data.tick+'-'+data.focus+'-')&&
            /-[a-fA-F0-9]{8}-[a-fA-F0-9]{8}\.lumen$/.test(leaf),'unexpected save prefix');
        const bytes=Buffer.from(data.origin,'base64');
        assert(bytes.length===2607084&&bytes.readInt32LE(0)===data.tick&&bytes.toString('base64')===data.origin);
        let value=2166136261;
        for(const b of bytes)value=Math.imul(value^b,16777619);
        assert.equal(value>>>0,data.checksum,'autosave world');
        return {tick:data.tick,world:data.checksum,tide:data.tide,memory:data.social,rules:data.rulesHash,
            body:data.bodyHash,lights:data.lightsHash,blueprint:data.blueprintHash,taste:data.tasteHash};
    });
    return rows.sort((a,b)=>a.tick-b.tick);
}
function near(a,b,tolerance,label){
    assert(Math.abs(a-b)<=tolerance,label);
}
function verify(job,states,frames,native,autosaves,opening){
    const first=9600,last=uint(states.at(-1),'tick'),ticks=last-first;
    assert(ticks>0&&last<=116080&&job.seed===91638&&job.rule===112&&job.speed===10);
    const dates=autosaves.map(r=>r.tick);
    assert.equal(dates.length,job.seconds===300?2:0,'autosave count');
    const counts=trace(native,first,last,dates,opening);
    for(const save of autosaves)same(save,native[save.tick-first],['tick',...hashes.filter(k=>k!=='history')]);
    assert.deepEqual(states.map(r=>[r.event,uint(r,'tick')]),[['start',first],['warm',first],['finish',last]]);
    for(const s of states){
        assert(+s.seed===job.seed&&+s.rule===112&&+s.width===1920&&+s.height===1080&&+s.scale===75&&+s.tier===2);
        assert(uint(s,'contextBytes')>0&&s.contextBytes===states[0].contextBytes);
        assert(number(s,'workingSet')>0&&number(s,'privateBytes')>0);
        same(s,native[s.tick-first],['pop','lives','rng',...hashes]);
    }
    assert(number(states[0],'ms')===0&&number(states[1],'ms')>0);
    assert(frames.length&&frames.length<=131072&&+frames.at(-1).tick===last);
    let raw=0,dt=0,step=0,wall=0,auto=0,clamps=0,recovered=0,maxStepError=0;
    let minPop=256,maxPop=0,maxHeld=0;
    const samples=[],expected=[];
    for(const [i,r] of frames.entries()){
        assert.equal(uint(r,'frame'),i,'frame order');
        const input=number(r,'raw'),display=number(r,'dt'),advance=number(r,'step'),elapsed=number(r,'wall');
        assert(input>0&&elapsed>0);
        near(display,Math.max(.0001,Math.min(.25,input)),1e-8,'presentation clamp');
        const recovery=i>0&&display>=.25&&elapsed>.25&&elapsed<=2;
        near(advance,recovery?Math.fround(elapsed):display,1.3e-7,'fast clock recovery');
        raw+=input;
        dt+=display;
        step+=advance;
        wall+=elapsed;
        clamps+=Number(display!==input);
        recovered+=Number(recovery);
        const cursor=number(r,'cursor'),tick=uint(r,'tick');
        assert(tick===Math.floor(cursor)&&tick>=first&&tick<=last&&uint(r,'steps')===tick-first);
        near(cursor,first+160*step,.00002,'cursor drift');
        maxStepError=Math.max(maxStepError,Math.abs(tick-first-160*step));
        same(r,native[tick-first],['pop','held','rng','decisions','sequence']);
        samples.push(elapsed*1000);
        minPop=Math.min(minPop,+r.pop);
        maxPop=Math.max(maxPop,+r.pop);
        maxHeld=Math.max(maxHeld,+r.held);
        auto=Math.fround(auto+Math.fround(display));
        if(auto>=120){expected.push(tick);auto=0;}
        if(i+1<frames.length)assert(Math.min(raw,dt,wall)<job.seconds+1e-7,'late stop');
    }
    assert.deepEqual(dates,expected,'autosave schedule');
    assert(Math.min(raw,dt,wall)>=job.seconds-1e-7&&wall<=job.seconds+30,'live duration');
    near(wall*1000,number(states.at(-1),'ms'),.0001,'wall interval sum');
    const wallError=ticks-160*wall,gameError=ticks-160*raw;
    samples.sort((a,b)=>a-b);
    const pct=p=>samples[Math.floor(p*samples.length)];
    return {first,last,ticks,frames:frames.length,raw,dt,step,wall,clamps,recovered,maxStepError,
        ticksPerWallSecond:ticks/wall,ticksPerGameSecond:ticks/raw,wallError,gameError,
        decisions:+frames.at(-1).decisions,sequence:+frames.at(-1).sequence,minPop,maxPop,maxHeld,...counts,
        meanMs:wall*1000/frames.length,p50:pct(.5),p95:pct(.95),p99:pct(.99),
        above33:samples.filter(x=>x>33).length,above33_333:samples.filter(x=>x>33.333).length,
        autosaves:dates.join('/'),pass:+(maxStepError<=1.000001&&Math.abs(wallError)<=1.000001)};
}
function live(out,jobs,digest,opening){
    const all=[],checkpoints=[];
    const summary=collect(path.join(out,'Live'),jobs,1,(job,dir,attempt)=>{
        const saved=path.join(dir,'Saved');
        const info=load(dir,job,attempt,digest,['LiveFrames.csv','LiveState.csv','LiveDone.txt']);
        assert(text(path.join(saved,'LiveDone.txt'))==='LUMEN_TASTE_112'&&!fs.existsSync(path.join(saved,'LiveFailure.txt')));
        const states=read(path.join(saved,'LiveState.csv')),end=states.at(-1),autosaves=saves(dir);
        const replay=path.join(dir,'Native.csv');
        assert.equal(sha(replay),text(path.join(dir,'Native.sha256')),'changed live replay');
        const clock=verify(job,states,read(path.join(saved,'LiveFrames.csv')),read(replay),autosaves,opening);
        const identity={...info,seed:job.seed,rule:job.rule,seconds:job.seconds};
        for(const s of states)all.push({...identity,accepted:+!info.overlap,...s});
        for(const s of autosaves)checkpoints.push({run:info.run,accepted:+!info.overlap,...s});
        return {...identity,...clock,...Object.fromEntries(['rng',...hashes].map(k=>[k,+end[k]]))};
    });
    write(path.join(out,'LiveSummary.csv'),summary);
    write(path.join(out,'LiveStates.csv'),all);
    write(path.join(out,'Autosaves.csv'),checkpoints);
    const misses=summary.filter(r=>r.accepted&&!r.pass).map(r=>r.run);
    console.log('Verified',summary.length,'live captures, 11 accepted. One-tick misses',misses.join(',')||'none');
    return {observed:summary.length,accepted:11,misses,summary};
}
module.exports={live,verify,saves};
