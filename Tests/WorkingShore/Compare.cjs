// Pair complete seas, never individual contacts. Use the same paired draws
// and conservative binary bounds as the historical Tests/Social analysis.
'use strict';
const assert=require('node:assert/strict');
const {archive,write,ticks}=require('./Tables.cjs');
const mean=a=>a.reduce((v,x)=>v+x,0)/a.length;
const round=x=>+x.toFixed(8);
function interval(d){
    assert(d.length&&d.every(Number.isFinite));
    let state=90317;
    const samples=new Float64Array(10000);
    for(let i=0;i<samples.length;i++){
        let total=0;
        for(let j=0;j<d.length;j++){
            state=(Math.imul(1664525,state)+1013904223)>>>0;
            total+=d[Math.floor(state*d.length/4294967296)];
        }
        samples[i]=total/d.length;
    }
    samples.sort();
    return [samples[249],samples[9749]];
}
// Solve Pr(Binomial(n,p) <= k) = 0.0125. Accumulate the probabilities
// in log space so the leading term can underflow on the larger archive.
function upper(k,n){
    if(k===n)return 1;
    if(!k)return 1-.0125**(1/n);
    let lo=0,hi=1;
    for(let i=0;i<55;i++){
        const p=(lo+hi)/2;
        let log=n*Math.log1p(-p),cdf=Math.exp(log);
        for(let j=1;j<=k;j++){
            log+=Math.log((n-j+1)*p/(j*(1-p)));
            cdf+=Math.exp(log);
        }
        if(cdf>.0125)lo=p;
        else hi=p;
    }
    return hi;
}
function discordance(d){
    const n=d.length,pos=d.filter(x=>x>0).length,neg=d.filter(x=>x<0).length;
    return [100*(1-upper(n-pos,n)-upper(neg,n)),100*(upper(pos,n)-1+upper(n-neg,n))];
}
function pair(control,candidate,first,n){
    assert(Number.isInteger(first)&&Number.isInteger(n)&&n>0);
    const key=r=>r.seed+'/'+r.tick;
    const [a,b]=[control,candidate].map(arm=>{
        const data=arm.filter(r=>r.seed>=first&&r.seed<first+n);
        const map=new Map(data.map(r=>[key(r),r]));
        assert.equal(data.length,n*ticks.length,'Incomplete arm');
        assert.equal(map.size,data.length,'Duplicate seed and tick');
        return map;
    });
    return ticks.map(tick=>Array.from({length:n},(_,i)=>{
        const id=key({seed:first+i,tick});
        assert(a.has(id)&&b.has(id),'Missing '+id);
        return [a.get(id),b.get(id)];
    }));
}
function margins(control,candidate,first,n){
    const out=[];
    const groups=pair(control,candidate,first,n);
    for(const [i,tick] of ticks.entries()){
        const minutes=tick/960;
        if(minutes===2)continue;
        const metrics=minutes===12?['sitePct']:['food','lumeSeconds','births','effective','extinctPct','sustainedPct','shared'];
        for(const metric of metrics){
            function value(r){
                assert(Number.isFinite(r.firstEmpty)&&Number.isFinite(r.firstSite)&&r.bodyTicks>0);
                if(metric==='lumeSeconds')return r.bodyTicks/16;
                if(metric==='extinctPct')return r.firstEmpty?100:0;
                if(metric==='sitePct')return r.firstSite?100:0;
                if(metric==='sustainedPct')return 100*r.turnTicks/r.bodyTicks;
                return r[metric];
            }
            const x=groups[i].map(([r])=>value(r)),y=groups[i].map(([,r])=>value(r));
            assert(x.concat(y).every(v=>Number.isFinite(v)&&v>=0));
            const ratio=!metric.endsWith('Pct');
            const delta=y.map((v,j)=>v-(ratio ? .9 : 1)*x[j]);
            const [lo,hi]=metric==='extinctPct'||metric==='sitePct'?discordance(delta):interval(delta);
            const avg=mean(delta);
            let test='above90pct',gap=avg,bottom=lo,top=hi;
            if(metric==='sitePct'){
                test='lossUnder5pp';gap=5+avg;bottom=5+lo;top=5+hi;
            }else if(!ratio){
                const limit=metric==='extinctPct'?5:.10;
                test=metric==='extinctPct'?'under5pp':'under0.10pp';
                gap=limit-avg;bottom=limit-hi;top=limit-lo;
            }
            out.push({first,n,minutes,metric,test,gap:round(gap),bottom:round(bottom),top:round(top),
                clear:+(bottom>0&&(!ratio||mean(x)>0))});
        }
    }
    return out;
}

// Secondary comparisons take a single scale, one row per seed and horizon.
// A missing rate in any sea withholds the estimate. Never drop a quiet sea.
function shoreEffects(control,candidate,first,n){
    const result=[];
    for(const group of pair(control,candidate,first,n)){
        const {tick,scale}=group[0][0];
        assert(Number.isFinite(scale)&&group.every(([x,y])=>x.scale===scale&&y.scale===scale));
        const metrics=['moving','nearPairs','misses','entries','overlaps','distinctLights','nextKnown','nextInReach',
            'owner','other','ownerEnergy','otherEnergy','uneaten','expired','censored','unknown'];
        const read=Object.fromEntries(metrics.map(k=>[k,r=>r[k]]));
        read.entriesPer1000=r=>r.moving?1000*r.entries/r.moving:null;
        read.reachPct=r=>r.nextKnown?100*r.nextInReach/r.nextKnown:null;
        for(const [metric,f] of Object.entries(read)){
            const x=group.map(([r])=>f(r)),y=group.map(([,r])=>f(r));
            const missing=group.filter(([a,b])=>f(a)===null||f(b)===null).length;
            assert(x.concat(y).every(v=>v===null||Number.isFinite(v)),metric);
            const stats={first,n,tick,scale,metric,missing,control:null,candidate:null,difference:null,low:null,high:null};
            if(!missing){
                const d=y.map((v,i)=>v-x[i]);
                const [low,high]=interval(d);
                Object.assign(stats,{control:mean(x),candidate:mean(y),difference:mean(d),low,high});
            }
            result.push(stats);
        }
    }
    return result;
}
function tests(){
    assert(discordance(Array(48).fill(0))[1]>5,'No discordance still leaves uncertainty');
    assert(Math.abs(upper(1,2)-Math.sqrt(.9875))<1e-12);
    const a=[1,2].flatMap(seed=>ticks.map(tick=>({seed,tick,scale:7,moving:seed-1,nearPairs:0,
        misses:0,entries:0,overlaps:0,distinctLights:0,nextKnown:0,nextInReach:0,owner:0,other:0,
        ownerEnergy:0,otherEnergy:0,uneaten:0,expired:0,censored:0,unknown:0,
        firstEmpty:0,firstSite:0,food:0,bodyTicks:100,births:1,effective:1,turnTicks:0,shared:0})));
    const b=a.map(r=>({...r,moving:r.seed===2?11:0,food:1})).reverse();
    assert.throws(()=>pair(a,b.slice(1),1,2),/Incomplete/);
    assert.throws(()=>pair(a,[b[1],...b.slice(1)],1,2),/Duplicate/);
    const effects=shoreEffects(a,b,1,2);
    assert.equal(effects.find(r=>r.metric==='moving').difference,5);
    assert.equal(effects.find(r=>r.metric==='entriesPer1000').difference,null);
    assert.equal(margins(a,b,1,2).find(r=>r.metric==='food').clear,0);
    console.log('PASS seed pairing, missing and duplicate rows, zero exposure and rare discordance');
}
function historical(){
    const results=[];
    for(const [folder,cohorts] of [['',[[71001,48],[71001,24],[71025,24]]],['Confirmation/',[[91001,1024]]]]){
        const path='9.0/Field/'+folder;
        const data=archive(path+'Field.csv');
        const expected=archive(path+'Margins.csv',['metric','test']);
        const rows=[];
        for(const [first,n] of cohorts){
            const batch=margins(data.filter(r=>!r.social),data.filter(r=>r.social===1),first,n);
            assert.equal(batch.length,15);
            rows.push(...batch);
            console.log('Archived ordinary vs Second Nature',first,n,batch.filter(r=>r.clear).length+'/15 clear');
        }
        assert.deepEqual(rows,expected);
        results.push(...rows);
    }
    write('Historical.csv',results);
    console.log('PASS all 60 archived margin rows including both development cohorts');
}
if(require.main===module){
    tests();
    if(process.argv[2]!=='Fixtures')historical();
}
module.exports={margins,shoreEffects};
