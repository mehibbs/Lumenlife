'use strict';
const assert = require('node:assert/strict');
const path = require('node:path');
const fs = require('node:fs');
const {json} = require('../FormsDelivery/Common.cjs');
const {cells} = require('./Frames.cjs');
const {base, snapshot, expected, verify, runtime, scopedReport} = require('./Candidate.cjs');

const out = process.argv[2];
const older = snapshot(base);
const target = expected();
assert.deepEqual([...older.keys()].filter(name => older.get(name) !== target.get(name)), [
    'Config/DefaultGame.ini', 'Lumenlife.uproject', 'Source/Lumenlife/GuideHost.cpp',
    'Source/Lumenlife/LumeClock.cpp', 'Source/Lumenlife/SiblingProof.inl'
]);
assert.equal(verify(target, new Map(target)).base, base);
assert.throws(() => runtime(base), /Runtime mismatch/);
assert.throws(() => runtime('HEAD'));
for (const file of ['Bridge/LumenCore.c', 'Source/Lumenlife/Landfall.cpp', 'Source/Lumenlife/LumeShoal.cpp',
    'Source/Lumenlife/GuideHost.cpp', 'Source/Lumenlife/LumeClock.cpp', 'Source/Lumenlife/SiblingProof.inl',
    'Config/DefaultGame.ini', 'Lumenlife.uproject', 'Source/Lumenlife/Unexpected.cpp']) {
    const changed = new Map(target);
    changed.set(file, '100644 blob ' + '0'.repeat(40));
    assert.throws(() => verify(target, changed), /Runtime mismatch|Unexpected runtime/);
}

const refs = new Map(cells.map(c => [c.cell, {subject: 22, lost: 0}]));
for (const baseline of ['11.2', '12.8']) {
    const folder = path.join(out, baseline);
    fs.mkdirSync(path.join(folder, 'Attempts'), {recursive: true});
    const seal = {target: {baseline, commit: 'c'.repeat(40), shipping: 'D'.repeat(64)}};
    const status = scopedReport({out: folder, refs, seal});
    const jobs = json(path.join(folder, 'Queue.json'));
    assert.equal(jobs.length, baseline === '11.2' ? 256 : 64);
    assert.equal(status.firstPassRequired, jobs.length);
    assert.equal(status.unpaired.length, jobs.length / 4);
    assert(jobs.every(j => baseline === '11.2' || j.speed === 1));
}
console.log('PASS exact runtime allowlist, altered source and metadata rejection, 512/128 launch schedules');
