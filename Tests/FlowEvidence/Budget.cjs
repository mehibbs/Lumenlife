'use strict';
const assert=require('node:assert/strict');
const {archive,ticks}=require('../WorkingShore/Tables.cjs');
const {margins,effects}=require('../WorkingShore/Compare.cjs');
const still=100,current=10301,untouched=10302,all=103;
const arms=[still,current,untouched,all];
const comparisons=[[still,current],[still,untouched],[current,untouched],[still,all],[current,all],[untouched,all]];
const field=archive('10.0/Field/Field.csv');
const anchors=archive('10.2/Attempts/States.csv').filter(r=>r.seed===709);

function balance(r){
    const integers=['initial','initialPearls','arrivals','pearlsIn','rejected','offered','singles','pearls',
        'expired','expiredPearls','remaining','remainingPearls','proposals','contacts','stalls','jams',
        'untouched','linked','handled','placed','lightTicks','shallow','depletedCells'];
    for(const k of integers)assert(Number.isSafeInteger(r[k])&&r[k]>=0,k);
    assert.equal(r.arrivals+r.pearlsIn+r.rejected,r.offered,'Incoming supply');
    assert.equal(r.initial+r.arrivals,r.remaining+r.singles+r.expired,'Single stock');
    assert.equal(r.initialPearls+r.pearlsIn,r.remainingPearls+r.pearls+r.expiredPearls,'Pearl stock');
    assert.equal(r.contacts,r.untouched+r.linked+r.handled+r.placed,'Reed classes');
    assert(r.remaining+r.remainingPearls<=320&&r.jams<=r.stalls&&r.stalls<=r.contacts);
    assert(r.contacts<=r.proposals&&r.proposals<=r.shallow&&r.shallow<=r.lightTicks);
    assert(r.depletion>=0&&r.depletion<=.120001*r.singles+.280001*r.pearls,'Excess depletion');
    assert(r.depletedCells<=4*(r.singles+r.pearls));
    assert(r.topEnergy>=0&&r.topEnergy<=r.singleEnergy+1e-6&&r.singleEnergy<=r.food+1e-6);
    assert(r.cost>=r.grip+r.carry&&r.cost>=0);
    if(r.rules===still)assert(!r.proposals);
    if(r.rules===still||r.rules===current)assert(!r.contacts);
    if(r.rules===untouched)assert.equal(r.contacts,r.untouched);
}
function check(states,seeds){
    const expected=new Set();
    for(const seed of seeds)for(const rules of arms)for(const t of ticks)expected.add([seed,rules,t].join('/'));
    assert.equal(expected.size,seeds.length*16);
    for(const r of states){
        const key=[r.seed,r.rules,r.tick].join('/');
        assert(expected.delete(key),'Unexpected or duplicate checkpoint '+key);
        balance(r);
        assert(!r.socialHash&&r.population===30*r.epoch+r.births-r.deaths&&r.bodyTicks>0,key);
        assert(r.firstEmpty<=r.tick&&r.firstSite<=r.tick&&r.effective<=r.lines&&r.lines<=30,key);
        assert(!r.firstEmpty||!r.lines,key);
        if(r.rules!==still)continue;
        const old=r.seed===709?anchors.find(v=>v.tick===r.tick):
            field.find(v=>v.seed===r.seed&&v.rules===still&&v.tick===r.tick);
        for(const k of ['hash','tideHash','socialHash','ruleHash','bodyHash','lightHash','rng',
            'bodyTicks','held','singles','moves','blocked','unresolved'])assert.equal(r[k],old[k],key+' '+k);
        // All historical active counters precede firstSplit. Later fields
        // such as expired and footprints refer to the old mouth probe.
        if(r.seed!==709){
            const keys=Object.keys(old);
            assert(keys.indexOf('firstSplit')>keys.indexOf('energy90'));
            for(const k of keys.slice(0,keys.indexOf('firstSplit')))assert.equal(r[k],old[k],key+' '+k);
        }
    }
    assert.equal(expected.size,0,'Missing checkpoint');
}
function compare(states,first,n){
    const tests=[],means=[];
    const raw=['food','cost','singleEnergy','grip','carry','energy','population','births','deaths','effective',
        'shared','overlapTicks','gifts','arrivals','pearlsIn','expired','depletion','traps','moves','held'];
    const measures=Object.fromEntries(raw.map(k=>[k,r=>r[k]]));
    Object.assign(measures,{
        net:r=>r.food-r.cost,
        foodRate:r=>1600*r.food/r.bodyTicks,
        costRate:r=>1600*r.cost/r.bodyTicks,
        lumeSeconds:r=>r.bodyTicks/16,
        extinctPct:r=>r.firstEmpty?100:0,
        sitePct:r=>r.firstSite?100:0,
        sustainedPct:r=>100*r.turnTicks/r.bodyTicks,
        topEaterPct:r=>r.singleEnergy?100*r.topEnergy/r.singleEnergy:null,
        topCarrierPct:r=>r.held?100*r.topHeld/r.held:null,
        survival60Pct:r=>r.eligible60?100*r.survived60/r.eligible60:null,
        quietSeconds:r=>r.longestQuietTicks/16
    });
    for(const [control,candidate] of comparisons){
        const a=states.filter(r=>r.rules===control),b=states.filter(r=>r.rules===candidate);
        for(const r of margins(a,b,first,n))tests.push({control,candidate,...r,adverse:+(r.gap<0),
            status:r.clear?'clear':r.top<0?'harm':'unresolved'});
        for(const {ordinary,working,...row} of effects(a,b,first,n,measures))
            means.push({control,candidate,...row,reference:ordinary,test:working});
    }
    assert.equal(tests.length,90);
    return {tests,means};
}
function fixtures(){
    const r={rules:all,initial:2,initialPearls:1,arrivals:1,pearlsIn:0,rejected:1,offered:2,singles:1,pearls:1,
        expired:1,expiredPearls:0,remaining:1,remainingPearls:0,proposals:5,contacts:3,stalls:1,jams:0,
        untouched:1,linked:0,handled:1,placed:1,lightTicks:7,shallow:6,depletedCells:6,depletion:.31,
        topEnergy:2,singleEnergy:2,food:8,cost:3,grip:.3,carry:.5};
    balance(r);
    for(const override of [{rules:untouched},{initial:1},{pearls:0},{remaining:2},{rejected:0},
        {topEnergy:4},{depletion:.41},{handled:0},{jams:3}])assert.throws(()=>balance({...r,...override}));
    const history=archive('10.0/Field/Margins.csv',['metric','test','status']);
    for(const [first,n] of [[71001,24],[71025,24],[71001,48]]){
        const actual=margins(field.filter(r=>r.rules===3),field.filter(r=>r.rules===still),first,n);
        assert.deepEqual(actual,history.filter(r=>r.first===first&&r.n===n).map(({adverse,status,...row})=>row));
    }
    console.log('PASS 45 historical preservation rows, stock balance, provenance, cost and depletion controls');
}
if(require.main===module)fixtures();
module.exports={arms,comparisons,balance,check,compare};
