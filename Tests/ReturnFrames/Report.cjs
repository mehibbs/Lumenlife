'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {sha, json, write} = require('../FormsDelivery/Common.cjs');
const {cells, schedule, nativeTable, capture, decision, median} = require('./Frames.cjs');

const plan = [...schedule(1), ...schedule(2)];
const lookup = new Map(plan.map(job => [job.id, job]));
// A contaminated scheduled pair needs a fresh comparison in both orders.
// The extra reverse observation stays separate from the four planned rounds.
for (const job of plan) {
    for (const attempt of [2, 3]) {
        const id = 'R' + attempt + '-' + job.id;
        lookup.set(id, {...job, id, reverse: 1, order: job.order === 'AB' ? 'BA' : 'AB'});
    }
}
const save = (file, data, flag = 'w') => fs.writeFileSync(file, JSON.stringify(data, null, 2) + '\n', {flag});
const table = (out, name, rows, header) => rows.length ? write(path.join(out, name), rows)
    : fs.writeFileSync(path.join(out, name), header + '\n');
const change = (a, b) => 100 * (b / a - 1);

function session(out) {
    const file = path.join(out, 'Seal.json');
    const seal = json(file);
    return {out, seal, digest: sha(file), refs: nativeTable(out)};
}

function open(context, key) {
    const id = key.slice(0, -2);
    const job = lookup.get(id);
    const attempt = +key.at(-1);
    assert(job && [1, 2, 3].includes(attempt) && key === id + '-' + attempt, 'Unknown attempt ' + key);
    const dir = path.join(context.out, 'Attempts', key);
    const start = json(path.join(dir, 'Start.json'));
    assert.equal(start.seal, context.digest, key + ' seal');
    assert.equal(start.key, key);
    assert(Number.isFinite(Date.parse(start.utc)));
    return {...context, dir, key, job, attempt, utc: start.utc};
}

function sample(trial, arm) {
    assert(['A', 'B'].includes(arm));
    const {dir, seal, refs, key, job, attempt} = trial;
    const base = path.join(dir, arm);
    const load = json(path.join(base, 'Load.json'));
    const run = key + '-' + arm;
    assert.equal(load.run, run);
    assert.equal(load.sha256, seal.packages[arm].shipping);
    assert.equal(load.options, job.options);
    const flags = [...seal.flags, '-UserDir="' + base + '"', ...job.options.split(' ')];
    assert.deepEqual(load.flags, flags, 'Changed launch flags ' + run);
    assert.equal(load.power, seal.machine.power);
    assert.equal(load.endPower, load.power);
    assert.equal(load.exitCode, 0);
    assert(load.peakWS > 0 && load.maxPrivate > 0 && load.polls >= 2);
    assert(Number.isInteger(load.overlap) && load.overlap >= 0 && load.overlap <= load.polls);
    assert(Date.parse(load.finished) >= Date.parse(load.utc) && Date.parse(load.utc) >= Date.parse(trial.utc));
    const folder = path.join(base, 'Saved');
    for (const name of ['Performance.csv', 'Performance.txt'])
        assert.equal(sha(path.join(folder, name)), load.files[name], 'Raw digest ' + run);
    const data = capture(folder, job, refs.get(job.cell));
    const {utc, finished, sha256, peakWS, maxPrivate, polls, overlap} = load;
    return {...job, attempt, run, arm, utc, finished, sha256, peakWS, maxPrivate, polls, overlap, ...data};
}

function evidence(trial) {
    const files = ['Start.json', 'Failure.json'];
    for (const arm of ['A', 'B'])
        for (const file of ['Load.json', 'FailedLoad.json', 'Saved/Performance.csv', 'Saved/Performance.txt'])
            files.push(arm + '/' + file);
    const hashes = {};
    for (const file of files) {
        const target = path.join(trial.dir, file);
        if (fs.existsSync(target))
            hashes[file] = sha(target);
    }
    return hashes;
}

// Only complete arms are ever compared. A crash leaves the original folder
// in place. Recovery can acknowledge a partial launch, never join two pairs.
function inspect(trial, interruption = '') {
    const {job, dir, key} = trial;
    const hashes = evidence(trial);
    const runs = [];
    for (const arm of job.order) {
        if (!hashes[arm + '/Load.json'])
            continue;
        assert.equal(arm, job.order[runs.length]);
        runs.push(sample(trial, arm));
    }
    let reason = '';
    if (runs.length === 2) {
        assert(Date.parse(runs[0].finished) <= Date.parse(runs[1].utc), 'Overlapping arms ' + key);
        if (runs.some(r => r.overlap))
            reason = 'Competing process';
    } else {
        reason = hashes['Failure.json'] ? json(path.join(dir, 'Failure.json')).reason : interruption;
        assert(reason && reason.trim(), 'Unfinished ' + key + '. Inspect the raw directory before Recover.');
    }
    const receipt = {key, hashes, reason};
    if (!reason && !job.reverse && trial.attempt > 1)
        receipt.companion = {...lookup.get('R' + trial.attempt + '-' + job.id), attempt: 1};
    return {runs, receipt};
}

function close(trial, interruption) {
    const {receipt} = inspect(trial, interruption);
    save(path.join(trial.dir, 'Receipt.json'), receipt, 'wx');
    return receipt;
}

function readAttempt(trial) {
    const {dir, job, key, utc, attempt} = trial;
    const file = path.join(dir, 'Receipt.json');
    assert(fs.existsSync(file), 'Open attempt ' + key + '. Inspect and Recover before resuming.');
    const receipt = json(file);
    const checked = inspect(trial, receipt.reason);
    assert.deepEqual(checked.receipt, receipt, 'Changed evidence ' + key);
    let reason = receipt.reason;
    const noise = path.join(dir, 'Noise.json');
    if (fs.existsSync(noise)) {
        const note = json(noise);
        assert(!reason && note.reason.trim() && note.receipt === sha(file), 'Invalid exclusion ' + key);
        reason = note.reason;
    }
    const accepted = +!reason;
    const runs = checked.runs.map(r => ({...r, accepted}));
    const row = {...job, utc, key, attempt, accepted, reason, launches: runs.length, receipt: sha(file)};
    if (!accepted)
        return {runs, row};
    const a = runs.find(r => r.arm === 'A');
    const b = runs.find(r => r.arm === 'B');
    const pair = {...job, attempt, prior: a.run, candidate: b.run,
        meanChangePct: change(a.mean, b.mean), p95ChangePct: change(a.p95, b.p95)};
    return {runs, row, pair};
}

function summarize(job, arm, runs, result) {
    const row = {cell: job.cell, pass: job.pass, seed: job.seed, scene: job.scene,
        speed: job.speed, rule: job.rule, mode: job.mode, arm, rounds: runs.length};
    const first = runs[0];
    for (const field of ['scale', 'tier', 'tick', 'world', 'tide', 'nativeSubject', 'nativeLost',
        'subjectRisk', 'lensVerified', 'sha256'])
        row[field] = first[field];
    for (const field of ['mean', 'fps', 'p50', 'p95', 'p99', 'fixedTicksPerSecond'])
        row[field] = median(runs.map(r => r[field]));
    for (const field of ['above16_67', 'above33', 'above33_333', 'slowRuns', 'below60'])
        row[field] = runs.reduce((sum, r) => sum + r[field], 0);
    row.slowShare = row.above16_67 / (runs.length * 720);
    row.longest = Math.max(...runs.map(r => r.longest));
    row.peak = Math.max(...runs.map(r => r.peak));
    return {...row, ...result};
}

function priority(job) {
    if (job.speed !== 1)
        return 2;
    return job.rule === 112 || job.rule === 3 ? 0 : 1;
}

function report(context) {
    const {out} = context;
    const attempts = [];
    const runs = [];
    const pairs = [];
    const summary = [];
    const queue = [];
    const stopped = [];
    const flagged = [];
    const hold = [];
    const pending = [];
    const unpaired = [];
    const seen = new Map();
    const companions = new Map();
    for (const key of fs.readdirSync(path.join(out, 'Attempts')).sort()) {
        const trial = open(context, key);
        const {job, attempt} = trial;
        const last = seen.get(job.id);
        assert(!last?.accepted && attempt === (last?.attempt ?? 0) + 1, 'Unexpected retry ' + key);
        const result = readAttempt(trial);
        if (job.reverse)
            assert(companions.has(job.id), 'Unscheduled reverse pair ' + key);
        if (!job.reverse && attempt > 1 && result.runs.length === 2 && !result.runs.some(r => r.overlap)) {
            const id = 'R' + attempt + '-' + job.id;
            companions.set(id, lookup.get(id));
        }
        attempts.push(result.row);
        runs.push(...result.runs);
        seen.set(job.id, result.row);
        if (result.pair)
            pairs.push(result.pair);
    }
    for (const pass of [1, 2]) {
        for (const cell of cells) {
            const match = r => r.pass === pass && r.cell === cell.cell;
            if (pass === 2 && !flagged.includes(cell.cell)) {
                assert(!attempts.some(match), 'Unscheduled repeat ' + cell.cell);
                continue;
            }
            const missingReverse = [...companions.values()].some(j => match(j) && !seen.get(j.id)?.accepted);
            const result = missingReverse ? null : decision(pairs.filter(p => !p.reverse && match(p)));
            if (!result) {
                (pass === 1 ? unpaired : pending).push(cell.cell);
                continue;
            }
            if (result.over10)
                (pass === 1 ? flagged : hold).push(cell.cell);
            for (const arm of ['A', 'B']) {
                const clean = runs.filter(r => !r.reverse && r.accepted && r.arm === arm && match(r));
                summary.push(summarize({...cell, pass}, arm, clean, result));
            }
        }
    }
    for (const job of [...companions.values(), ...plan]) {
        if (job.pass === 2 && !flagged.includes(job.cell))
            continue;
        const last = seen.get(job.id);
        if (last?.accepted)
            continue;
        if (last?.attempt === 3)
            stopped.push(job.id);
        else
            queue.push({...job, attempt: (last?.attempt ?? 0) + 1});
    }
    // Finish all priority 1x rounds, then other 1x cells, before other rates.
    queue.sort((a, b) => a.pass - b.pass || priority(a) - priority(b));
    const clusters = [];
    const intervals = Array.from({length: 720}, (_, frame) => ({frame}));
    runs.sort((a, b) => Date.parse(a.utc) - Date.parse(b.utc));
    for (const run of runs) {
        run.times.forEach((t, i) => intervals[i][run.run] = t.toFixed(4));
        for (const cluster of run.clusters)
            clusters.push({run: run.run, accepted: run.accepted, ...cluster});
        delete run.times;
        delete run.clusters;
    }
    attempts.sort((a, b) => Date.parse(a.utc) - Date.parse(b.utc));
    table(out, 'Attempts.csv', attempts, 'key,accepted,reason');
    table(out, 'Frames.csv', runs, 'run,accepted');
    table(out, 'Pairs.csv', pairs, 'cell,round,pass');
    table(out, 'Summary.csv', summary, 'cell,pass,arm');
    table(out, 'Clusters.csv', clusters, 'run,accepted,start,end,length,peak,elapsed');
    write(path.join(out, 'Frames-ms.csv'), intervals);
    const status = {
        launchesWithData: runs.length, rejectedAttempts: attempts.length - pairs.length,
        acceptedPairs: pairs.length, firstPassPairs: pairs.filter(p => !p.reverse && p.pass === 1).length,
        replacementChecks: pairs.filter(p => p.reverse).length,
        firstPassRequired: 256, unpaired, flagged, pending, hold, stopped,
        subjectRisk: cells.filter(c => {
            const ref = context.refs.get(c.cell);
            return !+ref.subject || +ref.lost;
        }).map(c => c.cell),
        lens: 'Fixed orbit input and native opening subject. No transform telemetry or subject lock.',
        below60At1x: runs.filter(r => r.accepted && r.speed === 1 && r.below60).map(r => r.run)
    };
    save(path.join(out, 'Status.json'), status);
    save(path.join(out, 'Queue.json'), stopped.length ? [] : queue);
    return {status, queue};
}

if (require.main === module) {
    const [command, out, key, value] = process.argv.slice(2);
    const context = session(out);
    if (command === 'report') {
        const {status} = report(context);
        console.log('Pairs', status.acceptedPairs, 'incomplete cells', status.unpaired.length,
            'pending repeats', status.pending.length, 'held', status.hold.join(',') || 'none');
        assert(!status.stopped.length, 'Three unsuccessful attempts. Resolve ' + status.stopped.join(','));
    } else {
        const trial = open(context, key);
        if (command === 'sample')
            sample(trial, value);
        else if (command === 'close')
            close(trial, value);
        else if (command === 'noise') {
            const {row} = readAttempt(trial);
            assert(row.accepted && value.trim());
            if (trial.job.pass === 1) {
                const repeated = fs.readdirSync(path.join(out, 'Attempts')).some(k =>
                    k.startsWith('2-') && open(context, k).job.cell === trial.job.cell);
                assert(!repeated, 'Repeat already underway. Preserve this session for review.');
            }
            save(path.join(trial.dir, 'Noise.json'), {
                receipt: row.receipt, utc: new Date().toISOString(), reason: value
            }, 'wx');
        } else
            throw new Error('Unknown action');
    }
}
module.exports = {plan, open, close, report, sample, readAttempt};
