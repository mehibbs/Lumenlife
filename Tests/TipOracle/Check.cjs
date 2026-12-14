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
const seeds = [71001,71038], stops = [1920,9600];
assert.equal(audit.length, seeds.length * stops.length);
assert.equal(spread.length, audit.length * 4);
for (const seed of seeds) for (const tick of stops) {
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
console.log('Verified native receipts and archived 110 at', audit.length, 'stops with', spread.length, 'spread rows.');
