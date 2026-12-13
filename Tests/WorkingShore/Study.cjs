// Rebuild all field summaries from the cumulative per-sea records.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const {rows,write,ticks}=require('./Tables.cjs');
const {check}=require('./Gate.cjs');
const {margins,effects}=require('./Compare.cjs');
const archive=path.join(__dirname,'../../Notes/Data/10.0/Field');
const verify=process.argv[2]==='Check';
const field=[...rows(verify?path.join(archive,'Field.csv'):'Field.csv')];
check(field,71048);
const wild=field.filter(r=>r.rules===3),working=field.filter(r=>r.rules===100);
if(verify){
    const pilot=[...rows(path.join(archive,'Pilot.csv'))];
    assert.equal(pilot.length,16);
    for(const [i,p] of pilot.entries()){
        assert.equal(p.seed,71001+Math.floor(i/4));
        assert.equal(p.scale,[0,2,4,7][i%4]);
        const r=wild.find(v=>v.seed===p.seed&&v.tick===28800);
        for(const k of ['tick','hash','tideHash','socialHash'])assert.equal(p[k],r[k]);
        assert.equal(p.hauls,r.held);
        assert.equal(p.nearPairs,p.misses+p.touches);
        assert.equal(p.touches,p.entries+p.overlaps);
        assert.equal(p.distinctLights,p.owner+p.other+p.expired+p.uneaten+p.censored+p.unknown);
    }
}
const measures=['food','singleEnergy','cost','signalCost','gripCost','loadCost','energy',
    'births','deaths','population','lines','effective','emptyTicks','overlapTicks','gifts','giftEnergy',
    'decisions','grips','placements','shared','held','peakHeld','singles','zeroMeals'];
const read=Object.fromEntries(measures.map(k=>[k,r=>r[k]]));
Object.assign(read,{
    lumeSeconds:r=>r.bodyTicks/16,
    foodRate:r=>1600*r.food/r.bodyTicks,
    costRate:r=>1600*r.cost/r.bodyTicks,
    giftRate:r=>1600*r.gifts/r.bodyTicks,
    extinctPct:r=>r.firstEmpty?100:0,
    sitePct:r=>r.firstSite?100:0,
    sustainedPct:r=>100*r.turnTicks/r.bodyTicks,
    survival60Pct:r=>r.eligible60?100*r.survived60/r.eligible60:null,
    topCarrierPct:r=>r.held?100*r.topHeld/r.held:null,
    quietSeconds:r=>r.longestQuietTicks/16,
    energyPerLife:r=>r.energy/(r.population+r.deaths)
});
for(const key of ['energy10','energy50','energy90'])read[key]=r=>r.population?r[key]:null;
function counts(first,n,tick){
    const set=working.filter(r=>r.seed>=first&&r.seed<first+n&&r.tick===tick);
    assert.equal(set.length,n);
    const count=f=>set.filter(f).length;
    const row={first,n,minutes:tick/960,withMoves:count(r=>r.moves),withGain:count(r=>r.gain),
        withLoss:count(r=>r.loss),moreGains:count(r=>r.gain>r.loss),moreLosses:count(r=>r.loss>r.gain)};
    for(const k of ['held','moves','lights','contested','blocked','unresolved','footprints',
        'gain','loss','both','neither','expired','absent','newEra','censored'])
        row[k]=set.reduce((total,r)=>total+r[k],0);
    row.checked=row.gain+row.loss+row.both+row.neither;
    for(const k of ['gain','loss']){
        row[k+'PerSea']=+(row[k]/n).toFixed(8);
        row[k+'Per1000Moves']=row.moves?+(1000*row[k]/row.moves).toFixed(8):null;
        row[k+'MeanPer1000Moves']=row.withMoves===n?
            +(set.reduce((v,r)=>v+1000*r[k]/r.moves,0)/n).toFixed(8):null;
    }
    return row;
}
const all=[],estimates=[],motion=[];
for(const [first,n] of [[71001,24],[71025,24],[71001,48]]){
    const batch=margins(wild,working,first,n);
    assert.equal(batch.length,15);
    for(const row of batch){
        const status=row.clear?'clear':row.top<0?'harm':'unresolved';
        all.push({...row,adverse:+(row.gap<0),status});
    }
    estimates.push(...effects(wild,working,first,n,read));
    for(const tick of ticks)motion.push(counts(first,n,tick));
    console.log(first,n,'pairs',batch.filter(r=>r.clear).length+'/15 clear,',
        batch.filter(r=>r.top<0).length,'beyond limit,',batch.filter(r=>r.gap<0).length,'adverse estimates');
}
for(const [file,table] of [['Margins.csv',all],['Effects.csv',estimates],['Motion.csv',motion]]){
    write(file,table);
    if(verify){
        const saved=fs.readFileSync(path.join(archive,file),'utf8').replaceAll('\r\n','\n');
        assert(saved===fs.readFileSync(file,'utf8'),file+' differs from archive');
    }
}
console.log('PASS 48 paired seas, 384 checkpoints and 45 preservation checks'+(verify?', archived summaries reproduced':''));
