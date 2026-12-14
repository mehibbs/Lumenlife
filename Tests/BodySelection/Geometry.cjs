'use strict';
const assert=require('node:assert/strict');
const {rows,write}=require('../WorkingShore/Tables.cjs');
const {compare}=require('./Tradeoffs.cjs');
const dimensions=['mode','stage','terrain','load'];
const data=[...rows('Geometry.csv',dimensions)];
const match=['radius','dry','rise','cross','x','y','heldY','half','width'];
const id=r=>[...dimensions.map(k=>r[k]),r.pairs,r.pair,r.bias,r.mirror].join('/');
const index=new Map(data.map(r=>[id(r),r]));
for(const r of data){
    r.input=match.map(k=>r[k]).join('/');
    const opposite=index.get(id({...r,mirror:-r.mirror}));
    for(const k of ['reachable','share','span','weight','tilt','support','stroke','slip','propulsion','r050','r075','r125','r150'])
        assert(Math.abs(r[k]-opposite[k])<1e-5,'Lateral asymmetry '+id(r)+' '+k);
    assert(Math.abs(r.centerSide+opposite.centerSide)<1e-5);
    if(r.terrain==='edge')assert(r.support>0&&r.stroke>0);
    if(r.load==='free')assert(r.propulsion===1&&r.weight===0);
}
const {status,dominates,cells,contrasts}=compare(data,true);
const counts=[];
for(const c of contrasts)for(const [metric,[better,worse,tied]] of Object.entries(c.counts))
    counts.push({a:c.a,b:c.b,metric,better,worse,tied,sets:cells});
write('Contrasts.csv',counts);
const distances=[];
for(const [i,k] of ['r050','r075','reachable','r125','r150'].entries()){
    const checks=compare(data.map(r=>({...r,reachable:r[k]})),true);
    for(const c of checks.contrasts){
        const [better,worse,tied]=c.counts.reachable;
        distances.push({radii:.5+i*.25,a:c.a,b:c.b,better,worse,tied,sets:cells});
    }
}
write('Distances.csv',distances);
const neutral=data.filter(r=>!r.bias&&r.reachable).length;
console.log('Geometry only',cells,'matched sets,',status,'dominant biases',dominates);
console.log('Original pickup check at one radius, neutral contacts',neutral,'of',cells);
// Record failures before stopping. These tests cannot determine fitness.
assert.equal(status,'opposed','An allocation never paid for its advantage');
assert(counts.filter(r=>r.metric==='propulsion').every(r=>r.better&&r.worse));
assert.equal(neutral,0,'Revisit the one-radius negative control');
for(const c of contrasts){
    const sweep=distances.filter(r=>r.a===c.a&&r.b===c.b);
    assert(sweep.some(r=>r.better)&&sweep.some(r=>r.worse),'One-sided distance sensitivity');
}
console.log('PASS opposing propulsion, original pickup blind spot retained, separate distance sensitivity');
