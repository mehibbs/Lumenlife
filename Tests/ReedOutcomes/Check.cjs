'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const {columns,parse,proof,summarise}=require('./Outcomes.cjs');
const {archive,rate,rates,select,csv}=require('./Analyse.cjs');

function fixtures(){
    const seed=71001;
    const base={seed,tick:100,holder:8,reed:4,born:0,light:11,birth:0,generation:1,contenders:1,
        x0:31,y0:22,x1:32,y1:22,seen:1,old2:400,new2:361,radius2:400,gained:1};
    const raw=(...rows)=>[columns,...rows.map(r=>columns.split(',').map(k=>({...base,...r})[k]??0).join(','))].join('\n')+'\n';
    const log='PASS 71001 moves 4 gains 2 losses 1 blocked 4 unresolved 0 world 600 tide 400';
    const expected=proof(log,seed);
    assert.throws(()=>proof(log,71002));
    assert.throws(()=>proof(log+'\n'+log,seed));
    assert.throws(()=>proof(log.slice(0,-3),seed));
    const eaten={eater:8,meal:102,food:12};
    const shifted={tick:101,x0:32,x1:31,gained:0,lost:1,old2:361,new2:400};
    // Same light is paid once after a repeat. Its earlier apparent meal is
    // interrupted on one side and its second comparison on the other side.
    const rows=raw({...eaten,again:101,offEater:9,offMeal:101,offFood:13,contenders:2},
        {...shifted,...eaten,offAgain:103,offEater:8,offMeal:104,offFood:12},
        {tick:200,birth:190,generation:2,eater:8,meal:201,offEater:9,offMeal:296,offFood:7},
        {tick:1391,light:12,seen:0,gained:0,old2:0,new2:0,radius2:0,expiry:1392,offExpiry:1392});
    const {sea,trials,outcomes,lights}=summarise(rows,seed,expected);
    assert.deepEqual([sea.moves,sea.lights,sea.repeatedLights,sea.extraMoves,sea.contested],[4,3,1,1,1]);
    assert.deepEqual([sea.gainLights,sea.lossLights,sea.bothLights],[2,1,1]);
    const [all,first]=trials;
    assert.equal(first.n,3);
    assert.equal(first.losses,0);
    assert.deepEqual([all.seen,all.gains,all.losses,all.ambiguous,all.paired],[3,2,1,2,2]);
    assert.equal(all.gainPaidNext,0); // a recorded meal with zero absorption
    const [on,bothOn,off,bothOff]=outcomes;
    assert.equal(on.holderEnergy,12);
    assert.equal(off.otherEnergy,20);
    assert.deepEqual([bothOn.holderEnergy,bothOn.holderZero,bothOff.otherEnergy,bothOn.expired],[0,1,7,1]);
    assert(!select('test',lights).some(r=>r.found));
    const change=summarise(raw({again:101},{tick:101,x0:32,x1:33,...eaten,offEater:9,offMeal:104,offFood:11}),
        seed,{moves:2,gains:2,losses:0});
    const picks=select('test',change.lights);
    assert(!picks[0].found&&picks[3].priorMoves===1&&picks[3].offEater===9);
    assert.equal(change.trials[0].gainOtherOff,1);
    const empty=summarise(raw(),seed,{moves:0,gains:0,losses:0});
    assert(empty.trials.every(r=>r.n===0&&!r.ambiguous));
    const weighted=rate([{n:1,h:1},{n:9,h:0},{n:0,h:0}],r=>r.h,r=>r.n);
    assert.deepEqual(weighted,{numerator:1,denominator:10,eligibleSeas:2,zeroSeas:1,mean:.5});
    assert.equal(rate([{}],()=>0,()=>0).mean,'');
    assert.equal(parse(raw({gained:0,new2:400,old2:441}),seed)[0].missed,true);
    assert.throws(()=>summarise(rows,seed,{...expected,moves:3}));
    for(const bad of [{seed:71002},{new2:400},{gained:0},{x1:34},{generation:0},{light:0},{born:101},
        {food:4},{meal:100,eater:8},{meal:197,eater:8},{again:198},{old2:NaN},{x1:''},
        {...eaten,again:102},{expiry:195},{seen:0},{contenders:0}]){
        assert.throws(()=>parse(raw(bad),seed),JSON.stringify(bad));
    }
    assert.throws(()=>parse(raw({},{}),seed));
    assert.throws(()=>parse(raw({},shifted),seed)); // missing interruption
    assert.throws(()=>parse(raw({again:101},{...shifted,x0:33}),seed));
    assert.throws(()=>parse(rows.slice(0,-3),seed));
    console.log('PASS strict reach, slot reuse, interrupted pairs, expiry, zero intake, 96 ticks, empty seas and invalid inputs');
}

function validate(data){
    const {Seas,Trials,Meals,Examples}=data;
    assert.equal(Seas.length,48);
    assert.equal(Trials.length,96);
    assert.equal(Meals.length,384);
    assert.equal(Examples.length,10);
    Seas.forEach((r,i)=>{
        assert.equal(r.seed,71001+i);
        assert.equal(r.extraMoves+r.lights,r.moves);
        assert(r.repeatedLights<=r.extraMoves&&r.contestedLights<=r.contested);
        assert(r.gainLights+r.lossLights-r.bothLights<=r.lights);
        assert(/^[0-9a-f]{64}$/.test(r.sha256));
        for(const unit of ['move','first']){
            const t=Trials.find(t=>t.seed===r.seed&&t.unit===unit);
            assert.equal(t.n,unit==='move'?r.moves:r.lights);
            assert.equal(t.seen,t.misses+t.gains+t.losses+t.bothIn);
            assert.equal(t.n,t.ambiguous+t.paired);
            assert(t.cleanGains<=t.gains&&t.gainPaidNext<=t.gainPaidOn&&t.gainPaidOn<=t.cleanGains);
            assert(t.cleanLosses<=t.losses&&t.lossPaidNextOff<=t.lossPaidOff&&t.lossPaidOff<=t.cleanLosses);
            assert(t.gainOtherOff<=t.gainOnOnly&&t.gainOnOnly<=t.gainPaidOn);
            assert(t.lossOtherOn<=t.lossOffOnly&&t.lossOffOnly<=t.lossPaidOff);
            for(const arm of ['on','off'])for(const basis of ['arm','pair']){
                const m=Meals.find(m=>m.seed===r.seed&&m.unit===unit&&m.arm===arm&&m.basis===basis);
                assert.equal(m.eligible,basis==='arm'?t.n-t[arm+'Interrupted']:t.paired);
                assert.equal(m.eligible,m.holderPaid+m.holderZero+m.otherPaid+m.otherZero+m.expired+m.noMeal);
                if(basis==='pair')assert.equal(m.holderPaid,t.earlier+t.sameTick+t.later+
                    (arm==='on'?t.holderOnOnly:t.holderOffOnly));
            }
        }
    });
    assert.equal(csv(data.Rates),csv(rates(Seas,Trials,Meals)),'Recompute sea-weighted rates');
    assert(Examples[0].seed===709&&Examples[0].tick===10869&&Examples[0].holder===107);
    for(const r of Examples.filter(r=>r.found)){
        assert(r.cohort==='example'||(r.cohort==='development'?r.seed<=71024:r.seed>=71025));
        if(['gain','recipient','replay'].includes(r.kind))
            assert(r.before>=r.radius&&r.after<r.radius&&r.onEater===r.holder&&r.onDelay===1&&r.onIntake>0);
        if(r.kind==='recipient')assert(r.offEater!==r.holder&&r.offIntake>0);
        else if(r.kind==='replay')assert(r.seed===71028&&r.tick===23838&&r.priorMoves===3&&!r.offEater);
        else assert.equal(r.priorMoves,0);
        if(r.kind==='loss')assert(r.before<r.radius&&r.after>=r.radius&&r.offEater===r.holder&&r.offDelay===1&&r.offIntake>0);
        if(r.kind==='miss')assert(r.before>r.after&&r.after>=r.radius&&r.after<=r.radius+1);
    }
    console.log('PASS 48 sea totals, first moves, arm and paired outcomes, weighted rates and examples');
}

fixtures();
if(process.argv[2]!=='--fixtures'){
    const data={};
    for(const name of ['Seas','Trials','Meals','Rates','Examples']){
        const file=path.join(process.argv[2]??archive,name+'.csv');
        const [header,...rows]=fs.readFileSync(file,'utf8').trimEnd().split(/\r?\n/);
        const fields=header.split(',');
        data[name]=rows.map(line=>{
            const parts=line.split(',');
            assert.equal(fields.length,parts.length);
            return Object.fromEntries(fields.map((k,i)=>[k,parts[i]!==''&&Number.isFinite(+parts[i])?+parts[i]:parts[i]]));
        });
    }
    validate(data);
}
