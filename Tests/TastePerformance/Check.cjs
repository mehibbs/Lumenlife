// Read-only audit. The archival path needs only CSV files and Node.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const [folder, phase] = process.argv.slice(2);
const seeds = [91932, 91638];
const rules = [3, 4, 100, 101, 110];
const modes = ['Ordinary', 'Social', 'Working', 'Load', 'Blueprint'];
const pairs = [...rules.map(rule => [rule, rule]), [110, 112]];
const prior = '39936801cc9a09ba209de8e02cd3e193605503a8';
const text = file => fs.readFileSync(file, 'utf8').replace(/\r\n/g, '\n');
const digest = file => crypto.createHash('sha256').update(text(file)).digest('hex').toUpperCase();
const times = 'rawUs,historyUs,copyUs,replay159Us,p50Us,p95Us,p99Us,maxUs';
const state = 'tick,rng,world,tide,memory,rules,body,lights,blueprint,history';
const counts = 'min,max,bodies,holds,decisions,nonzero';
const extra = 'diet,buds,growthEdits,dietEdits,contacts,grants,pushes,changed,mealTicks,changedTicks,gain,loss,capped,masked';
const checkpoints = 'opening,stamp,replay,final';
const windowsHeader = 'seed,round,cell,order,arm,version,rule,count,batches,historyFirst,' +
    'worldBytes,contextBytes,historyBytes,stampBytes,ringBytes,' +
    [times, counts, extra, checkpoints, state, 'taste,frame'].join(',');
const matchHeader = 'seed,tick,kind,sample,round,cycles,first,calls,hz,empty,a,b,pop,held,rng,' +
    'contacts,changed,input,taste,frame,worldA,worldB,afterA,afterB';

function csv(file, header) {
    const [head, ...lines] = text(file).trimEnd().split('\n');
    if (header) assert.equal(head, header, file);
    const keys = head.split(',');
    assert.equal(keys.length, new Set(keys).size);
    return lines.map(line => {
        const cells = line.split(',');
        assert.equal(cells.length, keys.length, line);
        return Object.fromEntries(keys.map((key, i) => {
            const value = cells[i];
            if (['mode', 'app', 'sha256', 'prior', 'candidate'].includes(key)) return [key, value];
            assert(/^\d+(\.\d+)?$/.test(value) && Number.isFinite(+value), key + ' ' + line);
            if (!key.endsWith('Us') && key !== 'speed') assert(Number.isSafeInteger(+value), key);
            return [key, +value];
        }));
    });
}
function equal(row, expected, fields = Object.keys(expected).join(',')) {
    assert(row && expected, 'missing record');
    for (const key of fields.split(',')) {
        assert(Object.hasOwn(row, key) && Object.hasOwn(expected, key), key);
        assert.equal(row[key], expected[key], key + ' in ' + JSON.stringify(row));
    }
}
function checkHashes(row, fields) {
    for (const key of fields.split(',')) {
        assert(Number.isInteger(row[key]) && row[key] >= 0 && row[key] <= 0xffffffff, key);
    }
}
function checkRule(r) {
    checkHashes(r, state);
    let key = 2166136261;
    for (let i = 0; i < 4; i++) key = Math.imul(key ^ ((r.rule >>> (8 * i)) & 255), 16777619) >>> 0;
    assert.equal(r.rules, r.rule < 100 ? 0 : key);
    assert.equal(!!r.memory, r.rule === 4);
    assert.equal(!!r.body, r.rule >= 100);
    assert.equal(!!r.lights, r.rule >= 100);
    assert.equal(!!r.blueprint, r.rule >= 110);
}

// Reconcile the independently generated frame endpoints and batch records
// before using the old work counts as the reference for the new candidate.
function reference() {
    const source = path.join(__dirname, '../../Notes/Data/11.0/Performance/Native');
    const read = name => csv(path.join(source, name + '.csv'));
    const job = read('NativeJobs').find(r => r.app === 'Windows' && r.accepted);
    assert.equal(job.sha256, digest(path.join(source, 'Windows.csv')));
    const windows = read('Windows');
    const endpoints = read('Endpoints');
    const baseline = new Map();
    for (const seed of seeds) for (const [index, rule] of rules.entries()) {
        const rows = windows.filter(r => r.seed === seed && r.version === 110 && r.rule === rule);
        assert(rows.length >= 8);
        const stop = endpoints.filter(r => r.seed === seed && r.mode === modes[index] && r.speed === 10);
        assert.equal(stop.length, 1);
        for (const r of rows) {
            checkRule(r);
            equal(r, stop[0], 'min,max,' + state);
            equal(r, rows[0], counts);
        }
        baseline.set(seed + '/' + rule, rows[0]);
    }
    return baseline;
}

function median(values) {
    const sorted = [...values].sort((a, b) => a - b);
    assert(sorted.length && sorted.every(Number.isFinite));
    return (sorted[(sorted.length - 1) >> 1] + sorted[sorted.length >> 1]) / 2;
}
function comparison(paired) {
    assert.equal(paired.length, 8);
    const deltas = paired.map(([a, b]) => {
        assert(a > 0 && b > 0, 'non-positive net timing');
        return 100 * (b / a - 1);
    });
    return [Math.min(...deltas), median(deltas), Math.max(...deltas)];
}
function report(label, paired, free = false) {
    const change = comparison(paired);
    const verdict = free ? 'free worlds' : change[1] > 20 ? 'investigate >20%' : 'within 20%';
    const medians = [0, 1].map(arm => median(paired.map(pair => pair[arm])).toFixed(3));
    console.log(label, change.map(x => x.toFixed(3)).join('/'), verdict, 'median µs', medians.join(' → '));
}
function selfTest() {
    const refs = reference();
    assert.equal(refs.size, 10);
    equal(refs.get('91932/110'), { bodies: 121323, world: 1125292751 });
    equal(refs.get('91638/110'), { bodies: 117320 });
    const ratios = [8, 7, 6, 5, 4, 3, 2, 1].map(x => [4, x]);
    assert.deepEqual(comparison(ratios), [-75, 12.5, 100]);
    assert.throws(() => comparison(ratios.slice(1)));
    assert.throws(() => comparison([...ratios.slice(1), [0, 1]]));
    assert.throws(() => checkRule({ ...refs.get('91932/110'), rule: 112 }));
    console.log('PASS 10 archived native endpoints, work counts, paired arithmetic and rejection cases');
}

const read = (name, header) => csv(path.join(folder, name + '.csv'), header);
function windows(rows, smoke) {
    const rounds = smoke ? 2 : 8;
    const baseline = smoke ? null : reference();
    const food = new Map();
    assert.equal(rows.length, seeds.length * rounds * pairs.length * 2);
    let index = 0;
    for (const [scene, seed] of seeds.entries()) {
        const byRule = new Map();
        const cells = pairs.map(() => []);
        for (let round = 1; round <= rounds; round++) for (const [cell, arms] of pairs.entries()) {
            const pair = [];
            for (const order of [1, 2]) {
                const arm = (round + order + scene) % 2;
                const rule = arms[arm];
                const version = cell < rules.length && !arm ? 111 : 112;
                const row = rows[index++];
                equal(row, { seed, round, cell, order, arm, version, rule,
                    count: smoke ? 256 : 2160, batches: smoke ? 1 : scene ? 2 : 8,
                    historyFirst: (cell + round) % 2, tick: smoke ? 416 : 11760,
                    worldBytes: 2607084, contextBytes: 2837384, historyBytes: 53660,
                    stampBytes: 2891044, ringBytes: 92513408 });
                checkRule(row);
                checkHashes(row, checkpoints + ',taste,frame');
                assert.equal(!!row.taste, rule === 112);
                assert.equal(!!row.frame, rule === 112);
                assert(row.min <= row.max && row.max <= 256);
                assert(row.bodies <= 256 * row.count && row.holds <= row.bodies);
                assert(row.decisions <= 256 * row.count && row.buds <= row.bodies);
                assert(row.nonzero <= row.bodies && row.diet <= row.bodies);
                assert(row.dietEdits <= row.buds && row.growthEdits <= row.buds);
                assert(row.grants <= row.contacts && row.changed <= row.contacts);
                assert(row.capped <= row.contacts && row.gain + row.loss + row.masked === row.changed);
                assert(row.changedTicks <= row.mealTicks && row.changedTicks <= row.changed);
                assert(row.mealTicks <= row.contacts && row.mealTicks <= row.count);
                if (rule < 110) equal(row, { nonzero: 0, growthEdits: 0 });
                if (rule !== 112) equal(row, { diet: 0, dietEdits: 0, changed: 0, changedTicks: 0, capped: 0 });
                for (const key of times.split(',')) assert(smoke ? row[key] === 0 : row[key] > 0, key);
                assert(row.p50Us <= row.p95Us && row.p95Us <= row.p99Us && row.p99Us <= row.maxUs);
                if (!byRule.has(rule)) byRule.set(rule, row);
                equal(row, byRule.get(rule), [counts, extra, checkpoints, state, 'taste,frame'].join(','));
                if (!smoke && rule !== 112) equal(row, baseline.get(seed + '/' + rule), counts + ',' + state);
                pair[arm] = row;
            }
            cells[cell].push(pair);
        }
        const active = byRule.get(112);
        food.set(seed, active);
        if (smoke) {
            equal(active, byRule.get(110), counts + ',rng,world,tide,body,lights,history,contacts,grants');
            equal(active, scene ? { world: 2264567296, contacts: 11 } : { world: 352490052, contacts: 17 });
            continue;
        }
        for (const [cell, values] of cells.entries()) {
            const label = seed + ' cell ' + cell + ' ' + pairs[cell].join('→');
            for (const key of times.split(',')) {
                report(label + ' ' + key, values.map(([a, b]) => [a[key], b[key]]), cell === 5);
            }
            for (const arm of [0, 1]) {
                const r = values[0][arm];
                const medians = times.split(',').map(k => k + '=' + median(values.map(p => p[arm][k])).toFixed(3));
                console.log(label, 'arm', arm, 'pop', r.min + '–' + r.max,
                    'bodies/holds/decisions', r.bodies, r.holds, r.decisions,
                    'contacts/grants/changed', r.contacts, r.grants, r.changed, medians.join(' '));
            }
        }
    }
    return food;
}

function matched(rows, smoke, food) {
    const rounds = smoke ? 2 : 8;
    const fields = 'pop,held,rng,contacts,changed,input,taste,frame,worldA,worldB,afterA,afterB';
    let index = 0;
    for (const seed of smoke ? [71038] : seeds) {
        const totals = smoke ? [1, 1, 1] : [
            2160 - food.get(seed).mealTicks,
            food.get(seed).mealTicks - food.get(seed).changedTicks,
            food.get(seed).changedTicks
        ];
        const needed = totals.map(n => Math.min(n, 6));
        const seen = [0, 0, 0];
        let previous = -1;
        for (let i = 0; i < needed[0] + needed[1] + needed[2]; i++) {
            const input = rows[index];
            assert(input, 'missing matched input');
            const { tick, kind } = input;
            assert(kind <= 2 && tick > previous);
            previous = tick;
            if (smoke) {
                equal(input, { tick: [960, 973, 1001][i], kind: i, contacts: [0, 2, 1][i] });
                if (kind === 2) equal(input, { input: 3593752462, worldA: 754891718, worldB: 1655843010 });
            } else {
                assert(tick >= 9600 && tick < 11760);
                if (i === 0) assert.equal(tick, 9600);
            }
            const sample = ++seen[kind];
            checkHashes(input, fields);
            assert(input.held <= input.pop && input.pop <= 256 && input.contacts <= 320);
            assert(input.changed <= input.contacts && input.taste && input.frame);
            assert.equal(kind, input.changed ? 2 : input.contacts ? 1 : 0);
            if (kind !== 2) assert.equal(input.worldA, input.worldB);
            for (let round = 1; round <= rounds; round++) for (const cycles of [2, 4]) {
                const r = rows[index++];
                equal(r, { seed, tick, kind, sample, round, cycles,
                    first: (round + cycles / 2 - 1 + tick) % 2, calls: 2 * cycles, hz: rows[0].hz });
                equal(r, input, fields);
                if (smoke) equal(r, { hz: 0, empty: 0, a: 0, b: 0 });
                else assert(r.hz > 0 && r.a > 0 && r.b > 0);
            }
        }
        assert.deepEqual(seen, needed);
        if (smoke) continue;
        for (const [kind, n] of needed.entries()) {
            const label = seed + ' kind ' + kind;
            console.log(label, n + '/6 inputs from', totals[kind], 'eligible ticks');
            if (!n) continue;
            for (const cycles of [2, 4]) {
                const paired = [];
                for (let round = 1; round <= rounds; round++) {
                    const selected = rows.filter(r => r.seed === seed && r.kind === kind &&
                        r.round === round && r.cycles === cycles);
                    assert.equal(selected.length, n);
                    const perCall = 1e6 / (rows[0].hz * n * 2 * cycles);
                    paired.push(['a', 'b'].map(key => perCall * selected.reduce((sum, r) => sum + r[key] - r.empty, 0)));
                }
                report(label + ' cycles ' + cycles, paired);
            }
        }
    }
    assert.equal(index, rows.length);
}

function checkJobs(names, log, hashFile) {
    const candidate = log[0]?.candidate;
    assert(/^[0-9a-f]{40}$/.test(candidate) && candidate !== prior);
    let i = 0;
    for (const app of names) for (let attempt = 1; attempt <= 3; attempt++) {
        const r = log[i++];
        assert(r, 'missing attempt');
        equal(r, { app, attempt, prior, candidate, powerOK: 1, exitCode: 0, accepted: +!r.overlap });
        assert(r.polls >= 2 && r.overlap <= r.polls && r.peakWS > 0 && r.maxPrivate > 0);
        const name = app + (r.accepted ? '' : '-' + attempt);
        assert.equal(r.sha256, hashFile(name));
        if (r.accepted) break;
        assert(attempt < 3, 'three contaminated attempts');
    }
    assert.equal(i, log.length);
    return candidate;
}
function jobs(names) {
    const log = read('NativeJobs',
        'app,attempt,polls,overlap,peakWS,maxPrivate,powerOK,exitCode,accepted,prior,candidate,sha256');
    const candidate = checkJobs(names, log, name => digest(path.join(folder, name + '.csv')));
    const seal = path.join(folder, 'Seal.json');
    if (fs.existsSync(seal)) equal(JSON.parse(text(seal)).build, { prior, candidate });
    console.log('PASS attempts and normalized data digests for', candidate);
}

// Only exercise the audit logic here. Do not emit synthetic job files.
function testJobs() {
    const names = ['Windows', 'Matched'];
    const row = { app: 'Windows', attempt: 1, polls: 4, overlap: 0, peakWS: 1, maxPrivate: 1,
        powerOK: 1, exitCode: 0, accepted: 1, prior, candidate: 'a'.repeat(40), sha256: 'Windows' };
    const attempts = [
        { ...row, overlap: 1, accepted: 0, sha256: 'Windows-1' },
        { ...row, attempt: 2 },
        { ...row, app: 'Matched', sha256: 'Matched' }
    ];
    const verify = entries => checkJobs(names, entries, name => name);
    assert.equal(verify(attempts), row.candidate);
    assert.throws(() => verify(attempts.slice(1)));
    assert.throws(() => verify(attempts.slice(0, 2)));
    for (const bad of [{ overlap: 1 }, { sha256: 'other' }, { powerOK: 0 }, { candidate: prior }, { exitCode: 1 }]) {
        assert.throws(() => verify([attempts[0], { ...attempts[1], ...bad }, attempts[2]]));
    }
    console.log('PASS retained contaminated attempt and rejection of seven incomplete or invalid job records');
}

function observer() {
    const rows = read('SmokeObserver', 'seed,tick,hash,tide,rng,liveBlueprint,taste,decisions,changes,eaten,grants,pushes,changed,gain,loss,capped,masked');
    const study = text(path.join(__dirname, '../MealCore/Expected.csv')).trimEnd().split('\n');
    const keys = study.shift().split(',');
    const active = study.map(line => {
        const cells = line.split(',');
        return Object.fromEntries(keys.map((key, i) => [key, Number(cells[i])]));
    }).filter(r => r.seed === 71038 && r.arm === 2);
    assert.equal(rows.length, 2);
    assert.equal(active.length, 2);
    for (const [i, row] of rows.entries()) {
        const r = active[i];
        equal(row, r, 'seed,tick,hash,tide,rng,decisions,changes,eaten,pushes,gain,loss,capped');
        // The research arm kept the 110 rule field. The new 112 metadata
        // hashes are checked separately from the shared physical values.
        equal(row, { tick: i ? 9600 : 1920, grants: r.eaten - r.zero, changed: r.gain + r.loss + row.masked,
            masked: i ? 16 : 0,
            liveBlueprint: i ? 4275344971 : 621309045, taste: i ? 3810055272 : 3530591251 });
    }
    console.log('PASS 71038 independently recorded physical endpoints, taste and growth hashes, 796 meals, 330 pushes');
}

if (folder === '--self-test') {
    selfTest();
    testJobs();
} else if (phase === 'Smoke') {
    observer();
    const w = read('SmokeWindows', windowsHeader);
    const m = read('SmokeMatched', matchHeader);
    const checkWindows = () => windows(w, true);
    const checkMatched = () => matched(m, true);
    checkWindows();
    checkMatched();
    for (const [row, key, check] of [[w[1], 'history', checkWindows], [w[3], 'stamp', checkWindows],
        [w[4], 'rawUs', checkWindows], [w[7], 'order', checkWindows], [w[11], 'taste', checkWindows],
        [m[2], 'calls', checkMatched], [m[4], 'input', checkMatched], [m[9], 'worldB', checkMatched]]) {
        row[key]++;
        assert.throws(check);
        row[key]--;
    }
    assert.throws(() => windows(w, false));
    assert.throws(() => matched(m.slice(1), true));
    console.log('PASS', w.length, 'untimed window rows,', m.length, 'matched rows and ten rejection tests');
} else {
    assert(['Windows', 'Native'].includes(phase), 'Specify a directory and Smoke, Windows or Native');
    jobs(phase === 'Windows' ? ['Windows'] : ['Windows', 'Matched']);
    const food = windows(read('Windows', windowsHeader), false);
    if (phase === 'Native') matched(read('Matched', matchHeader), false, food);
    console.log('PASS', phase, 'native checks, paired changes in percent');
}
