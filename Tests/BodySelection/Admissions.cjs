'use strict';
const assert=require('node:assert/strict');
const {rows,archive,write}=require('../WorkingShore/Tables.cjs');
const {pedigree}=require('./Pedigree.cjs');
const old=archive('10.0/Field/Field.csv');
const states=[...rows('States.csv')],admissions=[...rows('Admissions.csv')];
const results=[];
assert.equal(states.length,4);
for(const [i,r] of states.entries()){
    const rules=i<2?3:100,tick=i%2?9600:1920;
    const expected=old.find(v=>v.seed===71001&&v.rules===rules&&v.tick===tick);
    for(const k of Object.keys(r))assert.equal(r[k],expected[k],rules+' '+tick+' '+k);
    if(tick!==9600)continue;
    const group=admissions.filter(a=>a.rules===rules);
    const {lives,summary:s}=pedigree(group,tick);
    assert.equal(lives.size,r.population+r.deaths);
    assert.equal(s.births,r.births);
    assert.equal(s.deaths,r.deaths);
    assert.equal(s.retained,expected.lines);
    assert.equal(s.original,30);
    assert(s.third&&s.lost&&s.matureMatched&&s.censored);
    for(const a of group){
        if(a.matureBand)assert(a.entryRadius<=a.matureRadius);
        if(a.parent&&a.matureBand)assert(Math.abs(a.entryRadius/a.matureRadius-.65)<1e-6);
    }
    results.push(s);
    console.log('PASS 71001 rule',rules,JSON.stringify(s));
}
assert.equal(admissions.length,results.reduce((n,r)=>n+r.births+r.founders,0));
write('Legacy.csv',results);
