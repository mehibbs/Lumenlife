'use strict';
const path=require('node:path'),assert=require('node:assert/strict');
const {root,dir,read,save,mean,sum,paired}=require('./Stats.cjs');
const baseline=read(path.relative(dir,path.join(root,'Notes/Data/7.0/Wild.csv')));
const checks=[],pairs=[],estimates=[],windows=[];
function timeBands(seed,rows,seconds,study){
    const first=rows.filter(r=>r.tick<=11520),later=rows.filter(r=>r.tick>11520);
    const net=r=>r.food-r.omitFood;
    windows.push({seed,study,seconds,early:first.length,later:later.length,
        earlyFood:first.length?mean(first,net):null,laterFood:later.length?mean(later,net):null});
}
for(let seed=71001;seed<=71048;seed++)timeBands(seed,read('buds-'+seed+'.csv'),30,'pilot');
for(let seed=70001;seed<=70064;seed++){
    if(seed===70025||seed===70063)continue;
    const past=baseline.find(x=>x.seed===seed);
    const both=read('followChecks-'+seed+'.csv');
    const [c,end]=both;
    assert(both.length===2&&end.seed===seed&&end.tick===57600&&end.n===30*end.epoch+end.births-end.deaths);
    for(const k of ['seed','tick','hash','tideHash','births','deaths','epoch'])assert.equal(c[k],past[k]);
    assert.equal(c.n,past.population);
    const rows=read('follow-'+seed+'.csv');
    const early=rows.filter(x=>x.seconds===30),late=rows.filter(x=>x.seconds===120);
    assert.deepEqual(early.map(x=>[x.tick,x.id]),late.map(x=>[x.tick,x.id]));
    assert.equal(rows.length,2*early.length);
    assert.equal(new Set(early.map(x=>Math.floor((x.tick-1)/960))).size,early.length);
    for(const record of both)checks.push({...record,sampled:early.filter(r=>r.tick<=record.tick).length});
    for(const all of [early,late]){
      const seconds=all===early?30:120;
      timeBands(seed,all,seconds,'follow');
      for(const minutes of [12,60]){
        const group=all.filter(r=>r.tick<=minutes*960);
        for(const [outcome,k] of [['food','food'],['energy','energy'],['survival','alive'],['offspring','buds']]){
            const v='omit'+k[0].toUpperCase()+k.slice(1);
            pairs.push({seed,minutes,seconds,outcome,n:group.length,observed:sum(group,x=>x[k]),
                alternative:sum(group,x=>x[v]),higher:sum(group,x=>x[k]>x[v]),lower:sum(group,x=>x[k]<x[v])});
        }
      }
    }
}
assert.equal(checks.length,124);
for(const group of Object.values(Object.groupBy(pairs,x=>x.minutes+'/'+x.seconds+'/'+x.outcome))){
    const {minutes,seconds,outcome}=group[0],usable=group.filter(x=>x.n);
    estimates.push({minutes,seconds,outcome,n:sum(group,x=>x.n),observed:mean(usable,x=>x.observed/x.n),
        alternative:mean(usable,x=>x.alternative/x.n),...paired(usable.map(x=>(x.observed-x.alternative)/x.n))});
}
save('FollowChecks',checks);save('FollowPairs',pairs);save('Follow',estimates);
const bands=[];
for(const group of Object.values(Object.groupBy(windows,x=>x.study+'/'+x.seconds))){
    const {study,seconds}=group[0],usable=group.filter(x=>x.early&&x.later);
    bands.push({study,seconds,early:mean(usable,x=>x.earlyFood),later:mean(usable,x=>x.laterFood),
        ...paired(usable.map(x=>x.laterFood-x.earlyFood))});
}
save('BirthWindows',windows);save('TimingContrast',bands);
console.log('Verified '+checks.length+' checkpoints in the separate follow-up.');
