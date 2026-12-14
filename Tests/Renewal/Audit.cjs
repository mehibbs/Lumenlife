'use strict';
// Compare the two instruments only on identical observations. A movement
// sample precedes the haul and link pass at the same completed tick.
const assert=require('node:assert/strict');
const path=require('node:path');
const {read,check,sum}=require('../Continuity9/Census.cjs');
const dir=path.resolve(__dirname,'../../Notes/Data/10.5/Renewal');
const table=name=>read(path.join(dir,name+'.csv'));
const timeline=table('Timeline'),shade=table('Shade'),changes=table('Changes');
const near=(x,y)=>assert(Math.abs(x-y)<1e-7,[x,y].join(' vs '));
function one(rows,where){
    const found=rows.filter(r=>Object.keys(where).every(k=>r[k]===where[k]));
    assert.equal(found.length,1,JSON.stringify(where));
    return found[0];
}
for(const r of timeline.filter(v=>v.event!=='before')){
    assert(r.rules===3&&r.epoch===1);
    const before=one(timeline,{seed:r.seed,tick:r.tick-1,actor:r.actor,piece:r.piece});
    assert.equal(before.event,'before');
    if(r.event==='birth')assert(before.state==='absent'&&r.birth===r.tick);
    else check(r,before,'birth generation parent');
    if(r.event==='death')assert(before.state==='alive'&&['age','energy'].includes(r.state));
    if(r.event==='guest'||r.event==='return')assert(r.paid&&!before.paid&&r.actor!==r.maker);
}
for(const [seed,actor,first,last] of [[71003,148,13881,13894],[71012,124,13210,13216]]){
    const rows=shade.filter(r=>r.seed===seed&&r.actor===actor);
    assert.equal(rows.length,last-first+1);
    rows.forEach((r,i)=>{
        assert.equal(r.tick,first+i);
        near(r.overOff,r.raw-r.offShade);
        near(r.overPrior,r.raw-r.priorShade);
    });
    assert(sum(rows.slice(0,-1),r=>r.increment)<.056);
    for(const k of ['increment','overOff','overPrior'])assert(sum(rows,r=>r[k])>=.056);
    const available=sum(rows,r=>r.priorShade);
    assert(seed===71012?available===0:available>=.056);
    console.log('Sea',seed,'guest',actor,'credit',sum(rows,r=>r.increment).toFixed(8),'prior cover',available.toFixed(8));
}
const gap=one(shade,{seed:71012,tick:12686});
assert(gap.actor===98&&gap.winner===45&&gap.raw>0&&!gap.increment);
const handoff=read(path.resolve(dir,'../../9.6/Continuity/Handoff.csv'));
for(const r of handoff)near(r.credit,one(shade,{seed:71003,tick:r.tick}).increment);

function compare(service){
    const get=name=>read(path.resolve(service,name+'.csv'));
    const steps=get('Steps'),work=get('Work'),links=get('Connections'),states=get('States');
    let matched=0;
    for(const t of timeline){
        const state=states.find(r=>!r.social&&t.seed===r.seed&&t.tick===r.tick);
        if(state){assert(t.world===state.hash&&t.tide===state.tide);matched++;}
    }
    assert(matched>0);
    for(const r of shade){
        const {seed,tick}=r;
        if(r===gap){
            const other=one(get('Gap'),{seed,tick,id:r.actor,p:r.piece});
            assert.equal(other.winner,r.winner);
            near(other.observed,r.raw);
            continue;
        }
        for(const [mode,value,winner] of [[0,'raw','winner'],[2,'offShade','offWinner'],[3,'priorShade','priorWinner']]){
            const q=one(steps,{seed,tick,epoch:1,social:0,mode,id:r.actor,p:r.piece});
            check(r,q,'x y');
            assert.equal(q.winner,r[winner]);
            near(q.base,r.baseCost);
            near(q.raw,r[value]);
            if(!mode)near(q.focal,r.increment);
        }
    }
    for(const r of changes){
        const {seed,tick}=r;
        if(r.event!=='break'){
            const w=one(work,{seed,tick,social:0,id:r.mover,p:r.piece});
            assert.equal(r.flags&31,w.grip+2*w.strain+4*w.depleted+8*w.aged);
            assert(w.grab===r.heldSince&&w.decision===r.decisionTick&&w.revision===r.newRevision);
        }
        if(r.peer){
            const l=one(links,{seed,tick,social:0,p:r.piece,q:r.peer});
            assert(l.id===r.mover&&l.bp===r.born&&l.bq===r.peerBorn&&l.rp===r.newRevision&&l.rq===r.peerRevision);
            assert.deepEqual([l.wp,l.wq,l.afterP,l.afterQ],[r.wearBefore,r.peerWearBefore,r.wearAfter,r.peerWearAfter]);
        }
    }
    const vacancies=get('Vacancies');
    assert.deepEqual(vacancies.map(v=>v.length),[2122,2067]);
    for(const r of vacancies)assert(r.length===r.end-r.start+1&&r.next===r.end+1);
    console.log('Matched',matched,'timeline rows, release causes and wear, 21 guest steps in three modes, surviving shade and both vacancy clocks.');
}
if(process.argv[2])compare(process.argv[2]);

// The four early block seeds appear once. Keep 709 outside both blocks.
const snapshots=[...table('Pilot'),...table('Census')];
const turns=[...table('Turns'),...table('AdditionalTurns')];
const control=read(path.resolve(dir,'../../10.4/Crossings/Field.csv')).filter(r=>r.rules===100);
const stages=['noUnheldTouch','unavailable','damaged','unknown','alreadyTouching','fresh'];
const seeds=[709,...Array.from({length:48},(_,i)=>71001+i)];
assert.equal(snapshots.length,seeds.length*4);
assert(turns.every(r=>seeds.includes(r.seed)&&r.tick>0&&r.tick<=28800&&r.center<10&&r.tip>=10));
for(const seed of seeds)for(const tick of [1920,9600,11520,28800]){
    const p=one(snapshots,{seed,tick}),base=one(control,{seed,tick});
    check(p,base,'epoch hash tideHash socialHash ruleHash bodyHash lightHash rng grips');
    assert.equal(p.translations,base.placements);
    assert.equal(p.releases,p.translations+p.shortTip+p.candidates);
    const rows=turns.filter(r=>r.seed===seed&&r.tick<=tick);
    assert.equal(rows.length,p.candidates);
    assert.equal(new Set(rows.map(r=>r.tick)).size,p.forks);
    assert.equal(p.alive,sum(rows,r=>!(r.flags&12)));
    assert.equal(p.loose,sum(rows,r=>!r.degree));
    assert.equal(p.multiple,sum(rows,r=>r.releases>1));
    for(const k of stages)assert.equal(p[k],sum(rows,r=>r.stage===k));
    assert.equal(p.sockets,sum(rows,r=>r.sockets));
    assert.equal(p.bound,sum(rows,r=>r.bound>0));
    assert.equal(p.interference,sum(rows,r=>r.interference));
}
const finals=snapshots.filter(r=>r.tick===28800&&r.seed!==709);
for(const [first,last] of [[71001,71024],[71025,71048]]){
    const block=finals.filter(r=>r.seed>=first&&r.seed<=last);
    console.log(first,'through',last,sum(block,r=>r.releases),'releases,',sum(block,r=>r.candidates),
        'tip candidates,',sum(block,r=>r.noUnheldTouch),'without contact,',sum(block,r=>r.bound),'bound.');
}
assert.deepEqual(['releases','candidates',...stages,'interference'].map(k=>sum(finals,r=>r[k])),
    [153237,414,289,68,49,2,3,3,0]);
const guests=table('Guests'),added=turns.filter(r=>r.bound);
assert.equal(added.length,guests.length);
for(const r of added){
    const g=one(guests,{seed:r.seed,epoch:r.epoch,tick:r.tick,piece:r.piece});
    check(g,r,'mover birth born');
    assert(g.revision===r.revision+1&&g.peer===r.peer1&&r.bound===1&&!r.interference);
    assert.equal(g.end,g.tick+96);
    assert.equal(g.unchanged,g.changed?g.changed-g.tick-1:96);
    assert(!g.paid&&!g.groupPaid&&g.maximum<.056);
    near(g.raw-g.unbound,g.extra);
}
const witness=one(guests,{seed:71024});
assert(witness.exposures===8&&witness.best===80&&witness.extra>0&&witness.extra<.056);
const placement=table('Placement');
assert.equal(placement.length,18);
for(const motion of ['center','straight','arc'])for(const side of ['near','far']){
    const [normal,bypass,extra]=[100,'bypass',105].map(arm=>one(placement,{motion,side,arm}));
    check(normal,bypass,'world tide joins');
    check(extra,bypass,'contacts center tip priorCost');
    assert(extra.contacts===1&&extra.joins===1&&!!extra.paid===(side==='near'));
    near(extra.overPrior,extra.priorCost-extra.cost);
    near(extra.overBypass,bypass.cost-extra.cost);
    if(motion!=='arc')check(normal,extra,'world tide');
    else assert(!normal.joins&&bypass.eligible&&extra.bound);
}
console.log('PASS 196 rule 100 checkpoints, all three 96-tick follow-ups and 18 controlled additions.');
