// Reconstruct the comparison set from the raw rows, including every miss.
// No C summary, ranking of winners or grouping by public names is used.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const {createHash} = require('node:crypto');

function read(file, sha) {
    const data = fs.readFileSync(file, 'utf8').replaceAll('\r\n', '\n');
    if (sha) assert.equal(createHash('sha256').update(data).digest('hex'), sha, file);
    const [header, ...lines] = data.trimEnd().split('\n');
    const fields = header.split(',');
    return lines.map(line => {
        const values = line.split(',');
        assert.equal(values.length, fields.length);
        return Object.fromEntries(fields.map((field, j) => {
            const value = values[j];
            if (field === 'group' || field === 'arm') return [field, value];
            assert(value && Number.isFinite(+value), field);
            return [field, +value];
        }));
    });
}

function write(file, rows) {
    const header = Object.keys(rows[0]);
    const lines = rows.map(row => {
        assert.deepEqual(Object.keys(row), header);
        return Object.values(row).map(x => typeof x === 'number' && !Number.isInteger(x)
            ? Number(x.toPrecision(10)) : x).join(',');
    });
    fs.writeFileSync(file, [header.join(','), ...lines, ''].join('\n'));
}

const poses = read('Poses.csv');
const development = read('Trials.csv', '55ad00bbf7d108eaa5fb91e0a87f449eb6057d5db8d114ae60c2870c0bce32fc');
const repeat = read('Holdback/Reserved.csv', 'e49e25c168a7e17e0e957d9f84ad36eb6b374708eec5b38bd997549a2559a3e3');
assert.equal(poses.length, 19);
assert.equal(development.length, 22319);
assert.equal(repeat.length, 3201);
assert.deepEqual(repeat.filter(x => x.group !== 'reserved'), development.filter(x => x.group !== 'fixed'));
const rows = development.concat(repeat.filter(x => x.group === 'reserved'));
const sets = new Map();
for (const r of rows) {
    const key = [r.group, r.case].join('/');
    if (!sets.has(key)) sets.set(key, []);
    sets.get(key).push(r);
}

function unique(rows, test) {
    const matches = rows.filter(test);
    assert.equal(matches.length, 1);
    return matches[0];
}
function changed(a, b) {
    return Math.abs(a-b) > 1e-6 * Math.max(1, Math.abs(a), Math.abs(b));
}
function check(row, target) {
    const hit = row.winner === target;
    assert.equal(!!row.winner, !!row.primary);
    assert.equal(!!row.winner, row.carry > 0);
    assert.equal(!!row.release, hit);
    assert.equal(row.release === 1, row.held === 16);
    assert.equal(row.pass, Number(row.held === 16 && row.radii >= 1));
    assert(row.held >= 0 && row.held <= 16 && row.secondary <= row.held);
    assert(row.grip > 0 && row.radii >= 0 && row.error >= 0 && row.error < 3.142);
    if (!hit) assert.equal(row.held + row.radii + row.error, 0);
    if (row.arm !== 'split') assert.equal(row.secondary, 0);
    if (!row.spread) assert.equal(row.shares, row.held);
    if (row.arm === 'split') assert.equal(row.shares, (row.held + row.secondary)/2);
    if (row.arm === 'half') assert.equal(row.shares, row.held/2);
    assert(row.shares <= row.held);
}

const comparisons = [];
const counts = new Map();
for (const [group, n] of Object.entries({held:19, free:19, fixed:162, reserved:4})) {
    for (let id = 1; id <= n; ++id) {
        const recorded = group === 'held' || group === 'free';
        const pose = recorded ? poses[id-1] : null;
        if (pose) assert.equal(pose.case, id);
        const seed = recorded ? pose.seed : 0;
        const target = recorded ? pose.piece : 1;
        const side = recorded ? 0 : id % 2 ? 1 : -1;
        const units = recorded ? pose.d * 32 : 2;
        const batch = sets.get([group, id].join('/'));
        assert.equal(batch.length, group === 'free' ? 22 : 121);
        const singles = batch.filter(x => x.arm === 'single');
        const basic = singles.filter(x => !x.reach && !x.pressure);
        let mask = 0;
        for (let d = -4; d <= 4; ++d) {
            for (let a = 0; a < (group === 'free' ? 1 : 4); ++a) {
                for (let p = 0; p < (group === 'free' ? 1 : 3); ++p) {
                    const item = unique(singles, x => x.units === d && x.reach === a && x.pressure === p);
                    if (!a && !p && item.pass) mask |= 1 << (d+4);
                }
            }
        }
        const original = unique(basic, x => x.units === units);
        const pooled = unique(batch, x => x.arm === 'coincident');
        assert.deepEqual({...pooled, arm:'single'}, original);
        if (recorded) assert.equal(original.winner, pose.picked);
        for (const x of batch) {
            check(x, target);
            assert.equal(x.side, side);
            if (x.arm !== 'single') {
                assert.equal(x.units, units);
                assert.equal(x.reach + x.pressure, 0);
            }
        }
        for (let spread = 1; spread <= 4; ++spread) {
            const [split, equal, half] = ['split','equal','half'].map(arm =>
                unique(batch, x => x.arm === arm && x.spread === (side || 1)*spread));
            for (const control of [equal, half]) {
                assert.equal(control.primary, split.primary);
                assert.equal(control.winner, split.winner);
                if (!split.secondary) assert.deepEqual({...control, arm:'split'}, split);
            }
            const gridPass = singles.filter(x => x.pass).length;
            const row = {group, case:id, seed, side, spread, target, original:original.winner,
                chosen:split.winner, primary:split.primary, secondary:split.secondary, shares:split.shares,
                passMask:mask, gridPass};
            for (const x of [original, split, equal, half]) {
                for (const field of ['held','release','radii','error','grip','carry','pass'])
                    row[x.arm+'_'+field] = x[field];
            }
            comparisons.push(row);
            const key = [group, seed, spread].join('/');
            if (!counts.has(key)) counts.set(key, {group, seed, spread, starts:0, hit:0, miss:0,
                switched:0, both:0, held16:0, pass:0, originalPass:0, gain:0, loss:0,
                equalGain:0, equalLoss:0, halfGain:0, halfLoss:0, beyondNine:0, beyondGrid:0,
                travelChanged:0, errorChanged:0, mirrorKeyChanges:0, mirrorPassChanges:0});
            const c = counts.get(key);
            c.starts++;
            c.hit += split.winner === target;
            c.miss += !split.winner;
            c.switched += !!split.winner && split.winner !== target;
            c.both += split.secondary > 0;
            c.held16 += split.held === 16;
            c.pass += split.pass;
            c.originalPass += original.pass;
            c.gain += split.pass > original.pass;
            c.loss += split.pass < original.pass;
            c.equalGain += split.pass > equal.pass;
            c.equalLoss += split.pass < equal.pass;
            c.halfGain += split.pass > half.pass;
            c.halfLoss += split.pass < half.pass;
            c.beyondNine += split.pass && !mask;
            c.beyondGrid += split.pass && !gridPass;
            c.travelChanged += changed(split.radii, equal.radii);
            c.errorChanged += changed(split.error, equal.error);
            if (side < 0) {
                const other = comparisons.at(-5);
                assert(other.group === group && other.case === id-1 && other.spread === spread);
                assert.equal(row.chosen, other.chosen);
                c.mirrorKeyChanges += row.primary !== other.primary;
                c.mirrorPassChanges += row.split_pass !== other.split_pass;
            }
        }
    }
}
assert.equal(sets.size, 204);
assert.equal(comparisons.length, 816);
for (const c of counts.values()) {
    assert.equal(c.hit + c.miss + c.switched, c.starts);
    assert.equal(c.pass - c.originalPass, c.gain - c.loss);
}
write('Comparisons.csv', comparisons);
write('Counts.csv', [...counts.values()]);
console.log('PASS ' + rows.length + ' outcomes, ' + comparisons.length + ' comparisons, repeated poses counted once');
