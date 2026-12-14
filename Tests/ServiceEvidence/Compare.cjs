// Independent event comparison. Optional arguments point at another
// checkout's already exported tables, never at a running world.
'use strict';
const assert=require('node:assert/strict');
const path=require('node:path');
const fs=require('node:fs');
const {rows}=require('../WorkingShore/Tables.cjs');
const root=path.resolve(__dirname,'../../Notes/Data/10.5');
const folder=process.argv[2]||path.join(root,'Renewal');
const local=process.argv[3]||path.join(root,'Service');
const read=(dir,name,strings)=>[...rows(path.join(dir,name+'.csv'),strings)];
const shade=read(folder,'Shade'),changes=read(folder,'Changes',['event']),time=read(folder,'Timeline',['event','state']);
const steps=read(local,'Steps'),gap=read(local,'Gap'),work=read(local,'Work'),edges=read(local,'Connections');
const states=read(local,'States'),families=read(local,'Families');
const near=(a,b)=>assert(Math.abs(a-b)<1e-7);
let common=0,checked=0;
for(const row of shade){
    const same=r=>r.seed===row.seed&&r.tick===row.tick&&r.id===row.actor;
    if(row.tick===12686){
        const sample=gap.find(same);
        assert(sample.winner===row.winner&&sample.x===row.x&&sample.y===row.y);
        near(sample.observed,row.raw);continue;
    }
    const [a,b,c]=[0,2,3].map(mode=>steps.find(r=>same(r)&&r.mode===mode));
    assert(a.winner===row.winner&&a.x===row.x&&a.y===row.y&&a.p===row.piece);
    assert(b.winner===row.offWinner&&c.winner===row.priorWinner);
    near(a.base,row.baseCost);near(a.raw,row.raw);near(a.focal,row.increment);
    near(b.raw,row.offShade);near(c.raw,row.priorShade);
    near(a.raw-b.raw,row.overOff);near(a.raw-c.raw,row.overPrior);
}
for(const r of changes){
    const same=v=>v.seed===r.seed&&!v.social&&v.tick===r.tick;
    const edge=edges.find(e=>same(e)&&e.p===r.piece&&e.q===r.peer);
    if(r.peer){
        assert(edge&&edge.id===r.mover&&edge.bp===r.born&&edge.bq===r.peerBorn);
        assert(edge.wp===r.wearBefore&&edge.wq===r.peerWearBefore&&edge.afterP===r.wearAfter&&edge.afterQ===r.peerWearAfter);
    }
    if(r.mover){
        const m=work.find(v=>same(v)&&v.p===r.piece);
        assert(m&&m.id===r.mover&&m.grab===r.heldSince&&m.decision===r.decisionTick);
        assert.equal(m.grip+2*m.strain+4*m.depleted+8*m.aged,r.flags&15);
        assert.equal(m.revision,r.newRevision);
    }
    checked++;
}
for(const r of time){
    const state=states.find(v=>v.seed===r.seed&&v.social===+(r.rules===4)&&v.tick===r.tick);
    if(!state)continue;
    assert(r.world===state.hash&&r.tide===state.tide);
    const actor=families.find(v=>v.seed===state.seed&&v.social===state.social&&v.id===r.actor);
    if(actor)assert(r.birth===actor.birth&&r.generation===actor.gen&&r.parent===actor.parent);
    common++;
}
assert(shade.length===22&&checked===16&&common>0);
console.log('PASS independent comparison of',shade.length,'shade observations,',checked,'changes and',common,'common timeline rows');
if(fs.existsSync(path.join(folder,'Placement.csv'))){
    const table=read(folder,'Placement',['motion','side','arm']);
    const repeated=path.resolve(__dirname,'../../Saved/Service105F/Placement.csv');
    assert.deepEqual([...rows(repeated,['motion','side','arm'])],table);
    assert.equal(table.length,18);
    for(const group of Map.groupBy(table,r=>[r.motion,r.side].join('/')).values()){
        const [old,off,on]=group;
        assert(old.arm==='100'&&off.arm==='bypass'&&on.arm==='105');
        assert(group.every(r=>r.contacts===1&&r.priorCost===old.priorCost&&r.firstPaid===old.firstPaid));
        assert(old.world===off.world&&old.tide===off.tide&&old.cost===off.cost);
        for(const r of group){
            near(r.priorCost-r.cost,r.overPrior);
            near(off.cost-r.cost,r.overBypass);
        }
        if(on.motion==='arc'){
            assert(on.center<10&&on.tip>=10&&on.eligible===off.eligible&&on.bound===1&&!off.bound);
            assert(on.side==='near'?on.overBypass>0&&on.overBypass<.056:!on.overBypass);
        }else assert(!on.eligible&&!on.bound&&old.world===on.world);
    }
    console.log('PASS all 18 independent native placement rows, arm arithmetic, contact counts and histories');
}
