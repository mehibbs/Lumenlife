'use strict';
const assert=require('node:assert/strict');
const {ticks}=require('../WorkingShore/Tables.cjs');
const {effects}=require('../WorkingShore/Compare.cjs');
const {blocks}=require('./Safety.cjs');
const {pedigree,transmission,differential}=require('./Pedigree.cjs');

// Read a ledger clipped to the checkpoint. Later deaths, maturation and
// children must not enter an earlier cohort, including through denominators.
function at(admissions,tick){
    const records=admissions.filter(r=>r.entry<=tick).map(r=>({...r,
        death:r.death>tick?0:r.death,
        matureBand:r.maturityTick>tick?0:r.matureBand,
        held:r.maturityTick>tick?0:r.held}));
    const family=pedigree(records,tick),{summary}=family;
    const out={...summary,tick,...transmission(family)};
    if([101,10102].includes(summary.rules))Object.assign(out,differential(family));
    return out;
}
function directional(summaries){
    const a=summaries.filter(r=>r.rules===10102),b=summaries.filter(r=>r.rules===101);
    const required=48*ticks.length;
    assert.equal(a.length,required);
    assert.equal(b.length,required);
    for(const r of [...a,...b]){
        assert(Number.isInteger(r.seed)&&r.seed>=71001&&r.seed<=71048&&ticks.includes(r.tick));
        assert(r.children>0?Number.isFinite(r.shift):r.children===0&&r.shift===null);
    }
    const estimates=[];
    for(const [first,n] of blocks){
        const data=effects(a,b,first,n,{shift:r=>r.shift});
        for(const {ordinary,working,...r} of data)estimates.push({...r,marker:ordinary,functional:working});
    }
    const groups=estimates.filter(r=>r.n===24&&r.minutes===30);
    const direction=groups.some(r=>r.missing)?'incomplete':groups.every(r=>r.low>0)?'positive':
        groups.every(r=>r.high<0)?'negative':'unresolved';
    return {direction,estimates};
}
function fixtures(){
    const synthetic=[];
    for(let seed=71001;seed<=71048;seed++)for(const tick of ticks)for(const rules of [10102,101])
        synthetic.push({rules,seed,tick,children:tick===1920?0:1,shift:tick===1920?null:.5});
    assert.equal(directional(synthetic).direction,'unresolved');
    const same=synthetic.map(r=>r.rules===101&&r.children?{...r,shift:.75}:r);
    assert.equal(directional(same).direction,'positive');
    const reversed=same.map(r=>r.rules===101&&r.seed>71024&&r.children?{...r,shift:.25}:r);
    assert.equal(directional(reversed).direction,'unresolved');
    const absent=same.map(r=>r.rules===101&&r.seed===71001?{...r,shift:null,children:0}:r);
    assert.equal(directional(absent).direction,'incomplete');
    assert.throws(()=>directional(same.slice(1)));
    console.log('PASS equal-sea marker contrast, reversed repeat, empty stratum and incomplete cohort');
}
if(require.main===module)fixtures();
module.exports={at,directional};
