// Audit portable tables, without the package, local seal or raw saves.
// A faithfully recorded threshold miss remains a valid observation.
'use strict';
const assert=require('node:assert/strict'),path=require('node:path');
const {read,text,validDigest}=require('../FormsDelivery/Common.cjs');
const {key,endpoints,hashes,same}=require('./Reference.cjs');
const {plan}=require('./Report.cjs');
function near(a,b,eps=1e-7){
    assert(Math.abs(a-b)<=eps,a+' differs from '+b);
}
function attempts(rows,jobs,size){
    let index=0;
    for(let i=0;i<jobs.length;i+=size){
        for(let attempt=1;attempt<=3;attempt++){
            const group=rows.slice(index,index+size);
            assert.equal(group.length,size);
            const clean=group.every(r=>+r.overlap===0);
            for(const [j,r] of group.entries()){
                const job=jobs[i+j];
                assert.equal(r.run,job.id+'-'+attempt);
                assert(+r.attempt===attempt&&+r.seed===job.seed&&+r.rule===job.rule&&+r.accepted===+clean);
                assert(+r.polls>=2&&+r.overlap>=0&&+r.overlap<=+r.polls&&+r.peakWS>0&&+r.maxPrivate>0);
                if(size===1)assert.equal(+r.seconds,job.seconds);
                else for(const k of ['arm','round','cell','order','mode','speed','options'])assert.equal(r[k],String(job[k]));
            }
            index+=size;
            if(clean)break;
            assert(attempt<3);
        }
    }
    assert.equal(index,rows.length);
}
function audit(dir,phase='both',shipping,diagnostic){
    assert(['both','frames','live'].includes(phase));
    const rows=name=>read(path.join(dir,name+'.csv'));
    const {table,openings}=endpoints(dir),jobs=plan();
    if(phase!=='live'){
        const frames=rows('Frames'),pairs=rows('Pairs'),summary=rows('Summary');
        // The interval matrix has hyphenated run IDs as column labels.
        const [columns,...lines]=text(path.join(dir,'Frames-ms.csv')).split(/\r?\n/);
        assert.deepEqual(columns.split(','),frames.map(r=>r.run));
        const times=lines.map(line=>line.split(','));
        attempts(frames,jobs.frames,2);
        shipping=shipping||frames[0].sha256;
        validDigest(shipping);
        assert.equal(times.length,720);
        assert(times.every(line=>line.length===frames.length));
        for(const [n,r] of frames.entries()){
            assert.equal(r.sha256,shipping);
            const ref=table.get(key(r));
            assert(ref);
            same(r,ref,['min','max','tick','world','tide','rules','body','lights','blueprint']);
            assert.equal(+r.taste,+ref.taste);
            assert.equal(+r.nativeHistory,+ref.history);
            assert.equal(+r.nativeRng,+ref.rng);
            assert.equal(+r.scale,+r.speed===10?75:+r.speed===3?87:100);
            const ms=times.map(t=>+t[n]).sort((a,b)=>a-b);
            assert(ms.every(v=>Number.isFinite(v)&&v>0));
            near(+r.mean,ms.reduce((a,b)=>a+b)/720);
            for(const [k,i] of [['p50',360],['p95',684],['p99',712]])near(+r[k],ms[i],.005051);
            assert.equal(+r.above33,ms.filter(v=>v>33).length);
            assert(ms.filter(v=>v>33.333).length<=+r.above33_333&&+r.above33_333<=ms.filter(v=>v>=33.333).length);
        }
        assert(pairs.length===32&&summary.length===16);
        const flagged=[];
        for(let cell=1;cell<=8;cell++){
            const clean=frames.filter(r=>+r.cell===cell&&+r.accepted),ratios=[];
            for(let round=1;round<=4;round++){
                const [a,b]=clean.filter(r=>+r.round===round).sort((x,y)=>x.arm-y.arm);
                const p=pairs.find(v=>+v.cell===cell&&+v.round===round);
                assert(p&&p.control===a.run&&p.trial===b.run);
                const pct=100*(b.p95/a.p95-1);
                near(pct,+p.p95ChangePct);
                near(100*(b.mean/a.mean-1),+p.meanChangePct);
                ratios.push(pct);
            }
            ratios.sort((a,b)=>a-b);
            const change=+((ratios[1]+ratios[2])/2).toFixed(10);
            if(change>10)flagged.push(cell);
            for(const arm of [0,1]){
                const r=summary.find(v=>+v.cell===cell&&+v.arm===arm);
                assert(r&&+r.rule===(arm?112:110)&&r.sha256===shipping&&+r.rounds===4);
                near(change,+r.pairedP95ChangePct);
                assert.equal(+r.over10,+(change>10));
                for(const k of ['mean','fps','p50','p95','p99','fixedTicksPerSecond']){
                    const x=clean.filter(t=>+t.arm===arm).map(t=>+t[k]).sort((a,b)=>a-b);
                    near(+r[k],(x[1]+x[2])/2);
                }
            }
        }
        console.log('PASS fixed tables, 32 pairs, >10% p95 cells',flagged.join(',')||'none');
    }
    if(phase!=='frames'){
        const windows=rows('LiveSummary'),states=rows('LiveStates'),saves=rows('Autosaves');
        attempts(windows,jobs.live,1);
        diagnostic=diagnostic||windows[0].sha256;
        validDigest(diagnostic);
        assert.notEqual(shipping,diagnostic);
        assert.equal(states.length,3*windows.length);
        let saved=0;
        for(const w of windows){
            assert(w.sha256===diagnostic&&+w.first===9600&&+w.ticks===w.last-w.first);
            assert(Math.min(+w.wall,+w.raw,+w.dt)>=+w.seconds-1e-7);
            near(+w.ticks-160*w.wall,+w.wallError);
            near(+w.ticks/w.wall,+w.ticksPerWallSecond);
            assert.equal(+w.pass,+(Math.abs(w.wallError)<=1.000001&&+w.maxStepError<=1.000001));
            const group=states.filter(s=>s.run===w.run);
            assert.deepEqual(group.map(s=>s.event),['start','warm','finish']);
            for(const r of group){
                assert(r.sha256===diagnostic&&+r.seed===91638&&+r.rule===112&&r.accepted===w.accepted);
                if(r.event==='finish')same(r,{...w,tick:w.last},['tick','rng',...hashes]);
                else same(r,openings.get('91638/Taste'),['tick','pop','lives','rng',...hashes]);
            }
            const points=saves.filter(s=>s.run===w.run);
            assert.equal(points.length,+w.seconds===300?2:0);
            assert.equal(points.map(s=>s.tick).join('/'),w.autosaves);
            for(const p of points)assert(p.accepted===w.accepted&&+p.taste&&+p.blueprint&&+p.rules===1221723141);
            saved+=points.length;
        }
        assert.equal(saved,saves.length);
        console.log('PASS live tables, 11 windows, one-tick misses',windows.filter(w=>+w.accepted&&!+w.pass).length);
    }
}
if(require.main===module)audit(...process.argv.slice(2));
module.exports={audit};
