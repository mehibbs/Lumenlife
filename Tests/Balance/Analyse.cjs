// Read all pilots. No interrupted or failed sea may silently drop out.
'use strict';
const path=require('node:path'),assert=require('node:assert/strict');
const {root,dir,read,save,mean,sum,paired}=require('./Stats.cjs');
const families=require('./Families.cjs');
require('./Learning.cjs');
require('./Follow.cjs');
const archived=file=>read(path.relative(dir,path.join(root,'Notes/Data/7.1/Survey',file+'.csv')));
const field=archived('Field'),forks=archived('Forks');
const sea=[],checks=[],roles=[],cohorts=[],matches=[],samples=[],examples=[],groups=[],contrasts=[];
const reason=['','touch','widen','break','death','timeout','censored'];
const net=r=>r.gain-r.returned;
const id=(t,a,b)=>[t,a,b].join('/');
const key=r=>id(r.tick,r.a,r.b);
const avg=(a,f)=>a.length?mean(a,f):null;
function verifyFlow(row,subject,part){
    const q=suffix=>row[part+suffix];
    const predicted=row['start'+subject]-q('Move')-q('Signal')+q('Food')+q('Absorbed')-q('Lost')-q('Given')+q('Received')-48*q('Buds');
    assert(Math.abs(q('Energy')-predicted)<.002);
}
function effects(seed,source,values,pairs){
    for(const [outcome,k,v] of pairs){
        samples.push({seed,source,outcome,n:values.length,observed:sum(values,r=>r[k]),alternative:sum(values,r=>r[v]),
            higher:sum(values,r=>r[k]>r[v]),lower:sum(values,r=>r[k]<r[v])});
    }
}
const seen=new Set();
for(let seed=71001;seed<=71048;seed++){
    const load=name=>read(name+'-'+seed+'.csv');
    const [check,all,episodes,branches,children,adults,lives]=['checks','drains','episodes','costs','buds','adults','lives'].map(load);
    assert.equal(check.length,2);
    for(const [index,c] of check.entries()){
        const t=c.tick;
        assert.equal(t,28800*(index+1));
        assert(c.hash===c.plainHash&&c.tideHash===c.plainTideHash&&c.seed===seed&&c.maxResidual<.0001);
        const past=field.find(r=>r.seed===seed&&!r.frozen&&r.tick===t);
        for(const name of ['hash','tideHash','epoch','generation','births','deaths','drains','paid'])assert.equal(c[name],past[name]);
        assert.equal(c.n,past.population);
        const old=forks.find(r=>r.seed===seed&&r.tick===t);
        const selected=adults.filter(x=>x.tick>=t-28800&&x.tick<t);
        assert.equal(selected.length,old.samples);
        for(const k of ['any','birthAny','drain','birthDrain','named','birthNamed']){
            assert.equal(sum(selected,r=>r[k]),old[({named:'target',birthNamed:'birthTarget'})[k]||k]);
        }
        assert.equal(sum(selected,r=>r.any>r.birthAny),old.won);
        assert.equal(sum(selected,r=>r.any<r.birthAny),old.lost);
        checks.push({...c,adults:old.samples});
    }
    const last=check[1];
    assert.equal(lives.length,last.births+last.epoch*30);
    assert.equal(sum(lives,l=>l.end>0),last.deaths);
    const first=new Map();
    for(const l of lives){
        const minute=Math.floor((l.start-1)/960);
        if(l.parent&&!first.has(minute))first.set(minute,l.id);
    }
    assert.deepEqual(children.map(x=>x.id),Array.from(first.values()));
    const paid=all.filter(r=>r.pursuit&&r.gain>0);
    assert.equal(paid.length,last.paid);
    assert.equal(all.length,last.drains);
    assert.equal(sum(lives,r=>r.paid),paid.length);
    assert.equal(sum(lives,r=>r.hits),sum(all,r=>r.pursuit));
    assert.equal(paid.length,branches.length);
    const byId=new Map(all.map(r=>[key(r),r]));
    assert.equal(byId.size,all.length);
    for(const r of all){
        assert(r.removed>=r.converted&&r.converted>=r.gain&&r.gain>=0);
        const back=byId.get(id(r.tick,r.b,r.a));
        assert.equal(r.returned,back?.removed||0);
        if(back)assert(net(r)+net(back)<=0);
    }
    const outcomes=new Map(branches.map(r=>[key(r),r]));
    const linked=new Map();
    for(const e of episodes){
        assert(e.qualified-e.start>=18&&e.end>=e.qualified&&e.end-e.qualified<=96);
        for(const k of ['A','B']){
            verifyFlow(e,k,k.toLowerCase());verifyFlow(e,k,'later'+k);
        }
        if(e.reason===1&&e.pursuit&&e.gain>0){
            const k=id(e.end,e.a,e.b);
            assert(!linked.has(k)&&byId.get(k).gain===e.gain);
            linked.set(k,e);
        }
    }
    for(const r of paid){
        const k=key(r),back=byId.get(id(r.tick,r.b,r.a)),outcome=outcomes.get(k),e=linked.get(k);
        assert(outcome);
        if(e){
            assert.equal(e.returned,r.returned);
            assert(Math.abs(outcome.energy-(e.laterADead?0:e.laterAEnergy))<.00001);
        }
        const label=seed===71044&&[40641,40749].includes(r.tick)?'Tara'+r.tick:
            (seed===71001&&e&&e.aFood===0&&!e.aBuds&&(r.returned===0||net(r)<0))?
                (r.returned===0?'oneWay':'costly'):'';
        if(label&&!seen.has(label)){
            seen.add(label);
            examples.push({label,seed,...r,reverseGain:back?.gain||0,balance:net(r),otherBalance:(back?.gain||0)-r.removed,
                start:e.start,qualified:e.qualified,initial:e.startA,end:e.aEnergy,effort:e.aMove+e.aSignal,
                food:e.aFood,given:e.aGiven,received:e.aReceived,buds:e.aBuds,
                six:outcome.energy,omit:outcome.omitEnergy,otherSix:outcome.other,omitOther:outcome.omitOther});
        }
    }
    const re=paid.filter(r=>r.returned>0),one=paid.filter(r=>!r.returned);
    const away=paid.filter(r=>r.heading>=.5&&r.otherHeading<=-.5),face=paid.filter(r=>r.heading>=.5&&r.otherHeading>=.5);
    const row={seed,epoch:last.epoch,drains:all.length,capped:sum(all,x=>x.gain<x.converted),
        fatal:sum(all,x=>x.deadB),pursuits:sum(all,x=>x.pursuit),paid:paid.length,oneWay:one.length,
        returned:re.length,negative:sum(paid,x=>net(x)<0),positive:sum(paid,x=>net(x)>0),
        bothLost:sum(re,x=>net(x)<0&&byId.get(id(x.tick,x.b,x.a)).gain<x.removed),
        net:avg(paid,net),oneNet:avg(one,net),returnNet:avg(re,net),away:away.length,facing:face.length,
        awayNet:avg(away,net),facingNet:avg(face,net),episodes:episodes.length,matched:linked.size};
    for(let i=1;i<reason.length;i++)row[reason[i]]=sum(episodes,x=>x.reason===i);
    assert.equal(row.episodes,sum(reason.slice(1),k=>row[k]));
    sea.push(row);
    for(const [name,list] of [['paid',[...linked.values()]],['unpaidTouch',episodes.filter(e=>e.reason===1&&(!e.pursuit||!e.gain))],
        ['widen',episodes.filter(e=>e.reason===2)],['otherBreak',episodes.filter(e=>e.reason===3)],
        ['lost',episodes.filter(e=>e.reason===4)],['timeout',episodes.filter(e=>e.reason===5)]]){
        groups.push({seed,name,n:list.length,span:avg(list,e=>(e.end-e.start+1)/16),
            cost:avg(list,e=>e.aMove+e.aSignal),direct:avg(list,net),food:avg(list,e=>e.aFood),
            endDelta:avg(list,e=>(e.aDead?0:e.aEnergy)-e.startA),sixDelta:avg(list,e=>(e.laterADead?0:e.laterAEnergy)-e.startA),
            alive:avg(list,e=>1-e.laterADead),otherAlive:avg(list,e=>1-e.laterBDead)});
    }
    const family=families(seed,lives);
    matches.push(family.resemblance);cohorts.push(...family.groupsByGen);roles.push(...family.roles);
    effects(seed,'contact',branches,[['energy','energy','omitEnergy'],['survival','alive','omitAlive'],
        ['targetEnergy','other','omitOther'],['targetSurvival','otherAlive','omitOtherAlive']]);
    effects(seed,'bud',children,[['food','food','omitFood'],['energy','energy','omitEnergy'],['survival','alive','omitAlive'],['offspring','buds','omitBuds']]);
    effects(seed,'adult',adults,[['paid','any','birthAny'],['named','named','birthNamed'],['drain','drain','birthDrain'],
        ['energy','energy','birthEnergy'],['survival','alive','birthAlive']]);
}
for(const outcome of Object.values(Object.groupBy(samples,x=>x.source+'/'+x.outcome))){
    const {source,outcome:name}=outcome[0],usable=outcome.filter(x=>x.n>0);
    const obs=avg(usable,x=>x.observed/x.n),alt=avg(usable,x=>x.alternative/x.n);
    contrasts.push({source,outcome:name,n:sum(outcome,x=>x.n),observed:obs,alternative:alt,
        ...paired(usable.map(x=>(x.observed-x.alternative)/x.n))});
}
function contrast(source,outcome,rows,a,b){
    const available=rows.filter(r=>Number.isFinite(a(r))&&Number.isFinite(b(r)));
    contrasts.push({source,outcome,n:available.length,observed:avg(available,a),alternative:avg(available,b),
        ...paired(available.map(r=>a(r)-b(r)))});
}
contrast('position','awayMinusFacing',sea,x=>x.awayNet,x=>x.facingNet);
for(const k of ['diet','fang','plate'])contrast('family',k,matches,x=>x[k],()=>0);
const early=cohorts.filter(r=>r.first===1),late=cohorts.filter(r=>r.first===21);
for(const k of ['fang','plate','drain','pursuit','mixed','buds']){
    contrast('generation',k,late,x=>x[k],x=>early.find(r=>r.seed===x.seed)?.[k]);
}
assert.equal(examples.length,4);
assert(examples.some(x=>x.label==='Tara40641'&&x.a===539&&x.b===556));
assert(examples.some(x=>x.label==='Tara40749'&&x.a===556&&x.b===539));
for(const [name,rows] of Object.entries({Checks:checks,Seas:sea,Comparisons:contrasts,Pairs:samples,Examples:examples,
    Episodes:groups,Cohorts:cohorts,Family:matches,Roles:roles}))save(name,rows);
console.log('Validated 96 paired context, archive and adult checkpoints and matched '+sum(sea,r=>r.matched)+' paid events to courses.');
console.log(Object.fromEntries(Object.keys(sea[0]).filter(k=>!k.toLowerCase().includes('net')).map(k=>[k,sum(sea,r=>r[k])])));
console.table(contrasts.map(x=>[x.source,x.outcome,x.n,...[x.observed,x.alternative,x.diff,x.lower,x.upper].map(n=>n?.toFixed(5))]));
