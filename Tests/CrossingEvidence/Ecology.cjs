// Compare free trajectories only. Archived rule 3 is a reference for the
// standard margins, not another crossing-enabled intervention.
'use strict';
const assert=require('node:assert/strict');
const {archive,ticks}=require('../WorkingShore/Tables.cjs');
const {margins,effects}=require('../WorkingShore/Compare.cjs');
const old=archive('10.0/Field/Field.csv');
const wild=old.filter(r=>r.rules===3);
const base=archive('10.3/Flow/Field.csv').filter(r=>r.rules===100||r.rules===103);
const pairs=[[100,104],[103,10401]];
const rules=pairs.flat();
const blocks=[[71001,24],[71025,24],[71001,48]];
const name=r=>[r.seed,r.rules,r.tick].join('/');
const historical=new Map(base.map(r=>[name(r),r]));
const previous=new Map(old.map(r=>[name(r),r]));
const counters=Object.keys(old[0]).slice(0,Object.keys(old[0]).indexOf('firstSplit'));
assert.equal(counters.at(-1),'energy90');
function check(rows,seeds,arms=rules){
    const pending=new Set(seeds.flatMap(seed=>arms.flatMap(rules=>ticks.map(tick=>name({seed,rules,tick})))));
    assert.equal(pending.size,seeds.length*arms.length*4);
    for(const r of rows){
        const key=name(r);
        assert(pending.delete(key),'Unexpected or duplicate checkpoint '+key);
        assert(counters.every(k=>Number.isFinite(r[k])),key);
        assert(!r.socialHash&&r.population===30*r.epoch+r.births-r.deaths&&r.bodyTicks>0,key);
        assert(r.firstEmpty<=r.tick&&r.firstSite<=r.tick&&r.effective<=r.lines&&r.lines<=30,key);
        assert(!r.firstEmpty||!r.lines,key);
        assert(r.topHeld<=r.held&&r.survived60<=r.eligible60&&r.turnTicks<=r.bodyTicks,key);
        assert(r.singleEnergy<=r.food+1e-6&&r.signalCost<=r.cost&&r.cost>=0,key);
        if(r.rules!==100&&r.rules!==103)continue;
        const controls=[historical.get(key)];
        if(r.seed!==709&&r.rules===100)controls.push(previous.get(key));
        for(const control of controls){
            assert(control,'Missing archived control '+key);
            for(const k of counters)assert.equal(r[k],control[k],key+' '+k);
        }
    }
    assert.equal(pending.size,0,'Missing checkpoint');
}
function compare(rows,first,n){
    const tests=[],means=[];
    const measures=Object.fromEntries(['food','cost','energy','energy10','energy50','energy90','births','deaths',
        'population','effective','grips','held','placements','shared','gifts','overlapTicks','signalCost']
        .map(k=>[k,r=>r[k]]));
    Object.assign(measures,{
        net:r=>r.food-r.cost,
        lumeSeconds:r=>r.bodyTicks/16,
        extinctPct:r=>r.firstEmpty?100:0,
        sitePct:r=>r.firstSite?100:0,
        sustainedPct:r=>100*r.turnTicks/r.bodyTicks,
        topCarrierPct:r=>r.held?100*r.topHeld/r.held:null,
        survival60Pct:r=>r.eligible60?100*r.survived60/r.eligible60:null,
        quietSeconds:r=>r.longestQuietTicks/16
    });
    for(const [control,candidate] of pairs){
        const a=rows.filter(r=>r.rules===control),b=rows.filter(r=>r.rules===candidate);
        for(const r of margins(a,b,first,n)){
            const {bottom,top,clear,...desc}=r;
            const flag={adverse:+(r.gap<0)};
            if(n<24)tests.push({control,candidate,...desc,...flag,status:'pilot'});
            else tests.push({control,candidate,...r,...flag,status:clear?'clear':top<0?'harm':'unresolved'});
        }
        if(n>=24)for(const {ordinary,working,...r} of effects(a,b,first,n,measures))
            means.push({control,candidate,...r,reference:ordinary,test:working});
    }
    assert.equal(tests.length,30);
    return {tests,means};
}
function fixtures(){
    const all=[709,...Array.from({length:48},(_,i)=>71001+i)];
    check(base,all,[100,103]);
    const shore=base.filter(r=>r.rules===100),flow=base.filter(r=>r.rules===103);
    const shoreTests=archive('10.0/Field/Margins.csv',['metric','test','status']);
    const flowTests=archive('10.3/Flow/Margins.csv',['metric','test','status']);
    for(const [first,n] of blocks){
        const select=r=>r.first===first&&r.n===n;
        const read=({adverse,status,control,candidate,...fields})=>fields;
        assert.deepEqual(margins(wild,shore,first,n),shoreTests.filter(select).map(read));
        assert.deepEqual(margins(shore,flow,first,n),
            flowTests.filter(r=>select(r)&&r.control===100&&r.candidate===103).map(read));
    }
    // Duplicate old rows only as a negative control for the pairing code.
    // No null pair is a simulated trial or written as a crossing result.
    const pilot=all.slice(0,5);
    const controls=base.filter(r=>pilot.includes(r.seed));
    const sham=controls.concat(controls.map(r=>({...r,rules:r.rules===100?104:10401}))).reverse();
    check(sham,pilot);
    const {tests,means}=compare(sham,71001,4);
    assert(!means.length&&tests.every(r=>r.status==='pilot'&&!('bottom' in r)&&!('clear' in r)));
    assert.throws(()=>check(sham.slice(1),pilot),/Missing/);
    assert.throws(()=>check([...sham,sham[0]],pilot),/duplicate/);
    const changed=sham.map(r=>r.rules===103&&r.tick===1920?{...r,hash:r.hash+1}:r);
    assert.throws(()=>check(changed,pilot),/hash/);
    console.log('PASS 392 archived checkpoint controls, 90 historical margins, missing, duplicate and changed controls');
}
if(require.main===module)fixtures();
module.exports={check,compare,pairs,rules,blocks};
