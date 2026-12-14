'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {rows,ticks,write,archive}=require('../WorkingShore/Tables.cjs');
const {effects}=require('../WorkingShore/Compare.cjs');
const {arms,blocks,contrasts,compare}=require('./Safety.cjs');
const {directional}=require('./Selection.cjs');
const check=process.argv[2]==='Check';
const source=path.join(__dirname,'../../Notes/Data/10.1/Field');
const load=file=>[...rows(path.join(check?source:'.',file+'.csv'))];
const world=load('Field'),births=load('Births'),divergence=load('Divergence');
const prior=archive('10.0/Field/Field.csv');
const record=r=>[r.seed,r.rules,r.tick].join('/');
const families=new Map(births.map(r=>[record(r),r]));
assert.equal(world.length,960);
assert.equal(births.length,world.length);
assert.equal(families.size,world.length);
assert.equal(divergence.length,480);
for(const r of world){
    const f=families.get(record(r));
    assert.equal(f.end,r.tick);
    assert.equal(f.births,r.births);
    assert.equal(f.deaths,r.deaths);
    assert.equal(f.retained,r.lines);
    assert.equal(f.original,30);
    assert.equal(f.lost+f.retained,30);
    assert.equal(f.founders+f.births-f.deaths,r.population);
    assert.equal(f.mature+f.diedYoung+f.enteredLate+f.censored,r.population+r.deaths);
    assert(f.dyads===r.births&&f.third<=f.dyads&&f.matureMatched<=f.dyads&&f.matureTriple<=f.third);
    assert(f.informative+f.excluded===f.eligible120&&f.survived120<=f.eligible120);
    assert.equal(f.shiftValid,+(f.children>0));
    if(!f.shiftValid)assert.equal(f.shift,0);
    assert.equal(f.varying,[101,10102].includes(r.rules)?f.births:0);
    assert(f.changed<=f.varying&&f.reflected<=f.changed);
    assert(r.picked<=r.ready&&r.ready<=r.freeTicks&&r.nonfront<=r.held);
    assert(r.noPush<=r.held&&r.nonfrontMoves<=r.moves&&r.unbound<=r.freeSamples);
    if(r.rules>100)assert.equal(r.water+r.mixed+r.land,r.held);
    if(r.rules===10101){
        const other=world.find(v=>v.seed===r.seed&&v.rules===10102&&v.tick===r.tick);
        for(const k of Object.keys(r))if(!['rules','ruleHash','bodyHash'].includes(k))assert.equal(r[k],other[k],k);
    }
}
for(let seed=71001;seed<=71048;seed++){
    for(const [i,control] of arms.entries())for(const candidate of arms.slice(i+1)){
        const p=divergence.find(r=>r.seed===seed&&r.control===control&&r.candidate===candidate);
        assert(p&&p.firstSplit<=28800&&p.firstDraw<=28800);
        if(control===10101&&candidate===10102)assert(!p.firstSplit&&!p.firstDraw);
        if(control===3&&candidate===100){
            const r=prior.find(r=>r.seed===seed&&r.rules===100&&r.tick===28800);
            assert.equal(p.firstSplit,r.firstSplit);
            assert.equal(p.firstDraw,r.firstDraw);
        }
    }
}
const summaries=births.map(r=>({...r,shift:r.shiftValid?r.shift:null}));
const trend=directional(summaries);
const margins=[],estimated=[],activity=[];
const sum=(data,k)=>data.reduce((n,r)=>n+r[k],0);
function activityRow(first,n,rules,tick,data){
    const a=data.filter(r=>r.rules===rules&&r.tick===tick);
    assert.equal(a.length,n);
    const f=a.map(r=>families.get(record(r)));
    const out={first,n,rules,minutes:tick/960};
    for(const k of ['held','nonfront','water','mixed','land','ready','picked','noPush','moves','lights','nonfrontMoves',
        'blocked','unresolved','contested','gain','loss','both','neither','expired','absent','newEra','censored'])
        out[k]=sum(a,k);
    for(const k of ['births','third','birthMatched','matureMatched','matureTriple','lost','retained','diedYoung',
        'varying','changed','reflected','eligible120','children120','survived120','informative','children'])
        out[k]=sum(f,k);
    for(const k of ['moves','gain','loss']){
        out[k+'Seas']=a.filter(r=>r[k]).length;
        out[k+'PerSea']=+(out[k]/n).toFixed(8);
        if(k!=='moves'){
            out[k+'Per1000Moves']=out.moves?+(1000*out[k]/out.moves).toFixed(8):null;
            out[k+'MeanPer1000Moves']=out.movesSeas===n?
                +(a.reduce((v,r)=>v+1000*r[k]/r.moves,0)/n).toFixed(8):null;
        }
    }
    return out;
}
const metrics=['food','singleEnergy','cost','energy','population','births','deaths','lines','effective',
    'emptyTicks','overlapTicks','shared','gifts','held','grips','placements','gripCost','loadCost',
    'moves','lights','gain','loss','ready','picked'];
const values=Object.fromEntries(metrics.map(k=>[k,r=>r[k]]));
Object.assign(values,{
    foodRate:r=>1600*r.food/r.bodyTicks,
    costRate:r=>1600*r.cost/r.bodyTicks,
    lumeSeconds:r=>r.bodyTicks/16,
    quietSeconds:r=>r.longestQuietTicks/16,
    sitePct:r=>r.firstSite?100:0,
    extinctPct:r=>r.firstEmpty?100:0,
    sustainedPct:r=>100*r.turnTicks/r.bodyTicks,
    survival60Pct:r=>r.eligible60?100*r.survived60/r.eligible60:null,
    energyPerLife:r=>r.energy/(r.population+r.deaths),
    topCarrierPct:r=>r.held?100*r.topHeld/r.held:null,
    pickedPct:r=>r.ready?100*r.picked/r.ready:null,
    childrenPer120:r=>{
        const f=families.get(record(r));
        return f.eligible120?f.children120/f.eligible120:null;
    }
});
for(const k of ['energy10','energy50','energy90'])values[k]=r=>r.population?r[k]:null;
for(const [first,n] of blocks){
    const group=world.filter(r=>r.seed>=first&&r.seed<first+n);
    const tests=compare(group,first,n);
    margins.push(...tests);
    for(const tick of ticks)for(const rules of arms)activity.push(activityRow(first,n,rules,tick,group));
    for(const [control,candidate] of contrasts){
        const selected=tests.filter(r=>r.control===control&&r.candidate===candidate);
        assert.equal(selected.length,15);
        console.log(first,n,control,'to',candidate,selected.filter(r=>r.clear).length,'clear,',
            selected.filter(r=>r.status==='harm').length,'harm,',selected.filter(r=>r.adverse).length,'adverse estimates');
        const x=group.filter(r=>r.rules===control),y=group.filter(r=>r.rules===candidate);
        const read={...values};
        if(control>100){
            for(const k of ['nonfront','propulsion','load','slip','tilt'])read[k+'PerHeld']=r=>r.held?r[k]/r.held:null;
            read.freeTiltPerSample=r=>r.freeSamples?r.freeTilt/r.freeSamples:null;
        }
        for(const {ordinary,working,...row} of effects(x,y,first,n,read))
            estimated.push({control,candidate,...row,reference:ordinary,test:working});
    }
}
assert.equal(margins.length,405);
for(const [file,data] of Object.entries({Margins:margins,Effects:estimated,Activity:activity,Selection:trend.estimates})){
    const name=file+'.csv';
    write(name,data);
    if(check){
        const expected=fs.readFileSync(path.join(source,name),'utf8').replaceAll('\r\n','\n');
        assert.equal(fs.readFileSync(name,'utf8')===expected,true,name+' differs from archive');
    }
}
console.log('PASS 960 checkpoints, 405 margins, directional diagnostic',trend.direction);
