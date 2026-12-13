// Reproduce 9.0 first. All additional comparisons are descriptive.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {execFileSync}=require('node:child_process');
const {source,saved,archive,minute,early,end,study,development,missed,field,chain,checkTrace,checkBeds,checkVisits}=require('./Check.cjs');
const mode=process.argv[2]||'--check';
assert(['--check','--native','--lock'].includes(mode));
const results=path.join(saved,'Results'),locked=path.join(saved,'Locked');
for(const dir of [results,locked])fs.mkdirSync(dir,{recursive:true});
const contents=file=>fs.readFileSync(file,'utf8').replaceAll('\r','');
function save(name,rows){
    const names=Object.keys(rows[0]);
    const text=[names.join(','),...rows.map(row=>names.map(k=>{
        const v=row[k];
        if(typeof v==='string'){assert(!/[,\r\n]/.test(v));return v;}
        assert(Number.isFinite(v),name+' '+k);
        return +v.toFixed(8);
    }).join(',')),''].join('\n');
    fs.writeFileSync(path.join(results,name+'.csv'),text);
    if(mode==='--check')assert(text===contents(path.join(archive,name+'.csv')),name+' changed');
}
const sum=(rows,f=x=>x)=>rows.reduce((acc,x)=>acc+Number(f(x)),0);
const mean=(rows,f)=>sum(rows,f)/rows.length;
const pairs=(seeds,get,tick)=>seeds.map(seed=>[get(seed,0,tick),get(seed,1,tick)]);
const reached=(r,t)=>r.firstSite>0&&r.firstSite<=t;
const split=(rows,test)=>{
    const both=sum(rows,([a,b])=>test(a)&&test(b));
    const ordinary=sum(rows,([a])=>test(a)),social=sum(rows,([,b])=>test(b));
    return {ordinary,social,both,ordinaryOnly:ordinary-both,socialOnly:social-both,neither:rows.length-ordinary-social+both};
};

// Run the original estimator unchanged on a local copy of all 8,192 rows.
const reference=path.join(source,'Confirmation');
fs.copyFileSync(path.join(reference,'Field.csv'),path.join(locked,'Field.csv'));
execFileSync(process.execPath,[path.join(__dirname,'../Social/Report.cjs'),locked,'91001','1024']);
for(const file of ['Effects.csv','Margins.csv']){
    assert.equal(contents(path.join(locked,file)),contents(path.join(reference,file)),file+' differs from 9.0');
}
const final=pairs(study,field,end);
for(const p of final)for(const r of p)for(const t of [2,10,12]){
    assert.equal(field(r.seed,r.social,t*minute).firstSite,reached(r,t*minute)?r.firstSite:0);
}
const curve=[2,5,8,10,11,12,13,15,20,25,30].map(m=>({minute:m,...split(final,r=>reached(r,m*minute))}));
assert.deepEqual(curve[5],{minute:12,ordinary:872,social:848,both:736,ordinaryOnly:136,socialOnly:112,neither:40});
save('Curve',curve);
const late=[];
for(const arm of [0,1])for(const discordant of [0,1]){
    const group=final.filter(p=>!reached(p[arm],early)&&(!discordant||reached(p[1-arm],early))).map(p=>p[arm]);
    late.push({social:arm,discordant,n:group.length,
        hadSharedShade:sum(group,r=>field(r.seed,arm,early).shared>0),
        hadExtinction:sum(group,r=>r.firstEmpty>0&&r.firstEmpty<=early),
        by15:sum(group,r=>reached(r,15*minute)),by30:sum(group,r=>reached(r,end))});
}
assert.deepEqual(late.map(r=>[r.n,r.hadSharedShade,r.hadExtinction,r.by15,r.by30]),
    [[152,150,23,94,151],[112,110,17,69,112],[176,175,16,111,175],[136,135,11,83,135]]);
save('Late',late);
const cap30=mean(final,([a,b])=>((b.firstSite||end)-(a.firstSite||end))/16);
assert.equal(cap30.toFixed(2),'5.75');
console.log('Matched 9.0 effects, margins, incidence and late groups. Capped delay (seconds)',cap30);
if(mode==='--lock')process.exit(0);

const input=name=>{
    const file=path.join(archive,name+'.csv');
    if(mode==='--check')return file;
    const copy=path.join(results,name+'.csv');
    fs.copyFileSync(name==='Visits'?path.join(saved,'FollowUp','Visits.csv'):path.join(saved,name,'Trace.csv'),copy);
    return copy;
};
const studyRow=checkTrace('Study',input('Study')),dev=checkTrace('Development',input('Development'));
const historical=checkTrace('Historical',input('Historical')),crossed=checkBeds(input('Beds'),dev);
const follow=checkTrace('FollowUp',input('FollowUp'));
checkVisits(input('Visits'),follow);
for(const seed of missed)for(const arm of [0,1]){
    assert.deepEqual(follow(seed,arm,early),studyRow(seed,arm,early));
}
for(const seed of [709,...development])for(const tick of seed===709?[9600]:[early,end]){
    assert.deepEqual(historical(seed,0,tick),dev(seed,0,tick),'8.3.1 vs 9.0 ordinary '+seed);
}

// Keep the same paired indices across measures within a sample.
function resampler(n){
    let state=90317;
    const indices=new Uint16Array(10000*n);
    for(let j=0;j<indices.length;j++){
        state=(Math.imul(1664525,state)+1013904223)>>>0;
        indices[j]=Math.floor(state*n/4294967296);
    }
    return (rows,f)=>{
        assert.equal(n,rows.length);
        const x=rows.map(([a])=>f(a)),y=rows.map(([,b])=>f(b));
        const d=Float64Array.from(x,(v,i)=>y[i]-v);
        const draws=new Float64Array(10000);
        for(let i=0,k=0;i<draws.length;i++){
            let total=0;
            for(let j=0;j<n;j++)total+=d[indices[k++]];
            draws[i]=total/n;
        }
        draws.sort();
        return {ordinary:mean(x),social:mean(y),difference:mean(d),low:draws[249],high:draws[9749],
            higher:sum(d,v=>v>0),lower:sum(d,v=>v<0)};
    };
}
const all=pairs(study,studyRow,early);
// Same conservative paired binary method as the 9.0 field report. Bound both
// discordant probabilities separately, including at zero, then subtract.
function upper(k,n){
    if(k===n)return 1;
    if(!k)return 1-Math.pow(.0125,1/n);
    let lo=0,hi=1;
    for(let i=0;i<55;i++){
        const p=(lo+hi)/2;
        let term=n*Math.log1p(-p),cdf=Math.exp(term);
        for(let j=1;j<=k;j++){
            term+=Math.log((n-j+1)*p/(j*(1-p)));
            cdf+=Math.exp(term);
        }
        if(cdf>.0125)lo=p;else hi=p;
    }
    return hi;
}
function binary(n,higher,lower){
    return {low:100*(1-upper(n-higher,n)-upper(lower,n)),high:100*(upper(higher,n)-1+upper(n-lower,n))};
}
const incidence=[];
function countWorlds(metric,test){
    const c=split(all,test),n=all.length;
    incidence.push({metric,n,...c,points:100*(c.social-c.ordinary)/n,...binary(n,c.socialOnly,c.ordinaryOnly)});
}
for(const k of [...chain,'firstStill10','firstYounger','firstReturn','firstRepeat','any30',
                'siteNext','siteLater30','siteMixed','siteYounger'])countWorlds(k,r=>!!r[k]);
countWorlds('siteStillUnder10',r=>!!r.firstSite&&r.siteStill<160);
countWorlds('siteBy690s',r=>reached(r,early-480));
countWorlds('repeatWithoutSite',r=>!!r.homes&&!r.firstSite);
countWorlds('siteWithoutRepeat',r=>!!r.firstSite&&!r.homes);
const trigger=incidence.find(r=>r.metric==='firstSite');
assert.deepEqual([trigger.points,+trigger.low.toFixed(8),+trigger.high.toFixed(8)],[-2.34375,-6.99332015,2.32376564]);
save('Incidence',incidence);
// Same terrain by construction. Also match cumulative population through each
// of minutes 10 and 12 to 10% of the pair mean. This conditions on outcomes.
const close=(x,y)=>20*Math.abs(x-y)<=x+y;
const matched=all.filter(([a,b])=>close(a.bodyTicks,b.bodyTicks)&&
    close(field(a.seed,0,10*minute).bodyTicks,field(b.seed,1,10*minute).bodyTicks));
const samples={
    all,ordinaryOnly:all.filter(([a,b])=>a.firstSite&&!b.firstSite),
    socialOnly:all.filter(([a,b])=>!a.firstSite&&b.firstSite),
    neither:all.filter(([a,b])=>!a.firstSite&&!b.firstSite),matched,
    development:pairs(development,dev,early)
};
const milestones=[],measures=[],stages=[],misses=[];
const events=['firstLand','deposit','firstReach','firstCarry','firstMove','firstPlaced','firstBuild','firstUse',
    'firstShared','firstJoint','firstStill10','firstTwoHands',...chain,'firstYounger','firstReturn','firstRepeat'];
for(const [sample,rows] of Object.entries(samples)){
    const n=rows.length,estimate=resampler(n);
    const missingBed=sum(rows,([a,b])=>!a.deposit||!b.deposit);
    const changedBeds=sum(rows,([a,b])=>!!a.deposit&&!!b.deposit&&a.bed!==b.bed);
    console.log(sample,n,'different initial beds',changedBeds,'missing either bed',missingBed);
    for(const metric of [...events,'site30']){
        const later=metric==='site30',limit=later?end:early;
        const time=r=>later?field(r.seed,r.social,end).firstSite:r[metric];
        const hit=split(rows,r=>!!time(r));
        milestones.push({sample,n,metric,ordinaryHit:hit.ordinary,socialHit:hit.social,
            ordinaryOnly:hit.ordinaryOnly,socialOnly:hit.socialOnly,...estimate(rows,r=>(time(r)||limit)/16)});
    }
    let oa=n,sa=n,previous=null;
    for(const stage of chain){
        const {ordinary,social}=split(rows,r=>!!r[stage]);
        const wait=estimate(rows,r=>((r[stage]||early)-(previous?(r[previous]||early):0))/16);
        stages.push({sample,n,stage,ordinary,social,ordinaryStop:oa-ordinary,socialStop:sa-social,
            extraSocialStops:sa-social-(oa-ordinary),waitOrdinary:wait.ordinary,waitSocial:wait.social,
            waitDifference:wait.difference,low:wait.low,high:wait.high});
        oa=ordinary;sa=social;previous=stage;
    }
    for(const social of [0,1]){
        const group=rows.map(p=>p[social]).filter(r=>!r.firstSite);
        if(!group.length)continue;
        const missing=['onlySize','onlyHeld','onlyMover','onlyGuest','onlySpan','onlyAge','onlyGen'];
        misses.push({sample,social,n:group.length,...Object.fromEntries(missing.map(k=>[k,sum(group,r=>r[k])])),
            any:sum(group,r=>missing.some(k=>r[k]))});
    }
    const add=(metric,f)=>measures.push({sample,n,changedBeds,missingBed,metric,...estimate(rows,f)});
    for(const t of [2,10]){
        add('lumeSeconds'+t,r=>field(r.seed,r.social,t*minute).bodyTicks/16);
        add('population'+t,r=>field(r.seed,r.social,t*minute).population);
    }
    for(const k of ['births','deaths','emptyTicks','population','reach','press','grips','moves','placements','joins','breaks',
                     'uses','shared','returns','peakMovers','peakGuests','episodes','still10','stableVisits','crossEra','credited',
                     'multiple','returning','any30','homes'])add(k,r=>r[k]);
    add('lumeSeconds',r=>r.bodyTicks/16);
    add('standingSeconds',r=>r.standingTicks/16);
    add('longestSeconds',r=>r.longestTicks/16);
    for(const k of ['reach','placements','shared','stableVisits','homes'])add(k+'Per1000',r=>16000*r[k]/r.bodyTicks);
    for(const k of ['shared','returns','saved']){
        add(k+'After12',r=>field(r.seed,r.social,end)[k]-field(r.seed,r.social,early)[k]);
    }
}
save('Milestones',milestones);
save('Measures',measures);
save('Stages',stages);
save('NearMisses',misses);

// Separate half-hour development evidence. Never add historical controls to n.
const persistence=[],sensitivity=[];
for(const ids of [development,development.slice(0,24),development.slice(24)]){
    const label={first:ids[0],n:ids.length};
    const estimate=resampler(ids.length);
    for(const metric of ['shared','returns','stableVisits','returning','any30','homes']){
        persistence.push({...label,metric,...estimate(pairs(ids,dev,end),r=>r[metric])});
    }
    for(const metric of ['firstCarry','firstMove','firstBuild','firstShared','firstSite','sitePct','placements','shared']){
        const f=r=>metric==='sitePct'?100*Number(!!r.firstSite):metric.startsWith('first')?(r[metric]||early)/16:r[metric];
        const cells=ids.map(seed=>[0,1].map(arm=>[0,1].map(donor=>f(crossed(seed,arm,donor)))));
        const contrasts={
            natural:([[a],[,d]])=>[a,d],
            ordinaryBed:([[a],[c]])=>[a,c],socialBed:([[,b],[,d]])=>[b,d],
            ordinaryRecipient:([[a,b]])=>[a,b],socialRecipient:([,[c,d]])=>[c,d],
            recipientMean:([[a,b],[c,d]])=>[(a+b)/2,(c+d)/2],
            bedMean:([[a,b],[c,d]])=>[(a+c)/2,(b+d)/2]
        };
        for(const [contrast,select] of Object.entries(contrasts)){
            const {ordinary,social,...change}=estimate(cells.map(select),x=>x);
            const indicator=metric==='sitePct'&&!contrast.endsWith('Mean');
            if(indicator)Object.assign(change,binary(ids.length,change.higher,change.lower));
            sensitivity.push({...label,metric,contrast,from:ordinary,to:social,...change,
                interval:indicator?'pairedExactBounds':'pairedBootstrap'});
        }
    }
}
save('Development30',persistence);
save('Crossed',sensitivity);
console.log(mode==='--check'?'Reproduced all shelter tables':'Wrote results under Saved/ShelterTiming/Results');
