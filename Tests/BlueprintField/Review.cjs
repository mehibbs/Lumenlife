'use strict';
// Review the archived tables without creating any native worlds.
// The full raw check additionally reconstructs each admission and hold.
const assert = require('node:assert/strict');
const path = require('node:path');
const fs = require('node:fs');
const {root,read,archive,index,blocks,horizons,mean,round} = require('./Tables.cjs');
const {values,estimate,resample} = require('./Margins.cjs');

const full = process.argv[2]==='Generated';
const fixed=11001, marker=11002, active=110;
const nullable=['retainedPct','gainPct','lossPct','carrierPct','shift','transmission','neutralMin','neutralMax',
    'bottom','top','bothPct','triplePct'];
function table(name) {
    const file='Growth/'+name;
    if (full && !['Family','FamilyGrips'].includes(name)) {
        const source=path.join(root,'11.0/Field',file+'.csv');
        const text=p=>fs.readFileSync(p,'utf8').replaceAll('\r\n','\n');
        assert(text(source)===text(name+'.csv'),'Archive differs from full run in '+name);
    }
    return archive('11.0',file,nullable);
}

function checkHistorical() {
    const original=index(archive('10.1','Field'),['seed','rules','tick']);
    const audit=archive('11.0','Audit'), pins=index(audit,['seed','tick']);
    const entries=archive('11.0','Opportunities',nullable);
    const history=index(entries,['seed','tick']);
    assert.equal(entries.length,192);
    assert.equal(audit.length,204);
    for (const tick of horizons) for (let seed=71001;seed<=71048;seed++) {
        const pin=pins(seed,tick), reference=original(seed,100,tick), r=history(seed,tick);
        for (const [k,v] of Object.entries(pin)) if (Object.hasOwn(reference,k)) assert.equal(v,reference[k],k);
        for (const [k,v] of Object.entries(r)) if (Object.hasOwn(pin,k)) assert.equal(v,pin[k],k);
        assert.equal(r.immediate+r.retained,r.grips);
        assert.equal(r.grips+r.misses,r.attempts);
        assert.equal(r.retainedPct,r.attempts ? round(100*r.retained/r.attempts) : null);
        assert.equal(Boolean(r.first),Boolean(r.triples));
        assert(r.triples<=r.both && r.both<=r.births && r.first<=tick);
    }
    const totals=archive('11.0','Blocks',nullable);
    assert.equal(totals.length,12);
    for (const b of totals) {
        const group=entries.filter(r=>r.tick===b.tick && r.seed>=b.first && r.seed<b.first+b.n);
        assert.equal(group.length,b.n);
        for (const k of ['births','attempts','grips','retained','both','triples','lost','eligible120','children120'])
            assert.equal(b[k],group.reduce((sum,r)=>sum+r[k],0));
        assert.equal(b.tripleSeas,group.filter(r=>r.triples).length);
    }
    console.log('PASS archived historical opportunity counts and reference checkpoints');
}

function checkStudy() {
    const keys=['seed','rules','tick'];
    const rows=table('Audit'),genes=table('Inheritance'),moves=table('Motion');
    const checks=index(rows,keys),births=index(genes,keys),motion=index(moves,keys);
    const legacy=index(archive('10.1','Field'),keys);
    const historical=index(archive('11.0','Audit'),['seed','tick']);
    const opportunities=index(archive('11.0','Opportunities',nullable),['seed','tick']);
    const contacts=table('Contacts');
    const pairs=table('Divergence'),first=index(pairs,['seed','control','candidate']);
    assert.equal(pairs.length,144);
    for (const data of [rows,genes,moves]) assert.equal(data.length,576);
    const bySea=new Map();
    for (const e of contacts) {
        assert(e.seed>=71001 && e.seed<=71048 && e.rules===active && e.tick<=28800);
        assert(e.actual!==e.neutral && e.units && e.pressure>.15);
        assert.equal(e.type,!e.actual?'loss':!e.neutral?'gain':'changed');
        assert.equal(e.slot,e.actual||e.neutral);
        assert.equal(Boolean(e.load),Boolean(e.actual));
        assert.equal(Boolean(e.neutralLoad),Boolean(e.neutral));
        if (!bySea.has(e.seed)) bySea.set(e.seed,[]);
        bySea.get(e.seed).push(e);
    }
    for (let seed=71001;seed<=71048;seed++) {
        for (const k of ['firstSplit','firstDraw']) {
            assert.equal(first(seed,fixed,marker)[k],0);
            assert.equal(first(seed,fixed,active)[k],first(seed,marker,active)[k]);
        }
        for (const tick of horizons) for (const rules of [fixed,marker,active]) {
            const r=checks(seed,rules,tick),m=births(seed,rules,tick),f=motion(seed,rules,tick);
            assert.equal(r.serial,m.admissions);
            assert(m.both>=m.triples && m.both<=r.births);
            assert.equal(r.population+r.deaths,r.serial);
            assert.equal(r.moves,f.moves);
            assert.equal(r.moves,f.gain+f.loss+f.both+f.neither+f.expired+f.absent+f.newEra+f.censored);
            assert.equal(r.grips+r.misses,r.attempts);
            assert(m.neutralCount<=32 && m.kids<=m.children120 && m.informative<=m.eligible120);
            assert.equal(m.shift===null,m.kids===0);
            assert(r.allGrip>=r.gripCost && r.allLoad>=r.loadCost && r.movement>=r.allGrip+r.allLoad);
            assert(Math.abs(r.cost-r.signalCost-r.movement)<2e-9);
            if (rules!==active) {
                for (const [name,v] of Object.entries(historical(seed,tick)))
                    if (!['rules','ruleHash'].includes(name)) assert.equal(r[name],v,name);
                for (const name of ['both','triples','first','youngest'])
                    assert.equal(m[name],opportunities(seed,tick)[name],name);
                assert(!m.expressedAttempts && m.silent===m.nonzero);
                if (rules===fixed) assert(!m.nonzero);
            } else {
                const changes=(bySea.get(seed)||[]).filter(e=>e.tick<=tick);
                assert.equal(m.gained,changes.filter(e=>e.type==='gain').length);
                assert.equal(m.lost,changes.filter(e=>e.type==='loss').length);
                assert.equal(m.changed,changes.filter(e=>e.type==='changed').length);
                assert(!m.silent && m.expressedAttempts<=r.attempts-r.unseen);
            }
        }
    }
    const family=table('Family');
    assert.deepEqual(family.map(r=>[r.id,r.parent,r.units,r.origin]),
        [[29,0,0,29],[32,29,1,32],[39,32,2,39],[47,39,2,39],[52,47,2,39]]);
    const familyGrips=table('FamilyGrips');
    if (full) {
        const inFamily=r=>r.seed===71038 && r.rules===active && family.some(a=>a.id===r.id);
        assert.deepEqual(family,read('Lives.csv').filter(inFamily));
        assert.deepEqual(familyGrips,read('Starts.csv').filter(inFamily));
    }
    for (const a of family) {
        assert(a.seed===71038 && a.rules===active && a.era===1 && a.pairs===3 && a.units===a.applied);
        if (a.parent) {
            const parent=family.find(r=>r.id===a.parent);
            assert.equal(a.inherited,parent.units);
            assert.equal(a.parentOrigin,parent.origin);
            assert.equal(a.originReach,parent.reach);
            assert.equal(a.originPower,parent.power);
        }
    }
    const held=index(familyGrips,['id','tick']);
    assert.equal(held(47,3857).release,3894);
    assert.equal(held(52,4908).release,4963);
    assert(!familyGrips.some(r=>r.id===52 && r.tick===4699));
    for (const [id,tick,slot,type] of [[47,3857,157,'gain'],[52,4699,111,'loss'],[52,4908,47,'gain']]) {
        const a=family.find(r=>r.id===id);
        const e=contacts.find(r=>r.seed===71038 && r.id===id && r.tick===tick);
        assert(e && e.slot===slot && e.type===type && a.birth===e.birth && e.origin===a.origin && e.units===a.applied);
    }

    const activity=table('Activity'),shifts=table('Selection'),margins=table('Margins');
    assert.equal(activity.length,36);
    assert.equal(shifts.length,12);
    assert.equal(margins.length,405);
    const summary=index(activity,['first','n','rule','tick']);
    const directional=index(shifts,['first','n','tick']);
    const margin=index(margins,['first','n','control','candidate','minutes','metric']);
    for (const [start,n] of blocks) {
        const ids=Array.from({length:n},(_,i)=>start+i);
        for (const tick of horizons) {
            for (const rule of [fixed,marker,active]) {
                const total=summary(start,n,rule,tick);
                const g=ids.map(seed=>births(seed,rule,tick));
                for (const k of ['admissions','mutated','reflected','nonzero','chains','gained','lost','changed'])
                    assert.equal(total[k],g.reduce((sum,a)=>sum+a[k],0));
                assert.equal(total.bothDirections,g.filter(r=>r.gained && r.lost).length);
                assert.equal(total.chainSeas,g.filter(r=>r.chains).length);
                assert.equal(total.bothAges,g.reduce((sum,r)=>sum+r.both,0));
                assert.equal(total.triples,g.reduce((sum,r)=>sum+r.triples,0));
                assert.equal(total.mouthGains,ids.reduce((sum,seed)=>sum+motion(seed,rule,tick).gain,0));
                assert.equal(total.mouthLosses,ids.reduce((sum,seed)=>sum+motion(seed,rule,tick).loss,0));
            }
            const result=directional(start,n,tick);
            const comparisons=ids.map(seed=>[births(seed,active,tick).shift,births(seed,marker,tick).shift]);
            assert.equal(result.missing,comparisons.filter(pair=>pair.includes(null)).length);
            const d=comparisons.map(([a,b])=>a-b);
            assert.deepEqual([result.shift,result.bottom,result.top],
                result.missing ? [null,null,null] : [mean(d),...resample(d)].map(round));
        }
        const contrasts=[[fixed,marker],[fixed,active],[marker,active]];
        for (const control of [3,100]) for (const rule of [fixed,marker,active]) contrasts.push([control,rule]);
        for (const [control,candidate] of contrasts) for (const minutes of [10,12,30]) {
            for (const [metric,extract] of Object.entries(values)) {
                if ((minutes===12)!==(metric==='sitePct')) continue;
                const row=margin(start,n,control,candidate,minutes,metric);
                const sample=[control,candidate].map(rule=>ids.map(seed=>
                    extract((rule<=100?legacy:checks)(seed,rule,960*minutes))));
                const answer=estimate(metric,...sample);
                assert.deepEqual([row.reference,row.observed],sample.map(group=>round(mean(group))));
                for (const k of Object.keys(answer)) assert.equal(row[k],answer[k],k);
            }
        }
    }
    console.log('PASS archived growth checkpoints, changes, drift comparisons and all 405 margins');
}
checkHistorical();
checkStudy();
