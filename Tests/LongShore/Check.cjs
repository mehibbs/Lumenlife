'use strict';
// Independent checks on the published tables. The launchers additionally
// check native ticks, decision digests, flags, overlap and save envelopes.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const base = process.argv[2] || path.resolve(__dirname,'../../Notes/Data/10.7');
const reference = '296d42d5dc3aa7a038fa52bf823f3693fd3efcbe1b0be0fd8a1c299a597d33d9';
const release = '8cee042b9a6ad7796158f0b38cc618eda3737c2c942acce9e4ad7fb3633a7c15';
function rows(file){
    const lines = fs.readFileSync(path.join(base,file+'.csv'),'utf8').trim().split(/\r?\n/);
    const names = lines.shift().split(',');
    assert.equal(new Set(names).size,names.length,file);
    return lines.map(line=>{
        const fields=line.split(',');
        assert.equal(fields.length,names.length,file);
        return Object.fromEntries(fields.map((v,i)=>[names[i],v]));
    });
}
const median = a => {
    const b=a.map(Number).sort((x,y)=>x-y);
    assert(b.length&&b.every(Number.isFinite));
    return (b[(b.length-1)>>1]+b[b.length>>1])/2;
};
const near = (x,y,limit=1e-7) => assert(Math.abs(x-y)<=limit,x+' vs '+y);
function equal(a,b,keys){
    for(const key of keys.split(' '))assert(a[key]!==undefined&&a[key]===b[key],key+' mismatch in '+a.run);
}
function pairs(all,fields,expected){
    const accepted=[];
    const groups=Object.groupBy(all,r=>fields.map(k=>r[k]).join('/'));
    assert.equal(Object.keys(groups).length,expected);
    for(const group of Object.values(groups)){
        assert([2,4,6].includes(group.length));
        for(let i=0;i<group.length;i+=2){
            const a=group[i],b=group[i+1];
            assert(+a.order===1&&+b.order===2&&+a.attempt===1+i/2&&b.attempt===a.attempt);
            const clean=+a.overlap===0&&+b.overlap===0;
            assert.equal(clean,i+2===group.length);
            if('accepted' in a)assert(+a.accepted===+clean&&+b.accepted===+clean);
            if(clean)accepted.push(a,b);
        }
    }
    return accepted;
}
function intervals(all,file){
    const ms=rows(file);
    assert.equal(ms.length,720);
    assert.deepEqual(Object.keys(ms[0]),all.map(r=>r.run));
    for(const r of all){
        const times=ms.map(t=>+t[r.run]).sort((a,b)=>a-b);
        assert(times.every(v=>Number.isFinite(v)&&v>0));
        const mean=times.reduce((a,b)=>a+b)/720;
        if(r.mean)near(mean,r.mean);
        for(const [key,index] of [['p50',360],['p95',684],['p99',712]])near(times[index],r[key],.00506);
        assert.equal(times.filter(t=>t>33).length,+r.above33);
        assert(times.filter(t=>t>33.333).length<=+r.above33_333&&times.filter(t=>t>=33.333).length>=+r.above33_333);
        assert(+r.polls>0&&+r.peakWS>0&&+r.maxPrivate>0);
    }
}
function verifyModes(){
    const all=rows('Modes/Modes');
    const old=rows('../9.7/Modes');
    const clean=pairs(all,['round','cell'],32);
    for(const r of all){
        r.run=[r.round,r.cell,r.attempt,r.order].join('-');
        const control=old.find(v=>r.seed===v.seed&&r.speed===v.speed&&r.social===v.social);
        assert.equal(+r.social,(+r.round + +r.cell + +r.order - 1)%2);
        equal(r,control,'world tide memory tick min max scale tier');
    }
    intervals(all,'Modes/Modes-ms');
    console.log('PASS',clean.length,'clean mode records,',all.length-clean.length,'repeated');
}
function verifyFrames(follow=false){
    const dir=follow?'FollowUp/':'Frames/';
    const data=rows(dir+'Frames'), summary=rows(dir+'Summary'), endpoints=rows(dir+'Endpoints');
    const count=follow?40:128;
    const prior=follow?'3b68b68fb0b2f8579239ba1d21b24bd7d3f169df060eef82a378ef81487def84':reference;
    assert.equal(endpoints.length,32);
    const clean=pairs(data,['round','cell'],count);
    const joined=rows(dir+'Pairs');
    assert.equal(summary.length,count/2);
    assert.equal(joined.length,count);
    intervals(data,dir+'Frames-ms');
    if(follow){
        assert.deepEqual(endpoints,rows('Frames/Endpoints'));
        const old=rows(dir+'Excluded');
        assert(old.length===20&&old.every(r=>r.round==='2'&&r.excluded==='other-activity'));
        intervals(old,dir+'Excluded-ms');
        const misses=rows('Frames/Summary').filter(s=>+s.arm&&+s.over10).map(s=>+s.cell);
        assert.deepEqual(misses,[6,9,29,30,31]);
        assert(data.every(r=>misses.includes(+r.cell%40)));
    }
    for(const r of data){
        const ref=endpoints.find(e=>r.seed===e.seed&&r.speed===e.speed&&r.mode===e.mode);
        equal(r,ref,'tick world tide memory min max');
        assert.equal(+r.tick,9600+216*r.speed);
        assert.equal(+r.scale,r.speed==='10'?75:r.speed==='3'?87:100);
        assert.equal(+r.tier,r.speed==='10'?2:r.speed==='3'?1:0);
        const mixed=+r.cell<40&&(r.comparison==='Load'||r.comparison==='Working');
        const bin=+r.arm||mixed?'Candidate':'Reference';
        assert.equal(r.build,bin);
        assert.equal(r.sha256.toLowerCase(),bin==='Reference'?prior:release);
        assert.equal(r.mode,+r.arm||!mixed?r.comparison:r.comparison==='Load'?'Working':'Ordinary');
        if(r.mode==='Load'||r.mode==='Working')equal(r,ref,'rules body lights');
        near(+r.fixedTicksPerSecond,16000*r.speed/(60*r.mean));
    }
    assert.equal(new Set(joined.map(p=>p.control)).size,count);
    assert.equal(new Set(joined.map(p=>p.trial)).size,count);
    for(const p of joined){
        const a=clean.find(r=>r.run===p.control),b=clean.find(r=>r.run===p.trial);
        assert(a&&b&&+a.arm===0&&+b.arm===1&&a.order!==b.order);
        for(const r of [a,b])equal(r,p,'comparison seed round cell speed scene');
        near(+p.p95ChangePct,100*(b.p95/a.p95-1));
        near(+p.meanChangePct,100*(b.mean/a.mean-1));
    }
    const cells=new Set();
    for(const s of summary){
        const set=clean.filter(r=>s.cell===r.cell&&s.arm===r.arm);
        assert.equal(set.length,4);
        assert.equal(set.filter(r=>+r.order===1).length,2);
        for(const r of set)equal(r,s,'comparison scene seed speed build mode min max');
        for(const k of ['mean','p50','p95','p99','fps','fixedTicksPerSecond'])near(s[k],median(set.map(r=>r[k])));
        for(const k of ['above33','above33_333'])assert.equal(+s[k],set.reduce((n,r)=>n+Number(r[k]),0));
        const delta=median(joined.filter(p=>p.cell===s.cell).map(p=>p.p95ChangePct));
        near(s.pairedP95ChangePct,delta);
        assert.equal(+s.over10,+(delta>10));
        cells.add([s.cell,s.comparison,s.scene,s.speed,s.arm].join('/'));
    }
    assert.equal(cells.size,count/2);
    console.log('PASS',clean.length,'clean launches,',data.length-clean.length,'repeated for overlap');
}
function verifyLive(){
    const all=rows('Live/LiveSummary'), ops=rows('Live/LiveOperations');
    const live=all.filter(r=>+r.accepted);
    assert.equal(live.length,10);
    for(const s of all){
        assert.equal(+s.accepted,+(+s.overlap===0));
        assert(+s.wall>=30-1e-7&&+s.decisions>0&&+s.ticks===s.last-s.first);
        near(s.ticksPerWallSecond,s.ticks/s.wall,.00001);
        near(s.wallError,s.ticks-160*s.wall,.00001);
        assert.equal(+s.pass,+(+s.maxStepError<=1.000001&&Math.abs(s.wallError)<=1.000001));
        const r=ops.find(v=>v.run===s.run&&v.event==='finish');
        equal(s,r,'accepted overlap seed rule rng world tide memory rules body lights history ringBytes ledgerBytes');
    }
    for(const rule of [3,4,100,101]){
        const read=ops.filter(r=>+r.rule===rule&&r.seed==='709'&&+r.accepted);
        const events=k=>read.filter(r=>r.event===k);
        assert.equal(live.filter(r=>+r.rule===rule&&r.seed==='91638').length,2);
        assert.equal(events('restore').length,2);
        for(const tick of [9600,115200]){
            const item=k=>events(k).find(r=>+r.tick===tick);
            equal(item('save'),item('restore'),'rule tick pop lives rng world tide memory rules body lights history');
        }
        assert.equal(events('rewind').length,8);
        assert.equal(events('return').length,9);
        assert.equal(events('continue')[0].tick,'116080');
        for(const r of events('return'))equal(r,events('restore')[1],'world tide memory rules body lights history rng');
    }
    assert.equal(live.filter(r=>r.seed==='71028'&&r.rule==='100'&&+r.effects>0).length,2);
    console.log('PASS four save histories and',live.length,'live windows with',live.filter(r=>!+r.pass).length,'misses');
}
function verifyEngine(){
    const runs=rows('Engine/Jobs'),frames=rows('Engine/Frames'), events=rows('Engine/Operations');
    const endpoints=rows('Engine/Endpoints');
    const clean=pairs(runs,['round'],2);
    for(const job of runs){
        const same=r=>r.round===job.round&&r.attempt===job.attempt&&r.order===job.order;
        const samples=frames.filter(same), ops=events.filter(same);
        assert.equal(samples.length,(15+Number(job.social))*7);
        for(const r of [...samples,...ops]){
            assert.equal(r.social,job.social);
            const match=endpoints.find(e=>e.seed===r.seed&&e.social===r.social&&e.tick===(r.last||r.tick));
            equal(r,match,'world tide memory');
        }
        for(const k of ['map','history','journeyBook','liveTrip','exampleTrip'])assert(ops.some(r=>r.event===k));
        for(const k of ['journeys','recording','timeline','family','old','wall']){
            const set=samples.filter(s=>s.scene===k);
            assert.equal(new Set(set.map(s=>s.metric)).size,7);
            assert(+set.find(s=>s.metric==='frame').mean>0);
        }
    }
    console.log('PASS',clean.length,'clean engine runs and',endpoints.length,'native endpoints');
}
function verifyDrawing(){
    const runs=rows('Draw/Draw'), stages=rows('Draw/Draw-stages');
    const clean=pairs(runs,['round','cell'],2);
    for(const r of runs){
        r.run=[r.round,r.cell,r.attempt,r.order].join('-');
        const set=stages.filter(x=>x.run===r.run);
        assert.equal(set.length,720);
        assert(set.every((x,i)=>+x.frame===i&&+x.vertices>0&&+x.build>0&&+x.upload>0));
        const baseline=rows('Modes/Modes').find(v=>v.speed==='10'&&v.seed==='91638'&&v.social===r.social);
        equal(r,baseline,'world tide memory tick min max scale tier');
    }
    intervals(runs,'Draw/Draw-ms');
    console.log('PASS',clean.length,'clean geometry profiles');
}
const checks={modes:verifyModes,frames:verifyFrames,follow:()=>verifyFrames(true),live:verifyLive,engine:verifyEngine,draw:verifyDrawing};
for(const phase of process.argv.length>3?process.argv.slice(3):Object.keys(checks))checks[phase]();
