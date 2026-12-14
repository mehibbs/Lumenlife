'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const {text,json,sha,validDigest,read,write,load,collect,plan:forms}=require('../FormsDelivery/Common.cjs');
const {key,endpoints}=require('./Reference.cjs');
const {live}=require('./Live.cjs');

function plan(){
    // Preserve the reviewed scene order, alternating starts and retry units.
    const prior=forms();
    const frames=prior.frames.map(r=>{
        const route=r.arm?'-LumeTaste':'-LumeEndlessForms';
        const pace=r.speed===.25?'-LumeQuarter':'-LumePace'+r.speed;
        return {...r,rule:r.arm?112:110,mode:r.arm?'Taste':'Blueprint',
            options:'-LumeBench -LumeLive -LumeSeed='+r.seed+' '+route+' '+pace};
    });
    const live=prior.live.map(r=>({...r,rule:112,
        options:'-LumeBench -LumeLive -LumeSeed=91638 -LumeTaste -LumePace10 -LumeLiveCheck'+
            (r.seconds===300?' -LumeSustained112':'')}));
    return {frames,live};
}
function capture(job,dir,attempt,digest,table){
    const info=load(dir,job,attempt,digest,['Performance.csv','Performance.txt']);
    const ref=table.get(key(job));
    const scale=job.speed===10?75:job.speed===3?87:100,tier=job.speed===10?2:job.speed===3?1:0;
    const fields=text(path.join(dir,'Saved/Performance.txt')).split(' | ');
    const stats=fields.shift().match(/^LUMEN_TIMING (\d+\.\d{2}) fps avg, p50 (\d+\.\d{2}) p95 (\d+\.\d{2}) p99 (\d+\.\d{2}) ms, >33ms (\d+) of 720$/);
    assert(stats,'Shipping summary');
    const expected=['live '+job.speed+'x','population '+ref.min+'..'+ref.max,'tick '+ref.tick,
        'state '+ref.world,'quality '+scale+'% tier '+tier,'tide '+ref.tide+' profile auto',
        'shore '+job.rule+' rules '+ref.rules+' body '+ref.body+' lights '+ref.lights,'blueprint '+ref.blueprint];
    if(job.rule===112)expected.push('taste '+ref.taste);
    const rng=fields.at(-1)?.startsWith('rng ');
    if(rng)expected.push('rng '+ref.rng);
    assert.deepEqual(fields,expected,'Shipping endpoint '+info.run);
    const rows=read(path.join(dir,'Saved/Performance.csv'));
    assert.equal(rows.length,720);
    const times=rows.map((r,i)=>{
        assert(r.frame===String(i)&&/^\d+\.\d{4}$/.test(r.ms)&&+r.ms>0&&Number.isFinite(+r.ms));
        return +r.ms;
    });
    const mean=times.reduce((a,b)=>a+b)/720,fps=+stats[1],late=+stats[5];
    // The game compares unrounded intervals and writes four decimal places.
    assert(times.filter(t=>t>33.333).length<=late&&late<=times.filter(t=>t>=33.333).length);
    assert(fps>0&&fps>=1000/(mean+.00005)-.00501&&fps<=1000/(mean-.00005)+.00501);
    const sorted=times.slice().sort((a,b)=>a-b);
    for(const [i,rank] of [360,684,712].entries()){
        assert(+stats[i+2]>0&&Math.abs(sorted[rank]-Number(stats[i+2]))<=.005051,'percentile '+rank);
    }
    return {...job,...info,mean,fps,p50:+stats[2],p95:+stats[3],p99:+stats[4],
        above33:times.filter(t=>t>33).length,above33_333:late,scale,tier,fixedTicksPerSecond:16000*job.speed/(60*mean),
        min:+ref.min,max:+ref.max,tick:+ref.tick,world:+ref.world,tide:+ref.tide,rules:+ref.rules,body:+ref.body,
        lights:+ref.lights,blueprint:+ref.blueprint,taste:job.arm?+ref.taste:null,rng:rng?+ref.rng:null,
        nativeRng:+ref.rng,nativeHistory:+ref.history,nativeMemory:+ref.memory,intervals:rows.map(v=>v.ms)};
}
function median4(values){
    assert(values.length===4&&values.every(Number.isFinite));
    values.sort((a,b)=>a-b);
    return (values[1]+values[2])/2;
}
function analyse(rows){
    const clean=rows.filter(r=>r.accepted),pairs=[],summary=[];
    assert.equal(clean.length,64);
    for(let cell=1;cell<=8;cell++){
        const local=clean.filter(r=>r.cell===cell);
        for(let round=1;round<=4;round++){
            const group=local.filter(r=>r.round===round);
            const [a,b]=group.sort((x,y)=>x.arm-y.arm);
            assert(group.length===2&&a.rule===110&&b.rule===112&&a.attempt===b.attempt&&a.order!==b.order);
            pairs.push({cell,round,scene:a.scene,seed:a.seed,speed:a.speed,control:a.run,trial:b.run,
                meanChangePct:100*(b.mean/a.mean-1),p95ChangePct:100*(b.p95/a.p95-1)});
        }
        const matches=pairs.filter(p=>p.cell===cell);
        const change=+median4(matches.map(p=>p.p95ChangePct)).toFixed(10);
        for(const arm of [0,1]){
            const list=local.filter(r=>r.arm===arm),first=list[0];
            const row={cell,scene:first.scene,seed:first.seed,speed:first.speed,rule:first.rule,arm,rounds:list.length};
            for(const k of ['mean','fps','p50','p95','p99','fixedTicksPerSecond'])row[k]=median4(list.map(r=>r[k]));
            for(const k of ['above33','above33_333'])row[k]=list.reduce((s,r)=>s+r[k],0);
            for(const k of ['min','max','tick','world','tide','rules','body','lights','blueprint','taste',
                'nativeRng','nativeHistory','nativeMemory','scale','tier','sha256'])row[k]=first[k];
            summary.push({...row,pairedMeanChangePct:median4(matches.map(p=>p.meanChangePct)),
                pairedP95ChangePct:change,over10:+(change>10)});
        }
    }
    return {pairs,summary};
}
function fixed(out,jobs,digest,table){
    const rows=collect(path.join(out,'Frames'),jobs,2,(...args)=>capture(...args,digest,table));
    const {pairs,summary}=analyse(rows);
    write(path.join(out,'Frames-ms.csv'),Array.from({length:720},(_,i)=>Object.fromEntries(rows.map(r=>[r.run,r.intervals[i]]))));
    for(const r of rows)delete r.intervals;
    write(path.join(out,'Frames.csv'),rows);
    write(path.join(out,'Pairs.csv'),pairs);
    write(path.join(out,'Summary.csv'),summary);
    const repeat=summary.filter(r=>r.arm&&r.over10).map(r=>r.cell);
    console.log('Verified',rows.length,'fixed captures, 32 accepted pairs. Over 10% p95',repeat.join(',')||'none');
    return {observed:rows.length,accepted:64,repeat,summary,pairs};
}
function report(command,out,id,attempt){
    const schedule=plan();
    if(command==='plan')return console.log(JSON.stringify(schedule,null,2));
    const seal=json(path.join(out,'Seal.json'));
    assert.match(seal.head,/^[a-f0-9]{40}$/);
    validDigest(seal.shipping);
    validDigest(seal.cook);
    const files=['Plan.json','Endpoints.csv','Openings.csv'];
    for(const file of files)assert.equal(sha(path.join(out,file)),seal.inputs[file],file);
    assert.deepEqual(json(path.join(out,'Plan.json')),schedule,'launch plan');
    const {table,openings}=endpoints(out);
    if(command==='sample'){
        const job=schedule.frames.find(r=>r.id===id);
        assert(job&&/^[123]$/.test(attempt));
        return capture(job,path.join(out,'Frames',id+'-'+attempt),+attempt,seal.shipping,table);
    }
    assert(['frames','live','report'].includes(command));
    const result={head:seal.head,shipping:seal.shipping,cook:seal.cook,inputs:seal.inputs};
    if(command==='frames'||(command==='report'&&fs.existsSync(path.join(out,'Frames')))){
        result.fixed=fixed(out,schedule.frames,seal.shipping,table);
        files.push('Frames.csv','Frames-ms.csv','Pairs.csv','Summary.csv','Frames/Host.json');
    }
    if(command==='live'||(command==='report'&&fs.existsSync(path.join(out,'Live')))){
        const probe=json(path.join(out,'Probe.json'));
        validDigest(probe.shipping);
        assert(probe.shipping!==seal.shipping&&probe.original===seal.shipping&&probe.cook===seal.cook&&probe.head===seal.head);
        result.probe=probe;
        result.live=live(out,schedule.live,probe.shipping,openings.get('91638/Taste'));
        files.push('LiveSummary.csv','LiveStates.csv','Autosaves.csv','Live/Host.json','Probe.json');
    }
    assert(result.fixed||result.live,'no captures');
    const name=command==='report'?'Report':command==='frames'?'Frames':'Live';
    result.complete=!!(result.fixed&&result.live);
    result.needsReview=!!(result.fixed?.repeat.length||result.live?.misses.length);
    fs.writeFileSync(path.join(out,name+'.json'),JSON.stringify(result,null,2)+'\n');
    files.push(name+'.json');
    write(path.join(out,name+'Hashes.csv'),files.map(file=>({file,sha256:sha(path.join(out,file)),head:seal.head})));
    if(result.needsReview)console.error('Review the retained p95 comparisons or clock misses in '+name+'.json');
    return !result.needsReview;
}
if(require.main===module&&report(...process.argv.slice(2))===false)process.exitCode=2;
module.exports={plan,capture,analyse,report};
