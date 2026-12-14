// Keep every matched start, and count every real wet episode even when
// there is no start on firm land or no support. Avoid a per-tick archive.
'use strict';
const assert=require('node:assert/strict');
const count=(rows,select)=>rows.filter(select).length;
const groupKey=r=>[r.seed,r.rules,+!!r.load].join('/');
const key=r=>[r.seed,r.rules,r.epoch,r.id,r.birth,r.entry].join('/');
function journeys(field,routes){
    const groups=Map.groupBy(routes,groupKey),out=[];
    for(const {seed,rules} of field.filter(v=>v.tick===28800))for(const loaded of [0,1]){
        const data=groups.get([seed,rules,loaded].join('/'))||[];
        const pass=data.filter(r=>r.end===2);
        const stable=pass.filter(r=>!(r.flags&17));
        const row={seed,rules,loaded,entries:data.length,unanchored:count(data,r=>!r.start),
            returns:count(data,r=>r.end===1),passes:pass.length,deaths:count(data,r=>r.end===3),
            limits:count(data,r=>r.end===4),cutoff:count(data,r=>r.end===5),missing:count(data,r=>r.end===6),
            noOrigin:count(data,r=>r.end===7),tide:count(data,r=>r.flags&1),loadChanges:count(data,r=>r.flags&2),
            lost:count(data,r=>r.flags&8),shadeMissing:count(data,r=>r.flags&4),reversed:count(data,r=>r.turn),
            anyRelief:count(data,r=>r.wetRelief),noRelief:count(pass,r=>!r.wetRelief),
            intermittent:count(pass,r=>r.wetRelief&&r.wetRelief<r.wet),
            allWet:count(pass,r=>r.wetRelief===r.wet),stable:stable.length,
            stableAllWet:count(stable,r=>r.wetRelief===r.wet),shadeOnly:count(stable,r=>!r.bearing&&r.shade>0&&!(r.flags&4)),
            spans:count(pass,r=>r.span),guests:count(pass,r=>r.guest)};
        out.push(row);
    }
    return out;
}
function examples(routes){
    // All passages with any wet-centre relief, and the earliest stable
    // shaded passage without bearing in each seed, rule and load class.
    const used=new Set();
    return routes.filter(r=>{
        if(r.end!==2)return false;
        if(r.wetRelief)return true;
        if(r.bearing||r.flags||!r.shade||used.has(groupKey(r)))return false;
        used.add(groupKey(r));return true;
    });
}
function compact(trials){
    const columns=['seed','rules','epoch','entry','id','birth','anchor','start','level','prior','priorTide','hash','tide',
        'x0','y0','contactX','contactY','weight',
        'load','loadBorn','piece','born','revision','grab','joined','maker','peer','peerBorn','peerRevision','peerGrab',
        'peerJoin','peerMaker','baseSpeed','speed','onEnd','onBank','onFlags','onTurn','onSteps','onWet','onRelief',
        'onSpan','onGuest','onCost','onShade','onWear','onSignal','onBearing','onSlip','onDistance','onEnergy0','onEnergy1',
        'offEnd','offBank','offFlags','offTurn','offSteps','offWet','offCost','offShade','offSignal','offBearing',
        'offSlip','offDistance','offEnergy1','motor','surface','rng','supply','benefit'];
    return trials.map(r=>Object.fromEntries(columns.map(k=>[k,r[k]])));
}
const total=(a,k)=>a.reduce((n,r)=>n+r[k],0);
function validate(field,ledger,passages,trials){
    const end=field.filter(r=>r.tick===28800);
    const usable=new Set(end.map(r=>[r.seed,r.rules].join('/')));
    const unique=new Set();
    for(const r of ledger){
        const name=[r.seed,r.rules,r.loaded].join('/');
        assert(!unique.has(name)&&usable.has([r.seed,r.rules].join('/'))&&(r.loaded===0||r.loaded===1));
        unique.add(name);
        assert.equal(r.entries,r.returns+r.passes+r.deaths+r.limits+r.cutoff+r.missing+r.noOrigin);
        assert.equal(r.passes,r.noRelief+r.intermittent+r.allWet);
        assert(r.guests<=r.spans&&r.spans<=r.stableAllWet&&r.stableAllWet<=r.allWet&&r.stable<=r.passes);
    }
    assert.equal(ledger.length,end.length*2);
    for(const rows of [passages,trials]){
        assert.equal(new Set(rows.map(key)).size,rows.length);
        assert(rows.every(r=>usable.has([r.seed,r.rules].join('/'))));
    }
    for(const r of end){
        const same=t=>r.seed===t.seed&&r.rules===t.rules;
        const data=ledger.filter(same),selection=passages.filter(same),sample=trials.filter(same);
        for(const k of ['entries','passes','returns','unanchored','reversed','limits','spans','guests'])
            assert.equal(total(data,k),r[k]);
        assert.equal(total(data,'deaths'),r.routeDeaths);
        assert.equal(total(data,'cutoff'),r.censored);
        assert.equal(total(data,'noRelief'),r.unassisted);
        assert.equal(total(data,'loadChanges'),r.changedLoad);
        assert.equal(data.find(t=>t.loaded).entries,r.loadedStarts);
        assert.equal(r.entries,r.closed);
        assert.equal(r.matched,r.verified);
        assert.equal(sample.length,Math.min(32,r.eligible));assert.equal(sample.length,r.matched);
        assert.equal(count(selection,t=>t.wetRelief),r.partial+r.spans);
        assert.equal(count(selection,t=>t.guest),r.guests);
        for(const j of selection){
            assert(j.end===2&&j.start>0&&j.exitBank>0&&j.start!==j.exitBank&&j.wet>0&&j.wetRelief<=j.wet);
            assert(j.wetRelief||(!j.bearing&&j.shade>0&&!j.flags));
            assert(!j.span||(j.wet===j.wetRelief&&j.piece&&j.peer&&!(j.flags&17)));
        }
        for(const [i,t] of sample.entries()){
            if(i)assert(t.entry>sample[i-1].entry||(t.entry===sample[i-1].entry&&t.id>sample[i-1].id));
            assert(t.entry-t.anchor>0&&t.entry-t.anchor<=96&&t.speed>t.baseSpeed&&t.piece!==t.peer);
            assert(t.weight>0&&t.piece>=1&&t.peer>=1&&t.onCost>=0&&t.offCost>=0);
            assert(t.onRelief>0&&t.onSteps<=96&&t.offSteps<=96&&t.onRelief<=t.onWet);
            if(t.onEnd===2){
                const observed=selection.find(j=>key(j)===key(t));
                assert(observed&&observed.steps===t.onSteps&&observed.cost===t.onCost&&observed.exitBank===t.onBank);
                assert(observed.span===t.onSpan&&observed.guest===t.onGuest&&observed.wetRelief===t.onRelief);
            }
            assert(!t.onGuest||t.onSpan&&t.onRelief===t.onWet);
            const benefit=!t.supply&&!t.onFlags&&!t.offFlags&&t.onGuest&&t.onEnd===2&&t.offEnd===2&&
                t.onBank===t.offBank&&t.onSteps<t.offSteps&&t.onCost<=t.offCost;
            assert.equal(t.benefit,+!!benefit);
        }
    }
}
function rollup(field,ledger,trials,first,n,rules){
    const inBlock=r=>r.seed>=first&&r.seed<first+n&&r.rules===rules;
    const end=field.filter(r=>inBlock(r)&&r.tick===28800);
    assert.equal(end.length,n);
    const rows=ledger.filter(inBlock),paired=trials.filter(inBlock);
    const both=paired.filter(r=>r.onEnd===2&&r.offEnd===2&&r.onBank===r.offBank);
    const tally=(data,cols)=>Object.fromEntries(cols.map(k=>[k,total(data,k)]));
    return {first,n,rules,...tally(end,['actorTicks','loaded','openWater','edge','bearing','recovered','loadedBearing',
        'sharedLoad','transactions','shadeTravel','wetShade','firmShade','entries','unanchored','loadedStarts','passes',
        'unassisted','partial','spans','guests','returns','routeDeaths','limits','censored','reversed','interrupted','eligible']),
        ...tally(rows,['noOrigin','tide','loadChanges','lost','allWet','stable','stableAllWet','shadeOnly']),
        totalWear:+total(end,'totalWear').toFixed(9),matched:paired.length,pairedLoaded:count(paired,r=>r.load),
        sameBank:both.length,earlier:count(both,r=>r.onSteps<r.offSteps),later:count(both,r=>r.onSteps>r.offSteps),
        dearer:count(both,r=>r.onCost>r.offCost),onOnly:count(paired,r=>r.onEnd===2&&r.offEnd!==2),
        offOnly:count(paired,r=>r.offEnd===2&&r.onEnd!==2),different:count(paired,r=>r.onEnd===2&&r.offEnd===2&&r.onBank!==r.offBank),
        motor:count(paired,r=>r.motor),surface:count(paired,r=>r.surface),supply:count(paired,r=>r.supply),
        benefits:count(paired,r=>r.benefit),benefitSeas:new Set(paired.filter(r=>r.benefit).map(r=>r.seed)).size};
}
module.exports={journeys,examples,compact,validate,rollup};
