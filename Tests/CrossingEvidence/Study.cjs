'use strict';
const assert=require('node:assert/strict');
const {rows,write,ticks}=require('../WorkingShore/Tables.cjs');
const {rules,pairs,check,compare,blocks}=require('./Ecology.cjs');
const last=Number(process.argv[2]||71004);
assert([709,71024,71048].includes(last)||last>=71001&&last<=71004);
const seeds=[709,...Array.from({length:Math.max(0,last-71000)},(_,i)=>71001+i)];
const field=[],journeys=[],tests=[],splits=[];
const count=(arr,f)=>arr.filter(f).length;
const routeKey=r=>[r.seed,r.rules,r.epoch,r.id,r.birth,r.entry].join('/');
for(const seed of seeds){
    const states=new Map();
    for(const rule of rules){
        const read=type=>[...rows([seed,rule,type].join('-')+'.csv')];
        const world=read('Field'),observations=read('Counts'),route=read('Routes'),trial=read('Pairs');
        assert(world.length===4&&observations.length===4);
        states.set(rule,read('Drift'));
        for(const [i,r] of observations.entries()){
            const w=world[i];
            for(const item of [r,w])assert(item.seed===seed&&item.rules===rule&&item.tick===ticks[i]);
            assert(Math.abs(w.cost-w.signalCost-r.debit)<1e-5);
            assert(r.closed<=r.entries&&r.recovered<=r.bearing&&r.bearing<=r.edge);
            assert(r.passes===r.unassisted+r.partial+r.spans&&r.guests<=r.spans);
            assert(r.matched===Math.min(32,r.eligible)&&r.verified<=r.matched);
            assert.equal(count(route,j=>j.entry<=r.tick),r.entries);
            assert.equal(count(route,j=>j.last<=r.tick),r.closed);
            assert.equal(count(route,j=>j.end===2&&j.last<=r.tick),r.passes);
            assert.equal(count(route,j=>j.end===1&&j.last<=r.tick),r.returns);
            if(rule===100||rule===103)assert(!r.bearing&&!r.recovered&&!r.wear&&!r.matched);
            const {deaths:routeDeaths,...other}=r;
            const overlap=Object.keys(other).filter(k=>k in w);
            assert.deepEqual(overlap,['seed','rules','tick']);
            field.push({...w,...other,routeDeaths});
        }
        const end=observations.at(-1);
        assert(end.entries===end.closed&&end.matched===end.verified&&end.matched===trial.length);
        const indexed=new Map(route.map(j=>[routeKey(j),j]));
        assert.equal(indexed.size,route.length);
        for(const j of route){
            assert(j.seed===seed&&j.rules===rule&&j.last>=j.entry&&j.last-j.entry<96);
            if(j.span)assert(j.wet>0&&j.wet===j.wetRelief&&j.piece>0&&j.peer>j.piece&&j.end===2);
            if(j.end===2)assert(j.exitBank&&j.start&&j.exitBank!==j.start);
            if(j.end===1)assert(j.exitBank===j.start);
            assert(!j.guest||j.span);
        }
        for(const r of trial){
            const j=indexed.get(routeKey(r));
            assert(j&&r.onEnd===j.end&&r.onSteps===j.steps&&r.onCost===j.cost&&r.onSpan===j.span);
            assert(!r.offRelief&&!r.offWear);
            assert.equal(r.benefit,+!!(!r.supply&&!r.onFlags&&!r.offFlags&&r.onGuest&&r.onEnd===2&&
                r.offEnd===2&&r.offBank===r.onBank&&r.onSteps<r.offSteps&&r.onCost<=r.offCost));
        }
        journeys.push(...route);tests.push(...trial);
        if(seed===last)console.log(seed,rule,end.entries,'wet starts,',end.passes,'passages,',end.bearing,
            'bearing ticks,',end.eligible,'eligible entries,',end.spans,'supported,',count(trial,r=>r.benefit),'gains');
    }
    for(const [control,candidate] of pairs){
        const a=states.get(control),b=states.get(candidate);
        assert(a.length===28800&&b.length===28800&&a.every((r,i)=>r.tick===i+1&&b[i].tick===r.tick));
        const diff=k=>a.findIndex((r,i)=>r[k]!==b[i][k])+1;
        splits.push({seed,control,candidate,travel:diff('travel'),materials:diff('materials'),rng:diff('rng')});
    }
}
check(field,seeds);
write('Field.csv',field);write('Differences.csv',splits);
if(last<=71004)write('Routes.csv',journeys);
if(tests.length)write('Pairs.csv',tests);
if(last===71004)write('PilotMargins.csv',compare(field,71001,4).tests);
if(last>=71024){
    const results=blocks.filter(([first,n])=>first+n-1<=last).map(([first,n])=>compare(field,first,n));
    write('Margins.csv',results.flatMap(r=>r.tests));
    write('Allocation.csv',results.flatMap(r=>r.means).filter(r=>r.minutes===30));
}
console.log('PASS',field.length,'checkpoints,',journeys.length,'journeys,',tests.length,'matched replays');
