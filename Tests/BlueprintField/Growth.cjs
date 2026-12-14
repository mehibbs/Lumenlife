'use strict';
const assert = require('node:assert/strict');
const {read,index,archive,write,blocks,horizons,mean,round} = require('./Tables.cjs');
const {history,summary,mix} = require('./History.cjs');
const {values,estimate,resample} = require('./Margins.cjs');

const fixed=11001, marker=11002, active=110;
const arms=[fixed,marker,active];
const phase=process.argv[2];
assert(['Pilot','Growth','ReviewGrowth'].includes(phase));
const pilot=phase==='Pilot';
const seeds=pilot ? [71001,71038] : Array.from({length:48},(_,i)=>71001+i);
const times=pilot ? horizons.slice(0,2) : horizons;
const end=times.at(-1);
const key=['seed','rules','tick'];

function kernel(k,inherited) {
    const delta=(k&15)===0 ? -1 : (k&15)===1 ? 1 : 0;
    let units=inherited+delta;
    if (Math.abs(units)>4) units=inherited-delta;
    return {units,delta};
}
function inheritance(actors,rules) {
    for (const a of actors.slice(1)) {
        const parent=actors[a.parent];
        let k=0;
        if (parent && rules!==fixed) {
            k=mix(a.seed^0x47525701);
            for (const element of [a.era,a.parent,a.id,0]) k=mix(k^element);
        }
        const inherited=parent?.units||0;
        const {units,delta}=parent && rules!==fixed ? kernel(k,inherited) : {units:0,delta:0};
        const operation=!parent ? 1 : delta ? 3 : 2;
        const origin=operation===2 ? parent.origin : a.id;
        assert.deepEqual([a.inherited,a.units,a.applied,a.delta,a.mutationKey,a.operation,a.origin,a.parentOrigin],
            [inherited,units,rules===active?units:0,delta,k>>>0,operation,origin,parent?.origin||0],
            [a.seed,rules,a.id].join('/'));
        a.transmissions=operation===2 && units ? parent.transmissions+1 : 0;
    }
}

function checkContacts(events,actors) {
    let t=0;
    for (const r of events) {
        const a=actors[r.id];
        assert(r.rules===active && r.tick>=t && r.tick<=end && r.tick>a.entry && r.pressure>.15);
        t=r.tick;
        assert(!a.death || a.death>t);
        assert.deepEqual([r.era,r.birth,r.parent,r.origin,r.units,r.mature,r.pairs],
            [a.era,a.birth,a.parent,a.origin,a.applied,a.mature,a.pairs]);
        assert(r.units && r.actual!==r.neutral && r.slot===(r.actual||r.neutral));
        assert(r.grip>0 && !!r.load===!!r.actual && !!r.neutralLoad===!!r.neutral);
        const picked=a.starts.find(g=>g.tick===t);
        assert.equal(picked?.slot||0,r.actual);
        if (picked) {
            assert.equal(r.born,picked.born);
            assert.equal(r.revision,picked.revision);
        }
        assert.equal(!!r.actual,!!r.centreOK && r.clearance>0);
        if (!r.neutral || !r.actual)
            assert.equal(!!r.neutral,!!r.neutralCentreOK && r.neutralClearance>0);
    }
}

// Beyond the automatic field checks, compare every physical measure in
// fixed and marker with the observed rule 100 stream, including all costs.
function analyse() {
    const raw=read('Audit.csv'),meta=read('Metadata.csv'),changes=read('Changes.csv');
    const divergence=read('Divergence.csv');
    const movement=read('Motion.csv'),mouth=index(movement,key);
    const get=index(raw,key),instruction=index(meta,key);
    const baseline=index(archive('11.0','Audit'),key);
    const differences=index(divergence,['seed','control','candidate']);
    assert.equal(raw.length,seeds.length*times.length*3);
    assert.equal(meta.length,raw.length);
    assert.equal(movement.length,raw.length);
    assert.equal(divergence.length,seeds.length*3);
    const rows=[],examples=[];
    const byRun=table=>{
        const groups=new Map();
        for (const r of table) {
            assert(arms.includes(r.rules) && seeds.includes(r.seed));
            const id=r.seed+'/'+r.rules;
            if (!groups.has(id)) groups.set(id,[]);
            groups.get(id).push(r);
        }
        return (seed,rules)=>groups.get(seed+'/'+rules)||[];
    };
    const lives=byRun(read('Lives.csv')),grips=byRun(read('Starts.csv'));
    for (const seed of seeds) {
        const neutral=differences(seed,fixed,marker);
        assert.equal(neutral.end,end);
        assert(!neutral.firstSplit && !neutral.firstDraw);
        for (const k of ['firstSplit','firstDraw']) {
            const tick=differences(seed,fixed,active)[k];
            assert(tick>=0 && tick<=end);
            assert.equal(tick,differences(seed,marker,active)[k]);
        }
        for (const rules of arms) {
            const actors=history(seed,end,lives(seed,rules),grips(seed,rules),rules);
            inheritance(actors,rules);
            const events=changes.filter(r=>r.seed===seed && r.rules===rules);
            checkContacts(events,actors);
            if (rules===active) {
                for (const r of events) {
                    const a=actors[r.id],p=actors[a.parent];
                    const type=r.actual===0?'loss':r.neutral===0?'gain':'changed';
                    examples.push({...r,type,links:a.transmissions,elder:p.parent});
                }
            }
            for (const tick of times) {
                const r=get(seed,rules,tick),m=instruction(seed,rules,tick);
                const f=mouth(seed,rules,tick);
                assert.equal(r.moves,f.moves);
                assert.equal(r.moves,f.gain+f.loss+f.both+f.neither+f.expired+f.absent+f.newEra+f.censored);
                if (rules===marker) assert.deepEqual({...f,rules:fixed},mouth(seed,fixed,tick));
                const counts=summary(actors,r);
                if (rules!==active) {
                    const old=baseline(seed,100,tick);
                    for (const k of Object.keys(old)) if (!['rules','ruleHash'].includes(k))
                        assert.equal(r[k],old[k],[seed,rules,tick,k].join('/'));
                }
                const group=actors.slice(1).filter(a=>a.entry<=tick);
                const seen=events.filter(e=>e.tick<=tick);
                assert(m.blueprintHash && m.expressedAttempts<=r.attempts-r.unseen);
                assert.equal(m.gained,seen.filter(e=>!e.neutral).length);
                assert.equal(m.lost,seen.filter(e=>!e.actual).length);
                assert.equal(m.changed,seen.length-m.gained-m.lost);
                assert(m.expressedAttempts>=seen.length);
                const chains=group.filter(a=>a.transmissions>=2).length;
                const nonzero=group.filter(a=>a.units).length;
                const mutated=group.filter(a=>a.delta).length;
                const reflected=group.filter(a=>a.inherited+a.delta!==a.units).length;
                const silent=group.filter(a=>a.units && !a.applied).length;
                if (rules===fixed) assert(!nonzero && !mutated);
                if (rules!==active) assert(!m.expressedAttempts);
                rows.push({...m,admissions:group.length,nonzero,mutated,reflected,silent,chains,
                    eligible120:counts.eligible120,survived120:counts.survived120,children120:counts.children120,
                    both:counts.both,triples:counts.triples,first:counts.first,youngest:counts.youngest,
                    ...diagnostic(actors,tick,rules)});
            }
        }
    }
    assert.equal(examples.length,changes.length);
    for (const [id,tick,type,slot] of [[47,3857,'gain',157],[52,4699,'loss',111]]) {
        const c=examples.find(r=>r.seed===71038 && r.id===id && r.tick===tick);
        assert(c && c.slot===slot && c.type===type && c.origin===39 && c.units===2);
        if (id===52) assert(c.links===2 && c.parent===47 && c.elder===39);
    }
    write('Inheritance',rows);
    write('Contacts',examples);
    const final=rows.filter(r=>r.rules===active && r.tick===end);
    for (const r of final) console.log(r.seed,r.nonzero+'/'+r.admissions,'nonzero,',r.chains,'two links,',
        r.gained,'gains,',r.lost,'losses in',r.expressedAttempts,'altered attempts');
    if (pilot) {
        for (const k of ['chains','gained','lost']) assert(final.some(r=>r[k]>0),k);
        assert(final.every(r=>r.nonzero>0));
        const mock=lives(71038,active).map(a=>({...a}));
        mock[31].delta++;
        assert.throws(()=>inheritance([null,...mock],active));
    } else report(raw,rows,movement);
    console.log('PASS',seeds.length,'seas,',rows.length,'checkpoints, exact physical controls, keys and cost sums');
}

// Reweight within the historical birth strata. Each neutral trajectory
// changes the draw domain only and follows the realised, unaltered tree.
function diagnostic(actors,tick,rules) {
    const groups=new Map();
    for (const a of actors.slice(1)) {
        if (!a.parent || a.entry+1920>tick) continue;
        const group=[a.era,a.pairs,a.band,Math.floor((a.entry-1)/960)].join('/');
        if (!groups.has(group)) groups.set(group,[]);
        groups.get(group).push({id:a.id,children:a.children.filter(kid=>kid.entry<=a.entry+1920)});
    }
    function shift(v) {
        let informative=0,kids=0,selection=0,transmission=0;
        for (const g of groups.values()) {
            if (g.every(a=>v[a.id]===v[g[0].id]) || !g.some(a=>a.children.length)) continue;
            informative+=g.length;
            const centre=mean(g.map(a=>v[a.id]));
            for (const a of g) for (const kid of a.children) {
                kids++;
                selection+=v[a.id]-centre;
                transmission+=v[kid.id]-v[a.id];
            }
        }
        return {informative,kids,shift:kids?round(selection/kids/32):null,
            transmission:kids?round(transmission/kids/32):null};
    }
    const measured=shift(actors.map(a=>a?.units));
    const nulls=[];
    if (rules!==fixed) for (let trajectory=1;trajectory<=32;trajectory++) {
        const v=new Int8Array(actors.length);
        for (let i=1;i<actors.length && actors[i].entry<=tick;i++) {
            const a=actors[i];
            if (a.parent) v[i]=kernel(mix(a.mutationKey^Math.imul(trajectory,0x9e3779b9)),v[a.parent]).units;
        }
        const control=shift(v);
        if (control.shift!==null) nulls.push(control.shift);
    }
    return {...measured,neutralCount:nulls.length,neutralMin:nulls.length?Math.min(...nulls):null,
        neutralMax:nulls.length?Math.max(...nulls):null};
}

analyse();

function report(raw,rows,movement) {
    const legacy=index(archive('10.1','Field'),key);
    const measured=index(raw,key), inherits=index(rows,key),mouth=index(movement,key);
    const data=(seed,rule,tick)=>arms.includes(rule) ? measured(seed,rule,tick) : legacy(seed,rule,tick);
    const margins=[],activity=[],selection=[];
    const contrasts=[[3,fixed],[100,fixed],[3,marker],[100,marker],[3,active],[100,active],
        [fixed,active],[marker,active],[fixed,marker]];
    for (const [first,n] of blocks) {
        const ids=Array.from({length:n},(_,i)=>first+i);
        for (const [control,candidate] of contrasts) for (const minutes of [10,12,30]) {
            for (const [metric,extract] of Object.entries(values)) {
                if ((minutes===12)!==(metric==='sitePct')) continue;
                const groups=[control,candidate].map(rule=>ids.map(seed=>extract(data(seed,rule,960*minutes))));
                margins.push({first,n,control,candidate,minutes,metric,reference:round(mean(groups[0])),
                    observed:round(mean(groups[1])),...estimate(metric,...groups)});
            }
        }
        for (const tick of times) {
            const paired=ids.map(seed=>[inherits(seed,marker,tick).shift,inherits(seed,active,tick).shift]);
            const missing=paired.filter(pair=>pair.includes(null)).length;
            const deltas=missing ? [] : paired.map(([a,b])=>b-a);
            const [lo,hi]=missing ? [null,null] : resample(deltas);
            selection.push({first,n,tick,missing,shift:missing?null:round(mean(deltas)),
                bottom:missing?null:round(lo),top:missing?null:round(hi)});
            for (const rule of arms) {
                // Both positions being within mouth range and grips at
                // both ages are distinct counts in the two source tables.
                const batch=ids.map(seed=>({...data(seed,rule,tick),...inherits(seed,rule,tick),
                    mouthGain:mouth(seed,rule,tick).gain,mouthLoss:mouth(seed,rule,tick).loss}));
                const count=k=>batch.reduce((s,r)=>s+r[k],0);
                const present=k=>batch.filter(r=>r[k]>0).length;
                const avg=f=>round(mean(batch.map(f)));
                const pct=(numerator,denominator)=>present(denominator)===n ?
                    avg(r=>100*r[numerator]/r[denominator]) : null;
                activity.push({first,n,rule,tick,admissions:count('admissions'),mutated:count('mutated'),
                    reflected:count('reflected'),nonzero:count('nonzero'),silent:count('silent'),
                    chains:count('chains'),chainSeas:present('chains'),attempts:count('attempts'),
                    unseen:count('unseen'),retained:count('retained'),retainedPct:pct('retained','attempts'),
                    altered:count('expressedAttempts'),gained:count('gained'),lost:count('lost'),changed:count('changed'),
                    gainSeas:present('gained'),lossSeas:present('lost'),
                    bothDirections:batch.filter(r=>r.gained && r.lost).length,
                    gainPct:pct('gained','expressedAttempts'),lossPct:pct('lost','expressedAttempts'),
                    bothAges:count('both'),triples:count('triples'),tripleSeas:present('triples'),
                    moves:count('moves'),mouthGains:count('mouthGain'),mouthLosses:count('mouthLoss'),
                    meanCost:avg(r=>r.cost),meanGrip:avg(r=>r.allGrip),meanLoad:avg(r=>r.allLoad),
                    meanFood:avg(r=>r.food),meanShade:avg(r=>r.shared),meanGifts:avg(r=>r.gifts),
                    meanLiveEnergy:avg(r=>r.energy),meanQuietTicks:avg(r=>r.longestQuietTicks),
                    carrierPct:pct('topHeld','held'),zeroMeals:count('zeroMeals'),feedingOverlap:count('overlapTicks')});
            }
        }
    }
    write('Margins',margins);
    write('Activity',activity);
    write('Selection',selection);
    const activeChecks=margins.filter(r=>r.candidate===active && r.n===48 && [3,100].includes(r.control));
    for (const r of activeChecks) {
        const repeated=margins.filter(x=>x.control===r.control && x.candidate===active && x.n===24 &&
            x.metric===r.metric && x.minutes===r.minutes && x.adverse).length===2;
        if (r.status==='harm' || repeated)
            console.log('Review',r.control,r.minutes,r.metric,r.gap,r.bottom,r.top,r.status,'repeated',repeated);
    }
    for (const b of activity.filter(a=>a.rule===active && a.tick===28800))
        console.log('Block',b.first,b.n,'two links',b.chainSeas,'both directions',b.bothDirections,
            b.gained,'gains,',b.lost,'losses,',b.changed,'different reeds');
}
