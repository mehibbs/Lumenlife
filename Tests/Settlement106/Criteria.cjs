'use strict';
const assert=require('node:assert/strict');
const {observe}=require('../Districts/Routes.cjs');
const {connections}=require('../Districts/Evidence.cjs');
const {sum,check}=require('../Continuity9/Census.cjs');
const {vacancy,residency}=require('../Continuity9/Sites.cjs');
const {data,prior,copies,windowTicks,minimum}=require('./Select.cjs');
const durations=[30,60,120];
const unknown='unknown';
const local=(r,p)=>r.seed===p.seed&&r.social===p.social&&r.epoch===p.epoch;
const both=(observed,a,b)=>observed?+(a&&b):unknown;

function locations(){
    const visits=prior('Use'),controls=prior('Opportunity'),result=[];
    for(const w of data.groups){
        const map=observe(w);
        for(const site of w.sites){
            const here=r=>local(r,w)&&r.site===site.site;
            const p=data.locations.find(here);
            const history=w.stays.filter(here),use=visits.filter(here),people=[];
            const kept=map.districts.find(d=>d.site===p.site);
            const shade=w.uses.some(v=>here(v)&&v.tick<=p.enrol&&v.kind==='guestShade');
            if(kept)assert.equal(shade,kept.service==='shade');
            for(const v of history)people[v.id]=v;
            const residents=residency(people,use,history);
            check(residents,p,'residents generations');
            const benefit=use.find(v=>p.allDead>0&&v.placed>Math.max(p.allDead,p.enrol)&&
                (v.repair&&(v.continuous||v.originalLink)||v.replacement));
            assert.equal(benefit?.tick??0,p.firstRenewed);
            const ready=residents.second&&benefit?Math.max(residents.second,benefit.tick):0;
            assert.equal(ready,p.ready);
            const gaps=vacancy(history,w.end);
            const gap=ready?Math.max(0,...gaps.map(v=>Math.min(v.to,ready)-v.from+1)):0;
            const [f,a,b]=controls.filter(here),[on,unworked,none]=copies.filter(here);
            assert(f.ticks===on.ticks&&a.balanced+b.balanced===p.tight);
            for(const c of [a,b])assert.equal(c.balanced,+(c.matched&&c.n===f.n&&c.pearls===f.pearls&&
                Math.abs(c.traffic-f.traffic)<=240&&Math.abs(c.food-f.food)<=1));
            const natural=both(a.balanced&&b.balanced,f.ticks>a.ticks,f.ticks>b.ticks);
            const fixed=both([on,unworked,none].every(c=>c.matched&&c.end-c.enrol===windowTicks),
                on.ticks>unworked.ticks,on.ticks>none.ticks);
            assert.equal(+(fixed===1),p.equalInput);
            const row={seed:w.seed,social:w.social,epoch:w.epoch,site:p.site,kept:+!!kept,enrol:p.enrol,
                shade:+shade,makers:p.makers,allDead:p.allDead,firstRenewed:p.firstRenewed,
                residents:p.residents,generations:p.generations,second:residents.second,ready,
                gapThroughEvidence:ready?gap:unknown,shadeControl:a.balanced,foodControl:b.balanced,natural,fixed};
            for(const sec of durations){
                const continuous=+(ready>0&&gap<=16*sec);
                assert.equal(continuous,p['gap'+sec]);
                const passed=+(continuous&&p.cleanScreen&&natural===1&&fixed===1);
                row['ready'+sec]=continuous;
                row['settlement'+sec]=passed;
                // Only shade has a verified guest-use definition in these
                // histories, so its renewal and controls stay unchanged.
                row['service'+sec]=+(shade&&passed);
            }
            assert.equal(row.settlement60,p.candidate);
            result.push(row);
        }
    }
    assert.deepEqual([result.length,sum(result,v=>v.kept),sum(result,v=>v.firstRenewed>0),
        ...durations.map(sec=>sum(result,v=>v['ready'+sec]))],[24,15,9,1,3,3]);
    return result;
}

// Require evidence at one and the same endpoint. A busy target cannot
// supply residents to an origin that has only a later material change.
const required=['history','enoughTime','continuous','settlement','distinct','independent','twoWay','successive','downstream'];
const connected=t=>+required.every(k=>t[k]===1);
function route(p,outcome,sites){
    const w=data.groups.find(g=>local(g,p));
    const map=observe(w),pair=connections(map).find(r=>r.a===p.target&&r.b===p.source);
    const endpoints=sites.filter(s=>local(s,p)&&[p.source,p.target].includes(s.site));
    assert(endpoints.length===2&&endpoints.every(d=>d.kept));
    const {tests:t,all,guests,entire,longestVacancy}=pair;
    const record={seed:p.seed,social:p.social,epoch:p.epoch,source:p.source,target:p.target,
        start:p.start,through:w.end,history:+t.history,enoughTime:+t.follow120,
        services:+t.verifiedServices,distinct:+t.differentServices,
        trips:all.trips,travellers:all.travellers,returns:all.returns,independent:+t.independent,
        twoWay:+t.twoWay,successive:+t.successive,bothCredits:guests.trips,entire:entire.trips,
        independentGuests:+t.independentGuests,twoWayUse:+t.twoWayUse,successiveUse:+t.successiveUse,
        usedRenewal:+endpoints.some(s=>s.firstRenewed),longestVacancy,downstream:outcome.downstream};
    for(const sec of durations){
        const continuous=+(longestVacancy<=16*sec);
        const settlement=+endpoints.some(s=>s['service'+sec]);
        record['vacancy'+sec]=continuous;
        record['settlement'+sec]=settlement;
        record['connected'+sec]=connected({...record,continuous,settlement});
    }
    assert.equal(record.vacancy60,+t.vacancy60);
    return record;
}
function rawDrop(ticks,effective,drop){
    return ticks===windowTicks&&effective>0?+(drop>=minimum):unknown;
}
function fixtures(){
    assert.equal(rawDrop(windowTicks,1,minimum),1);
    assert.equal(rawDrop(windowTicks,1,minimum-1),0);
    assert.equal(rawDrop(windowTicks,0,minimum),unknown);
    assert.equal(rawDrop(windowTicks-1,1,minimum),unknown);
    const pass={history:1,enoughTime:1,continuous:1,settlement:1,distinct:1,
        independent:1,twoWay:1,successive:1,downstream:1};
    assert(connected(pass));
    for(const k of Object.keys(pass))for(const value of [0,null,unknown])assert(!connected({...pass,[k]:value}));
    assert.equal(both(false,true,true),unknown);
    assert.equal(both(true,false,true),0);
}
module.exports={locations,route,fixtures,rawDrop};
