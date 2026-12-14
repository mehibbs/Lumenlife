'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {read,index} = require('../BlueprintField/Tables.cjs');
const {field,folder,text} = require('./Reference.cjs');
const {digest} = require('../MealField/Checks.cjs');
const {seas,stops} = require('../MealField/Margins.cjs');

function pins() {
    const reference=text(path.join(folder,'Reference.csv'));
    assert.equal(digest(reference),'1fef02f87de09078335ebe9fc5e9e3f8fb8994693e276c10f54e76ba7269dec6');
    const lines=reference.trimEnd().split('\n').slice(1);
    const inputs=index(read(path.join(field,'Stops.csv')),['seed','tick']);
    const budgets=index(read(path.join(field,'Budget.csv')),['seed','tick','source']);
    const rows=[];
    for (const seed of seas) for (const tick of stops) {
        const r=inputs(seed,tick);
        const [a,b,p]=[17,439,0].map(k => budgets(seed,tick,k));
        const values=lines[rows.length].split(',');
        assert.deepEqual(values.slice(0,5).map(Number),[seed,tick,r.serial,a.arrivals+b.arrivals+p.arrivals,r.singles]);
        const hashes=values.slice(5);
        assert(hashes.length===3 && hashes.every(v=>/^[a-f0-9]{64}$/.test(v)));
        const controls=['hash','tideHash','socialHash','bodyHash','lightHash','blueprintHash','rng']
            .map(k => r[k]+'u');
        const counts=['epoch','population','births','deaths','grips','moves','zeroMeals','decisions','bodyTicks']
            .map(k => r[k]);
        const amounts=['food','singleEnergy','pairEnergy','movement','signalCost','allGrip','allLoad',
            'giftEnergy','taken','drain','energy'].map(k=>r[k]);
        rows.push([...values.slice(0,5),...hashes.map(v=>JSON.stringify(v)),...controls,...counts,
            a.arrivals,b.arrivals,p.arrivals,a.eaten,b.eaten,...amounts]);
    }
    assert.equal(rows.length,192);
    fs.writeFileSync('Pins.h','static const Expected reference[192]={\n'+
        rows.map(row => '{'+row.join(',')+'}').join(',\n')+'\n};\n');
    console.log('Prepared',rows.length,'archived expectations.');
}
pins();
