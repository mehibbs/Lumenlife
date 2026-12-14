// Score one pair of trajectories from a common pre-contact tick. The
// downstream axis and origin never follow a later turn of the current.
'use strict';
const assert=require('node:assert/strict');
const id=r=>[r.seed,r.epoch,r.light,r.birth,r.generation].join('/');
const obstacle=r=>[r.piece,r.born,r.revision,r.grab].join('/');
const validEnd=(r,t)=>t===(Math.floor(r.birth/16)+87)*16;
const hydrology=['untouched','linked','handled','placed'];
function score(c,trace,mode){
    assert(mode==='continuous'||mode==='once');
    assert(c.rules===103&&c.tick>0&&c.birth<c.tick&&c.generation>0&&c.light>0);
    assert(c.piece>0&&c.born<c.tick&&c.revision>=0&&c.grab<c.tick);
    assert(hydrology.includes(c.kind)&&c.contenders>=1);
    const dx=c.freeX-c.x,dy=c.freeY-c.y,length=Math.hypot(dx,dy);
    assert(length>0&&length<=3/16+1e-6);
    const end=Math.min(c.tick+95,28800);
    assert.equal(trace.length,end-c.tick+1,'Incomplete paired history');
    const arm=()=>({cross:0,meal:0,eater:0,energy:0,expired:0,interrupt:0,common:0,last:0});
    const on=arm(),off=arm();
    let unequal=0,rng=0,masks=0,ended=false,heldBack=0,changed=0;
    for(const [j,r] of trace.entries()){
        const t=c.tick+j;
        assert.equal(r.tick,t);
        assert(r.mask===0||r.mask===1);
        if(!j)assert(r.sameStart&&r.sameSupply&&r.mask,'Different incoming batch');
        if(mode==='once')assert.equal(r.mask,+(j===0));
        if(r.mask){assert(!ended,'Mask restarted');masks++}
        else ended=true;
        if(!r.sameSupply&&!unequal)unequal=t;
        if(!r.sameRng&&!rng)rng=t;
        for(const [a,k] of [[on,'on'],[off,'off']]){
            const step=r[k];
            if(a.meal||a.expired||a.interrupt&&step.missing){
                assert(!step.eater,'Duplicate intake');
                continue;
            }
            if(step.interrupt&&!a.interrupt)a.interrupt=t;
            if(step.expired){
                assert(!step.eater&&validEnd(c,t),'Wrong expiry');
                a.expired=t;
                continue;
            }
            if(step.missing){assert(a.interrupt&&!step.eater);continue;}
            assert(t<(Math.floor(c.birth/16)+87)*16,'Tracked after expiry');
            assert(Number.isFinite(step.x)&&Number.isFinite(step.y));
            a.last=t;
            const progress=((step.x-c.x)*dx+(step.y-c.y)*dy)/length;
            if(!a.cross&&progress>=1)a.cross=t;
            assert(step.energy>=0&&Number.isFinite(step.energy)&&(!step.energy||step.eater>0));
            if(step.eater){
                a.meal=t;a.eater=step.eater;a.energy=step.energy;a.common=step.common;
            }
        }
        if(!j)changed=+(r.on.x!==r.off.x||r.on.y!==r.off.y);
        if(off.cross===t&&!on.cross&&on.last===t)heldBack=t;
    }
    const resolved=a=>a.meal||a.expired||(a.last===c.tick+95?c.tick+95:0);
    const through=Math.max(resolved(on),resolved(off));
    const complete=!!(resolved(on)&&resolved(off));
    const equalSupply=!unequal||unequal>through;
    const sole=c.contenders===1&&!c.limit&&!on.interrupt&&!off.interrupt;
    const clean=complete&&equalSupply&&sole;
    const worked=(c.kind==='handled'||c.kind==='placed')&&c.holder>0&&c.release>=c.grab&&
        c.grab>0&&c.release<c.tick&&[2,3].includes(c.reason)&&!!c.changedPose;
    const retained=changed&&heldBack&&sole;
    const guest=on.energy>0&&on.common&&on.eater!==c.holder;
    const samePaid=on.energy>0&&off.energy>0&&on.eater===off.eater&&on.common&&off.common;
    const loss=off.cross&&off.meal>=off.cross&&off.energy>0&&off.common&&!samePaid;
    const benefit=clean&&worked&&retained&&!on.cross&&guest&&!samePaid;
    return {mode,through,masks,changed,heldBack,worked:+worked,retained:+!!retained,complete:+complete,
        unequal,rng,equalSupply:+equalSupply,clean:+clean,
        onCross:on.cross,offCross:off.cross,onStop:on.interrupt,offStop:off.interrupt,
        onExpired:on.expired,offExpired:off.expired,onMeal:on.meal,offMeal:off.meal,
        onEater:on.eater,offEater:off.eater,onEnergy:on.energy,offEnergy:off.energy,
        earlier:+(samePaid&&on.meal<off.meal),guestPaid:+!!guest,benefit:+!!benefit,
        lostDownstream:+!!(clean&&loss),displaced:clean&&loss?off.energy:0,netLight:on.energy-off.energy};
}
function traps(hits){
    const latest=new Map(),seen=new Set();
    let trapped=0,longest=0;
    for(const r of hits){
        const key=id(r),piece=obstacle(r),old=latest.get(key);
        assert(!old||old.tick<r.tick,'Duplicate contact');
        const stall=r.freeDistance>0&&r.moved===0;
        const streak=stall?1+(old?.piece===piece&&old.tick===r.tick-1?old.streak:0):0;
        latest.set(key,{piece,tick:r.tick,streak});
        if(streak===16){trapped++;seen.add(key)}
        longest=Math.max(longest,streak);
    }
    return {trapped,lights:seen.size,longest};
}
function fixtures(){
    const c={seed:71001,rules:103,epoch:1,tick:800,light:4,birth:20,generation:2,piece:3,born:100,revision:1,
        grab:200,release:260,reason:2,holder:7,changedPose:1,kind:'placed',contenders:1,limit:0,x:40,y:10,freeX:40.125,freeY:10};
    const step=(x,eater=0,energy=0)=>({x,y:10,eater,energy,common:1});
    const trace=Array.from({length:96},(_,i)=>({tick:c.tick+i,mask:+(i<15),sameSupply:1,sameRng:1,sameStart:1,
        on:step(40,i===11?8:0,i===11?4:0),
        off:step(40+(i+1)/8,i===14?9:0,i===14?12:0)}));
    const read=(records=trace,override={})=>score({...c,...override},records,'continuous');
    const trial=read();
    assert(trial.benefit&&trial.heldBack===807&&trial.lostDownstream&&trial.netLight===-8);
    for(const override of [{holder:8},{reason:4},{release:0},{changedPose:0},{kind:'untouched'},{kind:'linked'},
        {contenders:2},{limit:1}])assert(!read(trace,override).benefit);
    const change=(i,f)=>trace.map((r,j)=>i===j?f(r):r);
    assert(!read(change(5,r=>({...r,sameSupply:0}))).benefit);
    assert(read(change(18,r=>({...r,sameSupply:0}))).benefit);
    assert(!read(change(11,r=>({...r,on:step(40,8,0)}))).benefit);
    assert(!read(change(11,r=>({...r,on:{...r.on,common:0}}))).benefit);
    assert(!read(change(7,r=>({...r,on:{...r.on,interrupt:1}}))).benefit);
    const earlier=read(change(14,r=>({...r,off:step(42,8,10)})));
    assert(earlier.earlier&&!earlier.benefit&&!earlier.lostDownstream);
    const equal=trace.map(r=>({...r,off:r.on}));
    assert(!read(equal).retained&&!read(equal).benefit);
    assert.throws(()=>read(change(0,r=>({...r,sameStart:0}))),/incoming/);
    assert.throws(()=>read(change(2,r=>({...r,mask:0}))),/restarted/);
    assert.throws(()=>read(trace.slice(0,-1)),/Incomplete/);
    const once=trace.map((r,i)=>({...r,mask:+!i}));
    assert.equal(score(c,once,'once').masks,1);
    const jam=Array.from({length:17},(_,i)=>({...c,tick:c.tick+i,freeDistance:.1,moved:0}));
    assert.deepEqual(traps(jam),{trapped:1,lights:1,longest:17});
    assert(!traps(jam.filter((_,i)=>i!==8)).trapped);
    assert(!traps(jam.map((r,i)=>({...r,generation:i<8?2:3}))).trapped);
    assert(!traps(jam.map((r,i)=>({...r,revision:i<8?1:2}))).trapped);
    console.log('PASS retained guest meal with net loss, early meal, idle obstacle, interruption, supply and trapping fixtures');
}
if(require.main===module)fixtures();
module.exports={score,traps,id,obstacle,fixtures};
