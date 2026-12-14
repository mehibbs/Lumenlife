'use strict';
const assert=require('node:assert/strict');
const {rows,archive,write}=require('../WorkingShore/Tables.cjs');
const {pedigree,transmission}=require('./Pedigree.cjs');
const {at}=require('./Selection.cjs');
const old=archive('10.0/Field/Field.csv');
const states=[...rows('States.csv')],admissions=[...rows('Admissions.csv')];
const results=[];
assert.equal(states.length,7);
for(const [i,r] of states.entries()){
    const rules=[3,3,100,100,10101,10102,101][i],tick=i===1||i===3?9600:1920;
    assert(r.seed===71001&&r.rules===rules&&r.tick===tick);
    const expected=old.find(v=>v.seed===71001&&v.rules===rules&&v.tick===tick);
    if(rules===3||rules===100){
        for(const k of Object.keys(r))assert.equal(r[k],expected[k],rules+' '+tick+' '+k);
        if(tick!==9600)continue;
    }
    const group=admissions.filter(a=>a.rules===rules);
    const early=at(group,1920);
    const known=states.find(v=>v.rules===rules&&v.tick===1920);
    assert.equal(early.births,known.births);
    assert.equal(early.deaths,known.deaths);
    assert.equal(early.eligible120,0);
    if([101,10102].includes(rules))assert.equal(early.shift,null);
    const family=pedigree(group,tick),{lives,summary:s}=family;
    const evidence=transmission(family);
    assert.equal(lives.size,r.population+r.deaths);
    assert.equal(s.births,r.births);
    assert.equal(s.deaths,r.deaths);
    if(expected)assert.equal(s.retained,expected.lines);
    assert.equal(s.original,30);
    assert(s.third&&s.lost&&s.matureMatched);
    for(const a of group){
        if(a.matureBand)assert(a.entryRadius<=a.matureRadius);
        if(a.parent&&a.matureBand)assert(Math.abs(a.entryRadius/a.matureRadius-.65)<1e-6);
    }
    if(rules===10102||rules===101){
        assert.equal(evidence.varying,s.births);
        const child=group.find(r=>r.parent);
        const bad=new Map(lives);
        bad.set(child.id,{...child,mutationKey:child.mutationKey+1});
        assert.throws(()=>transmission({lives:bad}),/Wrong birth draw/);
    }
    results.push({...s,...evidence});
    console.log('PASS 71001 rule',rules,'tick',tick,'births',s.births,'third generation or later',s.third,
        'lost roots',s.lost,'mature matches',s.matureMatched,'verified bias transmissions',evidence.varying);
}
for(const k of Object.keys(states[4]))if(!['rules','bodyHash','ruleHash'].includes(k))
    assert.equal(states[4][k],states[5][k],'Marker changed '+k);
assert.notEqual(states[4].bodyHash,states[5].bodyHash);
const physical=rules=>admissions.filter(r=>r.rules===rules)
    .map(({rules,bias,mutationKey,mutation,...remaining})=>remaining);
assert.deepEqual(physical(10101),physical(10102));
assert.equal(admissions.length,results.reduce((n,r)=>n+r.births+r.founders,0));
write('Legacy.csv',results);

// The first generation-three admission in this short control. Its founder
// need not have entered as a newborn. No selection by reproductive success.
const births=admissions.filter(r=>r.rules===101);
const youngest=births.find(r=>r.gen===3);
const parent=births.find(r=>r.id===youngest.parent);
const founder=births.find(r=>r.id===parent.parent);
assert.equal(founder.gen,1);
write('Family.csv',[founder,parent,youngest]);
