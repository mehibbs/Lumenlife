'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {read, write, sha, json} = require('../FormsDelivery/Common.cjs');
const {cells, expectedFields} = require('./Frames.cjs');
const {open, close} = require('./Report.cjs');
const {snapshot} = require('./Candidate.cjs');
const {original, stage, verify, runtime, selection, gains, repairReport} = require('./Repair.cjs');
const root = process.argv[2];
const reference = snapshot(original);
const changed = '100644 blob ' + 'f'.repeat(40);
const habitat = 'Source/Lumenlife/LumeHabitat.cpp';
function edit(file, prior, next) {
    const modified = new Map(reference);
    modified.set(file, changed);
    return verify(reference, modified, () => [prior, next]);
}
assert.throws(() => runtime(original), /No renderer repair/);
for (const file of ['Bridge/LumenCore.c', 'Source/Lumenlife/LumeClock.cpp', 'Source/Lumenlife/GuideHost.cpp',
    'Config/DefaultGame.ini', 'Source/Lumenlife/New.cpp', 'Source/Lumenlife/Landfall.h'])
    assert.throws(() => edit(file, '', 'added'));
assert.throws(() => edit(stage, 'Advance(1.f/60.f);', 'Advance(1.f/30.f);'));
assert.throws(() => edit(stage, 'Draws>90', 'Draws>80'));
assert.throws(() => edit(stage, 'AutoSave();', ''));
assert.throws(() => edit(habitat, '', 'll_step(ctx,1);'));
assert.throws(() => edit(habitat, '', 'if(bBench)return;'));
assert.equal(edit(habitat, 'Count=784;', 'Count=196;').changes.length, 1);
assert.equal(edit(stage, 'Habitat.Draw(Simulation.Frame,Eye);',
    'Habitat.Draw(Simulation.Frame,Eye,QualityTier);').changes.length, 1);

const cell = '101-91638-10';
const target = {baseline: '12.9', cells: cell, commit: 'c'.repeat(40), shipping: 'B'.repeat(64)};
const refs = new Map(cells.map(c => [c.cell, {subject: 1, lost: 0}]));
const native = read(path.join(__dirname, '../../Notes/Data/11.0/Performance/Native/Endpoints.csv'))
    .find(r => r.seed === '91638' && r.speed === '10' && r.mode === 'Load');
refs.set(cell, {...native, taste: '0', subject: '5', lost: '0', initial: '1'});
const save = (file, data) => fs.writeFileSync(file, JSON.stringify(data));
function session(name, repair) {
    const out = path.join(root, name);
    fs.mkdirSync(path.join(out, 'Attempts'), {recursive: true});
    const packages = {A: {shipping: 'A'.repeat(64)}, B: {shipping: target.shipping}};
    const seal = {repair, packages, machine: {power: 'fixture'}, flags: ['-UseFixedTimeStep']};
    save(path.join(out, 'Seal.json'), seal);
    return {seal, out, digest: sha(path.join(out, 'Seal.json')), refs};
}
for (const [baseline, tenOnly, size] of [['11.2', false, 256], ['11.2', true, 64], ['12.8', false, 64]]) {
    const test = session(baseline + '-' + tenOnly, {...target, baseline, tenOnly});
    const status = repairReport(test);
    const queue = json(path.join(test.out, 'Queue.json'));
    assert.equal(queue.length, size);
    assert.equal(status.firstPassRequired, size);
    assert(queue.every(j => size === 256 || j.speed === (tenOnly ? 10 : 1)));
}
assert.equal(selection({...target, cells: cell + ',112-91932-10'}).size, 2);
assert.throws(() => selection({...target, cells: cell + ',' + cell}));
const boundary = {pairedMeanChangePct: -5, pairedP95ChangePct: -5};
assert.equal(gains(cell, boundary, boundary).outcome, 'met');
assert.equal(gains(cell, boundary).outcome, 'incomplete');
for (const field of Object.keys(boundary)) {
    const miss = {...boundary, [field]: -4.999};
    assert.equal(gains(cell, boundary, miss).outcome, 'miss');
    assert.equal(gains(cell, miss, boundary).outcome, 'miss');
}

const ctx = session('Direct', target);
const queue = () => json(path.join(ctx.out, 'Queue.json'));
let tick = 0;
const utc = () => new Date(1000000000000 + 10000 * tick++).toISOString();
function observe(job, noisy = false) {
    const key = job.id + '-' + job.attempt;
    const dir = path.join(ctx.out, 'Attempts', key);
    fs.mkdirSync(dir);
    save(path.join(dir, 'Start.json'), {key, seal: ctx.digest, utc: utc()});
    const trial = open(ctx, key);
    for (const arm of job.order) {
        const folder = path.join(dir, arm, 'Saved');
        fs.mkdirSync(folder, {recursive: true});
        const ms = arm === 'A' ? 20 : job.pass === 1 ? 19 : 18;
        const fps = (1000 / ms).toFixed(2);
        const stats = 'LUMEN_TIMING ' + fps + ' fps avg, p50 ' + ms + '.00 p95 ' + ms
            + '.00 p99 ' + ms + '.00 ms, >33ms 0 of 720';
        fs.writeFileSync(path.join(folder, 'Performance.txt'),
            [stats, ...expectedFields(job, refs.get(cell))].join(' | '));
        write(path.join(folder, 'Performance.csv'), Array.from({length: 720}, (_, frame) =>
            ({frame, ms: ms.toFixed(4)})));
        const files = {};
        for (const name of ['Performance.csv', 'Performance.txt'])
            files[name] = sha(path.join(folder, name));
        save(path.join(dir, arm, 'Load.json'), {
            run: key + '-' + arm, sha256: ctx.seal.packages[arm].shipping, options: job.options,
            flags: [...ctx.seal.flags, '-UserDir="' + path.join(dir, arm) + '"', ...job.options.split(' ')],
            utc: utc(), finished: utc(), power: 'fixture', endPower: 'fixture', exitCode: 0,
            peakWS: 1, maxPrivate: 2, polls: 3, overlap: +noisy, files
        });
    }
    return close(trial);
}

assert.equal(repairReport(ctx).timingMet, false);
const first = queue();
assert.equal(first.length, 4);
observe(first[0], true);
repairReport(ctx);
assert.equal(queue()[0].attempt, 2);
const companion = observe(queue()[0]).companion;
observe(companion);
for (const job of first.slice(1))
    observe(job);
assert.equal(repairReport(ctx).timingMet, false);
const second = queue();
assert.equal(second.length, 4);
assert(second.every((j, i) => j.order !== first[i].order && j.pass === 2));
for (const job of second)
    observe(job);
const outcome = repairReport(ctx);
assert(outcome.timingMet);
assert.equal(outcome.acceptedPairs, 8);
assert.equal(outcome.rejectedAttempts, 1);
assert.equal(outcome.replacementChecks, 1);
assert.deepEqual(outcome.gains[0], {cell, outcome: 'met', meanGain1: 5, p95Gain1: 5, meanGain2: 10, p95Gain2: 10});
assert.deepEqual(queue(), []);
console.log('PASS renderer scope, protected inputs, 512/128/128 archive launches and 16 direct launches');
console.log('PASS noisy replacement and reverse, independent second set, 5% boundary and one-metric misses');
