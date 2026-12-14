'use strict';
const assert=require('node:assert/strict');
const {execFileSync}=require('node:child_process');
const path=require('node:path');
const {rows,write}=require('../WorkingShore/Tables.cjs');
const names=['prior','priorTide','hash','tide','lastStall','drift','push','grasp','meal','eater','energy','expired','end'];
const key=['seed','rules','epoch','tick','light','birth','generation','piece','born','revision','grab'];
function select(hits,cases){
    // Illustrated retentions, changed time, interrupted history and
    // untimely downstream meal. Include every clean loss and benefit.
    const examples=new Set(['709/20513','71001/22467','71003/18969','71003/24592','71003/28112','71004/8947','71021/24090']);
    const out=hits.filter(r=>{
        if(r.streak===16)return true;
        if(!r.eligible)return false;
        const test=cases.find(v=>v.mode==='continuous'&&key.every(k=>v[k]===r[k]));
        assert(test);
        return examples.delete([r.seed,r.tick].join('/'))||test.benefit||test.lostDownstream;
    });
    assert(!examples.size);
    return out;
}
function validate(targets,follow,cases){
    assert.equal(follow.length,targets.length);
    for(const [i,t] of targets.entries()){
        const r=follow[i];
        assert(key.every(k=>r[k]===t[k])&&r.trap===+(t.streak===16));
        assert(names.every(k=>Number.isFinite(r[k])&&r[k]>=0));
        const expiry=(Math.floor(r.birth/16)+87)*16;
        assert.equal(r.end,Math.min(28800,r.trap?expiry:r.tick+95,r.meal||expiry));
        assert.equal(r.expired,r.end===expiry?expiry:0);
        assert(!!r.meal===!!r.eater&&(!r.energy||r.eater>0));
        for(const k of ['lastStall','drift','push','grasp','meal','expired'])
            assert(!r[k]||(r[k]>=r.tick&&r[k]<=r.end));
        if(r.trap){
            assert(r.lastStall>=r.tick&&(!r.drift||r.drift>r.lastStall));
        }else{
            const test=cases.find(v=>v.mode==='continuous'&&key.every(k=>v[k]===r[k]));
            assert(test&&r.meal===test.onMeal&&r.eater===test.onEater&&r.energy===test.onEnergy&&r.expired===test.onExpired);
        }
    }
}
function followCases(){
    const states=[...rows('Field.csv')],hits=[...rows('Contacts.csv',['kind'])],cases=[...rows('Cases.csv',['kind','mode'])];
    const targets=select(hits,cases),follow=[];
    const fields=[...key.slice(2),'trap','x','y','freeX','freeY','actualX','actualY'];
    for(const group of Map.groupBy(targets,r=>r.seed+'/'+r.rules).values()){
        const {seed,rules}=group[0];
        const input=group.map(r=>fields.map(k=>k==='trap'?+(r.streak===16):r[k]).join(' ')).join('\n')+'\n';
        const output=execFileSync(path.resolve('Follow.exe'),[String(seed),String(rules)],{input,encoding:'ascii',windowsHide:true});
        let count=0,checks=0;
        for(const line of output.trim().split(/\r?\n/)){
            const [type,...rest]=line.split(','),[i,...values]=rest.map(Number);
            if(type==='check'){
                const r=states.find(r=>r.seed===seed&&r.rules===rules&&r.tick===i);
                assert(r&&r.hash===values[0]&&r.tideHash===values[1]);
                checks++;continue;
            }
            assert(type==='event'&&i===count&&values.length===names.length);
            const r=group[i];
            follow.push({...Object.fromEntries(key.map(k=>[k,r[k]])),trap:+(r.streak===16),
                ...Object.fromEntries(names.map((k,j)=>[k,values[j]]))});
            count++;
        }
        assert(count===group.length&&checks);
        console.log('PASS follow',seed,rules,count,'records,',checks,'checkpoint pairs');
    }
    validate(targets,follow,cases);
    write('Follow.csv',follow);
}
if(require.main===module)followCases();
module.exports={select,validate};
