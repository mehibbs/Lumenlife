'use strict';
const assert=require('node:assert/strict');
const {rows,write}=require('../WorkingShore/Tables.cjs');
const {compare}=require('./Tradeoffs.cjs');
const data=[...rows('Motion.csv',['mode','stage','terrain','load'])];
const id=r=>[r.mode,r.pairs,r.stage,r.terrain,r.load,r.pair,r.mirror].join('/');
const common=['x','y','height','rise','cross','rng','after'];
const baseline=new Map(data.filter(r=>!r.bias).map(r=>[id(r),r]));
let changed=0;
for(const r of data){
    r.input=common.map(k=>r[k]).join('/');
    const neutral=baseline.get(id(r));
    const change=['turn','pace','grip'].some(k=>r[k]!==neutral[k]);
    if(r.mode==='motors')assert(!change&&r.after===r.rng);
    if(r.load==='free'){
        assert(!change&&r.travel===neutral.travel&&r.cost===neutral.cost);
    }else changed+=change;
}
const panel=compare(data);
const counts=[];
for(const mode of ['motors','policy']){
    for(const c of panel.contrasts){
        const matching=data.filter(r=>r.mode===mode&&r.bias===c.a&&r.load!=='free');
        const other=new Map(data.filter(r=>r.mode===mode&&r.bias===c.b).map(r=>[id(r),r]));
        for(const [metric,sign] of [['travel',1],['cost',-1]]){
            let better=0,worse=0;
            for(const r of matching){
                const a=r[metric],b=other.get(id(r))[metric],diff=sign*(a-b);
                const e=1e-6*Math.max(1,a,b);
                better+=diff>e;worse+=diff< -e;
            }
            counts.push({mode,a:c.a,b:c.b,metric,better,worse,tied:matching.length-better-worse,sets:matching.length});
        }
    }
}
write('Loaded.csv',counts);
console.log('Native single moves',panel.cells,'sets,',changed,'loaded policy responses differ from neutral,',panel.status);
assert.equal(panel.status,'opposed','Review one-sided or unresolved body response');
assert(counts.filter(r=>r.metric==='travel').every(r=>r.better&&r.worse),'One-sided progress');
