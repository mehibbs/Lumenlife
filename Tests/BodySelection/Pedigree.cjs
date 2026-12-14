'use strict';
// One complete ledger for one trajectory. Serial identity is scoped to that
// trajectory. A live slot and a shared clan colour are never family keys.
const assert=require('node:assert/strict');
const minute=960;
const alive=(r,t)=>r.entry<=t&&(!r.death||r.death>t);
const band=x=>Number.isInteger(x)&&x>=1&&x<=5;

// Independent unsigned-word arithmetic. Neither a live slot nor an
// ancestor's current posture enters the native birth draw.
function mix(x){
    x=BigInt.asUintN(32,(x^(x>>16n))*0x7feb352dn);
    x=BigInt.asUintN(32,(x^(x>>15n))*0x846ca68bn);
    return x^(x>>16n);
}
function mutation(r){
    let word=mix(BigInt(r.seed)^0x8c6739d5n);
    for(const id of [r.epoch,r.parent,r.id])word=mix(word^BigInt(id));
    const draw=(2*Number(word>>8n)-16777215)/16777216;
    return {key:Number(word),change:r.parent?draw/8:draw};
}
function reflect(parent,change){
    const value=Math.fround(parent+change);
    if(Math.abs(value)<=1)return value;
    return Math.fround(Math.sign(value)*(2-Math.abs(value)));
}
function transmission({lives}){
    let varying=0,changed=0,reflected=0;
    for(const r of lives.values()){
        assert.equal(r.hasBias,+[101,10101,10102].includes(r.rules));
        if(!r.hasBias||r.rules===10101){
            assert(!r.bias&&!r.mutationKey&&!r.mutation);
            continue;
        }
        const {key,change}=mutation(r);
        assert.equal(r.mutationKey,key,'Wrong birth draw');
        assert.equal(Math.fround(r.mutation),change,'Wrong mutation increment');
        const inherited=r.parent?Math.fround(lives.get(r.parent).bias):0;
        assert.equal(Math.fround(r.bias),reflect(inherited,change),'Wrong birth value');
        if(r.parent){
            varying++;
            changed+=Math.fround(r.bias)!==inherited;
            reflected+=Math.abs(Math.fround(inherited+change))>1;
        }
    }
    return {varying,changed,reflected};
}

function pedigree(admissions,end){
    assert(Number.isInteger(end)&&end>0&&admissions.length);
    const {seed,rules}=admissions[0],lives=new Map(),founders=new Map();
    const summary={seed,rules,end,births:0,deaths:0,founders:0,original:0,retained:0,lost:0,
        mature:0,diedYoung:0,censored:0,enteredLate:0,dyads:0,third:0,
        birthMatched:0,matureMatched:0,matureTriple:0,children120:0,eligible120:0,survived120:0};
    let priorEntry=0,epoch=0;
    for(const row of admissions){
        const r={...row,children:[]};
        assert(r.seed===seed&&r.rules===rules,'Mixed trajectories');
        assert([r.id,r.epoch,r.entry,r.birth,r.death,r.parent,r.gen,r.maturityTick,r.pairs].every(Number.isInteger));
        assert(r.id===lives.size+1&&r.entry>=priorEntry&&r.entry<=end,'Incomplete admission order');
        assert(r.pairs>=2&&r.pairs<=4&&r.birth<=r.entry&&r.maturityTick>r.birth&&band(r.band));
        assert(r.death===0||(r.death>r.entry&&r.death<=end),'Invalid death');
        if(r.epoch!==epoch){
            assert(r.epoch===epoch+1&&!r.parent);
            for(const old of lives.values())assert(old.death&&old.death<r.entry,'Repopulation overlaps a live line');
            epoch=r.epoch;
        }
        if(r.parent){
            const p=lives.get(r.parent);
            assert(p&&p.epoch===epoch&&alive(p,r.entry)&&p.entry<r.entry,'Missing or ineligible parent');
            assert.equal(p.gen+1,r.gen);
            assert.equal(r.entry,r.birth);
            p.children.push(r);
            r.root=p.root;
            summary.births++;
        }else{
            assert.equal(r.gen,1);
            r.root=r.id;
            founders.set(r.id,{epoch,survivors:0});
            summary.founders++;
            if(epoch===1)summary.original++;
        }
        // The first adult reading must have been observed exactly at
        // maturity. A birth before entry does not supply a newborn portrait.
        if(r.maturityTick<r.entry)summary.enteredLate++;
        else if(r.death&&r.death<=r.maturityTick)summary.diedYoung++;
        else if(r.maturityTick>end)summary.censored++;
        else summary.mature++;
        assert.equal(Boolean(r.matureBand),r.maturityTick<=end&&alive(r,r.maturityTick),'Missing or invented stage');
        if(r.matureBand)assert(band(r.matureBand)&&(r.held===0||r.held===1));
        if(r.death)summary.deaths++;
        else founders.get(r.root).survivors++;
        lives.set(r.id,r);
        priorEntry=r.entry;
    }
    for(const f of founders.values())if(f.epoch===1){
        if(f.survivors)summary.retained++;
        else summary.lost++;
    }
    const matureMatch=(a,b)=>a.matureBand&&a.matureBand===b.matureBand&&
        a.pairs===b.pairs&&!a.held&&!b.held;
    for(const r of lives.values())if(r.parent){
        const p=lives.get(r.parent);
        summary.dyads++;
        if(p.entry===p.birth&&r.band===p.band&&r.pairs===p.pairs)summary.birthMatched++;
        if(matureMatch(r,p))summary.matureMatched++;
        if(p.parent){
            summary.third++;
            if(matureMatch(r,p)&&matureMatch(p,lives.get(p.parent)))summary.matureTriple++;
        }
        const until=r.entry+2*minute;
        if(until>end)continue;
        summary.eligible120++;
        summary.survived120+=alive(r,until);
        summary.children120+=r.children.filter(c=>c.entry<=until).length;
    }
    return {lives,founders,summary};
}

// Signed difference between the offspring-weighted and ordinary birth
// allocation within a stratum. The same statistic on a nonfunctional
// marker is the drift control. Only compare the resulting SEA summaries.
function differential({lives,summary}){
    const strata=new Map();
    for(const r of lives.values()){
        if(!r.parent||r.entry+2*minute>summary.end)continue;
        assert(Number.isFinite(r.bias)&&Math.abs(r.bias)<=1,'Missing allocation');
        const key=[r.epoch,r.pairs,r.band,Math.floor((r.entry-1)/minute)].join('/');
        if(!strata.has(key))strata.set(key,[]);
        strata.get(key).push(r);
    }
    let weighted=0,children=0,informative=0,groups=0;
    for(const group of strata.values()){
        if(group.every(r=>r.bias===group[0].bias))continue;
        const mean=group.reduce((v,r)=>v+r.bias,0)/group.length;
        groups++;informative+=group.length;
        for(const r of group){
            const n=r.children.filter(c=>c.entry<=r.entry+2*minute).length;
            weighted+=(r.bias-mean)*n;
            children+=n;
        }
    }
    return {groups,informative,children,excluded:summary.eligible120-informative,
        shift:children?weighted/children:null};
}
function fixtures(){
    assert.equal(reflect(.9375,.125),.9375);
    assert.equal(reflect(-.9375,-.125),-.9375);
    const entry=(id,parent,t,gen,bias,death=0)=>({id,parent,gen,bias,death,seed:71001,rules:101,
        birth:t,entry:t,epoch:1,pairs:3,held:0,band:2,maturityTick:t+400,matureBand:death&&death<=t+400?0:2});
    const a=[entry(1,0,0,1,.5),entry(2,0,0,1,-.5,1500),
        entry(3,1,500,2,.5),entry(4,2,501,2,-.5,502),entry(5,3,1000,3,.5)];
    const family=pedigree(a,3000),f=family.summary;
    assert.deepEqual([f.diedYoung,f.third,f.matureTriple,f.retained,f.lost,f.survived120],[1,1,1,1,1,2]);
    const signal=differential(family),marker=differential(pedigree(a.map(r=>({...r,rules:10102})),3000));
    assert.equal(signal.shift,.5);
    assert.equal(signal.shift-marker.shift,0,'Unequal reproduction alone can mimic selection');
    assert.equal(differential(pedigree(a.map(r=>({...r,bias:0})),3000)).shift,null);
    assert.equal(differential(pedigree(a.map(r=>({...r,bias:-r.bias})),3000)).shift,-.5);
    assert.throws(()=>differential(pedigree(a.map(r=>({...r,bias:null})),3000)),/Missing allocation/);
    assert.throws(()=>pedigree(a.map(r=>({...r,epoch:r.id===5?2:1})),3000));
    assert.throws(()=>pedigree(a.map(r=>({...r,parent:r.id===5?4:r.parent})),3000),/ineligible/);
    assert.throws(()=>pedigree(a.map(r=>({...r,matureBand:0})),3000),/invented stage/);
    const again=pedigree([{...a[0],death:520},{...entry(2,0,568,1,.5),epoch:2}],3000);
    assert.equal(again.summary.retained,0);
    assert.equal(again.summary.lost,1);
    assert.equal(pedigree([a[0],a[1],{...a[2],matureBand:3}],3000).summary.matureMatched,0);
    console.log('PASS three generations, early death, terrain mismatch, reseed and false selection under a neutral marker');
}
if(require.main===module)fixtures();
module.exports={pedigree,differential,transmission,fixtures};
