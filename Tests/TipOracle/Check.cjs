'use strict';
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const pinned = path.resolve(__dirname, '../../Notes/Data/11.0/Field/Growth');
function rows(file, digest) {
    const data = fs.readFileSync(file, 'utf8').replace(/\r\n/g, '\n');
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
const audit = rows('Audit.csv');
const spread = rows('Spread.csv');
const pilot = process.argv[2] === 'Pilot';
const seeds = pilot ? [71001,71038,71013] : [71001,71038];
const stops = seed => seed === 71013 ? [1920,9600,11520,28800] : [1920,9600];
assert.equal(audit.length, seeds.reduce((n, seed) => n + stops(seed).length, 0));
assert.equal(spread.length, audit.length * 4);
const life = rows('Family.csv');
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
if (pilot) {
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
    for (const f of branch) console.log('71013', f.id, 'at', f.entry, 'death', f.death,
        'keys', f.key0,f.key1,'spread', f.spread, 'loss', f.lost);
}
console.log('Verified native receipts and archived 110 at', audit.length, 'stops with', spread.length, 'spread rows.');
