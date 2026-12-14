'use strict';
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const pinned = path.resolve(__dirname, '../../Notes/Data/11.0/Field/Growth');
const phase = process.argv[2] ?? 'Archive';
const directory = phase === 'Archive' ? path.resolve(__dirname,'../../Notes/Data/11.1/History') : '';
function rows(file, digest) {
    const data = fs.readFileSync(path.resolve(directory,file), 'utf8').replace(/\r\n/g, '\n');
    if (digest) assert.equal(crypto.createHash('sha256').update(data).digest('hex'), digest);
    const [header, ...lines] = data.trimEnd().split('\n');
    const names = header.split(',');
    assert.equal(new Set(names).size, names.length);
    return lines.map(line => {
        const entries = line.split(',');
        assert.equal(entries.length, names.length);
        if (!digest) assert(entries.every(v => v !== '' && Number.isFinite(+v)));
        return Object.fromEntries(names.map((k, i) => [k, +entries[i]]));
    });
}
const original = rows(path.join(pinned, 'Audit.csv'),
    'c0fb05e5a6c0f7529621eee7688cb5c36bc17c094e7fb6e93be79080a6baa0e9');
const genes = rows(path.join(pinned, 'Inheritance.csv'),
    '2531da74b9c2af43f6a3f609fa6c27514d039f6ee271bfdd733b79b184c1eaac');
const historical = Array.from({length:48}, (_,i) => 71001+i);
const horizons = [1920,9600,11520,28800];
if (phase === 'Pins') {
    // Fail at the first changed checkpoint inside the native run.
    const fields = ('seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,blueprintHash,rng,' +
        'epoch,population,births,deaths,serial,nonzero,mutated,reflected,freeHands,attempts,grips,' +
        'retained,held,releases').split(',');
    const pins = [];
    for (const seed of historical) for (const tick of horizons) {
        const match = a => a.seed === seed && a.rules === 110 && a.tick === tick;
        const source = {...genes.find(match),...original.find(match)};
        const numbers = fields.map(k => source[k]);
        assert(numbers.every(Number.isInteger));
        pins.push(JSON.stringify([...numbers,source.allGrip.toFixed(9),source.allLoad.toFixed(9)].join(',')));
    }
    fs.writeFileSync('Pins.h','static const char *const pins[192]={\n' + pins.join(',\n') + '\n};\n');
    process.exit(0);
}
assert(['Fixtures','Pilot','Survey','Archive'].includes(phase));
const audit = rows('Audit.csv');
const spread = rows('Spread.csv');
const projections = rows('Projection.csv');
const events = rows('Encounters.csv');
const survey = phase === 'Survey' || phase === 'Archive';
const pilot = phase === 'Pilot';
const seeds = survey ? historical : pilot ? [71001,71038,71013] : [71001,71038];
const stops = seed => survey || seed === 71013 ? horizons : [1920,9600];
assert.equal(audit.length, seeds.reduce((n, seed) => n + stops(seed).length, 0));
assert.equal(spread.length, audit.length * 4);
assert.equal(projections.length, audit.length);
assert(events.every(e => seeds.includes(e.seed) && e.tick <= stops(e.seed).at(-1)));
const input = rows(directory ? 'Births.csv' : 'Family.csv');
const life = require('./Pedigree.cjs')(input);
if (!directory) for (let i=0; i<life.length; i++) assert.deepEqual(life[i],input[i]);
assert.equal(life.length, audit.filter(a => a.tick === stops(a.seed).at(-1)).reduce((n,a) => n + a.serial,0));
for (const seed of seeds) for (const tick of stops(seed)) {
    const select = r => r.seed === seed && r.tick === tick;
    const reference = original.find(r => select(r) && r.rules === 110);
    const births = genes.find(r => select(r) && r.rules === 110);
    const a = audit.find(select);
    for (const k of Object.keys(a)) {
        if (['anySingle', 'allNine'].includes(k)) continue;
        const expected = reference[k] ?? births[k];
        assert.equal(a[k], expected, [seed,tick,k,a[k],expected].join(' '));
    }
    assert(a.grips <= a.anySingle && a.anySingle <= a.attempts && a.allNine <= a.grips);
    const family = life.filter(r => r.seed === seed && r.entry <= tick);
    assert.equal(family.length, a.serial);
    assert.equal(family.filter(r => r.death && r.death <= tick).length, a.deaths);
    assert.equal(family.filter(r => r.parent).length, a.births);
    for (let i = 0; i < family.length; ++i) {
        const f = family[i];
        assert.equal(f.id,i+1);
        assert(f.parent < f.id && f.entry >= f.birth && (!f.death || f.death > f.entry));
        assert(f.key0 && (!f.key1 || f.key1 > f.key0));
        if (!f.key1) assert.equal(f.spread,0);
        if (f.parent) {
            const p = family[f.parent-1];
            assert.equal(f.root, p.root);
            assert.equal(f.era, p.era);
            assert(p.entry < f.entry && (!p.death || p.death > f.entry));
            assert.equal(f.inherited, p.spread);
        }
    }
    const info = projections.find(select);
    const attempts = events.filter(e => e.seed === seed && e.tick <= tick);
    assert(info.coincident + info.attempts <= a.attempts);
    assert(attempts.length <= info.attempts);
    const count = predicate => attempts.filter(predicate).length;
    assert.equal(info.grips, count(e => e.actual));
    assert.equal(info.hits, count(e => e.projected));
    assert.equal(info.dual, count(e => e.secondary));
    assert.equal(info.gains, count(e => !e.actual));
    assert.equal(info.losses, count(e => !e.projected));
    assert.equal(info.switches, count(e => e.projected && e.actual && e.actual !== e.projected));
    assert.equal(info.only, count(e => !e.anySingle));
    assert.equal(info.uniqueShaft, count(e => e.uniqueShaft));
    assert(info.only <= info.uniqueShaft && info.uniqueShaft <= info.gains + info.switches);
    const visited = new Set();
    for (const e of attempts) {
        const actor = family[e.id - 1];
        assert(actor.entry < e.tick && (!actor.death || e.tick <= actor.death));
        assert.equal(actor.birth,e.birth);
        assert.equal(actor.era,e.era);
        assert.equal(actor.spread,e.spread);
        assert(e.spread && e.key0 === actor.key0 && e.key1 === actor.key1);
        assert(e.pair === 1 && e.born <= e.tick && e.slot && e.slot === (e.projected || e.actual));
        assert(e.projected ? [e.key0,e.key1].includes(e.primary) : !e.primary && !e.secondary);
        if (e.secondary) assert(e.secondary !== e.primary && [e.key0,e.key1].includes(e.secondary));
        assert.equal(+!!e.singleCount,e.anySingle);
        assert(e.singleCount <= 9 && (!e.actual || e.anySingle));
        const key = [e.tick,e.id].join('.');
        assert(!visited.has(key));
        visited.add(key);
    }
    for (let step = 1; step <= 4; ++step) {
        const c = spread.find(r => select(r) && r.spread === step);
        assert.equal(c.attempts, a.attempts);
        assert.equal(c.hits, a.grips + c.gains - c.losses);
        assert(c.dual <= c.hits && c.hits <= c.attempts);
        assert(c.switches + c.losses <= a.grips && c.gains <= a.attempts - a.grips);
        assert(c.only <= c.gains && c.only <= c.uniqueShaft && c.uniqueShaft <= c.gains + c.switches);
        assert(c.only <= a.attempts - a.anySingle);
    }
}
if (pilot || survey) {
    const ids = [146,154,171,180,186,203,224,252,282,292,308];
    const branch = life.filter(r => r.seed === 71013 && ids.includes(r.id));
    assert.deepEqual(branch.map(f => f.id), ids);
    assert(branch.every((f,i) => f.era === 2 && f.root === 79 && (!i || f.parent === ids[i-1])));
    assert.deepEqual(branch.map(f => f.entry),
        [11984,12465,13434,13997,14475,15622,16841,18653,20684,21506,22497]);
    assert.deepEqual(branch.map(f => f.death),
        [15497,15005,16148,17113,17329,19101,19581,21244,23906,24660,26121]);
    assert.equal(branch[1].silent,1);
    assert(branch.slice(1,10).every(f => f.key0 === 79 && f.key1 === 154 && f.from1 === 79));
    assert(branch.slice(0,9).every(f => !f.spread));
    assert.equal(branch[9].spread,-1);
    const last = branch[10];
    assert.deepEqual([last.lost,last.key0,last.from0,last.key1,last.spread],[79,154,79,0,0]);
    assert.deepEqual(events.filter(e => e.seed === 71013 && e.id === 292)
        .map(e => [e.tick,e.actual,e.projected,e.primary,e.secondary,e.singleCount]),
        [[22172,119,0,0,0,9],[22200,73,73,154,0,9]]);
    console.log('71013 era 2 verified',branch.length,'lives from 146 to 308 including split, spread and loss');
}
console.log('Verified native receipts and archived 110 at', audit.length, 'stops with', spread.length, 'spread rows.');
if (survey) require('./Report.cjs')({audit,spread,projections,life,events,seeds,horizons},directory);
