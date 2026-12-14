'use strict';
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const fs = require('node:fs');
const {execFileSync} = require('node:child_process');
const path = require('node:path');
const {json, sha} = require('../FormsDelivery/Common.cjs');
const {cells, nativeTable} = require('./Frames.cjs');
const {open, report} = require('./Report.cjs');

const base = '4421df7ddc94018860e739acc1858b9cae1a80c1';
// Reviewed Escape, Free roam and Settings assertions in the sibling proof.
const sibling = '3f5883dda6f7f2982305d0a9b96bf7e1da220986';
const guide = 'Source/Lumenlife/GuideHost.cpp';
const clock = 'Source/Lumenlife/LumeClock.cpp';
const proof = 'Source/Lumenlife/SiblingProof.inl';
const game = 'Config/DefaultGame.ini';
const project = 'Lumenlife.uproject';
const stage = 'Source/Lumenlife/Landfall.cpp';

function git(...args) {
    return execFileSync('git', ['--no-replace-objects', ...args],
        {cwd: path.join(__dirname, '../..'), encoding: 'utf8'});
}

function snapshot(commit) {
    const entries = git('ls-tree', '-rz', commit, '--', 'Bridge', 'Source', 'Content',
        'Config', 'Build', 'Plugins', 'Platforms', project).split('\0').filter(Boolean);
    return new Map(entries.map(entry => {
        const split = entry.indexOf('\t');
        return [entry.slice(split + 1), entry.slice(0, split)];
    }));
}

function blob(text) {
    return '100644 blob ' + crypto.createHash('sha1')
        .update('blob ' + Buffer.byteLength(text) + '\0').update(text).digest('hex');
}

function expected() {
    const tree = snapshot(base);
    const read = name => git('show', base + ':' + name);
    const title = 'Lumenlife 12.9 | The Long Return';
    const previous = 'Lumenlife 12.8 | A Habit of Its Own?';
    tree.set(guide, blob(read(guide).replace('GuideSchema = 128001', 'GuideSchema = 129001')));
    tree.set(clock, blob(read(clock).replaceAll('Worlds128', 'Worlds129')
        .replaceAll('Lumenlife-128', 'Lumenlife-129').replace('lumen-12.8', 'lumen-12.9')
        .replace('128001', '129001')));
    tree.set(proof, '100644 blob ' + sibling);
    tree.set(game, blob(read(game).replace('ProjectVersion=12.8.0', 'ProjectVersion=12.9.0')
        .replace(previous, title)));
    tree.set(project, blob(read(project).replace(previous, title)));
    return tree;
}

function verify(reference, candidate) {
    for (const [name, entry] of reference)
        assert.equal(candidate.get(name), entry, 'Runtime mismatch at ' + name);
    for (const name of candidate.keys())
        assert(reference.has(name), 'Unexpected runtime file ' + name);
    const manifest = crypto.createHash('sha256').update(JSON.stringify([...candidate])).digest('hex');
    return {
        base, manifest, count: candidate.size, schema: 129001,
        landfall: candidate.get(stage), clock: candidate.get(clock), guide: candidate.get(guide),
        sibling, game: candidate.get(game), project: candidate.get(project)
    };
}

function runtime(commit) {
    assert.match(commit, /^[0-9a-f]{40}$/);
    assert.equal(git('cat-file', '-t', commit).trim(), 'commit');
    git('merge-base', '--is-ancestor', base, commit);
    return verify(expected(), snapshot(commit));
}

// Keep the original archive runner and all its sealed inputs byte-identical.
// Scope both the queue and the incomplete counts before exposing a 12.8 job.
function scopedReport(context) {
    const {out, seal} = context;
    const {baseline, commit, shipping} = seal.target;
    assert(['11.2', '12.8'].includes(baseline));
    const selected = cells.filter(c => baseline === '11.2' || c.speed === 1);
    const allowed = new Set(selected.map(c => c.cell));
    for (const key of fs.readdirSync(path.join(out, 'Attempts')))
        assert(allowed.has(open(context, key).job.cell), 'Unexpected attempt for this baseline ' + key);
    const {status, queue} = report(context);
    status.baseline = baseline;
    status.candidate = {version: '12.9', commit, shipping};
    status.firstPassRequired = selected.length * 4;
    status.unpaired = status.unpaired.filter(cell => allowed.has(cell));
    status.subjectRisk = status.subjectRisk.filter(cell => allowed.has(cell));
    const remaining = status.stopped.length ? [] : queue.filter(job => allowed.has(job.cell));
    fs.writeFileSync(path.join(out, 'Queue.json'), JSON.stringify(remaining, null, 2) + '\n');
    fs.writeFileSync(path.join(out, 'Status.json'), JSON.stringify(status, null, 2) + '\n');
    return status;
}

if (require.main === module) {
    const [, , action, input] = process.argv;
    if (action === 'report') {
        const file = path.join(input, 'Seal.json');
        const status = scopedReport({out: input, seal: json(file), digest: sha(file), refs: nativeTable(input)});
        console.log('12.9 vs', status.baseline, 'initial pairs', status.firstPassPairs, '/', status.firstPassRequired,
            'pending repeats', status.pending.length, 'held', status.hold.join(',') || 'none');
        assert(!status.stopped.length, 'Three unsuccessful attempts. Resolve ' + status.stopped.join(','));
    } else {
        assert.equal(action, 'runtime');
        console.log(JSON.stringify(runtime(input)));
    }
}
module.exports = {base, snapshot, expected, verify, runtime, scopedReport};
