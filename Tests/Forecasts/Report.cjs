// Each sea gets equal weight. Both ecologies stay separate throughout.
'use strict';
const assert=require('node:assert/strict'),path=require('node:path');
const {root,dir,read,save,paired,mean}=require('../Balance/Stats.cjs');
const phase=process.argv[4],smoke=+process.argv[5],eco=phase==='Ecology',score=phase==='Score';
const arms=eco?['wild','combined','flat','cover']:score?['original']:['original','forecast','duplicate','shuffled','cue'];
const first=phase==='Steer'?71025:71001;
const count=smoke?1:24,groups=eco?[0]:[0,1];
const worlds=read('Worlds.csv');
const reference=read(path.relative(dir,path.join(root,'Notes/Data/9.0/Field/Field.csv')));
const minutes=[2,10,12,30];
const seeds=Array.from({length:count},(_,i)=>first+i);
assert.equal(worlds.length,seeds.length*groups.length*arms.length*minutes.length);
let checks=0;
for(const seed of seeds)for(const social of groups)for(const tick of minutes.map(x=>x*960)){
    const rows=worlds.filter(r=>r.seed===seed&&r.social===social&&r.tick===tick).sort((a,b)=>a.variant-b.variant);
    assert.deepEqual(rows.map(r=>r.variant),arms.map((_,i)=>i));
    const old=reference.find(r=>r.seed===seed&&r.social===social&&r.tick===tick);
    for(const key of Object.keys(old))assert.equal(rows[0][key],old[key],seed+' '+social+' '+tick+' '+key);
    checks++;
    for(const r of rows){
        assert(Object.values(r).every(Number.isFinite));
        assert(r.population===30*r.epoch+r.births-r.deaths&&r.bodyTicks>0&&r.overlapTicks<=tick);
        assert(r.survived60<=r.eligible60&&r.turnTicks<=r.bodyTicks&&(!r.firstEmpty||!r.effective));
        if(phase==='Steer'){
            assert(r.driven<=r.eligible&&r.eligible<=r.observed+r.deaths);
            assert(r.variant?!r.slots&&!r.verified:!r.driven&&r.verified<=r.sampled&&r.sampled<=r.slots);
        }
        if(!eco)continue;
        assert.equal(r.bodyCosts,r.bodyTicks+30*(r.epoch-1));
        assert(r.seen<=r.checks&&r.otherSeen<=r.otherChecks&&r.meanProduct>=0&&r.meanProduct<=1);
        if(r.variant===1)assert.equal(r.totalCharge,r.combinedCost);
        if(r.variant===0||r.variant===3)assert.equal(r.totalCharge,0);
    }
    if(eco){
        for(const k of ['landing','rain','pearlsInRain'])assert.equal(rows[0][k],rows[3][k]);
        if(tick===28800){
            assert.equal(rows[0].otherLights,rows[3].otherLights);
            assert(Math.abs(rows[0].combinedCost/rows[0].bodyCosts-rows[2].totalCharge/rows[2].bodyCosts)<1e-8);
        }
    }
}
console.log('Matched every 9.0 field and hash at',checks,'control checkpoints');
// Upper one-sided exact binomial bound. Pair both discordances as in the social survey.
function upper(k,n){
    if(k===n)return 1;
    let lo=0,hi=1;
    for(let i=0;i<55;i++){
        const p=(lo+hi)/2;
        let term=(1-p)**n,cdf=term;
        for(let j=1;j<=k;j++){
            term*=(n+1-j)*p/((1-p)*j);cdf+=term;
        }
        if(cdf>.0125)lo=p;else hi=p;
    }
    return hi;
}
function contrast(x,y,binary=false){
    assert(x.length&&x.length===y.length);
    const result=paired(y.map((v,i)=>v-x[i]));
    if(binary){
        const {positive:a,negative:b,seeds:n}=result;
        result.lower=100*(1-upper(n-a,n)-upper(b,n));
        result.upper=100*(upper(a,n)-1+upper(n-b,n));
    }
    return {controlMean:mean(x),testMean:mean(y),...result};
}
assert(Math.abs(upper(1,2)-Math.sqrt(1-.0125))<1e-12);
assert(upper(0,24)>.05);
const rates={
    foodRate:r=>1600*r.food/r.bodyTicks,seconds:r=>r.bodyTicks/16,
    survival:r=>r.eligible60?100*r.survived60/r.eligible60:null,
    extinction:r=>100*Number(r.firstEmpty>0),shelter:r=>100*Number(r.firstSite>0),
    turning:r=>100*r.turnTicks/r.bodyTicks,overlap:r=>100*r.overlapTicks/r.tick,
    quiet:r=>r.longestQuietTicks/16,paidRate:r=>16000*r.paid/r.bodyTicks,
    shallowUsage:r=>100*r.shallowTicks/r.bodyCosts,
    shallowVisible:r=>r.checks?100*r.seen/r.checks:null,
    elsewhereVisible:r=>r.otherChecks?100*r.otherSeen/r.otherChecks:null,
    chargeRate:r=>16*r.totalCharge/r.bodyCosts
};
const health=['food','foodRate','seconds','births','deaths','population','generation','effective','survival',
    'extinction','turning','shelter','shared','gifts','pearls','drains','paidRate','overlap','quiet'];
if(eco)health.push('meanProduct','chargeRate','shallowUsage','shallowVisible','elsewhereVisible','rain','otherLights');
const comparisons=eco?[[0,1],[2,1],[0,3]]:[[0,1],[2,1],[3,1],[4,1]];
const effects=[];
for(const social of groups)for(const time of minutes){
    const block=worlds.filter(r=>r.social===social&&r.tick===time*960);
    if(score)continue;
    for(const [a,b] of comparisons){
        const rows=i=>block.filter(r=>r.variant===i).sort((a,b)=>a.seed-b.seed);
        const x=rows(a),y=rows(b);
        for(const metric of health){
            const fn=rates[metric]??(r=>r[metric]);
            if(x.concat(y).some(r=>fn(r)===null))continue;
            const binary=['extinction','shelter'].includes(metric);
            const stats=contrast(x.map(fn),y.map(fn),binary);
            let margin=null;
            if(!a&&[10,30].includes(time)){
                if(['food','seconds','births','effective','shared'].includes(metric)&&stats.controlMean>0)
                    margin=paired(y.map((r,i)=>fn(r)-.9*fn(x[i]))).lower;
                if(metric==='turning')margin=.1-stats.upper;
                if(metric==='extinction')margin=5-stats.upper;
            }
            if(!a&&time===12&&metric==='shelter')margin=5+stats.lower;
            effects.push({social,minutes:time,control:arms[a],test:arms[b],metric,...stats,margin});
        }
    }
}
save('Worlds',worlds);
if(effects.length)save('Effects',effects);
if(!eco)require('./Accuracy.cjs')({score,smoke,groups,seeds,worlds,arms,contrast});
console.log('Checked',phase,smoke?'smoke':'study',seeds.length,'seeds');
