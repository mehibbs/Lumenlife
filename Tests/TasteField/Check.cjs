'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {read,index} = require('../BlueprintField/Tables.cjs');
const {seas,stops,pilot} = require('../MealField/Margins.cjs');
const {digest} = require('../MealField/Checks.cjs');
const {text,field,folder} = require('./Reference.cjs');

const mode=process.argv[2] || 'Archive';
assert(['Archive','Pilot','Seal','Verify','Survey'].includes(mode));
const directory=mode==='Archive'?folder:process.cwd();
const input=name=>path.join(directory,name+'.csv');
const short=['Pilot','Seal','Verify'].includes(mode);
const checkpoints=read(input('Stops'));
assert.equal(digest(text(path.join(folder,'Reference.csv'))),
    '1fef02f87de09078335ebe9fc5e9e3f8fb8994693e276c10f54e76ba7269dec6');
if (!short) assert.equal(digest(text(input('Stops'))),'43b8d454b7fbd7d2cd857140c7280247bd1739fc8f139213ba399774c1e16759');
const get=index(checkpoints,['seed','tick']);
const original=index(read(path.join(field,'Stops.csv')),['seed','tick']);
const budgets=index(read(path.join(field,'Budget.csv')),['seed','tick','source']);
assert.equal(checkpoints.length,short?6:192);
const repeated = [];
for (const seed of short?pilot:seas) for (const tick of short?stops.slice(0,2):stops) {
    const r=get(seed,tick);
    const parent=original(seed,tick);
    for (const key of Object.keys(r)) {
        if (['rules','ruleHash','blueprintHash'].includes(key)) continue;
        if (key in parent) assert.equal(r[key],parent[key],[seed,tick,key].join('/'));
    }
    assert.equal(r.rules,112);
    assert.equal(r.ruleHash,1221723141);
    assert.equal(r.referenceGrowth,parent.blueprintHash);
    assert.notEqual(r.blueprintHash,r.referenceGrowth);
    const [a,b,p]=[17,439,0].map(k => budgets(seed,tick,k));
    assert.deepEqual([r.flecks,r.grains,r.pearls,r.ateFleck,r.ateGrain],
        [a.arrivals,b.arrivals,p.arrivals,a.eaten,b.eaten]);
    assert.equal(r.arrivals,r.flecks+r.grains+r.pearls);
    assert.equal(r.singles,r.ateFleck+r.ateGrain);
    assert(r.instant>=0 && r.instant<=r.singles+p.eaten);
}
for (const seed of pilot) for (const tick of [1920,9600]) repeated.push(get(seed,tick));
const columns=Object.keys(repeated[0]);
const csv=[columns.join(','),...repeated.map(r=>columns.map(k=>r[k]).join(',')),''].join('\n');
assert.equal(digest(csv),'b70daa6901621cfa9be5761aa9659a012d15ddf8fdfb9974f2c511ede91d9754');
assert.equal(digest(text(input('Family'))),'03f36255b4702611b26de46b49cb51198cab0fce51e7450edb11156477d355f0');
assert.equal(digest(text(input('Meals'))),'861dae83fc9b2a39671fe93764545cf2c89c2d4e8beeb1e2dcf7d403b14e1d28');
const family=index(read(input('Family')),['tick']);
assert.deepEqual([family(0).serial,family(0).food,family(1).flecks],[30,58,1]);
for (const [t,id,parent,units,inherited] of [[696,32,29,-1,0],[1075,35,12,0,0],[1401,40,32,-1,-1],[2833,48,40,-1,-1]]) {
    const a=family(t);
    assert.deepEqual([a.id,a.parent,a.birth,a.units,a.parentUnits],[id,parent,t,units,inherited]);
}
assert.equal(family(1074).serial,34);
assert.equal(family(1075).serial,35);
const meals=index(read(input('Meals')),['tick']);
for (const [t,slot,born,generation,profile] of [[1002,162,872,2,811],[1193,69,0,1,37]]) {
    const before=family(t-1), after=family(t), m=meals(t);
    assert.deepEqual([m.id,m.birth,m.units,m.slot,m.born,m.generation,m.profile],
        [32,696,-1,slot,born,generation,profile]);
    assert.equal(after.flecks-before.flecks,+(profile===37));
    assert.equal(after.grains-before.grains,+(profile===811));
    assert.equal(after.energy,m.after);
    assert.equal(Math.fround(m.after),Math.fround(Math.fround(m.before)+Math.fround(m.absorbed)));
    assert.equal(m.absorbed>m.ordinary,t===1002);
}
if (mode==='Seal'||mode==='Verify') {
    const hash=digest(fs.readFileSync('Replay.exe'));
    if (mode==='Seal') fs.writeFileSync('Passed.txt',hash+'\n',{flag:'wx'});
    else assert.equal(text('Passed.txt').trim(),hash);
    console.log('Pilot executable',hash);
}
console.log('Verified',checkpoints.length,'rule 112 checkpoints and 71038 dates through 2,833');
