'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const {root,read,index} = require('../BlueprintField/Tables.cjs');
const {historical,pilot,seas,stops} = require('./Margins.cjs');

function close(a,b,tolerance=2e-9) {
    assert(Math.abs(a-b)<=tolerance,String(a)+' vs '+b);
}
function same(a,b,exclude=[]) {
    for (const key of Object.keys(a))
        if (key in b && !exclude.includes(key)) assert.equal(a[key],b[key],key+' '+a[key]+' vs '+b[key]);
}
function checkBudget(row, kinds, exposure) {
    assert.equal(kinds.length,3);
    const [fleck,grain,pair] = kinds;
    assert.deepEqual(kinds.map(k => [k.source,k.profile,k.partA]),[[17,37,900],[439,811,100],[0,0,0]]);
    for (const k of kinds) {
        assert.equal(k.arrivals,k.eaten+k.expired+k.stock);
        assert(k.moved<=k.arrivals && k.moved>=k.ateMoved+k.expiredMoved && k.pushes>=k.moved);
        assert(k.moved-k.ateMoved-k.expiredMoved<=k.stock);
        if (k===pair) continue;
        assert.equal(k.positive+k.negative+k.same,k.eaten);
        assert(k.zero<=k.capped && k.masked<=k.capped && k.capped<=k.eaten && k.earlierEra<=k.eaten);
        assert(k.gross>=10*k.eaten && k.gross<=15*k.eaten && k.debit<=.12001*k.eaten);
        close(k.ceiling,k.absorbed+k.saturation+k.unused,.00001*k.eaten);
        close(k.offered,k.absorbed+k.saturation,.00001*k.eaten);
        if (row.arm<2) {
            assert.equal(k.ordinary,k.offered);
            assert.equal(k.absorbed,k.neutral);
            assert(!k.positive && !k.negative && !k.masked);
        }
    }
    assert.equal(row.attempts,row.rejected+fleck.arrivals+grain.arrivals);
    assert.equal(row.pairAttempts,row.pairRejected+pair.arrivals);
    assert.equal(row.singles,fleck.eaten+grain.eaten);
    assert.equal(row.moves,fleck.pushes+grain.pushes);
    assert.equal(row.zeroMeals,fleck.zero+grain.zero);
    close(row.singleEnergy,fleck.absorbed+grain.absorbed);
    close(row.food,row.singleEnergy+row.pairEnergy+row.remains,3e-9);
    close(row.cost,row.movement+row.signalCost);
    assert(row.movement>=row.allLoad+row.allGrip && row.drain<=row.taken);
    assert.equal(row.serial,row.population+row.deaths);
    assert.equal(row.serial,30*row.epoch+row.births);
    assert(row.lines<=30 && row.effective<=row.lines && (!row.firstEmpty || !row.lines));
    assert(row.bodyTicks>0 && row.turnTicks<=row.bodyTicks && row.firstSite<=row.tick);
    const e = exposure;
    assert.equal(e.decisions,row.decisions);
    assert.equal(e.decisions,e.absent+e.nearestA+e.nearestB);
    assert(e.outsideBoth<=e.both && e.both<=Math.min(e.decisionsA,e.decisionsB));
    assert.equal(e.decisionsA+e.decisionsB-e.both,e.decisions-e.absent);
    assert(e.remains>=e.overriddenA+e.overriddenB && e.remains<=e.decisions);
    for (const suffix of ['A','B']) {
        const value = key => e[key+suffix];
        assert.equal(value('nearest'),value('overridden')+value('sensed'));
        assert(value('outside')<=value('available') && value('entered')<=value('available'));
        assert(value('nearest')<=value('decisions') && value('decisions')<=value('available'));
    }
}

function inspect(data,short) {
    const {audit,budget,exposure} = data;
    const keys = ['seed','arm','tick'];
    const stop = index(audit,keys);
    const source = index(budget,[...keys,'source']);
    const view = index(exposure,keys);
    assert.equal(audit.length,short?18:192);
    assert.equal(budget.length,3*audit.length);
    assert.equal(exposure.length,audit.length);
    const get = historical();
    const prior = short ? index(read(path.join(root,'11.2/Meals/Supply.csv'),
        '2253d56c3f6fd2009701865cee84f7ff1fbe2dfbe5d57c509cff307207bc1c2a'),['seed']) : null;
    for (const seed of short?pilot:seas) for (const tick of short?stops.slice(0,2):stops) {
        for (const arm of short?[0,1,2]:[2]) {
            const r = stop(seed,arm,tick);
            assert.equal(r.rules,110);
            const kinds = [17,439,0].map(k => source(seed,arm,tick,k));
            checkBudget(r,kinds,view(seed,arm,tick));
            if (arm===2) continue;
            same(r,get(seed,110,tick),['attempts']);
            if (arm===0) assert(!r.mutated && !r.nonzero && !r.chains && !r.reflected);
            if (arm===1) {
                same(r,stop(seed,0,tick),['arm','sideHash','mutated','reflected','nonzero','chains']);
                for (const k of kinds) same(k,source(seed,0,tick,k.source),['arm']);
                same(view(seed,1,tick),view(seed,0,tick),['arm']);
            }
            if (tick===9600) {
                const p = prior(seed);
                for (const key of ['attempts','rejected','pairAttempts','pairRejected','pairEnergy','taken','drain'])
                    assert.equal(r[key],p[key]);
                close(r.remains,p.remains,.00001);
                assert.equal(p.pushes,r.moves);
                assert.equal(p.eaten,r.singles);
                assert.equal(p.earlierEra,kinds[0].earlierEra+kinds[1].earlierEra);
            }
        }
    }
}
const digest = contents => crypto.createHash('sha256').update(contents).digest('hex');
function verifyPilot() {
    const data = {audit:read('Stops.csv'),budget:read('Budget.csv'),exposure:read('Exposure.csv')};
    inspect(data,true);
    const traces = ['Budget.csv','Divergence.csv','Exposure.csv','Stops.csv',
        ...pilot.flatMap(seed => ['Items','Lives','Meals'].map(name => name+seed+'.csv'))].sort();
    const hashes = traces.map(name => name+','+digest(fs.readFileSync(name,'utf8').replaceAll('\r\n','\n')));
    const result = digest(hashes.join('\n'));
    assert.equal(result,'344e6cc477f3923dc8513543afc82b87d644653e75b9e081c7c4ce1f0fc38e39');
    const binary = digest(fs.readFileSync('Field.exe'));
    const reference = digest(fs.readFileSync('Reference.dll'));
    const text = [binary,reference,result].join('\n')+'\n';
    if (process.argv[2]==='Seal') fs.writeFileSync('Passed.txt',text,{flag:'wx'});
    else assert.equal(fs.readFileSync('Passed.txt','utf8'),text);
    console.log('Verified pilot',result,'binary',binary,'reference',reference);
}
if (require.main===module) verifyPilot();
module.exports = {inspect,close,digest};
