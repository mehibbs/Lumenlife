'use strict';
// Independent implementation paired against the archived estimator. Reuse
// only CSV parsing and indexing. No simulation or random world inputs here.
const assert = require('node:assert/strict');
const path = require('node:path');
const {root,read,index,archive} = require('../BlueprintField/Tables.cjs');
const old = require('../BlueprintField/Margins.cjs');

const stops = [1920,9600,11520,28800];
const blocks = [[71001,24],[71025,24],[71001,48]];
const controls = [3,100,110];
const pilot = [71001,71038,71013];
const seas = Array.from({length:48},(_,i) => 71001+i);
const avg = v => v.reduce((total,x) => total+x,0)/v.length;
const round = x => Number(x.toFixed(8));
const measures = {
    food:r => r.food,
    lumeSeconds:r => r.bodyTicks/16,
    births:r => r.births,
    effective:r => r.effective,
    extinctPct:r => r.firstEmpty ? 100 : 0,
    sustainedPct:r => 100*r.turnTicks/r.bodyTicks,
    shared:r => r.shared,
    sitePct:r => r.firstSite ? 100 : 0,
};

// Draw whole pairs in the registered seed order. Signed errors are
// evaluated before rounding the exported endpoints.
const sampleOrder = new Map();
function continuous(values) {
    const n = values.length;
    if (!sampleOrder.has(n)) {
        const table = new Uint8Array(n*10000);
        let state = 90317;
        for (let i=0;i<table.length;i++) {
            state = (Math.imul(state,1664525)+1013904223) >>> 0;
            table[i] = Math.trunc(state*n / 4294967296);
        }
        sampleOrder.set(n,table);
    }
    const order = sampleOrder.get(n);
    const means = new Float64Array(10000);
    for (let b=0;b<means.length;b++) {
        for (let k=0;k<n;k++) means[b] += values[order[n*b+k]];
        means[b] /= n;
    }
    means.sort();
    return [means[249],means[9749]];
}

// P(X >= k) increases in p. Invert the right tail and obtain the
// opposite limit by exchanging successes and failures.
function lower(n,k) {
    if (!k) return 0;
    let lo = 0, hi = 1;
    for (let i=0;i<60;i++) {
        const p = (lo+hi)/2;
        let mass = p**n, sum = mass;
        for (let j=n;j>k;j--) {
            mass *= j*(1-p)/((n+1-j)*p);
            sum += mass;
        }
        if (sum < .0125) lo = p;
        else hi = p;
    }
    return (hi+lo)/2;
}
function discordance(d) {
    const n = d.length;
    const up = d.filter(v => v>0).length, down = d.filter(v => v<0).length;
    return [100*(lower(n,up)-(1-lower(n,n-down))),100*(1-lower(n,n-up)-lower(n,down))];
}

function assess(metric, baseline, observed) {
    assert.equal(baseline.length,observed.length);
    assert([24,48].includes(observed.length));
    assert([...baseline,...observed].every(x => Number.isFinite(x) && x>=0));
    const site = metric==='sitePct', empty = metric==='extinctPct', turn = metric==='sustainedPct';
    const ratio = !(empty || turn || site);
    const offset = ratio ? 0 : turn ? .1 : 5;
    const diff = observed.map((v,i) => v-(ratio ? .9 : 1)*baseline[i]);
    const [low,high] = site || empty ? discordance(diff) : continuous(diff);
    const gap = offset+(empty || turn ? -avg(diff) : avg(diff));
    const bottom = offset+(empty || turn ? -high : low);
    const top = offset+(empty || turn ? -low : high);
    const zeroControl = +!baseline.some(x => x);
    const clear = +(bottom>0 && !(zeroControl && ratio));
    const answer = {
        test:ratio?'above90pct':site?'lossUnder5pp':empty?'under5pp':'under0.10pp',
        gap:round(gap),bottom:round(bottom),top:round(top),clear,
        adverse:+(gap<0),status:clear?'clear':top<0?'harm':'unresolved',zeroControl,
    };
    assert.deepEqual(answer,old.estimate(metric,baseline,observed));
    return answer;
}
function calculate(pairs,get) {
    const out = [];
    for (const [first,n] of blocks) for (const [control,candidate] of pairs) {
        for (const minutes of [10,12,30]) for (const [metric,extract] of Object.entries(measures)) {
            if ((minutes===12)!==(metric==='sitePct')) continue;
            const samples = [control,candidate].map(key =>
                Array.from({length:n},(_,i) => extract(get(first+i,key,minutes*960))));
            const stats = assess(metric,...samples);
            out.push({first,n,control,candidate,minutes,metric,
                reference:round(avg(samples[0])),observed:round(avg(samples[1])),...stats});
        }
    }
    return out;
}

function historical() {
    const oldField = archive('10.1','Field');
    const growth = read(path.join(root,'11.0/Field/Growth/Audit.csv'),
        'c0fb05e5a6c0f7529621eee7688cb5c36bc17c094e7fb6e93be79080a6baa0e9');
    const get = index([...oldField,...growth],['seed','rules','tick']);
    assert.equal(oldField.length,960);
    assert.equal(growth.length,576);
    for (const seed of seas) for (const tick of stops) {
        for (const rule of [3,100,10101,10102,101,11001,11002,110]) {
            const r = get(seed,rule,tick);
            assert.equal(r.population,30*r.epoch+r.births-r.deaths);
            assert(r.bodyTicks>0 && r.turnTicks<=r.bodyTicks && r.effective<=r.lines && r.lines<=30);
            assert(!r.firstEmpty || (r.firstEmpty<=tick && !r.lines && !r.effective));
            assert(r.firstSite<=tick && r.food>=r.singleEnergy && r.singles>=r.zeroMeals);
            if (rule===11001 || rule===11002) {
                const parent = get(seed,100,tick);
                for (const name of Object.keys(parent)) {
                    if (name in r && !['rules','ruleHash'].includes(name))
                        assert.equal(r[name],parent[name],[seed,tick,rule,name].join('/'));
                }
            }
        }
    }
    return get;
}
function reproduce() {
    const get = historical();
    const pairs = [[11001,11002],[11001,110],[11002,110]];
    for (const control of [3,100]) for (const arm of [11001,11002,110]) pairs.push([control,arm]);
    const target = read(path.join(root,'11.0/Field/Growth/Margins.csv'),
        '3084986c5642f7e4765456b75d1056796d5460296b71c20b1f1e101a24e73c65');
    const fields = ['first','n','control','candidate','minutes','metric'];
    const expected = index(target,fields);
    const actual = calculate(pairs,get);
    assert.equal(actual.length,405);
    assert.equal(target.length,405);
    for (const r of actual) assert.deepEqual(r,expected(...fields.map(k => r[k])));
    return get;
}

function warnings(rows) {
    const result = [];
    for (const r of rows.filter(r => r.n===48)) {
        const blocks = rows.filter(a => a.n===24 && a.control===r.control &&
            a.candidate===r.candidate && a.metric===r.metric && a.minutes===r.minutes);
        assert.equal(blocks.length,2);
        const bad = a => +(a.status==='unresolved' && a.adverse);
        result.push({control:r.control,candidate:r.candidate,minutes:r.minutes,metric:r.metric,
            adverse1:bad(blocks[0]),adverse2:bad(blocks[1]),repeated:+blocks.every(bad),
            harm:+[...blocks,r].some(a => a.status==='harm'),pooled:r.status});
    }
    return result;
}

function compare(candidate) {
    const baseline = historical();
    const inputs = index(candidate,['seed','tick']);
    assert.equal(candidate.length,192);
    const margins = calculate(controls.map(c => [c,112]),(seed,arm,tick) =>
        arm===112 ? inputs(seed,tick) : baseline(seed,arm,tick));
    assert.equal(margins.length,135);
    return {margins,warnings:warnings(margins)};
}

if (require.main===module) {
    const get = reproduce();
    const none = Array(24).fill(0);
    const all = none.map(() => 100);
    assert.equal(assess('food',none,all).clear,0);
    assert.equal(assess('food',all,none).status,'harm');
    assert.equal(assess('extinctPct',none,all).status,'harm');
    assert.equal(assess('sitePct',none,all).status,'clear');
    assert.equal(assess('sitePct',none,none).status,'unresolved');
    const same = seas.flatMap(seed => stops.map(tick => get(seed,110,tick)));
    const alias = compare(same);
    assert.equal(alias.warnings.length,45);
    assert(!alias.warnings.some(r => r.repeated || r.harm));
    const affected = same.map(r => ({...r,firstEmpty:1,food:0}));
    const changed = compare(affected);
    assert(changed.warnings.some(r => r.metric==='food' && r.harm));
    assert.throws(() => compare(same.slice(1)));
    assert.throws(() => compare([same[0],...same.slice(0,-1)]),/Duplicate/);
    const warning = [71001,71025,71001].map((first,i) => ({first,n:i===2?48:24,status:'unresolved',adverse:1}));
    assert.equal(warnings(warning)[0].repeated,1);
    warning[1].adverse=0;
    assert.equal(warnings(warning)[0].repeated,0);
    console.log('Verified 1,536 historical inputs, 405 growth margins, 135 parent checks and failure controls.');
}
module.exports = {seas,stops,blocks,pilot,historical,compare,avg,round};
