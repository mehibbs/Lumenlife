'use strict';
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const {execFileSync} = require('node:child_process');
const {json, sha, write} = require('../FormsDelivery/Common.cjs');
const {snapshot} = require('./Candidate.cjs');
const {cells, nativeTable, decision, median} = require('./Frames.cjs');
const {plan, open, readAttempt, report} = require('./Report.cjs');

const original = 'f53d4b3929b6b65edce7b179140dddc56ff57cef';
const stage = 'Source/Lumenlife/Landfall.cpp';
const allowed = new Set([stage, ...['LumeHabitat.cpp', 'LumeHabitat.h', 'LumeShoal.cpp', 'LumeWorks.cpp']
    .map(name => 'Source/Lumenlife/' + name)]);
const git = (...args) => execFileSync('git', ['--no-replace-objects', ...args],
    {cwd: path.join(__dirname, '../..'), encoding: 'utf8'});

// Permit the reviewed tier-2 reflection override and tier argument.
// Keep the quality selection, scaling, simulation and TestFrame identical.
function normalizeStage(text) {
    const namedTier = 'namespace\n{\nconstexpr int32 FastViewTier = 2;\n}\n\n';
    const quality = 'void ALumeStage::ApplyQuality()';
    if (text.includes(namedTier + quality)) {
        text = text.replace(namedTier + quality, quality)
            .replace('Rate<=3.?1:FastViewTier;', 'Rate<=3.?1:2;')
            .replace(/^    QualityTier=Wanted;\n(?:    \/\/[^\n]*\n)*    auto& Post = Lens->PostProcessSettings;\n    Post\.bOverride_ReflectionMethod = Wanted == FastViewTier;\n    if \(Post\.bOverride_ReflectionMethod\)\n        Post\.ReflectionMethod = EReflectionMethod::ScreenSpace;\n/m, '    QualityTier=Wanted;\n');
    }
    return text.replace(/Habitat\.Draw\(([^;{}]+)\);/g, (call, args) => {
        const values = args.replace(/\s+/g, '').split(',');
        const tier = values.findIndex(a => /^(QualityTier|QualityTier==2|QualityTier>=2|QualityTier==FastViewTier)$/.test(a));
        if (tier >= 0)
            values.splice(tier, 1);
        return 'Habitat.Draw(' + values.join(',') + ');';
    });
}

function protectedLines(text) {
    const sensitive = /(^\s*#|\b(?:ll_\w+|FLumeClock|Simulation|FCommandLine|FParse|FPlatformTime|FFileHelper|FPaths|const_cast|bBench|bLiveTrial|LumeBench|LumeLive|TestFrame|Performance|Timings|AutoSave|SaveGame|LoadGame|Save|Restore|Seek|Advance|RequestExit)\b)/;
    return text.split('\n').filter(line => sensitive.test(line.replace(/\/\/.*$/, '')));
}

function verify(before, after, read) {
    for (const name of before.keys())
        assert(after.has(name), 'Removed runtime file ' + name);
    const changes = [];
    for (const [name, entry] of after) {
        if (entry === before.get(name))
            continue;
        assert(allowed.has(name) && before.has(name), 'Unexpected runtime change ' + name);
        assert.match(entry, /^100644 blob [a-f0-9]{40}$/);
        const [prior, candidate] = read(name);
        const unchanged = name === stage ? normalizeStage : protectedLines;
        assert(JSON.stringify(unchanged(candidate)) === JSON.stringify(unchanged(prior)),
            'Protected stage or renderer inputs changed in ' + name);
        changes.push({name, prior: before.get(name), candidate: entry});
    }
    assert(changes.length, 'No renderer repair found');
    const manifest = crypto.createHash('sha256').update(JSON.stringify([...after])).digest('hex');
    return {original, manifest, changes};
}

function runtime(commit) {
    assert.match(commit, /^[a-f0-9]{40}$/);
    assert.equal(git('cat-file', '-t', commit).trim(), 'commit');
    git('merge-base', '--is-ancestor', original, commit);
    return verify(snapshot(original), snapshot(commit), name =>
        [git('show', original + ':' + name), git('show', commit + ':' + name)]);
}

function selection(target) {
    if (target.baseline === '12.9') {
        const selected = target.cells.split(',');
        assert(selected.length && new Set(selected).size === selected.length);
        for (const id of selected)
            assert(cells.some(c => c.cell === id), 'Unknown cell ' + id);
        return new Set(selected);
    }
    assert(['11.2', '12.8'].includes(target.baseline));
    const speed = target.baseline === '12.8' ? 1 : target.tenOnly ? 10 : 0;
    return new Set(cells.filter(c => !speed || c.speed === speed).map(c => c.cell));
}

function gains(cell, first, second) {
    const row = {cell, outcome: 'incomplete'};
    for (const [i, set] of [first, second].entries()) {
        const mean = set ? +(-set.pairedMeanChangePct).toFixed(10) : null;
        const p95 = set ? +(-set.pairedP95ChangePct).toFixed(10) : null;
        row['meanGain' + (i + 1)] = mean;
        row['p95Gain' + (i + 1)] = p95;
    }
    if (first && second)
        row.outcome = Math.min(row.meanGain1, row.meanGain2, row.p95Gain1, row.p95Gain2) >= 5 ? 'met' : 'miss';
    return row;
}

function save(out, file, value) {
    fs.writeFileSync(path.join(out, file), JSON.stringify(value, null, 2) + '\n');
}

function distribution(out, runs) {
    const intervals = Array.from({length: 720}, (_, frame) => ({frame}));
    const clusters = [];
    runs.sort((a, b) => Date.parse(a.utc) - Date.parse(b.utc));
    for (const run of runs) {
        run.times.forEach((t, i) => intervals[i][run.run] = t.toFixed(4));
        for (const cluster of run.clusters)
            clusters.push({run: run.run, accepted: run.accepted, ...cluster});
        delete run.times;
        delete run.clusters;
    }
    write(path.join(out, 'Frames-ms.csv'), intervals);
    if (runs.length)
        write(path.join(out, 'Frames.csv'), runs);
    if (clusters.length)
        write(path.join(out, 'Clusters.csv'), clusters);
    else
        fs.writeFileSync(path.join(out, 'Clusters.csv'), 'run,accepted,start,end,length,peak,elapsed\n');
}

// The earlier reporter schedules repeats only after a breach. The repair
// decision instead needs two unconditional independent sets, with reversed
// starts. Use its unchanged raw, receipt, retry and native sample readers.
function direct(context, selected, trials) {
    const {out} = context;
    const attempts = [];
    const runs = [];
    const pairs = [];
    const summary = [];
    const checks = new Map();
    const latest = new Map();
    for (const trial of trials) {
        const {job, attempt, key, dir} = trial;
        const last = latest.get(job.id);
        assert(!last?.accepted && attempt === (last?.attempt ?? 0) + 1, 'Unexpected retry ' + key);
        if (job.reverse)
            assert(checks.has(job.id), 'Unexpected reverse ' + key);
        const result = readAttempt(trial);
        const companion = json(path.join(dir, 'Receipt.json')).companion;
        if (companion)
            checks.set(companion.id, companion);
        latest.set(job.id, result.row);
        attempts.push(result.row);
        runs.push(...result.runs);
        if (result.pair)
            pairs.push(result.pair);
    }
    const queue = [];
    const stopped = [];
    const rows = [];
    const unpaired = [];
    const pending = [];
    const hold = [];
    for (const cell of selected) {
        const sets = [];
        for (const pass of [1, 2]) {
            const match = r => r.cell === cell && r.pass === pass;
            if (pass === 2 && !sets[0]) {
                assert(!attempts.some(match), 'Second set before first completed ' + cell);
                break;
            }
            let complete = true;
            for (const job of [...checks.values(), ...plan].filter(match)) {
                const last = latest.get(job.id);
                if (last?.accepted)
                    continue;
                complete = false;
                if (last?.attempt === 3)
                    stopped.push(job.id);
                else
                    queue.push({...job, attempt: (last?.attempt ?? 0) + 1});
            }
            if (!complete) {
                (pass === 1 ? unpaired : pending).push(cell);
                break;
            }
            const result = decision(pairs.filter(p => match(p) && !p.reverse));
            assert(result);
            sets.push(result);
            for (const arm of ['A', 'B']) {
                const clean = runs.filter(r => match(r) && r.arm === arm && r.accepted && !r.reverse);
                const row = {cell, pass, arm, ...result};
                for (const name of ['mean', 'p50', 'p95', 'p99', 'fps'])
                    row[name] = median(clean.map(r => r[name]));
                summary.push(row);
            }
        }
        if (sets.length === 2 && sets.every(s => s.over10))
            hold.push(cell);
        rows.push(gains(cell, ...sets));
    }
    distribution(out, runs);
    for (const [name, data] of Object.entries({Attempts: attempts, Pairs: pairs, Summary: summary, Gains: rows})) {
        const file = path.join(out, name + '.csv');
        if (data.length)
            write(file, data);
        else
            fs.writeFileSync(file, 'cell,pass\n');
    }
    const status = {
        unpaired, pending, stopped, hold, gains: rows, pairsRequired: selected.size * 8,
        launchesWithData: runs.length, rejectedAttempts: attempts.length - pairs.length,
        acceptedPairs: pairs.filter(p => !p.reverse).length, replacementChecks: pairs.filter(p => p.reverse).length,
        timingMet: rows.every(r => r.outcome === 'met'), pictureEquivalence: 'requires separate review'
    };
    return {status, queue};
}

function repairReport(context) {
    const {out, seal, refs} = context;
    const target = seal.repair;
    const selected = selection(target);
    const trials = fs.readdirSync(path.join(out, 'Attempts')).sort().map(key => open(context, key));
    for (const trial of trials)
        assert(selected.has(trial.job.cell), 'Attempt outside sealed comparison ' + trial.key);
    const {status, queue} = target.baseline === '12.9' ? direct(context, selected, trials) : report(context);
    status.baseline = target.baseline;
    status.candidate = {commit: target.commit, shipping: target.shipping};
    status.firstPassRequired = selected.size * 4;
    status.unpaired = status.unpaired.filter(cell => selected.has(cell));
    status.subjectRisk = [...selected].filter(cell => !+refs.get(cell).subject || +refs.get(cell).lost);
    const remaining = status.stopped.length ? [] : queue.filter(job => selected.has(job.cell));
    save(out, 'Queue.json', remaining);
    save(out, 'Status.json', status);
    return status;
}

if (require.main === module) {
    const [, , action, input] = process.argv;
    if (action === 'runtime')
        console.log(JSON.stringify(runtime(input)));
    else {
        assert.equal(action, 'report');
        const file = path.join(input, 'Seal.json');
        const status = repairReport({out: input, seal: json(file), digest: sha(file), refs: nativeTable(input)});
        console.log('Repair vs', status.baseline, 'pairs', status.acceptedPairs, 'incomplete cells',
            status.unpaired.length, 'pending repeats', status.pending.length, 'held', status.hold.join(',') || 'none');
        if (status.gains)
            console.table(status.gains);
        assert(!status.stopped.length, 'Three unsuccessful attempts. Resolve ' + status.stopped.join(','));
    }
}
module.exports = {original, stage, verify, runtime, selection, gains, repairReport};
