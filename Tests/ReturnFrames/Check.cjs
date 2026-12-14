'use strict';
const assert = require('node:assert/strict');
const path = require('node:path');
const fs = require('node:fs');
const {execFileSync} = require('node:child_process');
const {sha, json, read, write} = require('../FormsDelivery/Common.cjs');
const {cells, schedule, endpoints, capture, expectedFields, slowRuns, decision} = require('./Frames.cjs');
const {plan, open, close, report, sample} = require('./Report.cjs');

const out = process.argv[2];
const save = (file, data) => fs.writeFileSync(file, JSON.stringify(data) + '\n');
const source = revision => execFileSync('git', ['show', revision + ':Source/Lumenlife/Landfall.cpp'],
    {cwd: __dirname, encoding: 'utf8'});
for (const revision of ['v11.2', 'v12.8']) {
    const stage = source(revision);
    for (const fragment of ['Advance(1.f/60.f)', 'Draws>90', 'Timings.Num()==720', 'Shot=0;Rate=10.',
        'FPlatformTime::Seconds()', 'Yaw+=DeltaSeconds*8.', 'B.Energy>Pick->Energy', 'LumeClassic',
        'LumeReference', 'LumeSocial', 'LumeLoad', 'LumeWorkingShore', 'LumeEndlessForms', 'LumeTaste',
        'LumeQuarter', 'LumePace1', 'LumePace3', 'Timings[360],Timings[684],Timings[712]'])
        assert(stage.includes(fragment), revision + ' missing ' + fragment);
}
assert.equal(plan.length, 512);
assert.equal(new Set(plan.map(j => j.id)).size, 512);
assert.deepEqual(cells.slice(0, 4).map(c => c.cell), ['112-91638-1', '112-91932-1', '3-91638-1', '3-91932-1']);
assert(cells.slice(0, 16).every(c => c.speed === 1));
for (const cell of cells) {
    const orders = plan.filter(r => r.cell === cell.cell).map(r => r.order);
    const first = orders[0];
    const other = first === 'AB' ? 'BA' : 'AB';
    assert.deepEqual(orders, [first, other, first, other, other, first, other, first]);
}
assert.deepEqual(slowRuns([17, 16.67, 33, 33.333, 34]).map(c => [c.start, c.end, c.length]),
    [[0, 0, 1], [2, 4, 3]]);
const threshold = schedule(1).filter(j => j.cell === cells[0].cell)
    .map(j => ({...j, p95ChangePct: 100 * (11 / 10 - 1), meanChangePct: 10}));
assert.equal(decision(threshold).over10, 0);
assert.equal(decision(threshold.slice(1)), null);

const older = read(path.join(__dirname, '../../Notes/Data/11.0/Performance/Native/Endpoints.csv'));
const rows = cells.map(({seed, rule, mode, speed}) => {
    const prior = older.find(r => +r.seed === seed && +r.speed === speed && r.mode === mode);
    return {seed: String(seed), mode, speed: String(speed), tick: String(9600 + 216 * speed),
        min: '4', max: '7', rng: '12', world: '15', tide: rule === 112 ? '23' : '0', memory: '0',
        rules: rule === 112 ? '1221723141' : '0', body: rule === 112 ? '8' : '0',
        lights: rule === 112 ? '5' : '0', blueprint: rule === 112 ? '9' : '0',
        taste: rule === 112 ? '61' : '0', history: '84', ...prior,
        rule: String(rule), initial: '91', subject: '7', lost: rule === 112 && speed === 10 ? '9900' : '0'};
});
const refs = endpoints(rows, older);
assert.throws(() => endpoints(rows.slice(1), older));
assert.throws(() => endpoints([rows[1], ...rows.slice(1)], older));
assert.throws(() => endpoints(rows, [{...older[0], world: '0'}]));
write(path.join(out, 'Endpoints.csv'), rows);
write(path.join(out, 'Taste.csv'), rows.filter(r => +r.rule >= 110));
const seal = {machine: {power: 'fixture'}, flags: ['-UseFixedTimeStep'],
    packages: {A: {shipping: 'A'.repeat(64)}, B: {shipping: 'B'.repeat(64)}}};
save(path.join(out, 'Seal.json'), seal);
const digest = sha(path.join(out, 'Seal.json'));
const context = {out, seal, digest, refs};
fs.mkdirSync(path.join(out, 'Attempts'));

function fixture(dir, cell, ms) {
    const ref = refs.get(cell.cell);
    const fields = expectedFields(cell, ref);
    const value = ms.toFixed(2);
    const fps = (1000 / ms).toFixed(2);
    const stats = 'LUMEN_TIMING ' + fps + ' fps avg, p50 ' + value + ' p95 ' + value + ' p99 ' + value
        + ' ms, >33ms 1 of 720';
    fs.writeFileSync(path.join(dir, 'Performance.txt'), [stats, ...fields].join(' | '));
    // The two excursions have the same mean. Exercise both ends of a run.
    const times = Array(720).fill(ms);
    times[0] = 34;
    times[1] = 33;
    for (let i = 2; i < 12; ++i)
        times[i] -= (67 - 2 * ms) / 10;
    write(path.join(dir, 'Performance.csv'), times.map((t, frame) => ({frame, ms: t.toFixed(4)})));
}
const probe = path.join(out, 'Probe');
fs.mkdirSync(probe);
for (const cell of cells) {
    fixture(probe, cell, 14);
    const result = capture(probe, cell, refs.get(cell.cell));
    assert.equal(result.above33, 1);
    assert.equal(result.above33_333, 1);
    assert.equal(result.above16_67, 2);
    assert.equal(result.longest, 2);
}
fixture(probe, cells[0], 14);
const file = path.join(probe, 'Performance.txt');
const log = fs.readFileSync(file, 'utf8');
const readProbe = () => capture(probe, cells[0], refs.get(cells[0].cell));
for (const fragment of ['taste 61', 'live 1x', 'tick 9816', 'state 15', 'profile auto', 'quality 100%', 'p95 14.00']) {
    fs.writeFileSync(file, log.replace(fragment, fragment + '1'));
    assert.throws(readProbe);
}
fs.writeFileSync(file, log);
const csv = path.join(probe, 'Performance.csv');
fs.appendFileSync(csv, '720,14.0000\n');
assert.throws(readProbe);

let tick = 0;
const utc = () => new Date(1000000000000 + tick++ * 10000).toISOString();
function attempt(job, index, overlap = false, partial = false) {
    const key = job.id + '-' + index;
    const dir = path.join(out, 'Attempts', key);
    fs.mkdirSync(dir);
    save(path.join(dir, 'Start.json'), {key, seal: digest, utc: utc()});
    const trial = open(context, key);
    for (const arm of job.order) {
        const folder = path.join(dir, arm, 'Saved');
        fs.mkdirSync(folder, {recursive: true});
        fixture(folder, job, arm === 'B' ? 18 : 14);
        const files = {};
        for (const name of ['Performance.csv', 'Performance.txt'])
            files[name] = sha(path.join(folder, name));
        save(path.join(dir, arm, 'Load.json'), {
            run: key + '-' + arm, sha256: seal.packages[arm].shipping, options: job.options,
            flags: [...seal.flags, '-UserDir="' + path.join(dir, arm) + '"', ...job.options.split(' ')],
            utc: utc(), finished: utc(), power: 'fixture', endPower: 'fixture', exitCode: 0, peakWS: 1, maxPrivate: 2,
            polls: 3, overlap: +overlap, files
        });
        sample(trial, arm);
        if (partial)
            return trial;
    }
    close(trial);
    return trial;
}

const queue = report(context).queue;
assert.equal(queue.length, 256);
assert(queue.slice(0, 16).every(j => j.speed === 1 && [112, 3].includes(j.rule)));
assert(queue.slice(0, 64).every(j => j.speed === 1));
const jobs = plan.filter(j => j.cell === cells[0].cell);
const rejected = attempt(jobs[0], 1, true);
assert.throws(() => open({...context, digest: 'changed'}, rejected.key));
assert.equal(report(context).queue[0].attempt, 2);
const interrupted = attempt(jobs[0], 2, false, true);
assert.throws(() => report(context), /Open attempt/);
assert.throws(() => close(interrupted), /Unfinished/);
close(interrupted, 'Interrupted fixture');
assert.equal(report(context).queue[0].attempt, 3);
const first = attempt(jobs[0], 3);
assert.throws(() => close(first));
const companion = report(context).queue[0];
assert(companion.reverse && companion.order !== jobs[0].order);
attempt(companion, 1);
assert.equal(report(context).queue.length, 255);
for (const job of jobs.slice(1, 4))
    attempt(job, 1);
const trigger = report(context);
assert.deepEqual(trigger.status.flagged, [cells[0].cell]);
assert.equal(trigger.queue.filter(j => j.pass === 2).length, 4);
for (const job of jobs.slice(4))
    attempt(job, 1);
const result = report(context);
assert.deepEqual(result.status.hold, [cells[0].cell]);
assert.equal(result.status.acceptedPairs, 9);
assert.equal(result.status.replacementChecks, 1);
assert.equal(result.status.rejectedAttempts, 2);
assert.equal(result.status.below60At1x.length, 9);
assert.equal(result.status.subjectRisk.length, 2);
const msTable = fs.readFileSync(path.join(out, 'Frames-ms.csv'), 'utf8').trim().split(/\r?\n/);
assert.equal(msTable.length, 721);
assert(msTable[0].split(',').includes(first.key + '-A'));
assert(msTable.every(line => line.split(',').length === 1 + result.status.launchesWithData));
assert.equal(read(path.join(out, 'Summary.csv')).length, 4);
const raw = path.join(first.dir, 'A', 'Saved', 'Performance.csv');
const original = fs.readFileSync(raw);
fs.appendFileSync(raw, '\n');
assert.throws(() => report(context), /Raw digest/);
fs.writeFileSync(raw, original);
const noisy = plan[1];
for (let n = 1; n <= 3; ++n)
    attempt(noisy, n, true);
assert.deepEqual(report(context).status.stopped, [noisy.id]);
assert.deepEqual(json(path.join(out, 'Queue.json')), []);
console.log('PASS 64 routes, 256 initial pairs, both orders, native domains, interval and cluster checks');
console.log('PASS interrupted and noisy retries, resume digests, 10% boundary, repeat, hold and three-attempt stop');
