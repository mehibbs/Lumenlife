'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [root,dir,size]=process.argv.slice(2);
const n=Number(size);
assert([1,24].includes(n));
const out=path.join(dir,'Summary');
fs.mkdirSync(out,{recursive:true});
function read(file){
    const [header,...records]=fs.readFileSync(file,'utf8').trim().split(/\r?\n/);
    const keys=header.split(',');
    return records.map(line=>{
        const parts=line.split(',');
        assert.equal(parts.length,keys.length);
        return Object.fromEntries(parts.map((v,i)=>{
            assert(v&&Number.isFinite(+v),file);
            return [keys[i],+v];
        }));
    });
}
function save(name,rows){
    const keys=Object.keys(rows[0]);
    const fields=rows.map(r=>keys.map(k=>{
        const v=r[k];
        if(v===null)return '';
        if(typeof v==='string')return v;
        assert(Number.isFinite(v),name+' '+k);
        return +v.toFixed(9);
    }).join(','));
    fs.writeFileSync(path.join(out,name+'.csv'),[keys.join(','),...fields,''].join('\n'));
}
const sum=(a,fn=x=>x)=>a.reduce((acc,x)=>acc+Number(fn(x)),0);
const mean=(a,fn)=>a.length?sum(a,fn)/a.length:null;
function bounds(values){
    if(!values.length)return {lower:null,upper:null};
    let state=912373;
    const series=[];
    for(let i=0;i<10000;i++){
        let total=0;
        for(let k=0;k<values.length;k++){
            state=(Math.imul(1664525,state)+1013904223)>>>0;
            total+=values[Math.floor(state*values.length/4294967296)];
        }
        series.push(total/values.length);
    }
    series.sort((a,b)=>a-b);
    return {lower:series[249],upper:series[9749]};
}
const archive=read(path.join(root,'Notes/Data/7.1/Survey/Field.csv'));
const worlds=[],comparisons=[],effects=[],examples=[],events=[];
const labels=['usual','omit','mirror','mask','invert'];
const flip=(a,b)=>Number((a>0)!==(b>0));
const bits=n=>n.toString(2).split('1').length-1;
const direct=x=>x.pos!==0||x.neg!==0||x.peer!==0;
for(let seed=71001;seed<=71000+n;seed++){
    const load=kind=>read(path.join(dir,kind+'-'+seed+'.csv'));
    const [w]=load('world'),rows=load('trials'),relay=load('relays');
    const expected=archive.find(x=>x.seed===seed&&x.tick===28800&&x.frozen===0);
    for(const k of ['seed','tick','hash','tideHash','epoch','births','deaths'])assert.equal(w[k],expected[k],seed+' '+k);
    assert.equal(w.samples*labels.length,rows.length);
    assert.equal(w.samples,relay.length);
    assert.equal(w.samples,w.verified);
    assert(w.samples<=60&&w.samples<=w.eligible&&w.eligible<=w.lessons);
    const pairs=relay.map((r,i)=>{
        const arms=rows.slice(i*5,i*5+5);
        for(const [k,q] of arms.entries()){
            assert.equal(q.arm,k);
            for(const key of ['seed','epoch','tick','pupil','teacher'])assert.equal(q[key],r[key]);
            assert.equal(q.alive,q.later);
            assert(q.start>=q.later&&q.hits<=8&&q.laterHits<=8);
        }
        const [a,b,c,d,e]=arms;
        assert(!d.pos&&!d.neg&&!d.peer&&a.pos===e.neg&&a.neg===e.pos&&a.peer===-e.peer);
        if(!direct(a)){
            assert.equal(a.food,d.food);assert.equal(a.energy,d.energy);assert.equal(a.actual,d.actual);
        }
        if(r.nextTick)assert(r.observed&&r.nextTick>r.tick&&r.nextTick<=r.tick+1920&&r.nextPupil&&(!r.death||r.nextTick<=r.death));
        const group={a,b,c,d,e,arms,r};
        events.push(group);return group;
    });
    assert.equal(new Set(pairs.map(p=>Math.floor((p.r.tick-1)/480))).size,w.samples);
    const observed=pairs.filter(p=>p.r.observed),linked=observed.filter(p=>p.r.nextTick);
    worlds.push({...w,emptyWindows:60-w.samples,uniquePupils:new Set(pairs.map(p=>p.r.pupil)).size,
        crossLine:sum(pairs,p=>p.a.line!==p.a.teacherLine),directLight:sum(pairs,p=>direct(p.a)),
        teacherGone6:sum(pairs,p=>!p.a.teacherAlive),dead6:sum(pairs,p=>!p.a.alive),
        observed:observed.length,links:linked.length,afterTeacher:sum(linked,p=>p.r.teacherDeath>0&&p.r.teacherDeath<p.r.nextTick),
        distinctLinks:new Set(linked.map(p=>[p.r.epoch,p.r.pupil,p.r.nextPupil,p.r.nextTick].join('/'))).size,
        threeLines:sum(linked,p=>p.a.line!==p.a.teacherLine)});
    for(let arm=1;arm<labels.length;arm++){
        const data=pairs.map(p=>[p.a,p.arms[arm]]);
        function compare(measure,extract,usable=data){
            const v=usable.map(([a,b])=>extract(a,b));
            const ordinary=mean(v,x=>x[0]),alternative=mean(v,x=>x[1]);
            comparisons.push({seed,arm:labels[arm],measure,n:v.length,ordinary,alternative,
                difference:v.length?ordinary-alternative:null,greater:sum(v,x=>x[0]>x[1]),less:sum(v,x=>x[0]<x[1])});
        }
        compare('absolutePreferenceChange',(a,b)=>[Math.abs(a.preference-b.preference),0]);
        compare('turnFlip',(a,b)=>[flip(a.actual,b.actual),0]);
        compare('teacherMismatch',(a,b)=>[Math.abs(a.preference-a.demo),Math.abs(b.preference-b.demo)]);
        compare('food',(a,b)=>[a.food,b.food]);
        compare('energy',(a,b)=>[a.energy,b.energy]);
        compare('survival',(a,b)=>[a.alive,b.alive]);
        for(const late of [false,true]){
            const q=data.filter(([a,b])=>late?a.later&&b.later:a.start&&b.start);
            const key=late?'after6':'after0';
            for(const base of ['hits','agree','mismatch']){
                const col=late?'later'+base[0].toUpperCase()+base.slice(1):base;
                const scale=base==='mismatch'?1:8;
                compare(key+'_'+base,(a,b)=>[a[col]/scale,b[col]/scale],q);
            }
            const col=late?'laterBits':'bits';
            compare(key+'_flip',(a,b)=>[bits(a[col]^b[col])/8,0],q);
        }
    }
}
for(const data of Object.values(Object.groupBy(comparisons,r=>r.arm+'_'+r.measure))){
    const included=data.filter(r=>r.n>0),diff=included.map(r=>r.difference);
    effects.push({arm:data[0].arm,measure:data[0].measure,seas:included.length,pairs:sum(included,x=>x.n),
        ordinary:mean(included,x=>x.ordinary),alternative:mean(included,x=>x.alternative),difference:mean(diff),
        ...bounds(diff),greater:sum(included,x=>x.greater),less:sum(included,x=>x.less)});
}
// Examples are deliberately illustrative, chosen after observing the results.
for(const [label,predicate] of [
    ['relay',p=>p.r.nextTick&&p.a.line!==p.a.teacherLine],
    ['afterTeacher',p=>p.r.nextTick&&p.r.teacherDeath&&p.r.teacherDeath<p.r.nextTick&&p.a.line!==p.a.teacherLine],
    ['turnChange',p=>flip(p.a.actual,p.d.actual)],
    ['moreFood',p=>p.a.food>p.b.food+5],
    ['lessFood',p=>p.b.food>p.a.food+5],
    ['soloGain',p=>p.a.later&&p.b.later&&p.a.laterHits>p.b.laterHits],
    ['soloLoss',p=>p.a.later&&p.b.later&&p.a.laterHits<p.b.laterHits]]){
    const match=events.find(predicate);
    if(!match)continue;
    const {r,a,b,d}=match;
    examples.push({label,seed:r.seed,epoch:r.epoch,tick:r.tick,pupil:r.pupil,teacher:r.teacher,nextTick:r.nextTick,
        nextPupil:r.nextPupil,demo:a.demo,turn:a.actual,skipTurn:b.actual,maskTurn:d.actual,food:a.food,skipFood:b.food,
        maskFood:d.food,energy:a.energy,skipEnergy:b.energy,maskEnergy:d.energy,soloHits:a.start?a.hits:null,
        skipSoloHits:b.start?b.hits:null,lateHits:a.later?a.laterHits:null,skipLateHits:b.later?b.laterHits:null,
        teacherDeath:r.teacherDeath,pupilDeath:r.death,observed:r.observed});
}
save('Seas',worlds);save('Effects',effects);save('BySeed',comparisons);save('Examples',examples);
console.log('Verified '+n+' half-hour worlds, '+events.length+' matched decisions and '+events.length*5+' native branches.');
console.log(Object.fromEntries(Object.keys(worlds[0]).slice(7).map(k=>[k,sum(worlds,r=>r[k])])));

// Second pass. Distinct second lessons may share people or environments.
const chains=[],evaluated=[],chainSeas=[],chainEffects=[];
for(const w of worlds){
    const load=kind=>read(path.join(dir,kind+'-'+w.seed+'.csv'));
    const [check]=load('verify'),items=load('chains');
    assert(check.hash===w.hash&&check.tideHash===w.tideHash&&check.chains===w.distinctLinks&&check.chains===items.length);
    for(const r of items){
        const source=events.find(p=>p.a.seed===r.seed&&p.a.tick===r.tick);
        assert(source.r.pupil===r.pupil&&source.r.teacher===r.teacher&&source.r.nextTick===r.second&&source.r.nextPupil===r.last);
        assert(r.gainTick<r.second&&r.gainTick>r.second-32&&r.second-r.tick<=1920);
        r.threeLines=Number(source.a.line!==source.a.teacherLine);
        r.afterTeacher=Number(r.teacherDeath>0&&r.teacherDeath<r.second);
        r.delay=(r.second-r.tick)/16;
        r.shownChange=Math.abs(r.shown-r.omitted);
        r.shownFlip=flip(r.shown,r.omitted);
        r.turnChange=Math.abs(r.usualTurn-r.skipTurn);
        r.turnFlip=flip(r.usualTurn,r.skipTurn);
        r.hitDifference=r.usualAvailable&&r.skipAvailable?r.usualHits-r.skipHits:null;
        chains.push(r);
    }
    chainSeas.push({seed:w.seed,n:items.length,threeLines:sum(items,x=>x.threeLines),afterTeacher:sum(items,x=>x.afterTeacher),
        preExisting:sum(items,x=>x.gainTick<x.tick),middlePresent:sum(items,x=>x.middlePresent),lastPresent:sum(items,x=>x.lastPresent),
        identityMatch:sum(items,x=>x.same),both:sum(items,x=>x.same&&x.middlePresent),repeated:sum(items,x=>x.repeated),
        changed:sum(items,x=>x.shownChange>0),shownFlip:sum(items,x=>x.shownFlip),turnFlip:sum(items,x=>x.turnFlip),
        soloAvailable:sum(items,x=>x.hitDifference!==null),soloChanged:sum(items,x=>x.hitDifference!==null&&x.hitDifference!==0)});
    if(!items.length)continue;
    for(const arm of ['skip','mirror','off']){
        const display=arm==='skip'?'omitted':arm==='mirror'?'mirrored':'shown';
        const metrics={
            shownChange:x=>Math.abs(x.shown-x[display]),shownFlip:x=>flip(x.shown,x[display]),
            turnChange:x=>Math.abs(x.usualTurn-x[arm+'Turn']),turnFlip:x=>flip(x.usualTurn,x[arm+'Turn']),
            food:x=>x.usualFood-x[arm+'Food'],hits:x=>(x.usualHits-x[arm+'Hits'])/8,
            soloTurnFlip:x=>bits(x.usualBits^x[arm+'Bits'])/8
        };
        for(const [measure,fn] of Object.entries(metrics)){
            const rows=['hits','soloTurnFlip'].includes(measure)?items.filter(x=>x.usualAvailable&&x[arm+'Available']):items;
            if(rows.length)evaluated.push({seed:w.seed,arm,measure,n:rows.length,value:mean(rows,fn),
                changed:sum(rows,x=>fn(x)!==0),greater:sum(rows,x=>fn(x)>0),less:sum(rows,x=>fn(x)<0)});
        }
    }
}
for(const group of Object.values(Object.groupBy(evaluated,x=>x.arm+'/'+x.measure))){
    const {arm,measure}=group[0],values=group.map(x=>x.value);
    chainEffects.push({arm,measure,seas:values.length,n:sum(group,x=>x.n),value:mean(values),...bounds(values),
        changed:sum(group,x=>x.changed),greater:sum(group,x=>x.greater),less:sum(group,x=>x.less)});
}
save('Chains',chains);save('ChainSeas',chainSeas);save('ChainEffects',chainEffects);
console.log('Checked '+chains.length+' distinct second lessons.');
console.log(Object.fromEntries(Object.keys(chainSeas[0]).slice(1).map(k=>[k,sum(chainSeas,r=>r[k])])));
