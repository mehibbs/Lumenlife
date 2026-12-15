'use strict';
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const path = require('node:path');
const {execFileSync} = require('node:child_process');
const {snapshot} = require('./Candidate.cjs');
const {selection} = require('./Repair.cjs');
const {cells} = require('./Frames.cjs');

const base = '76d781be0d5aa4fac5026df4ff599759fbaae60c';
// Exact reviewed blobs. The four-line gate belongs immediately before
// Shoal.Draw. The setter is consumed once, and a toggle invalidates the cache.
const pins = new Map([
    ['Source/Lumenlife/Landfall.cpp', '4c88865219e155878e3283216ed871b4a9fcaa1a'],
    ['Source/Lumenlife/LumeShoal.cpp', '688b71e590cc745f00f6b7b12e6a2c1866fbb73e'],
    ['Source/Lumenlife/LumeShoal.h', '9756a2272ddec326c07d88bc40e75db035414059']
]);

function verify(reference, candidate) {
    const changes = [];
    for (const [name, prior] of reference) {
        const expected = pins.has(name) ? '100644 blob ' + pins.get(name) : prior;
        assert.equal(candidate.get(name), expected, 'Unexpected crowd runtime at ' + name);
        if (expected !== prior)
            changes.push({name, prior, candidate: expected});
    }
    assert.equal(changes.length, pins.size);
    assert.equal(candidate.size, reference.size, 'Extra production files');
    const manifest = crypto.createHash('sha256').update(JSON.stringify([...candidate])).digest('hex');
    return {base, manifest, changes};
}

function runtime(commit) {
    assert.match(commit, /^[a-f0-9]{40}$/);
    const git = (...args) => execFileSync('git', ['--no-replace-objects', ...args],
        {cwd: path.join(__dirname, '../..'), encoding: 'utf8'});
    assert.equal(git('cat-file', '-t', commit).trim(), 'commit');
    git('merge-base', '--is-ancestor', base, commit);
    return verify(snapshot(base), snapshot(commit));
}

function check() {
    const reference = snapshot(base);
    const exact = new Map(reference);
    for (const [name, hash] of pins)
        exact.set(name, '100644 blob ' + hash);
    assert.equal(verify(reference, exact).changes.length, 3);
    assert.throws(() => runtime(base), /Unexpected crowd runtime/);
    for (const name of [...pins.keys(), 'Source/Lumenlife/LumeClock.cpp', 'Bridge/LumenCore.c',
        'Source/Lumenlife/LumeHabitat.cpp', 'Source/Lumenlife/New.cpp', 'Config/DefaultGame.ini']) {
        const modified = new Map(exact);
        modified.set(name, '100644 blob ' + 'f'.repeat(40));
        assert.throws(() => verify(reference, modified));
    }
    const normal = cells.filter(c => c.speed === 1).map(c => c.cell);
    assert.equal(normal.length, 16);
    assert.deepEqual([...selection({baseline: '12.9', cells: normal.join(',')})], normal);
    assert.deepEqual([...selection({baseline: '12.8'})], normal);
    assert.equal(selection({baseline: '11.2'}).size, 64);
    console.log('PASS exact crowd pin, changed and added file rejection, 16 direct and 64/16 archive cells');
}

const [, , action, commit] = process.argv;
if (action === 'check')
    check();
else if (action === 'cells')
    console.log(cells.filter(c => c.speed === 1).map(c => c.cell).join(','));
else {
    assert.equal(action, 'runtime');
    console.log(JSON.stringify(runtime(commit)));
}
