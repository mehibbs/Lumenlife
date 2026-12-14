'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs');
const {archive}=require('../WorkingShore/Tables.cjs');
const same=(w,r)=>w.seed===r.seed&&w.social===r.social&&w.epoch===r.epoch;
const key=r=>[r.seed,r.social,r.epoch].join('/');
const distance=(p,q)=>Math.hypot(p.x-q.x,p.y-q.y);
const locations=archive('9.6/Continuity/Locations.csv',['type']);
const options=archive('9.6/Continuity/Opportunity.csv',['type']);
function select(rows){
    const kept=[];
    return [...rows].sort((a,b)=>a.enrol-b.enrol||a.site-b.site).map(r=>{
        const near=kept.find(p=>distance(p,r)<=192);
        if(!near)kept.push(r);
        return {...r,kept:+!near,blockedBy:near?.site||0};
    });
}
function study(){
    const all=locations.filter(r=>r.type==='pair').map(l=>{
        const {seed,social,epoch,site,start,enrol,endEra}=l;
        const a=options.filter(v=>same(l,v)&&v.site===site&&v.kind===0);
        assert(a.length===1&&a[0].enrol===enrol&&a[0].found===1);
        return {seed,social,epoch,site,start,enrol,end:endEra,x:Math.fround(a[0].x),y:Math.fround(a[0].y)};
    });
    const candidates=[...Map.groupBy(all,key).values()].map(select);
    const groups=candidates.filter(a=>a.filter(r=>r.kept).length>=2);
    assert.equal(locations.length,215);assert.equal(all.length,24);
    assert.equal(candidates.flat().filter(r=>r.kept).length,15);
    assert.deepEqual(groups.map(a=>key(a[0])).sort(),['71002/1/1','71009/0/1','71010/1/1','71014/0/2']);
    return groups;
}
if(require.main===module){
    const input=[];
    for(const group of study()){
        const {seed,social,epoch}=group[0];
        input.push([seed,social,epoch,group.length]);
        for(const r of group)input.push([r.site,r.enrol,r.kept,r.x,r.y]);
    }
    fs.writeFileSync('Selection.txt',input.map(r=>r.join(' ')).join('\n')+'\n');
}
module.exports={same,study,options,key,select};
