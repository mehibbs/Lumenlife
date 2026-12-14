'use strict';
// Rebuild the descriptive tables from actor and attempt records. Every
// cumulative rate is computed within a sea before averaging across seas.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');

function digest(text) {
    return crypto.createHash('sha256').update(text).digest('hex');
}
function compact(out, life, review) {
    // A smaller public transcript retains the native facts. The exact
    // projected CSV, including key ancestry, must be recoverable from it.
    const births = life.map(({seed,era,id,parent,birth,entry,death}) =>
        ({seed,era,id,parent,birth,entry,death}));
    table(out,'Births',births,review);
    const raw = [Object.keys(life[0]).join(','),...life.map(f => Object.values(f).join(','))].join('\n')+'\n';
    const checksums = [{file:'Family.csv',sha256:digest(raw)}];
    if (!review) assert.equal(digest(fs.readFileSync('Family.csv')),checksums[0].sha256);
    for (const name of ['Audit.csv','Spread.csv','Projection.csv','Encounters.csv']) {
        const text = fs.readFileSync(review ? path.join(out,name) : name,'utf8').replace(/\r\n/g,'\n');
        checksums.push({file:name,sha256:digest(text)});
        if (!review) fs.writeFileSync(path.join(out,name),text);
    }
    table(out,'Digests',checksums,review);
    const manifest = fs.readFileSync(path.join(out,'Digests.csv'),'utf8').replace(/\r\n/g,'\n');
    assert.equal(digest(manifest),'0471c72865bd40da22be4b9106a992bfcf13a96bdd2e351707268b906844d9c4',
        'Changed 48-sea transcript');
}

function table(out, file, rows, review) {
    assert(rows.length > 0);
    const header = Object.keys(rows[0]);
    const data = [header.join(','), ...rows.map(row => {
        assert.deepEqual(Object.keys(row),header);
        return Object.values(row).join(',');
    })].join('\n') + '\n';
    const name = path.join(out,file + '.csv');
    if (review) {
        assert(fs.readFileSync(name,'utf8').replace(/\r\n/g,'\n') === data,
            file + ' does not match the records');
    } else {
        fs.writeFileSync(name,data);
    }
}

function development(seed, tick, family) {
    const count = test => family.filter(test).length;
    const splits = count(f => f.accepted && !f.lost);
    const losses = count(f => f.lost);
    const silent = count(f => f.silent);
    const buds = count(f => f.parent);
    const paired = count(f => f.key1);
    const separated = count(f => f.spread);
    const single = buds - paired;
    const proposals = count(f => f.proposal);
    const rejectedSplits = count(f => f.proposal === 1 && !f.accepted);
    const rejectedLosses = count(f => f.proposal === 2 && !f.accepted);
    assert.equal(proposals,splits+losses+rejectedSplits+rejectedLosses);
    assert(silent <= splits+losses && separated <= paired && single >= 0);
    return {
        seed,tick,buds,proposals,splits,losses,rejectedSplits,rejectedLosses,silent,
        silentSplits:count(f => f.silent && !f.lost),lostOlder:count(f => f.lost && f.lost < f.key0),
        paired,separated,coincident:paired-separated,
        changed:count(f => f.spread !== f.inherited),reflected:count(f => Math.abs(f.inherited+f.step)>4),
        twoLinks:count(f => f.links>=2),twoSeparated:count(f => f.links>=2 && f.spread),
        duplicateSeparated:count(f => f.duplicate),
        controlDiffers:count(f => f.duplicate !== f.spread),
        deadSeparated:count(f => f.spread && f.death && f.death<=tick),
        aliveSeparated:count(f => f.spread && (!f.death || f.death>tick)),
        maxSpread:Math.max(...family.map(f => Math.abs(f.spread))),
    };
}

function firstOf(rows, tests, date) {
    const selected = [];
    const byDate = [...rows].sort((a,b) => a[date]-b[date] || a.id-b.id);
    for (const [kind,test] of Object.entries(tests)) {
        const first = byDate.find(test);
        if (first) selected.push({kind,...first});
    }
    return selected;
}
const editCases = {
    split:f => f.accepted && !f.lost,
    silentSplit:f => f.silent && !f.lost,
    separated:f => f.spread,
    twoLinks:f => f.links>=2,
    twoSeparated:f => f.links>=2 && f.spread,
    lost:f => f.lost,
    lostOlder:f => f.lost && f.lost < f.key0,
    rejectSplit:f => f.proposal===1 && !f.accepted,
    rejectLoss:f => f.proposal===2 && !f.accepted,
};
const pickupCases = {
    one:e => e.primary && !e.secondary,
    both:e => e.secondary,
    gain:e => !e.actual,
    loss:e => !e.projected,
    switched:e => e.actual && e.projected && e.actual!==e.projected,
    outsideNine:e => !e.anySingle,
    shaftOutsideNine:e => e.uniqueShaft,
};
function sum(rows,key) {
    return rows.reduce((n,row) => n+row[key],0);
}
function blocks(first, n, tick, comparison, set) {
    const records = set.filter(r => r.seed>=first && r.seed<first+n && r.tick===tick);
    assert.equal(records.length,n);
    const part = records.filter(r => r.attempts);
    const rate = key => part.length ?
        (100*part.reduce((v,r) => v+r[key]/r.attempts,0)/part.length).toFixed(8) : '';
    const seas = key => records.filter(r => r[key]).length;
    return {
        first,n,tick,comparison,informative:part.length,attempts:sum(records,'attempts'),
        grips:sum(records,'grips'),hits:sum(records,'hits'),dual:sum(records,'dual'),
        gains:sum(records,'gains'),losses:sum(records,'losses'),switches:sum(records,'switches'),
        only:sum(records,'only'),uniqueShaft:sum(records,'uniqueShaft'),
        dualSeas:seas('dual'),gainSeas:seas('gains'),lossSeas:seas('losses'),
        bothDirections:records.filter(r => r.gains && r.losses).length,onlySeas:seas('only'),
        nativePct:rate('grips'),projectedPct:rate('hits'),dualPct:rate('dual'),
        gainPct:rate('gains'),lossPct:rate('losses'),onlyPct:rate('only'),
    };
}

module.exports = ({audit,spread,projections,life,events,seeds,horizons},directory) => {
    const review = !!directory;
    const out = directory || 'Generated';
    if (!review) fs.mkdirSync(out,{recursive:true});
    compact(out,life,review);
    const counts = [], edits = [], contacts = [], means = [];
    for (const seed of seeds) {
        const lives = life.filter(f => f.seed===seed);
        const touches = events.filter(e => e.seed===seed);
        for (const tick of horizons) {
            const row = development(seed,tick,lives.filter(f => f.entry<=tick));
            const exposure = projections.find(c => c.seed===seed && c.tick===tick);
            assert(row.separated || !exposure.attempts);
            assert(row.coincident || !exposure.coincident);
            assert.equal(row.aliveSeparated+row.deadSeparated,row.separated);
            counts.push(row);
        }
        edits.push(...firstOf(lives,editCases,'entry'));
        contacts.push(...firstOf(touches,pickupCases,'tick'));
    }
    for (const [first,n] of [[71001,24],[71025,24],[71001,48]]) {
        for (const tick of horizons) {
            means.push(blocks(first,n,tick,'projected',projections));
            for (let i=1;i<=4;i++) {
                const inputs = spread.filter(r => r.spread===i && r.tick===tick).map(r => ({
                    ...r,grips:audit.find(a => a.seed===r.seed && a.tick===r.tick).grips,
                }));
                means.push(blocks(first,n,tick,'spread'+i,inputs));
            }
        }
    }
    table(out,'Development',counts,review);
    table(out,'FirstEdits',edits,review);
    table(out,'FirstContacts',contacts,review);
    table(out,'Blocks',means,review);
    const last = counts.filter(r => r.tick===28800);
    const lastMeans = means.find(r => r.n===48 && r.tick===28800 && r.comparison==='projected');
    const outside = events.filter(e => !e.anySingle);
    assert.equal(outside.length,lastMeans.only);
    assert.equal(new Set(outside.map(e => [e.seed,e.id].join('/'))).size,8);
    assert(outside.every(e => e.primary && !e.secondary));
    assert.deepEqual(events.filter(e => e.seed===71018 && e.id===215 && [18816,18817].includes(e.tick))
        .map(e => [e.tick,e.actual,e.projected,e.primary,e.secondary,e.singleCount]),
        [[18816,0,33,13,0,1],[18817,0,33,13,0,0]]);
    console.log('Buds',sum(last,'buds'),'splits',sum(last,'splits'),'losses',sum(last,'losses'),
        'separated',sum(last,'separated'),'across',last.filter(r => r.separated).length,'seas');
    console.log('Separated projections on',lastMeans.attempts,'attempts across',lastMeans.informative,
        'seas, gains',lastMeans.gains,'losses',lastMeans.losses,'switches',lastMeans.switches,
        'dual',lastMeans.dual,'outside all nine singles',lastMeans.only);
};
