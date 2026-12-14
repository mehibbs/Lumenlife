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
const extra = 'diet,buds,growthEdits,dietEdits,contacts,grants,pushes,changed,mealTicks,changedTicks';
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
    console.log(label, change.map(x => x.toFixed(3)).join('/'), verdict);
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

if (folder === '--self-test') selfTest();
else throw new Error('Use --self-test to verify the archived reference');
