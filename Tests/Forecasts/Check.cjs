// Smoke checks compare only seed-level records, including both 709 examples.
// A full run checks every published table, allowing Windows line endings.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [root,dir,phase,smoke]=process.argv.slice(2);
const archive=path.join(root,'Notes/Data/9.3/Forecasts',phase);
const source=path.join(dir,'Summary');
const seed=phase==='Steer'?'71025':'71001';
const data=(folder,name)=>fs.readFileSync(path.join(folder,name),'utf8').trim().split(/\r?\n/);
let matched=0;
for(const file of fs.readdirSync(archive).filter(name=>name.endsWith('.csv'))){
    const [header,...reference]=data(archive,file);
    const column=header.split(',').indexOf('seed');
    if(+smoke&&column<0)continue;
    const [observed,...rows]=data(source,file);
    assert.equal(observed,header,file);
    const expected=+smoke?reference.filter(line=>[seed,'709'].includes(line.split(',')[column])):reference;
    assert(expected.length>0,file);
    assert.equal(rows.length,expected.length,file);
    for(let i=0;i<expected.length;i++)assert.equal(rows[i],expected[i],file+' line '+(i+2));
    matched+=rows.length;
}
assert(matched>0);
console.log('Matched',matched,'archived records in',phase);
