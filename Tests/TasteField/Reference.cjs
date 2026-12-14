'use strict';
// Independent of the new native implementation. Build step-limited byte
// expectations from the original, separately archived food experiment.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {root,read,index} = require('../BlueprintField/Tables.cjs');
const {digest} = require('../MealField/Checks.cjs');
const {seas,stops} = require('../MealField/Margins.cjs');
const folder = path.join(root,'11.2/Taste');
const field = path.join(root,'11.2/Field');
const text = name => fs.readFileSync(name,'utf8').replaceAll('\r\n','\n');

function receipt(m,p) {
    const integers = [m.tick,m.ordinal,m.era,p.slot,p.born,p.generation,p.era,p.profile,p.source,
        p.source===17?900:100,m.id,m.birth,m.units];
    const before = Math.fround(m.before);
    const credit = Math.fround(m.absorbed);
    const floats = [m.x,m.y,before,m.ordinary,m.offered,credit,Math.min(122,Math.fround(before+credit))];
    return pack(integers,floats);
}
function pack(integers,floats=[]) {
    const bytes=Buffer.alloc(4*(integers.length+floats.length));
    let cursor=0;
    for (const n of integers) {
        assert(Number.isInteger(n));
        cursor=bytes.writeInt32LE(n,cursor);
    }
    for (const x of floats) {
        assert(Number.isFinite(x));
        cursor=bytes.writeFloatLE(x,cursor);
    }
    return bytes;
}

function expected(seed,lives,items,meals,tick) {
    const lifeRows=lives.filter(a => a.entry<=tick).map(a => pack(
        [a.id,a.era,a.entry,a.birth,a.parent,a.units,a.parent?lives[a.parent-1].units:0,
            a.death<=tick?a.death:0]));
    const arrivals=items.filter(p => p.born<=tick).sort((a,b) => a.born-b.born || a.slot-b.slot);
    const foodRows=arrivals.map(p => {
        const ended=p.exit && p.exit<=tick;
        return pack([p.born,p.slot,p.generation,p.era,+p.type,p.source,p.profile,
            p.source===17?900:p.source===439?100:0,ended?p.exit:0,ended?p.fate:0,ended?p.pushes:0],
            [p.originX,p.originY,ended?p.x:0,ended?p.y:0]);
    });
    const contacts=meals.filter(m => m.tick<=tick).map(m => receipt(m,items[m.number-1]));
    const sha=rows => digest(Buffer.concat(rows));
    return {seed,tick,lives:lifeRows.length,arrivals:foodRows.length,meals:contacts.length,
        lifeHash:sha(lifeRows),foodHash:sha(foodRows),mealHash:sha(contacts)};
}

function build(source) {
    const [header,...lines]=text(path.join(field,'Traces.csv')).trimEnd().split('\n');
    assert.equal(header,'seed,filename,bytes,sha256');
    assert.equal(lines.length,144);
    const targets=new Map(lines.map(line => {
        const [seed,name,size,hash]=line.split(',');
        return [name,{seed:+seed,size:+size,hash}];
    }));
    const stop=index(read(path.join(field,'Stops.csv')),['seed','tick']);
    const all=[];
    for (const seed of seas) {
        const [lives,items,meals]=['Lives','Items','Meals'].map(group => {
            const name=group+seed+'.csv';
            const filename=path.join(source,name);
            const ref=targets.get(name);
            assert.equal(seed,ref.seed);
            assert.equal(Buffer.byteLength(text(filename)),ref.size);
            return read(filename,ref.hash);
        });
        for (const tick of stops) {
            const row=expected(seed,lives,items,meals,tick);
            const r=stop(seed,tick);
            assert.equal(row.meals,r.singles);
            assert.equal(row.lives,r.serial);
            assert.equal(row.arrivals,r.attempts+r.pairAttempts-r.rejected-r.pairRejected);
            all.push(row);
        }
    }
    const keys=Object.keys(all[0]);
    return [keys.join(','),...all.map(r => Object.values(r).join(',')),''].join('\n');
}

if (require.main===module) {
    assert(process.argv[2],'Supply a directory with the original 48 research histories');
    const expectedRows=build(path.resolve(process.argv[2]));
    if (process.argv[3]==='Generate') fs.writeFileSync('Reference.csv',expectedRows,{flag:'wx'});
    else assert(expectedRows===text(path.join(folder,'Reference.csv')));
    console.log('Authenticated 144 source files and 192 cumulative references',digest(expectedRows));
}
module.exports={field,folder,text,pack,receipt};
