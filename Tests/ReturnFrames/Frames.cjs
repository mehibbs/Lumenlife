'use strict';
const assert = require('node:assert/strict');
const path = require('node:path');
const {text, read, uint} = require('../FormsDelivery/Common.cjs');

const routes = [
    [112, 'Taste', '-LumeTaste'],
    [3, 'Ordinary', ''],
    [4, 'Social', '-LumeSocial'],
    [100, 'Working', '-LumeWorkingShore'],
    [101, 'Load', '-LumeLoad'],
    [110, 'Blueprint', '-LumeEndlessForms'],
    [2, 'Shore', '-LumeClassic'],
    [1, 'Reference', '-LumeClassic -LumeReference']
];
const cells = [];
for (const speed of [1, 0.25, 3, 10]) {
    for (const [rule, mode, flag] of routes) {
        for (const seed of [91638, 91932]) {
            const pace = speed === 0.25 ? '-LumeQuarter' : '-LumePace' + speed;
            const options = ['-LumeBench', '-LumeLive', '-LumeSeed=' + seed, flag, pace].filter(Boolean).join(' ');
            const tier = speed === 10 ? 2 : speed === 3 ? 1 : 0;
            cells.push({
                cell: [rule, seed, speed].join('-'), rule, mode, seed, speed, tier,
                scale: [100, 87, 75][tier], scene: seed === 91638 ? 'Busy' : 'Quiet', options
            });
        }
    }
}

function schedule(pass) {
    const pairs = [];
    for (let round = 1; round <= 4; ++round) {
        for (const [index, cell] of cells.entries()) {
            const order = (round + index + pass) % 2 ? 'AB' : 'BA';
            const id = [pass, round, cell.cell].join('-');
            pairs.push({...cell, pass, round, order, id, reverse: 0});
        }
    }
    return pairs;
}

const referenceKey = row => [row.mode, row.seed, row.speed].join('/');
function endpoints(rows, previous) {
    assert.equal(rows.length, cells.length);
    const table = new Map();
    const starts = new Map();
    for (const row of rows) {
        const key = referenceKey(row);
        const cell = cells.find(c => referenceKey(c) === key);
        assert(cell && !table.has(cell.cell), 'Unknown or duplicate endpoint ' + key);
        const {rule, speed} = cell;
        assert.equal(uint(row, 'rule'), rule);
        assert.equal(uint(row, 'tick'), 9600 + 216 * speed);
        assert(uint(row, 'min') <= uint(row, 'max') && +row.max <= 256);
        for (const name of ['rng', 'world', 'history', 'initial', 'subject', 'lost'])
            uint(row, name);
        const domains = {
            tide: rule >= 3, memory: rule === 4, rules: rule >= 100, body: rule >= 100,
            lights: rule >= 100, blueprint: rule >= 110, taste: rule === 112
        };
        for (const [field, active] of Object.entries(domains))
            assert.equal(uint(row, field) !== 0, active, key + ' ' + field);
        const start = [rule, row.seed].join('/');
        const opening = [row.initial, row.subject];
        if (starts.has(start))
            assert.deepEqual(starts.get(start), opening, start);
        starts.set(start, opening);
        assert(!+row.lost || (+row.subject && +row.lost > 9600 && +row.lost <= +row.tick));
        table.set(cell.cell, row);
    }
    // Historical files predate the two classic routes. They are checks on
    // the independent reader, never substituted for the Shipping output.
    for (const historical of previous) {
        const key = referenceKey(historical);
        const cell = cells.find(c => referenceKey(c) === key);
        assert(cell, key);
        for (const [name, value] of Object.entries(historical))
            assert.equal(table.get(cell.cell)[name], value, key + ' ' + name);
    }
    return table;
}

function nativeTable(dir) {
    const older = read(path.join(__dirname, '../../Notes/Data/11.0/Performance/Native/Endpoints.csv'));
    const taste = read(path.join(dir, 'Taste.csv'));
    assert.equal(older.length, 40);
    assert.equal(taste.length, 16);
    return endpoints(read(path.join(dir, 'Endpoints.csv')), [...older, ...taste]);
}

function expectedFields(cell, ref) {
    const fields = [
        'live ' + cell.speed + 'x', 'population ' + ref.min + '..' + ref.max, 'tick ' + ref.tick,
        'state ' + ref.world, 'quality ' + cell.scale + '% tier ' + cell.tier,
        'tide ' + ref.tide + ' profile auto'
    ];
    if (cell.rule === 4)
        fields.push('memory ' + ref.memory);
    if (cell.rule >= 100)
        fields.push('shore ' + cell.rule + ' rules ' + ref.rules + ' body ' + ref.body + ' lights ' + ref.lights);
    if (cell.rule >= 110)
        fields.push('blueprint ' + ref.blueprint);
    if (cell.rule === 112)
        fields.push('taste ' + ref.taste);
    return fields;
}

// A cluster is a maximal contiguous run. Retain singletons and both edge
// cases so every slow frame is accounted for without crossing launches.
function slowRuns(times) {
    const clusters = [];
    let i = 0;
    while (i < times.length) {
        const start = i;
        if (times[i++] <= 16.67)
            continue;
        while (i < times.length && times[i] > 16.67)
            ++i;
        const values = times.slice(start, i);
        clusters.push({
            start, end: i - 1, length: i - start, peak: Math.max(...values),
            elapsed: values.reduce((a, b) => a + b)
        });
    }
    return clusters;
}

function capture(dir, cell, ref) {
    const fields = text(path.join(dir, 'Performance.txt')).split(' | ');
    const stats = fields.shift().match(/^LUMEN_TIMING (\d+\.\d{2}) fps avg, p50 (\d+\.\d{2}) p95 (\d+\.\d{2}) p99 (\d+\.\d{2}) ms, >33ms (\d+) of 720$/);
    assert(stats, 'Wrong Shipping summary');
    assert.deepEqual(fields, expectedFields(cell, ref), 'Wrong endpoint or route ' + cell.cell);
    const rows = read(path.join(dir, 'Performance.csv'));
    assert.equal(rows.length, 720);
    assert.deepEqual(Object.keys(rows[0]), ['frame', 'ms']);
    const times = rows.map(({frame, ms}, i) => {
        assert(frame === String(i) && /^\d+\.\d{4}$/.test(ms) && Number.isFinite(+ms) && +ms > 0, 'frame ' + i);
        return +ms;
    });
    const mean = times.reduce((a, b) => a + b) / times.length;
    const [, fps, p50, p95, p99, above33_333] = stats.map(Number);
    // The 11.2 method checks the four-decimal CSV against the rounded
    // Shipping summary. Only the 33.333 test sees unrounded samples.
    const count = limit => times.filter(t => t > limit).length;
    assert(count(33.333) <= above33_333 && above33_333 <= times.filter(t => t >= 33.333).length);
    assert(fps > 0 && fps >= 1000 / (mean + .00005) - .00501 && fps <= 1000 / (mean - .00005) + .00501);
    const sorted = times.slice().sort((a, b) => a - b);
    for (const [rank, value] of [[360, p50], [684, p95], [712, p99]])
        assert(value > 0 && Math.abs(sorted[rank] - value) <= .005051, 'percentile ' + rank);
    const clusters = slowRuns(times);
    const above16_67 = count(16.67);
    return {
        times, clusters, mean, fps, p50, p95, p99, below60: +(fps < 60),
        above16_67, slowShare: above16_67 / 720, above33: count(33), above33_333,
        slowRuns: clusters.length, longest: Math.max(0, ...clusters.map(c => c.length)),
        peak: sorted.at(-1), fixedTicksPerSecond: 16000 * cell.speed / (60 * mean),
        measuredTicks: 192 * cell.speed, tick: +ref.tick, min: +ref.min, max: +ref.max,
        world: ref.world, tide: ref.tide, memory: ref.memory, rules: ref.rules, body: ref.body,
        lights: ref.lights, blueprint: ref.blueprint, taste: ref.taste, nativeRng: ref.rng,
        nativeHistory: ref.history, nativeInitial: ref.initial, nativeSubject: ref.subject, nativeLost: ref.lost,
        subjectRisk: +(!+ref.subject || +ref.lost !== 0), lensVerified: 0
    };
}

function median(values) {
    const sorted = values.slice().sort((a, b) => a - b);
    return (sorted[1] + sorted[2]) / 2;
}

function decision(pairs) {
    if (pairs.length < 4)
        return null;
    assert.deepEqual(pairs.map(p => p.round).sort(), [1, 2, 3, 4]);
    assert.equal(pairs.filter(p => p.order === 'AB').length, 2);
    const change = +median(pairs.map(p => p.p95ChangePct)).toFixed(10);
    return {pairedP95ChangePct: change, pairedMeanChangePct: median(pairs.map(p => p.meanChangePct)),
        over10: +(change > 10)};
}

module.exports = {cells, schedule, endpoints, nativeTable, capture, expectedFields, slowRuns, median, decision};
