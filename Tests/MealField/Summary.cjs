'use strict';
const assert = require('node:assert/strict');
const {index} = require('../BlueprintField/Tables.cjs');
const {blocks,stops,avg,round} = require('./Margins.cjs');
const {sum,count} = require('./Trace.cjs');

// These are horizon summaries. No final-life decision is carried backwards
// to an earlier stop. Event rates retain their actual denominators.
function atStop(data,coverage) {
    const budget = index(data.budget,['seed','arm','tick','source']);
    const view = index(data.exposure,['seed','arm','tick']);
    const people = index(coverage,['seed','tick']);
    return data.audit.map(r => {
        const {seed,tick} = r;
        const a = budget(seed,2,tick,17), b = budget(seed,2,tick,439);
        const e = view(seed,2,tick);
        const h = people(seed,tick);
        assert.equal(h.lives,r.serial);
        assert.equal(h.buds,r.births);
        assert.equal(h.dead,r.deaths);
        assert.equal(h.chains,r.chains);
        assert(h.noMeal<=h.noPaid && h.noPaid+h.bothPaid<=h.lives);
        assert(h.eligible120>=h.survived120 && h.eligible120<=h.buds);
        const arrivals=a.arrivals+b.arrivals;
        const gain=a.positive+b.positive, loss=a.negative+b.negative;
        const pushed=a.ateMoved+b.ateMoved;
        const diff=r.singleEnergy-(a.neutral+b.neutral);
        return {seed,tick,arrivals,flecks:a.arrivals,grains:b.arrivals,
            incomingA:(9*a.arrivals+b.arrivals)/10,incomingB:(a.arrivals+9*b.arrivals)/10,
            decisions:e.decisions,absent:e.absent,both:e.both,outsideBoth:e.outsideBoth,
            availableA:e.availableA,availableB:e.availableB,enteredA:e.enteredA,enteredB:e.enteredB,
            sensedA:e.sensedA,sensedB:e.sensedB,overridden:e.overriddenA+e.overriddenB,
            meals:r.singles,paidA:a.eaten-a.zero,paidB:b.eaten-b.zero,gain,loss,tie:a.same+b.same,
            capped:a.capped+b.capped,masked:a.masked+b.masked,zero:r.zeroMeals,pushed,
            earlierEra:a.earlierEra+b.earlierEra,gross:a.gross+b.gross,delta:round(diff),
            food:r.food,cost:r.cost,movement:r.movement,signal:r.signalCost,
            lives:h.lives,noMeal:h.noMeal,bothPaid:h.bothPaid,noPaid:h.noPaid,
            bothDirections:h.bothDirections,nonzero:h.nonzero,chains:h.chains,
            firstEmpty:r.firstEmpty,overlap:r.overlapTicks};
    });
}
function aggregate(perSea) {
    const rows=[];
    for (const [first,n] of blocks) for (const tick of stops) {
        const seas=perSea.filter(r => r.tick===tick && r.seed>=first && r.seed<first+n);
        assert.equal(seas.length,n);
        const mean=key => round(avg(seas.map(row => row[key])));
        const sufficient=key => count(seas,row => row[key]>0);
        const rate=(k,d) => {
            const eligible=seas.filter(row => row[d]>0);
            return eligible.length ? round(100*avg(eligible.map(row => row[k]/row[d]))) : null;
        };
        rows.push({first,n,tick,lives:sum(seas,'lives'),arrivals:sum(seas,'arrivals'),
            supplySeas:sufficient('arrivals'),meanFleckPct:rate('flecks','arrivals'),
            decisions:sum(seas,'decisions'),decisionSeas:sufficient('decisions'),
            meanBothPct:rate('both','decisions'),meanNeitherPct:rate('absent','decisions'),
            meanBothOutsidePct:rate('outsideBoth','decisions'),meanReplacedPct:rate('overridden','decisions'),
            meals:sum(seas,'meals'),mealSeas:sufficient('meals'),paidA:sum(seas,'paidA'),paidB:sum(seas,'paidB'),
            gain:sum(seas,'gain'),loss:sum(seas,'loss'),tie:sum(seas,'tie'),zero:sum(seas,'zero'),
            capped:sum(seas,'capped'),masked:sum(seas,'masked'),earlierEra:sum(seas,'earlierEra'),
            pushed:sum(seas,'pushed'),meanGainPct:rate('gain','meals'),meanLossPct:rate('loss','meals'),
            bothSeas:count(seas,row => row.gain && row.loss),
            bothWithinLifeSeas:sufficient('bothDirections'),nonzero:sum(seas,'nonzero'),
            chains:sum(seas,'chains'),chainSeas:sufficient('chains'),emptySeas:sufficient('firstEmpty'),
            noMeal:sum(seas,'noMeal'),noPaid:sum(seas,'noPaid'),bothPaid:sum(seas,'bothPaid'),
            overlapSeas:sufficient('overlap'),meanGross:mean('gross'),meanMealDelta:mean('delta'),
            meanFood:mean('food'),meanMovement:mean('movement'),meanSignal:mean('signal'),meanCost:mean('cost')});
    }
    return rows;
}

function examples(seed,{lives,items,meals}) {
    const choices = {
        positive:m => m.direction>0,negative:m => m.direction<0,tied:m => !m.direction,
        capHidChange:m => m.ordinary!==m.offered && !m.direction,
        full:m => !m.absorbed,pushed:m => m.pushes,previousEra:m => m.created<m.era,
    };
    const rows=[];
    for (const [reason,test] of Object.entries(choices)) {
        const m=meals.find(test);
        if (!m) continue;
        const p=items[m.number-1], a=lives[m.id-1];
        rows.push({seed,reason, ...m,parent:a.parent,origin:a.origin,slot:p.slot,born:p.born,
            generation:p.generation,originX:p.originX,originY:p.originY,profile:p.profile});
    }
    return rows;
}
function firstFamily(seed,lives) {
    const child=lives.find(a => a.links>=2);
    if (!child) return [];
    const parent=lives[child.parent-1], elder=lives[parent.parent-1];
    return [elder,parent,child].map(({id,era,entry,birth,death,parent,root,origin,units,links}) =>
        ({seed,id,era,entry,birth,death,parent,root,origin,units,links}));
}
function audience(seed,lives) {
    return {seed,lives:lives.length,decisions:sum(lives,'decisions'),
        noDecision:count(lives,a => !a.decisions),noneInRange:count(lives,a => !a.any),
        bothInRange:count(lives,a => a.both),noSolitarySignal:count(lives,a => !a.sawA && !a.sawB),
        bothSignals:count(lives,a => a.sawA && a.sawB),
        noPaid:count(lives,a => !a.paidA && !a.paidB),bothPaid:count(lives,a => a.paidA && a.paidB),
        gainLoss:count(lives,a => a.gained && a.lost),
        deadNonzero:count(lives,a => a.units && a.death),
        aliveNonzero:count(lives,a => a.units && !a.death)};
}
module.exports = {atStop,aggregate,examples,firstFamily,audience};
