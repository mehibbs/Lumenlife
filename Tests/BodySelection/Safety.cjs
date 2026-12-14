'use strict';
// Reuse the same whole-sea intervals, rare discordance limits and exposure
// definitions as the previous release. Each input is one cumulative record.
const assert=require('node:assert/strict');
const {archive,ticks}=require('../WorkingShore/Tables.cjs');
const {margins}=require('../WorkingShore/Compare.cjs');
const wild=3,v1=100,fixed=10101,marker=10102,functional=101;
const arms=[wild,v1,fixed,marker,functional];
const blocks=[[71001,24],[71025,24],[71001,48]];
const contrasts=[[wild,v1],[wild,fixed],[v1,fixed],[wild,marker],[v1,marker],
    [wild,functional],[v1,functional],[fixed,functional],[marker,functional]];
const legacy=archive('10.0/Field/Field.csv');
const key=r=>[r.seed,r.rules,r.tick].join('/');
const reference=new Map(legacy.map(r=>[key(r),r]));
const outputKeys=Object.keys(legacy[0]).filter(k=>!['rules','bodyHash','ruleHash','firstSplit','firstDraw'].includes(k));

function validate(records,first,n){
    assert(Number.isInteger(first)&&Number.isInteger(n)&&n>0&&first>=71001&&first+n<=71049);
    const index=new Map();
    for(const r of records){
        const id=key(r);
        assert(Number.isInteger(r.seed)&&r.seed>=first&&r.seed<first+n&&arms.includes(r.rules)&&ticks.includes(r.tick),id);
        assert(!index.has(id),'Duplicate checkpoint '+id);
        index.set(id,r);
        for(const k of [...outputKeys,'ruleHash','bodyHash'])assert(Number.isFinite(r[k])&&r[k]>=0,id+' '+k);
        assert.equal(r.socialHash,0,id);
        assert.equal(r.population,r.epoch*30+r.births-r.deaths,id);
        assert(r.population<=256&&r.bodyTicks>0&&r.lines<=30&&r.effective<=r.lines,id);
        assert(!r.firstEmpty||(!r.lines&&!r.effective&&r.firstEmpty<=r.tick),id);
        assert(r.firstSite<=r.tick&&r.survived60<=r.eligible60&&r.topHeld<=r.held,id);
        assert.equal(r.moves,r.gain+r.loss+r.both+r.neither+r.absent+r.expired+r.newEra+r.censored,id);
        if(r.rules===wild||r.rules===v1){
            const prior=reference.get(id);
            for(const k of [...outputKeys,'ruleHash','bodyHash'])
                assert.equal(r[k],prior[k],'Legacy mismatch '+id+' '+k);
        }
    }
    assert.equal(index.size,n*arms.length*ticks.length,'Incomplete five-arm block');
    // Only the stored treatment and marker state may differ. First
    // divergence is a property of a comparison rather than a single arm.
    for(const a of records)if(a.rules===fixed){
        const b=index.get(key({...a,rules:marker}));
        for(const k of outputKeys)assert.equal(a[k],b[k],'Marker leak '+key(a)+' '+k);
    }
}
function compare(records,first,n){
    validate(records,first,n);
    const results=[];
    for(const [control,candidate] of contrasts){
        const x=records.filter(r=>r.rules===control),y=records.filter(r=>r.rules===candidate);
        for(const r of margins(x,y,first,n))results.push({control,candidate,...r,
            adverse:+(r.gap<0),status:r.clear?'clear':r.top<0?'harm':'unresolved'});
    }
    return results;
}
function fixtures(){
    const expected=archive('10.0/Field/Margins.csv',['metric','test','status']);
    const prior=[];
    for(const [first,n] of blocks){
        const batch=margins(legacy.filter(r=>r.rules===wild),legacy.filter(r=>r.rules===v1),first,n);
        for(const r of batch)prior.push({...r,adverse:+(r.gap<0),status:r.clear?'clear':r.top<0?'harm':'unresolved'});
    }
    assert.equal(prior.length,45);
    assert.deepEqual(prior,expected);

    // Deliberately identical synthetic arms test the checker, not the new
    // rules. No row escapes this fixture. A tie cannot certify rare safety.
    const base=legacy.filter(r=>r.seed===71001);
    const controls=base.filter(r=>r.rules===v1);
    const mock=[...base,...[fixed,marker,functional].flatMap(rules=>controls.map(r=>({...r,rules})))];
    const results=compare([...mock].reverse(),71001,1);
    assert.equal(results.length,contrasts.length*15);
    assert(results.filter(r=>r.metric==='extinctPct').every(r=>!r.clear));
    assert.throws(()=>validate(mock.slice(1),71001,1),/Incomplete/);
    assert.throws(()=>validate([...mock,mock[0]],71001,1),/Duplicate/);
    const change=(rule,k)=>mock.map(r=>r.rules===rule?{...r,[k]:r[k]+1}:r);
    assert.throws(()=>validate(change(marker,'rng'),71001,1),/Marker leak/);
    assert.throws(()=>validate(change(marker,'food'),71001,1),/Marker leak/);
    assert.throws(()=>validate(change(v1,'bodyHash'),71001,1),/Legacy mismatch/);
    assert.throws(()=>validate(change(wild,'hash'),71001,1),/Legacy mismatch/);
    const harm=compare(mock.map(r=>r.rules===functional?{...r,food:0,singleEnergy:0}:r),71001,1);
    assert.equal(harm.filter(r=>r.candidate===functional&&r.metric==='food'&&r.status==='harm').length,8);
    console.log('PASS 45 archived margins, five-arm pairing, marker leakage, missing cells, rare uncertainty and known harm');
}
if(require.main===module)fixtures();
module.exports={compare,validate,arms,contrasts,blocks};
