'use strict';
const assert=require('node:assert/strict');
const path=require('node:path');
const {text,read,write,uint,load,collect,plan}=require('./Common.cjs');
const key=r=>[r.seed,r.mode,r.speed].join('/');
const base=['tick','min','max','rng','world','tide','memory','rules','body','lights'];
function endpoints(file){
    const archive=new Map(read(path.join(__dirname,'../../Notes/Data/10.7/Frames/Endpoints.csv')).map(r=>[key(r),r]));
    const table=new Map();
    for(const r of read(file)){
        if(!['Working','Blueprint'].includes(r.mode))continue;
        const id=key(r),growth=r.mode==='Blueprint';
        assert(!table.has(id),'duplicate endpoint '+id);
        for(const k of [...base,'blueprint','history'])uint(r,k);
        assert(+r.min<=+r.max&&+r.max<=256&&+r.tick===9600+216*Number(r.speed),'population/tick '+id);
        assert(+r.memory===0&&+r.rules===(growth?655854939:89986737)&&(+r.blueprint!==0)===growth,'hash domain '+id);
        if(!growth)for(const k of base)assert.equal(r[k],archive.get(id)?.[k],'Working Shore '+k+' '+id);
        table.set(id,r);
    }
    assert.equal(table.size,16,'endpoint count');
    for(const job of plan().frames)assert(table.has(key(job)),key(job));
    return table;
}
function intervals(rows,report){
    assert.equal(rows.length,720,'missing intervals');
    const times=rows.map((r,i)=>{
        assert(r.frame===String(i)&&/^\d+\.\d{4}$/.test(r.ms)&&+r.ms>0&&Number.isFinite(+r.ms),'frame '+i);
        return +r.ms;
    });
    const mean=times.reduce((a,b)=>a+b)/720,fps=+report[1],late=+report[5];
    // Shipping compares with 33.333 before rounding each interval to 4 places.
    assert(times.filter(t=>t>33.333).length<=late&&late<=times.filter(t=>t>=33.333).length,'tail count');
    assert(fps>0&&fps>=1000/(mean+.00005)-.00501&&fps<=1000/(mean-.00005)+.00501,'FPS');
    const sorted=times.slice().sort((a,b)=>a-b);
    [360,684,712].forEach((rank,j)=>{
        assert(+report[2+j]>0&&Math.abs(sorted[rank]-Number(report[2+j]))<=.005051,'percentile '+rank);
    });
    return {mean,fps,p50:+report[2],p95:+report[3],p99:+report[4],above33:times.filter(t=>t>33).length,
        above33_333:late};
}
function capture(job,dir,attempt,digest,table){
    const info=load(dir,job,attempt,digest,['Performance.csv','Performance.txt']);
    const ref=table.get(key(job));
    const scale=job.speed===10?75:job.speed===3?87:100,tier=job.speed===10?2:job.speed===3?1:0;
    const log=text(path.join(dir,'Saved/Performance.txt'));
    const fields=log.split(' | ');
    const stats=fields.shift().match(/^LUMEN_TIMING (\d+\.\d{2}) fps avg, p50 (\d+\.\d{2}) p95 (\d+\.\d{2}) p99 (\d+\.\d{2}) ms, >33ms (\d+) of 720$/);
    assert(stats,'Shipping summary');
    const expected=['live '+job.speed+'x','population '+ref.min+'..'+ref.max,'tick '+ref.tick,
        'state '+ref.world,'quality '+scale+'% tier '+tier,'tide '+ref.tide+' profile auto',
        'shore '+job.rule+' rules '+ref.rules+' body '+ref.body+' lights '+ref.lights];
    if(job.rule===110)expected.push('blueprint '+ref.blueprint);
    if(fields.at(-1)?.startsWith('rng '))expected.push('rng '+ref.rng);
    assert.deepEqual(fields,expected,'Shipping endpoint '+info.run);
    const rows=read(path.join(dir,'Saved/Performance.csv')),performance=intervals(rows,stats);
    return {...job,...info,...performance,scale,tier,fixedTicksPerSecond:16000*job.speed/(60*performance.mean),
        min:+ref.min,max:+ref.max,tick:+ref.tick,world:+ref.world,tide:+ref.tide,rules:+ref.rules,body:+ref.body,
        lights:+ref.lights,blueprint:job.rule===110?+ref.blueprint:null,rng:fields.at(-1).startsWith('rng ')?+ref.rng:null,
        nativeRng:+ref.rng,nativeHistory:+ref.history,nativeMemory:+ref.memory,intervals:rows.map(v=>v.ms)};
}
function median(values){
    const a=values.slice().sort((x,y)=>x-y),n=a.length;
    return (a[(n-1)>>1]+a[n>>1])/2;
}
function analyse(rows){
    const clean=rows.filter(r=>r.accepted);
    assert.equal(clean.length,64);
    const pairs=[],summary=[];
    for(let cell=1;cell<=8;cell++){
        const local=clean.filter(r=>r.cell===cell);
        for(let round=1;round<=4;round++){
            const group=local.filter(r=>r.round===round),[a,b]=group.sort((x,y)=>x.arm-y.arm);
            assert(group.length===2&&a.rule===100&&b.rule===110&&a.attempt===b.attempt&&a.order!==b.order);
            pairs.push({cell,round,scene:a.scene,seed:a.seed,speed:a.speed,control:a.run,trial:b.run,
                meanChangePct:100*(b.mean/a.mean-1),p95ChangePct:100*(b.p95/a.p95-1)});
        }
        const comparisons=pairs.filter(p=>p.cell===cell);
        const change=+median(comparisons.map(p=>p.p95ChangePct)).toFixed(10);
        for(const arm of [0,1]){
            const list=local.filter(r=>r.arm===arm),first=list[0];
            const row={cell,scene:first.scene,seed:first.seed,speed:first.speed,rule:first.rule,arm,rounds:list.length};
            for(const k of ['mean','fps','p50','p95','p99','fixedTicksPerSecond'])row[k]=median(list.map(r=>r[k]));
            for(const k of ['above33','above33_333'])row[k]=list.reduce((s,r)=>s+r[k],0);
            for(const k of ['min','max','tick','world','tide','rules','body','lights','blueprint',
                'nativeRng','nativeHistory','nativeMemory','scale','tier','sha256'])row[k]=first[k];
            summary.push({...row,pairedMeanChangePct:median(comparisons.map(p=>p.meanChangePct)),
                pairedP95ChangePct:change,over10:+(change>10)});
        }
    }
    return {pairs,summary};
}
function frames(out,digest){
    const table=endpoints(path.join(out,'Endpoints.csv'));
    const rows=collect(path.join(out,'Frames'),plan().frames,2,(...args)=>capture(...args,digest,table));
    const {pairs,summary}=analyse(rows);
    write(path.join(out,'Frames-ms.csv'),Array.from({length:720},(_,i)=>Object.fromEntries(rows.map(r=>[r.run,r.intervals[i]]))));
    for(const r of rows)delete r.intervals;
    write(path.join(out,'Frames.csv'),rows);
    write(path.join(out,'Pairs.csv'),pairs);
    write(path.join(out,'Summary.csv'),summary);
    const repeat=summary.filter(r=>r.arm&&r.over10).map(r=>r.cell);
    console.log('Verified '+rows.length+' fixed launches, 32 accepted pairs. Over 10% p95: '+(repeat.join(', ')||'none'));
    return {observed:rows.length,accepted:64,repeat,summary,pairs};
}
module.exports={endpoints,capture,analyse,frames};
