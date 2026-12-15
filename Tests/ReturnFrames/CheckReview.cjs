'use strict';
// Offline consistency check for the published aggregates. Raw captures,
// process names, profiles and machine-specific paths stay on the test host.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const {read} = require('../FormsDelivery/Common.cjs');
const data = path.resolve(__dirname, '../../Notes/Data/12.9');
const table = name => read(path.join(data, name + '.csv'));
const median = values => {
    assert.equal(values.length, 4);
    values.sort((a, b) => a - b);
    return (values[1] + values[2]) / 2;
};
const near = (a, b) => assert(Math.abs(a - b) < 1e-7, a + ' differs from ' + b);
const shipping = '7D451304E1DF6E50253C89DB98DB8B70D98D51B7F190D0596C4912CDA92C5977';
const prior = {
    112: '67C15CF45F41C7A6324D99AA07D48BC9308358B8EEB5AA05E88E59825BDDD973',
    128: '847ECF550774282173B389110F96D41D61160C36AC41F4A6C0B66807A0A60B12'
};

for (const version of [112, 128]) {
    const frames = table('Frames' + version);
    const pairs = table('Pairs' + version).filter(pair => pair.reverse === '0');
    const scales = version === 112 ? [[.25, 100], [1, 100], [3, 87], [10, 75]] : [[1, 100]];
    const count = scales.length * 16;
    assert.equal(frames.length, count * 2);
    assert.equal(pairs.length, count * 4);
    for (const [speed, scale] of scales) {
        for (const rule of [1, 2, 3, 4, 100, 101, 110, 112]) {
            for (const seed of [91932, 91638]) {
                const cell = [rule, seed, speed].join('-');
                const rows = frames.filter(r => r.cell === cell);
                assert.equal(rows.length, 2);
                const control = rows.find(r => r.arm === 'A');
                const candidate = rows.find(r => r.arm === 'B');
                assert.equal(control.sha256, prior[version]);
                assert.equal(candidate.sha256, shipping);
                for (const key of ['rule', 'seed', 'tick', 'world', 'tide', 'scale'])
                    assert.equal(control[key], candidate[key], cell + ' ' + key);
                assert.equal(+candidate.tick, 9600 + 216 * speed);
                assert.equal(+candidate.scale, scale);
                const runs = pairs.filter(r => r.cell === cell);
                assert.deepEqual(runs.map(r => r.round).sort(), ['1','2','3','4']);
                assert.equal(runs.filter(r => r.order === 'AB').length, 2);
                near(median(runs.map(r => +r.p95ChangePct)), +candidate.pairedP95ChangePct);
                near(median(runs.map(r => +r.meanChangePct)), +candidate.pairedMeanChangePct);
                assert(+candidate.pairedP95ChangePct <= 10);
                near(+candidate.slowShare, +candidate.above16_67 / (4 * 720));
            }
        }
    }
    console.log('PASS', count, 'matched cells against', version);
}

const held = table('FirstPass').filter(r => r.arm === 'B' && r.pass === '2' && r.over10 === '1');
assert.deepEqual(held.map(r => r.cell), ['101-91638-10']);
for (const name of ['FirstRepair', 'FastRepair', 'CrowdRepair']) {
    for (const row of table(name)) {
        const met = ['meanGain1', 'p95Gain1', 'meanGain2', 'p95Gain2'].every(k => +row[k] >= 5);
        assert.equal(met, name !== 'FirstRepair');
        assert.equal(row.outcome, met ? 'met' : 'miss');
    }
}
for (const run of ['FastA', 'FastB']) {
    const rows = table(run);
    assert.equal(new Set(rows.map(r => r.seed + '/' + r.requested)).size, 4);
    for (const row of rows) {
        near(+row.actual, 3600 / +row.seconds);
        assert(Math.abs(+row.actual / +row.requested - 1) <= .01);
        assert(Math.max(+row.stopMs, +row.lossMs) <= 100);
    }
}
const paced = table('Paced').filter(r => r.layer === 'paced');
assert.equal(paced.length, 36);
for (const r of paced) {
    const rate = 1000000 * (r.last - r.first) / (16 * +r.elapsedUs);
    assert(Math.abs(rate / +r.requestedX - 1) <= .01);
}
const live = table('Live');
assert.equal(live.length, 14);
assert(live.every(r => !+r.overlap && +r.accepted && !+r.stepMisses));
assert.equal(live.filter(r => +r.speed === 10 && +r.pass && Math.abs(+r.roundedError) <= 1).length, 11);
assert.deepEqual(live.filter(r => !+r.pass).map(r => +r.roundedError), [-3, -11, -30]);
const long = live.find(r => +r.seconds === 300);
assert.equal(long.autosaves, table('Autosaves').map(r => r.tick).join('/'));
assert.equal(table('Explorer').length, 81);
console.log('PASS retained misses, paired repairs, paced and elapsed runs, saves and Explorer sample count');

// The original Windows reader emitted CRLF. Regenerate its exact bytes on
// demand so a portable checkout can reproduce the sealed input hash.
const csv = fs.readFileSync(path.join(data, 'TasteEndpoints.csv'), 'utf8').replace(/\r?\n/g, '\r\n');
assert.equal(crypto.createHash('sha256').update(csv).digest('hex'),
    '0a1db8eceb13c8d22f91bb26d6f79c9b9dcae66e0e82907ad99dc5b8717ee35c');
if (process.argv[2])
    fs.writeFileSync(process.argv[2], csv, {flag: 'wx'});
