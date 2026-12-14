'use strict';
const assert = require('node:assert/strict');
const {round} = require('./Tables.cjs');
const f = Math.fround;

// Decode native single precision from the nine-significant-figure ledger.
// Reconstruct each draw, including the draw selecting a mutation scale.
function mix(value) {
    value = Math.imul(value^(value>>>16),0x7feb352d);
    value = Math.imul(value^(value>>>15),0x846ca68b);
    return value^(value>>>16);
}
function traits(row,parent) {
    const {seed,id} = row;
    let state = mix(seed^Math.imul(id,0xada22d4b)^0x54414354);
    const draw = ()=>(mix(state=(state+0x9e3779b9)>>>0)>>>8)/8388608-1;
    for (const key of ['reach','power']) {
        let value;
        if (parent) {
            const scale = draw()>f(.918) ? f(.175) : f(.061);
            const noise = f(f(draw()+draw())+draw());
            value = Math.min(f(.97),Math.max(f(.03),f(f(parent[key])+f(scale*noise))));
        } else value = f(.5+f(f(.35)*draw()));
        assert.equal(f(row[key]),value,[seed,id,key].join('/'));
        assert.equal(row[key==='power'?'originPower':'originReach'],(parent||row)[key]);
    }
    const bulk = f(row.bulk), feet = f(row.feet);
    assert.equal(row.mature,row.birth+Math.trunc(f(23+f(13*bulk))*16));
    assert.equal(row.pairs,2+Math.trunc(f(3*f(f(f(.65)*feet)+f(f(.35)*bulk)))));
}

function history(seed,end,lives,grabs,rules=100) {
    const actors = [null];
    for (const row of lives) {
        assert(row.seed===seed && row.id===actors.length && row.parent>=0 && row.parent<row.id);
        const parent = actors[row.parent];
        assert(row.birth<=row.entry && row.entry<=end && row.band>=1 && row.band<=5);
        assert(row.entry>=(actors.at(-1)?.entry||0) && (!row.death || (row.death>row.entry && row.death<=end)));
        if (parent) {
            assert(row.birth===row.entry && row.era===parent.era && row.root===parent.root);
            assert(parent.mature<=row.entry && (!parent.death || parent.death>row.entry));
            assert.equal(row.generation,parent.generation+1);
            parent.children.push(row);
        } else {
            assert(row.id===row.root && row.generation===1 && row.entry-row.birth<384);
            assert(row.id<=30 ? row.entry===0 && row.era===1 : row.entry>0 && row.era>1);
        }
        traits(row,parent);
        actors.push({...row,children:[],juvenile:0,adult:0,starts:[]});
    }
    const latest = new Map();
    let t = 0;
    for (const g of grabs) {
        assert(g.rules===rules && g.seed===seed && g.tick>=t && g.tick<=end);
        t = g.tick;
        const a = actors[g.id];
        assert(a && a.birth===g.birth && a.era===g.era);
        assert(g.tick>=a.entry+Number(!!a.parent),'No pickup on a child admission tick');
        assert(g.tick===g.grabTick && g.slot>=1 && g.slot<=192 && g.pair===1 && g.tip===1);
        assert(g.born>0 && g.born<=t && g.revision>=0);
        assert(g.release ? g.release>=t && g.release<=end && [2,3,4].includes(g.reason) : !g.reason);
        assert(!a.death || (g.release && g.release<=a.death));
        if (g.reason===4) assert.equal(a.death,g.release);
        for (const previous of [latest.get(g.slot),a.starts.at(-1)]) {
            if (previous) assert(previous.release>0 && previous.release<t,'Overlapping or duplicated grip');
        }
        latest.set(g.slot,g);
        a.starts.push(g);
        if (g.release===t) continue;
        if (t<a.mature) a.juvenile ||= t;
        else a.adult ||= t;
    }
    return actors;
}
function qualifies(child,parent,elder,t) {
    return Boolean(child?.parent && parent?.parent && elder?.parent &&
        child.parent===parent.id && parent.parent===elder.id &&
        child.era===parent.era && parent.era===elder.era &&
        child.pairs===parent.pairs && parent.pairs===elder.pairs &&
        child.juvenile && child.adult && child.adult<=t &&
        parent.adult && parent.adult<child.birth &&
        elder.adult && elder.adult<parent.birth && child.adult-elder.adult<=4800);
}
const rate = (n,d)=>d ? round(100*n/d) : null;
function summary(actors,row) {
    const {seed,tick} = row;
    const roots = new Set();
    let births=0,deaths=0,founders=0,both=0,triples=0,first=0,youngest=0;
    let eligible60=0,survived60=0,eligible120=0,survived120=0,children120=0;
    let grips=0,held=0,retained=0,releases=0,top=0,serial=0;
    for (const a of actors.slice(1)) {
        if (a.entry>tick) break;
        serial++;
        if (a.death && a.death<=tick) deaths++;
        else if (a.root<=30) roots.add(a.root);
        let carrying=0;
        for (const g of a.starts) {
            if (g.tick>tick) break;
            grips++;
            retained+=g.release!==g.tick;
            releases+=g.release>0 && g.release<=tick;
            carrying+=Math.min(tick+1,g.release||Infinity)-g.tick;
        }
        top=Math.max(top,carrying);
        held+=carrying;
        if (!a.parent) {
            founders++;
            continue;
        }
        births++;
        if (a.juvenile && a.adult && a.adult<=tick) both++;
        const parent=actors[a.parent];
        if (qualifies(a,parent,actors[parent.parent],tick)) {
            triples++;
            if (!first || a.adult<first) {
                first=a.adult;
                youngest=a.id;
            }
        }
        if (a.entry+960<=tick) {
            eligible60++;
            survived60+=!a.death || a.death>a.entry+960;
        }
        if (a.entry+1920<=tick) {
            eligible120++;
            survived120+=!a.death || a.death>a.entry+1920;
            children120+=a.children.filter(c=>c.entry<=a.entry+1920).length;
        }
    }
    const facts={serial,births,deaths,population:serial-deaths,lines:roots.size,grips,held,topHeld:top,retained,releases};
    for (const [k,v] of Object.entries(facts)) assert.equal(row[k],v,[seed,tick,k].join('/'));
    assert.equal(founders,30*row.epoch);
    assert(row.misses+grips===row.attempts && row.attempts<=row.freeHands && row.blockedHands<=row.misses);
    assert(row.unseen<=row.attempts && row.allGrip>=row.gripCost && row.allLoad>=row.loadCost);
    assert(Math.abs(row.movement+row.signalCost-row.cost)<2e-9);
    return {seed,tick,births,deaths,founders,lines:roots.size,lost:30-roots.size,eligible60,survived60,
        eligible120,survived120,children120,grips,held,retained,immediate:grips-retained,releases,
        freeHands:row.freeHands,attempts:row.attempts,misses:row.misses,blockedHands:row.blockedHands,unseen:row.unseen,
        retainedPct:rate(retained,row.attempts),both,bothPct:rate(both,births),triples,triplePct:rate(triples,births),
        first,youngest,allGrip:row.allGrip,allLoad:row.allLoad};
}

function boundaries() {
    const elder = {id:2,parent:1,era:1,pairs:3,adult:1000};
    const parent = {...elder,id:3,parent:2,birth:1001,adult:2000};
    const child = {...elder,id:4,parent:3,birth:2001,juvenile:2002,adult:5800};
    assert(qualifies(child,parent,elder,5800));
    assert(!qualifies(child,parent,elder,5799));
    for (const change of [{adult:5801},{juvenile:0},{parent:2},{era:2},{pairs:2},{birth:2000}])
        assert(!qualifies({...child,...change},parent,elder,5900));
    assert(!qualifies(child,parent,{...elder,parent:0},5900));
    assert(!qualifies(child,{...parent,birth:1000},elder,5900));
    assert.equal(rate(0,0),null);
    assert.equal(rate(0,5),0);
}

module.exports={history,summary,boundaries,mix};
