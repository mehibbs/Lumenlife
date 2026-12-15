// Recompute the paired changes without running Unreal or collecting new timings.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {createHash} = require('node:crypto');
const {execFileSync} = require('node:child_process');
const folder = path.resolve(__dirname, '../Notes/Data/13.8');

function parse(text) {
    const [header, ...rows] = text.trimEnd().split(/\r?\n/);
    const names = header.split(',');
    return rows.map(row => {
        const values = row.split(',');
        assert.equal(values.length, names.length);
        return Object.fromEntries(names.map((name, i) => [name, values[i]]));
    });
}

function table(name, count) {
    const data = parse(fs.readFileSync(path.join(folder, name + '.csv'), 'utf8'));
    assert.equal(data.length, count, name);
    return data;
}

function near(actual, expected) {
    assert(actual !== '' && Math.abs(+actual - expected) <= 0.00051, actual + ' vs ' + expected);
}

const paired = table('Paired', 108);
for (const job of table('Jobs', 2)) {
    assert.equal(job.accepted, '1');
    assert.equal(job.overlap, '0');
    const file = path.join(folder, 'Native' + job.run + '.csv');
    // The original receipts hash the Windows output before Git normalises lines.
    const original = fs.readFileSync(file, 'utf8').replace(/\r?\n/g, '\r\n');
    assert.equal(createHash('sha256').update(original).digest('hex'), job.nativeSha256);
    const report = execFileSync(process.execPath, [path.join(__dirname, 'ReturnNative/Check.cjs'),
        'report', file], {encoding: 'utf8'});
    const rows = parse(report);
    assert.equal(rows.length, paired.length);
    rows.forEach((row, i) => {
        for (const key of ['seed', 'rule', 'metric']) assert.equal(row[key], paired[i][key]);
        near(paired[i][job.run + '_pairedMedianPct'], +row.medianChangePct);
        assert.equal(paired[i][job.run + '_decision'], row.decision);
    });
}
const alerts = paired.filter(row => row.A_decision === 'investigate' || row.B_decision === 'investigate');
assert.equal(alerts.length, 7);
assert(alerts.every(row => row.A_decision !== row.B_decision && ['maxUs', 'p99Us'].includes(row.metric)));

function median(values) {
    assert.equal(values.length, 4);
    const sorted = values.slice().sort((a, b) => a - b);
    return (sorted[1] + sorted[2]) / 2;
}

const frames = table('FrameRuns', 48);
const menus = table('ExplorerRuns', 16);
const pairs = table('Pairs', 56);
for (const row of [...frames, ...menus]) {
    assert.equal(row.accepted, '1');
    assert.equal(row.overlap, '0');
    assert.equal(row.order, (+row.round + +row.pass) % 2 === 0 ? 'AB' : 'BA');
}
for (const row of menus) {
    assert.equal(+row.bounds, 165);
    assert.equal(+row.driftPx, 0);
    assert.equal(+row.verifiedViews, 23);
}

function checkPair(cell, pass, metric, runs, field) {
    const changes = [];
    for (let round = 1; round <= 4; round++) {
        const selected = row => row.cell === cell && row.pass === pass && +row.round === round;
        const both = runs.filter(selected);
        assert.equal(both.length, 2);
        const before = +both.find(row => row.arm === 'A')[field];
        const after = +both.find(row => row.arm === 'B')[field];
        assert(before > 0 && after > 0);
        const change = 100 * (after / before - 1);
        if (metric !== 'first') {
            const pair = pairs.find(row => selected(row) && row.metric === metric);
            near(pair.p95A, before);
            near(pair.p95B, after);
            near(pair.p95ChangePct, change);
        }
        changes.push(change);
    }
    return median(changes);
}

for (const row of table('Frames', 12)) {
    const change = checkPair(row.cell, row.pass, 'frame', frames, 'p95');
    near(row.pairedP95ChangePct, change);
    assert(change <= 10);
    const runs = frames.filter(run => run.cell === row.cell && run.arm === row.arm);
    near(row.p95, median(runs.map(run => +run.p95)));
    near(row.fps, median(runs.map(run => +run.fps)));
}
for (const row of table('Explorer', 20)) {
    const field = row.view === 'first' ? 'first' : row.view + '95';
    const change = checkPair('Explorer', row.pass, row.view, menus, field);
    near(row.pairedChangePct, change);
    if (field !== 'first') assert.equal(change > 10, row.view === 'page' && row.pass === '1');
}
console.log('PASS 384 native arms, 48 frame runs, 16 Explorer runs and the retained paging repeat');
