'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const {archive}=require('../Districts/Study.cjs');
const {observe}=require('../Districts/Routes.cjs');
const {connections}=require('../Districts/Evidence.cjs');
const {read}=require('../Continuity9/Census.cjs');
const data=archive();
const prior=name=>read(path.resolve(__dirname,'../../Notes/Data/9.6/Continuity',name+'.csv'));
const minimum=480,windowTicks=1920;
const copies=prior('SamePlace');
const local=copies.filter(r=>r.type==='pair'&&r.mode===0&&r.matched&&r.end-r.enrol===windowTicks).map(r=>{
    const other=copies.find(v=>v.seed===r.seed&&v.social===r.social&&v.site===r.site&&v.epoch===r.epoch&&v.mode===1);
    assert(other.matched&&other.end===r.end);
    return Math.abs(r.ticks-other.ticks);
}).sort((a,b)=>a-b);
assert.equal(local.length,23);
assert.equal(local[11],448);

const pairs=[];
for(const w of data.groups){
    const selected=observe(w);
    for(const p of connections(selected)){
        const now=observe(w,p.enrolled);
        const source=now.districts.find(d=>d.site===p.b),target=now.districts.find(d=>d.site===p.a);
        assert(source.enrol===p.enrolled&&target.enrol<=source.enrol);
        assert(Math.hypot(source.x-target.x,source.y-target.y)>192);
        const {seed,social,epoch}=w;
        pairs.push({seed,social,epoch,source:source.site,target:target.site,start:source.enrol,
            end:Math.min(w.end,source.enrol+windowTicks),sx:source.x,sy:source.y,tx:target.x,ty:target.y});
    }
}
assert.deepEqual(pairs.map(p=>[p.seed,p.social,p.epoch,p.source,p.target,p.start]),[
    [71002,1,1,4,3,18813],[71009,0,1,4,3,23687],[71009,0,1,5,3,28632],
    [71009,0,1,5,4,28632],[71010,1,1,5,3,17010],[71014,0,2,4,3,20445]]);
assert.equal(pairs.filter(p=>p.end-p.start===windowTicks).length,4);
if(require.main===module){
    const list=process.argv[2]==='smoke'?pairs.filter(p=>p.seed===71014):pairs;
    const rows=list.map(p=>Object.values(p).join(' '));
    if(process.argv[3])fs.writeFileSync(process.argv[3],[rows.length,...rows,''].join('\n'));
    console.log(rows.join('\n'));
    console.log('Prior median',local[11],'body-ticks. Downstream loss threshold',minimum);
}
module.exports={data,pairs,minimum,windowTicks,prior,copies};
