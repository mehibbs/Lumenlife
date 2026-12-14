'use strict';
// Reconstruct the two independent keyed streams and the before/after
// accounting without executing the bridge or loading a native world.
const assert = require('node:assert/strict');
const {read} = require('../BlueprintField/Tables.cjs');
const {close} = require('./Checks.cjs');
const f = Math.fround;
const sum = (rows,k) => rows.reduce((a,b) => a+b[k],0);
const count = (rows,test) => rows.filter(test).length;
function mix(x) {
    x = Math.imul(x^(x>>>16),0x7feb352d);
    x = Math.imul(x^(x>>>15),0x846ca68b);
    return (x^(x>>>16))>>>0;
}

function births(seed,lives) {
    const index = [null];
    for (const a of lives) {
        assert.equal(a.id,index.length);
        assert(a.birth<=a.entry && (!a.death || a.death>a.entry));
        const p = index[a.parent];
        if (a.parent) {
            assert(p && a.entry===a.birth && p.entry<a.entry && p.era===a.era);
            assert(!p.death || p.death>a.entry);
        }
        const draw = [0x44494701,a.era,a.parent,a.id,0].reduce((v,k) => mix(v^k),seed);
        const delta = p ? [-1,1][draw%16] ?? 0 : 0;
        const start = p?.units ?? 0;
        a.mutation = +!!delta;
        a.reflection = +(Math.abs(start+delta)>8);
        assert.equal(a.units,start+(a.reflection?-delta:delta));
        assert.equal(a.origin,!p || delta ? a.id : p.origin);
        assert.equal(a.root,p ? p.root : a.id);
        assert.equal(a.links,!delta && a.units ? p.links+1 : 0);
        assert(a.decisions>=a.any && a.any>=a.both && a.sawA+a.sawB<=a.any);
        assert(a.contactsA>=a.paidA && a.contactsB>=a.paidB);
        index.push(a);
    }
}

function source(seed,p) {
    if (p.type===2) return [0,0];
    assert.equal(p.type,1);
    const key = [110001^0x464f4f44,p.era,p.slot,p.born,p.generation,0x53524331]
        .reduce((v,k) => mix(v^k),seed);
    return key<2**31 ? [17,37] : [439,811];
}
function allocations(seed,items) {
    const slots = new Map();
    for (const [index,p] of items.entries()) {
        assert.equal(p.number,index+1);
        assert(p.slot>=1 && p.slot<=320);
        const prior = slots.get(p.slot);
        assert.equal(p.generation,prior ? prior.generation+1 : 1);
        assert(!prior || (prior.exit && prior.exit<=p.born));
        slots.set(p.slot,p);
        assert.deepEqual([p.source,p.profile],source(seed,p));
        assert.equal(p.expires,16*(Math.floor(p.born/16)+(p.type===1?87:113)));
        if (!p.pushes) assert(p.x===p.originX && p.y===p.originY);
        else assert(p.type===1 && p.pushes>0);
        if (p.fate===3) assert(!p.actor && p.expires===p.exit);
        else if (p.fate===4) assert(p.actor>0 && p.exit>=p.born && p.exit<p.expires);
        else assert(!p.fate && !p.exit && !p.actor);
    }
}

function absorbed(offer,energy) {
    return Math.max(0,Math.min(offer,f(122-energy)));
}
function verifyMeal(m) {
    assert([10,13,15].includes(m.gross) && m.before<=122);
    const ordinary = f(m.base*f(f(f(1.21)-f(f(.31)*m.fang))-f(f(.083)*m.rot)));
    const bound = f(m.base*f(1.21));
    const room = Math.min(ordinary,f(bound-ordinary));
    const contrast = f(m.source===17?.8:-.8);
    const change = f(f(f(room*.5)*(m.units/8))*contrast);
    const offered = f(ordinary+change);
    assert.equal(m.ordinary,ordinary);
    assert.equal(m.neutral,absorbed(ordinary,m.before));
    assert.equal(m.offered,offered);
    assert.equal(m.absorbed,absorbed(offered,m.before));
    assert.equal(m.saturation,f(offered-m.absorbed));
    assert.equal(m.unused,f(bound-offered));
    assert(m.debit>=0 && m.debit<=.12001);
    close(m.absorbed+m.saturation+m.unused,bound,.00001);
    return {bound,swapped:absorbed(f(ordinary-change),m.before)};
}

function contacts(lives,items,meals) {
    let tick = 0, ordinal = 0;
    const seen = new Set();
    const eaten = new Map();
    for (const m of meals) {
        const p = items[m.number-1], actor = lives[m.id-1];
        assert(p && p.type===1 && p.fate===4 && p.actor===m.id && p.exit===m.tick);
        assert.equal(m.pushes,p.pushes);
        assert(m.x===p.x && m.y===p.y);
        assert(actor.era===m.era && actor.birth===m.birth && actor.units===m.units);
        assert((actor.entry<m.tick || (!actor.parent && actor.entry===m.tick)) &&
            (!actor.death || m.tick<=actor.death));
        assert(!seen.has(m.number) && m.tick>=tick);
        seen.add(m.number);
        if (tick!==m.tick) ordinal=0;
        assert.equal(m.ordinal,++ordinal);
        tick=m.tick;
        for (const k of ['before','fang','rot','base','ordinary','neutral','offered','absorbed','saturation','unused','debit'])
            m[k]=f(m[k]);
        m.source=p.source;
        m.created=p.era;
        const {bound,swapped}=verifyMeal(m);
        m.ceiling=bound;
        m.exchange=swapped;
        m.direction=Math.sign(m.absorbed-m.neutral);
        if (!eaten.has(m.id)) eaten.set(m.id,[]);
        eaten.get(m.id).push(m);
    }
    assert.equal(seen.size,count(items,p => p.type===1 && p.fate===4));
    for (const a of lives) {
        const row = eaten.get(a.id) ?? [];
        assert.equal(a.gained,count(row,m => m.direction>0));
        assert.equal(a.lost,count(row,m => m.direction<0));
        for (const k of ['A','B']) {
            const bites = row.filter(m => m.source===(k==='A'?17:439));
            assert.equal(a['contacts'+k],bites.length);
            assert.equal(a['paid'+k],count(bites,m => m.absorbed>0));
            close(a['income'+k],sum(bites,'absorbed'));
        }
    }
}
function reconcileSupply(items,meals,budget,last) {
    const b=budget;
    const available = items.filter(p => p.source===b.source && p.born<=b.tick);
    const spent = available.filter(p => p.exit && p.exit<=b.tick);
    assert.equal(b.arrivals,available.length);
    assert.equal(b.expired,count(spent,p => p.fate===3));
    assert.equal(b.eaten,count(spent,p => p.fate===4));
    assert.equal(b.stock,count(available,p => (!p.exit || p.exit>b.tick) && p.expires>b.tick));
    assert.equal(b.expiredMoved,count(spent,p => p.fate===3 && p.pushes));
    assert.equal(b.ateMoved,count(spent,p => p.fate===4 && p.pushes));
    if (b.tick===last) {
        assert.equal(b.moved,count(available,p => p.pushes));
        assert.equal(b.pushes,sum(available,'pushes'));
    }
    if (!b.source) return;
    const selected = meals.filter(m => m.source===b.source && m.tick<=b.tick);
    assert.equal(b.eaten,selected.length);
    assert.equal(b.earlierEra,count(selected,m => m.created<m.era));
    assert.equal(b.positive,count(selected,m => m.direction>0));
    assert.equal(b.negative,count(selected,m => m.direction<0));
    assert.equal(b.same,count(selected,m => !m.direction));
    assert.equal(b.masked,count(selected,m => !m.direction && m.offered!==m.ordinary));
    assert.equal(b.zero,count(selected,m => !m.absorbed));
    assert.equal(b.capped,count(selected,m => m.saturation>0));
    for (const k of ['gross','base','ceiling','ordinary','offered','absorbed','saturation','unused','debit','neutral'])
        close(b[k],sum(selected,k));
}

function coverage(audit,lives,meals) {
    const {seed,tick} = audit;
    const admitted = lives.filter(a => a.entry<=tick);
    const alive = admitted.filter(a => !a.death || a.death>tick);
    const buds = admitted.filter(a => a.parent);
    const actors = alive.filter(a => a.root<=30);
    const roots = new Map();
    for (const a of actors) roots.set(a.root,1+(roots.get(a.root)??0));
    const squares = [...roots.values()].reduce((v,n) => v+n*n,0);
    assert.equal(audit.lines,roots.size);
    close(audit.effective,squares ? actors.length**2/squares : 0,5.01e-8);
    assert.equal(audit.serial,admitted.length);
    assert.equal(audit.population,alive.length);
    assert.equal(audit.births,buds.length);
    assert.equal(audit.mutated,sum(buds,'mutation'));
    assert.equal(audit.reflected,sum(buds,'reflection'));
    assert.equal(audit.nonzero,count(buds,a => a.units));
    assert.equal(audit.chains,count(buds,a => a.links>=2));
    assert.equal(audit.bodyTicks,admitted.reduce((v,a) => v+Math.min(a.death||tick,tick)-a.entry,0));
    const byActor = new Map();
    for (const m of meals) {
        if (m.tick>tick) break;
        const d = byActor.get(m.id) ?? {mask:0,contrast:0};
        if (m.absorbed) d.mask |= m.source===17 ? 1 : 2;
        if (m.direction) d.contrast |= m.direction>0 ? 1 : 2;
        byActor.set(m.id,d);
    }
    const eligible = buds.filter(a => a.entry<=tick-1920);
    return {seed,tick,lives:admitted.length,buds:buds.length,dead:admitted.length-alive.length,
        changed:audit.mutated,reflected:audit.reflected,nonzero:audit.nonzero,chains:audit.chains,
        eligible120:eligible.length,survived120:count(eligible,a => !a.death || a.death>a.entry+1920),
        noMeal:admitted.length-byActor.size,noPaid:count(admitted,a => !byActor.get(a.id)?.mask),
        bothPaid:count(admitted,a => byActor.get(a.id)?.mask===3),
        bothDirections:count(admitted,a => byActor.get(a.id)?.contrast===3),
        lostBeforeStop:count(buds,a => a.units && a.death && a.death<=tick)};
}

function records(seed,data) {
    const lives=read('Lives'+seed+'.csv');
    const items=read('Items'+seed+'.csv');
    for (const p of items) p.type=Number(p.type);
    const meals=read('Meals'+seed+'.csv');
    births(seed,lives);
    allocations(seed,items);
    contacts(lives,items,meals);
    const matches = r => r.seed===seed && r.arm===2;
    const audit=data.audit.filter(matches);
    const last=audit.at(-1).tick;
    for (const b of data.budget.filter(matches)) reconcileSupply(items,meals,b,last);
    const population=audit.map(row => coverage(row,lives,meals));
    const final=data.exposure.find(e => matches(e) && e.tick===last);
    assert.equal(final.decisions,sum(lives,'decisions'));
    assert.equal(final.absent,final.decisions-sum(lives,'any'));
    assert.equal(final.both,sum(lives,'both'));
    assert.equal(final.sensedA,sum(lives,'sawA'));
    assert.equal(final.sensedB,sum(lives,'sawB'));
    return {lives,items,meals,population};
}
module.exports = {records,verifyMeal,sum,count};
