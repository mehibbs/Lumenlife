'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {text, json, sha, read, number, uint, write, collect, load, validDigest} = require('../FormsDelivery/Common.cjs');
const {same, hashes} = require('../TasteDelivery/Reference.cjs');

const routes = new Map([
    [2, '-LumeClassic'], [3, ''], [4, '-LumeSocial'], [100, '-LumeWorkingShore'],
    [101, '-LumeLoad'], [110, '-LumeEndlessForms'], [112, '-LumeTaste']
]);
function schedule() {
    const jobs = [];
    function add(rule, seed, speed, seconds) {
        const pace = speed === .25 ? '-LumeQuarter' : '-LumePace' + speed;
        const options = ['-LumeBench', '-LumeLive', '-LumeSeed=' + seed, routes.get(rule), pace,
            '-LumeLiveCheck', seconds === 300 ? '-LumeLongReturn' : ''].filter(Boolean).join(' ');
        jobs.push({id: 'L' + (jobs.length + 1), seed, rule, speed, seconds, options});
    }
    for (const rule of routes.keys()) add(rule, 91638, 10, 30);
    for (const rule of [3, 110, 112]) add(rule, 91932, 10, 30);
    add(112, 91638, 10, 300);
    for (const speed of [.25, 1, 3]) add(112, 91638, speed, 30);
    return jobs;
}

function readRuntime(out) {
    const runtime = json(path.join(out, 'Runtime.json'));
    assert.match(runtime.release, /^[0-9a-f]{40}$/);
    assert([128, 129].includes(runtime.version));
    assert.equal(runtime.receipt, runtime.version === 128 ? 'LUMEN_RETURN_128' : 'LUMEN_RETURN_129_' + runtime.release);
    return runtime;
}

function autosaves(dir, profile, seed, version) {
    const files = fs.readdirSync(dir, {recursive: true}).filter(f => /\.lumen(?:\.part)?$/i.test(f));
    return files.map(file => {
        assert.equal(path.dirname(file), path.join(profile, 'ProofWorlds' + version), 'save isolation');
        const data = json(path.join(dir, file));
        assert.equal(data.format, version === 129 ? 'lumen-12.9' : 'lumen-12.8');
        assert.equal(data.schema, version * 1000 + 1);
        assert.equal(data.seed, seed);
        assert(data.rules === 112 && data.hz === 16 && data.shore === 1 && data.wild === 1);
        const leaf = path.basename(file);
        assert(leaf.startsWith('Lumenlife-' + version + 'TasteAuto-' + seed + '-' + data.tick + '-' + data.focus + '-'));
        assert.match(leaf, /-[0-9A-F]{8}-[0-9A-F]{8}\.lumen$/i);
        const bytes = Buffer.from(data.origin, 'base64');
        assert(bytes.length === 2607084 && bytes.readInt32LE() === data.tick);
        assert.equal(bytes.toString('base64'), data.origin);
        let world = 2166136261;
        for (const byte of bytes) world = Math.imul(world ^ byte, 16777619);
        assert.equal(world >>> 0, data.checksum, 'autosave payload');
        return {tick: data.tick, world: data.checksum, tide: data.tide, memory: data.social,
            rules: data.rulesHash, body: data.bodyHash, lights: data.lightsHash,
            blueprint: data.blueprintHash, taste: data.tasteHash, sha256: sha(path.join(dir, file))};
    }).sort((a, b) => a.tick - b.tick);
}

function near(actual, expected, tolerance, label) {
    assert(Math.abs(actual - expected) <= tolerance, label + ': ' + actual + ' vs ' + expected);
}
function verify(job, first, states, frames, native, saves) {
    const last = uint(states.at(-1), 'tick');
    const ticks = last - first;
    const rate = job.speed * 16;
    const tier = job.speed === 10 ? 2 : job.speed === 3 ? 1 : 0;
    assert(ticks > 0 && last <= 116080 && native.length === ticks + 1);
    for (const [i, row] of native.entries()) assert.equal(uint(row, 'tick'), first + i, 'reader gap');
    assert.equal(saves.length, job.seconds === 300 ? 2 : 0, 'autosave count');
    for (const save of saves) same(save, native[save.tick - first], hashes.filter(k => k !== 'history'));
    assert.deepEqual(states.map(s => [s.event, uint(s, 'tick')]), [['start', first], ['warm', first], ['finish', last]]);
    for (const state of states) {
        assert.equal(uint(state, 'seed'), job.seed);
        assert.equal(uint(state, 'rule'), job.rule);
        assert.equal(number(state, 'speed'), job.speed);
        assert.equal(uint(state, 'tier'), tier);
        assert.equal(uint(state, 'scale'), [100, 87, 75][tier]);
        assert(uint(state, 'width') === 1920 && uint(state, 'height') === 1080);
        assert(uint(state, 'contextBytes') && number(state, 'workingSet') && number(state, 'privateBytes'));
        same(state, native[state.tick - first], ['pop', 'lives', 'rng', 'contextBytes', ...hashes]);
    }
    assert(number(states[0], 'elapsed') === 0 && number(states[1], 'elapsed') > 0);
    assert(frames.length && frames.length <= 131072 && uint(frames.at(-1), 'tick') === last);
    let raw = 0, display = 0, step = 0, wall = 0, auto = 0;
    let clamps = 0, recovered = 0, clampedWall = 0, suspensions = 0;
    let maxStepError = 0, stepMisses = 0, maxWallError = 0;
    const expected = [], intervals = [];
    for (const [index, row] of frames.entries()) {
        assert.equal(uint(row, 'frame'), index, 'frame order');
        const input = number(row, 'raw'), dt = number(row, 'dt');
        const charge = number(row, 'step'), gap = number(row, 'wall');
        assert(input > 0 && gap > 0);
        near(dt, Math.max(.0001, Math.min(.25, input)), 1e-8, 'display clamp');
        const recovery = job.speed === 10 && index > 0 && dt >= .25 && gap > .25 && gap <= 2;
        near(charge, recovery ? Math.fround(gap) : dt, 1.3e-7, 'fast clock');
        raw += input;
        display += dt;
        step += charge;
        wall += gap;
        clamps += Number(input !== dt);
        recovered += Number(recovery);
        clampedWall += Number(gap > .25 && dt >= .25);
        suspensions += Number(gap > 2);
        intervals.push(gap * 1000);
        const tick = uint(row, 'tick'), cursor = number(row, 'cursor');
        assert(tick >= first && tick <= last && Math.floor(cursor) === tick);
        assert.equal(uint(row, 'steps'), tick - first, 'native ticks');
        near(cursor, first + rate * step, .00005, 'cursor');
        const error = Math.abs(tick - first - rate * step);
        maxStepError = Math.max(maxStepError, error);
        stepMisses += Number(error > 1.000001);
        maxWallError = Math.max(maxWallError, Math.abs(tick - first - rate * wall));
        same(row, native[tick - first], ['pop', 'lives', 'held', 'rng', 'decisions', 'decisionOrder', 'events', 'eventOrder']);
        auto = Math.fround(auto + Math.fround(dt));
        if (auto >= 120) {
            expected.push(tick);
            auto = 0;
        }
        if (index + 1 < frames.length) assert(Math.min(raw, display, wall) < job.seconds + 1e-7, 'late stop');
    }
    assert.deepEqual(saves.map(s => s.tick), expected, 'autosave schedule');
    assert(Math.min(raw, display, wall) >= job.seconds - 1e-7 && wall <= job.seconds + 30, 'duration');
    near(wall, number(states.at(-1), 'elapsed'), .000001, 'elapsed sum');
    intervals.sort((a,b) => a - b);
    const percentile = p => intervals[Math.floor(p * intervals.length)];
    const wallError = ticks - rate * wall;
    const roundedError = ticks - Math.round(rate * wall);
    const finish = frames.at(-1);
    return {first, last, ticks, frames: frames.length, raw, display, step, wall, clamps, clampedWall,
        recovered, suspensions, stepMisses, maxStepError, maxWallError, ticksPerSecond: ticks / wall,
        gameError: ticks - rate * raw, wallError, roundedError, roundedMiss: Number(Math.abs(roundedError) > 1),
        decisions: +finish.decisions, decisionOrder: +finish.decisionOrder, events: +finish.events,
        eventOrder: +finish.eventOrder, autosaves: expected.join('/'), p95ms: percentile(.95), p99ms: percentile(.99),
        pass: Number(!stepMisses && Math.abs(wallError) <= 1.000001)};
}

function fixtures(out) {
    const runtime = readRuntime(out);
    const jobs = schedule();
    assert.equal(jobs.filter(j => j.speed === 10 && j.seconds === 30).length, 10);
    assert.equal(jobs.filter(j => j.seconds === 300 && j.seed === 91638 && j.rule === 112).length, 1);
    const rows = [];
    for (const rule of routes.keys()) {
        const job = {seed: 71038, rule, speed: 10, seconds: .25};
        const dir = path.join(out, 'Fixture', String(rule));
        const native = read(path.join(dir, 'Native.csv'));
        const states = read(path.join(dir, 'ReplayFixture', 'LiveState.csv'));
        const frames = read(path.join(dir, 'ReplayFixture', 'LiveFrames.csv'));
        assert.equal(text(path.join(dir, 'ReplayFixture', 'LiveDone.txt')), runtime.receipt);
        const review = () => verify(job, 980, states, frames, native, []);
        const result = review();
        assert(result.pass && result.last === 1020 && result.decisions > 0);
        if (rule === 112) {
            assert.equal(result.decisions, 219);
            assert.equal(result.decisionOrder, 4184760866);
            assert.equal(+states.at(-1).world, 3886291137);
            assert.equal(+states.at(-1).taste, 3049222390);
        }
        rows.push({rule, ticks: result.ticks, decisions: result.decisions, decisionOrder: result.decisionOrder,
            events: result.events, eventOrder: result.eventOrder, ...Object.fromEntries(hashes.map(k => [k, +states.at(-1)[k]]))});
        for (const [row, field] of [[frames[2], 'steps'], [frames[3], 'eventOrder'], [frames[4], 'decisionOrder'],
            [frames[5], 'rng'], [states[2], 'history'], [native[7], 'tick']]) {
            const saved = row[field];
            row[field] = String(+saved + 1);
            assert.throws(review);
            row[field] = saved;
        }
        frames.at(-1).wall = '0.0625';
        states.at(-1).elapsed = '0.28125';
        assert.equal(review().pass, 0, 'retain a valid slow sample');
    }
    assert(rows.some(row => row.events > 0));
    const stall = path.join(out, 'Fixture', 'Stall');
    const native = read(path.join(stall, 'Native.csv'));
    const states = read(path.join(stall, 'ReplayFixture', 'LiveState.csv'));
    const frames = read(path.join(stall, 'ReplayFixture', 'LiveFrames.csv'));
    const result = verify({seed: 71038, rule: 112, speed: 10, seconds: .25}, 980, states, frames, native, []);
    assert(result.pass && result.clamps === 1 && result.recovered === 1 && result.ticks === 65);
    assert.equal(text(path.join(stall, 'ReplayFixture', 'LiveDone.txt')), runtime.receipt);
    const saved = autosaves(stall, 'ReplayFixture', 71038, runtime.version);
    assert.equal(saved.length, 1);
    same(saved[0], native.at(-1), ['tick', ...hashes.filter(k => k !== 'history')]);
    assert.throws(() => autosaves(stall, 'Saved', 71038, runtime.version), /save isolation/);
    assert.throws(() => autosaves(stall, 'ReplayFixture', 71038, runtime.version === 128 ? 129 : 128), /save isolation/);
    assert.throws(() => autosaves(stall, 'ReplayFixture', 91638, runtime.version));
    console.log('PASS synthetic stall recovery, native step order, proof save and wrong profile refusals');
    write(path.join(out, 'Fixture.csv'), rows);
    console.log('PASS 7 real clock fixtures, independent native replay, corrupted order, ticks, RNG, history and elapsed misses');
}

function report(out) {
    const runtime = readRuntime(out);
    const jobs = schedule();
    assert.deepEqual(json(path.join(out, 'Plan.json')), jobs);
    const build = json(path.join(out, 'Build.json'));
    assert.equal(build.release, runtime.release);
    const digest = build.shipping;
    validDigest(digest);
    const states = [], saves = [];
    const rows = collect(path.join(out, 'Live'), jobs, 1, (job, dir, attempt) => {
        const info = load(dir, job, attempt, digest, ['LiveFrames.csv', 'LiveState.csv', 'LiveDone.txt']);
        const saved = path.join(dir, 'Saved');
        assert.equal(text(path.join(saved, 'LiveDone.txt')), runtime.receipt);
        assert(!fs.existsSync(path.join(saved, 'LiveFailure.txt')));
        const samples = read(path.join(saved, 'LiveState.csv'));
        const autos = autosaves(dir, 'Saved', job.seed, runtime.version);
        assert.deepEqual(autos.map(s => s.sha256).sort(), json(path.join(dir, 'Saves.json')).sort(), 'changed save');
        const file = path.join(dir, 'Native.csv');
        assert.equal(sha(file), text(path.join(dir, 'Native.sha256')));
        const result = verify(job, 9600, samples, read(path.join(saved, 'LiveFrames.csv')), read(file), autos);
        for (const sample of samples) states.push({run: info.run, ...sample});
        for (const save of autos) saves.push({run: info.run, ...save});
        const sequence = json(path.join(dir, 'Load.json')).sequence;
        return {...info, sequence, seed: job.seed, rule: job.rule, speed: job.speed, seconds: job.seconds, ...result};
    });
    write(path.join(out, 'LiveSummary.csv'), rows);
    write(path.join(out, 'LiveStates.csv'), states);
    write(path.join(out, 'Autosaves.csv'), saves);
    const misses = rows.filter(r => r.accepted && !r.pass).map(r => r.run);
    console.log('Checked', rows.length, 'attempts,', jobs.length, 'accepted. Delivery misses:', misses.join(', ') || 'none');
    if (misses.length) process.exitCode = 1;
}

const [phase, out] = process.argv.slice(2);
if (phase === 'plan') console.log(JSON.stringify(schedule(), null, 2));
else if (phase === 'fixtures') fixtures(out);
else if (phase === 'report') report(out);
else throw new Error('Expected plan, fixtures or report');
