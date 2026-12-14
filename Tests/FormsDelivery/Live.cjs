'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {text,json,read,write,sha,number,uint,plan,load,collect}=require('./Common.cjs');
const hashes=['world','tide','memory','rules','body','lights','blueprint','history'];
const near=(x,y,tol,why)=>assert(Math.abs(x-y)<=tol,why);
function compare(observed,native,keys){
    for(const k of keys)assert.equal(uint(observed,k),uint(native,k),k+' at tick '+observed.tick);
}
function verify(job,states,frames,native){
    const first=9600,last=uint(states.at(-1),'tick'),ticks=last-first;
    assert(last>first&&native.length===ticks+1,'native coverage');
    assert.deepEqual(states.map(r=>[r.event,uint(r,'tick')]),[['start',first],['warm',first],['finish',last]]);
    for(const r of states){
        assert(+r.seed===job.seed&&+r.rule===110&&+r.width===1920&&+r.height===1080&&+r.scale===75&&+r.tier===2,
            'live profile');
        assert(+r.rules===655854939&&+r.blueprint>0&&+r.memory===0&&+r.contextBytes>0&&
            +r.workingSet>0&&+r.privateBytes>0&&+r.lives>=+r.pop,'live identity');
        compare(r,native[r.tick-first],['pop','lives','rng',...hashes]);
    }
    assert(+states[0].ms===0&&number(states[1],'ms')>0,'warm boundary');
    let hauls=0,effects=0;
    for(let j=0;j<native.length;j++){
        const n=native[j];
        assert(uint(n,'tick')===first+j&&uint(n,'pop')<=256&&uint(n,'held')<=+n.pop,'native tick order');
        assert(uint(n,'hauls')<=192&&uint(n,'effects')<=320,'native work bounds');
        hauls+=+n.hauls;effects+=+n.effects;
    }
    assert(frames.length&&frames.length<=131072&&+frames.at(-1).tick===last,'incomplete live frames');
    let raw=0,dt=0,step=0,wall=0,maxError=0,clamps=0,recovered=0,auto=0;
    let minPop=256,maxPop=0,maxHeld=0;
    const samples=[],autosaves=[];
    for(const [i,f] of frames.entries()){
        assert(uint(f,'frame')===i,'live frame order');
        const input=number(f,'raw'),display=number(f,'dt'),advance=number(f,'step'),elapsed=number(f,'wall');
        assert(input>0&&elapsed>0,'nonpositive live delta');
        near(display,Math.max(.0001,Math.min(.25,input)),1e-8,'presentation clamp');
        // FLumeFastClock has no preceding fast frame on the first live draw.
        const recovery=i>0&&display>=.25&&elapsed>.25&&elapsed<=2;
        near(advance,recovery?Math.fround(elapsed):display,1.3e-7,'stall recovery');
        raw+=input;dt+=display;step+=advance;wall+=elapsed;
        clamps+=+(input!==display);recovered+=+recovery;
        const cursor=number(f,'cursor'),tick=uint(f,'tick');
        assert(tick===Math.floor(cursor)&&tick>=first&&tick<=last&&uint(f,'steps')===tick-first,'tick loss');
        near(cursor,first+160*step,.00002,'cursor drift');
        maxError=Math.max(maxError,Math.abs(tick-first-160*step));
        compare(f,native[tick-first],['pop','held','rng','decisions','sequence']);
        samples.push(elapsed*1000);
        minPop=Math.min(minPop,+f.pop);maxPop=Math.max(maxPop,+f.pop);maxHeld=Math.max(maxHeld,+f.held);
        auto=Math.fround(auto+Math.fround(display));
        if(auto>=120){autosaves.push(tick);auto=0;}
        if(i+1<frames.length)assert(Math.min(raw,dt,wall)<job.seconds+1e-7,'late live stop');
    }
    assert(Math.min(raw,dt,wall)>=job.seconds-1e-7&&wall<=job.seconds+30,'short or excessive live window');
    near(wall*1000,number(states.at(-1),'ms'),.0001,'wall interval sum');
    const wallError=ticks-160*wall,gameError=ticks-160*raw;
    samples.sort((a,b)=>a-b);
    const pct=p=>samples[Math.floor(p*samples.length)];
    return {first,last,ticks,frames:frames.length,raw,dt,step,wall,clamps,recovered,maxStepError:maxError,
        ticksPerWallSecond:ticks/wall,ticksPerGameSecond:ticks/raw,wallError,gameError,
        decisions:+frames.at(-1).decisions,sequence:+frames.at(-1).sequence,minPop,maxPop,maxHeld,hauls,effects,
        meanMs:wall*1000/frames.length,p50:pct(.5),p95:pct(.95),p99:pct(.99),
        above33:samples.filter(x=>x>33).length,above33_333:samples.filter(x=>x>33.333).length,
        autosaves:autosaves.join('/'),pass:+(maxError<=1.000001&&Math.abs(wallError)<=1.000001)};
}
function checkSaves(dir,clock){
    const files=fs.readdirSync(dir,{recursive:true}).filter(p=>/\.lumen(?:\.part)?$/i.test(p));
    const ticks=[];
    for(const name of files){
        assert(path.dirname(name)===path.join('Saved','ProofWorlds110')&&
            /^Lumenlife-110FormsAuto-.*\.lumen$/.test(path.basename(name)),'unexpected save');
        const save=json(path.join(dir,name));
        assert(save.schema===110001&&save.seed===91638&&save.rules===110&&save.blueprintHash>0&&
            save.rulesHash===655854939&&save.hz===16,'autosave identity');
        const bytes=Buffer.from(save.origin,'base64');
        let hash=2166136261;
        for(const b of bytes)hash=Math.imul(hash^b,16777619);
        assert(bytes.readInt32LE(0)===save.tick&&(hash>>>0)===save.checksum,'autosave world');
        ticks.push(save.tick);
    }
    assert.equal(ticks.sort((a,b)=>a-b).join('/'),clock.autosaves,'autosave schedule');
}
function live(out,digest){
    const states=[];
    const summary=collect(path.join(out,'Live'),plan().live,1,(job,dir,attempt)=>{
        const saved=path.join(dir,'Saved');
        const info=load(dir,job,attempt,digest,['LiveFrames.csv','LiveState.csv','LiveDone.txt']);
        assert(text(path.join(saved,'LiveDone.txt'))==='LUMEN_FORMS_110'&&!fs.existsSync(path.join(saved,'LiveFailure.txt')),
            'diagnostic did not finish');
        const endpoints=read(path.join(saved,'LiveState.csv')),end=endpoints.at(-1);
        const nativeFile=path.join(dir,'Native.csv');
        assert.equal(sha(nativeFile),text(path.join(dir,'Native.sha256')),'changed live replay');
        const clock=verify(job,endpoints,read(path.join(saved,'LiveFrames.csv')),read(nativeFile));
        checkSaves(dir,clock);
        const identity={...info,seed:job.seed,rule:job.rule,seconds:job.seconds};
        for(const r of endpoints)states.push({...identity,accepted:+!info.overlap,...r});
        return {...identity,...clock,...Object.fromEntries(['rng',...hashes].map(k=>[k,+end[k]]))};
    });
    write(path.join(out,'LiveSummary.csv'),summary);
    write(path.join(out,'LiveStates.csv'),states);
    const misses=summary.filter(r=>r.accepted&&!r.pass).map(r=>r.run);
    console.log('Verified '+summary.length+' live captures, 11 accepted windows. One-tick misses: '+(misses.join(', ')||'none'));
    return {observed:summary.length,accepted:11,misses,summary};
}
module.exports={verify,checkSaves,live};
