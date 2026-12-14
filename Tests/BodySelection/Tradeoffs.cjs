'use strict';
// Compare the same body, policy and scene at each imposed allocation.
// A matched set is a diagnostic, never an independent field replicate.
const assert=require('node:assert/strict');
const biases=[-1,0,1];
const metrics={reachable:1,span:1,travel:1,slip:-1,cost:-1};
const key=r=>[r.mode,r.pairs,r.stage,r.terrain,r.load,r.pair,r.mirror].join('/');
function* schedule(){
    for(const mode of ['motors','policy'])
    for(const pairs of [2,3,4])
    for(const stage of ['birth','mature'])
    for(const terrain of ['water','edge','level','uphill','downhill'])
    for(const load of ['free','light','heavy'])
    for(let pair=1;pair<=pairs;pair++)
    for(const mirror of [-1,1])yield {mode,pairs,stage,terrain,load,pair,mirror};
}
function compare(rows,geometry=false){
    const measured=geometry?{reachable:1,span:1,propulsion:1,slip:-1}:metrics;
    const groups=new Map();
    for(const r of rows){
        const id=key(r);
        assert(biases.includes(r.bias)&&r.input,'Unknown allocation or missing input');
        assert(r.reachable===0||r.reachable===1);
        for(const k of Object.keys(measured))assert(Number.isFinite(r[k])&&r[k]>=0,id+' '+k);
        if(!groups.has(id))groups.set(id,new Map());
        const cell=groups.get(id);
        assert(!cell.has(r.bias),'Duplicate allocation '+id);
        cell.set(r.bias,r);
    }
    const contrasts=[[-1,0],[1,0],[1,-1]].map(([a,b])=>({a,b,better:0,worse:0,equal:0,
        firstBetter:null,firstWorse:null,counts:Object.fromEntries(Object.keys(measured).map(k=>[k,[0,0,0]]))}));
    let cells=0;
    for(const scene of schedule()){
        if(geometry&&scene.mode!=='motors')continue;
        const id=key(scene),cell=groups.get(id);
        assert(cell?.size===biases.length,'Incomplete allocation set '+id);
        const reference=cell.get(0);
        for(const r of cell.values())assert.equal(r.input,reference.input,'Unmatched input '+id);
        for(const c of contrasts){
            for(const [k,sign] of Object.entries(measured)){
                const a=cell.get(c.a)[k],b=cell.get(c.b)[k];
                const diff=sign*(a-b),epsilon=1e-6*Math.max(1,a,b);
                c.counts[k][diff>epsilon?0:diff< -epsilon?1:2]++;
                if(diff>epsilon){c.better++;c.firstBetter??=id+'/'+k}
                else if(diff< -epsilon){c.worse++;c.firstWorse??=id+'/'+k}
                else c.equal++;
            }
        }
        cells++;
    }
    assert.equal(groups.size,cells,'Unscheduled case');
    // Treat equality as a tie. An allocation that is never worse and is
    // sometimes better against BOTH alternatives triggers model review.
    const dominates=biases.filter(x=>contrasts.every(c=>{
        if(c.a===x)return c.better&&!c.worse;
        if(c.b===x)return c.worse&&!c.better;
        return true;
    }));
    const status=dominates.length?'dominance':contrasts.every(c=>c.better&&c.worse)?'opposed':'unresolved';
    return {status,dominates,cells,contrasts};
}
function fixtures(){
    // Artificial readings exercise the classification only. There is no
    // model of support, propulsion or inheritance in this test.
    const rows=[];
    for(const scene of schedule())for(const bias of biases){
        const direction=scene.terrain==='uphill'?1:scene.terrain==='downhill'?-1:0;
        rows.push({...scene,bias,input:key(scene),reachable:1,span:10,slip:0,cost:1,
            travel:5+direction*bias});
    }
    const a=compare(rows);
    assert.equal(a.status,'opposed');
    const reversed=compare(rows.map(r=>({...r,bias:-r.bias})).reverse());
    assert.equal(reversed.status,'opposed');
    assert(a.contrasts[2].firstBetter.includes('uphill'));
    assert(reversed.contrasts[2].firstBetter.includes('downhill'));
    const oneWay=rows.map(r=>({...r,travel:5+r.bias}));
    assert.deepEqual(compare(oneWay).dominates,[1]);
    assert.deepEqual(compare(oneWay.map(r=>({...r,bias:-r.bias}))).dominates,[-1]);
    assert.deepEqual(compare(rows.map(r=>({...r,cost:1+Math.abs(r.bias),travel:5}))).dominates,[0]);
    assert.equal(compare(rows.map(r=>({...r,travel:5}))).status,'unresolved');
    assert.throws(()=>compare(rows.filter(r=>r.terrain!=='downhill')),/Incomplete/);
    assert.throws(()=>compare([...rows,rows[0]]),/Duplicate/);
    assert.throws(()=>compare([{...rows[0],input:'changed slope'},...rows.slice(1)]),/Unmatched/);
    console.log('PASS synthetic grading of',a.cells,'matched sets, slope and bias reversal, dominance, ties and missing cases');
}
if(require.main===module)fixtures();
module.exports={schedule,biases,compare,fixtures};
