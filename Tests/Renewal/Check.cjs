'use strict';
// Reanalyse the frozen 9.6 tables without advancing a world or writing files.
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const {read,sum,count,check,distance}=require('../Continuity9/Census.cjs');
const {vacancy,residency}=require('../Continuity9/Sites.cjs');
const {material,edges,contributors,guest,fresh}=require('./Records.cjs');
const data=path.resolve(__dirname,'../../Notes/Data');
const table=name=>read(path.join(data,'9.6/Continuity',name+'.csv'));
const tables=Object.fromEntries(('Seas Counts Attribution Locations Pairs Pieces Links Use Presence Repairs '+
    'Handoff Vacancy Meetings Replacements Camera AfterRestart Opportunity SamePlace Effects').split(' ').map(n=>[n,table(n)]));
const {Seas,Locations,Pairs,Use,Pieces,Presence,Links,Repairs,Opportunity,SamePlace}=tables;
const same=(a,b)=>a.seed===b.seed&&a.social===b.social;
const local=(rows,p)=>rows.filter(r=>same(r,p)&&p.epoch===r.epoch&&p.site===r.site);
const one=(rows,fields)=>{
    const found=rows.filter(r=>Object.entries(fields).every(([k,v])=>r[k]===v));
    assert.equal(found.length,1,JSON.stringify(fields));
    return found[0];
};
const pairSites=Locations.filter(p=>p.type==='pair');
const seeds=Array.from({length:48},(_,i)=>71001+i);
require('../Continuity9/Checks.cjs').validate(tables,seeds);

// Keep both cohorts and both hand controls, including seas without a site.
const field=read(path.join(data,'9.0/Field/Field.csv'));
for(const seed of seeds)for(const social of [0,1]){
    const runs=Seas.filter(s=>same(s,{seed,social}));
    assert.deepEqual(runs.map(r=>r.arm),['usual','frozen','noGrip']);
    const [usual,,disabled]=runs;
    assert(!disabled.placements&&!disabled.episodes);
    check(usual,one(field,{seed,social,tick:28800}),'tick hash tideHash socialHash epoch births deaths population');
    check(usual,one(tables.Attribution,{seed,social}),'hash tideHash socialHash placements deaths repairs');
    assert.equal(usual.nearbyPairs,pairSites.filter(p=>same(p,usual)).length);
}
for(const c of tables.Counts){
    const runs=Seas.filter(s=>s.social===c.social&&s.arm===c.arm&&(!c.cohort||c.cohort===(s.seed<=71024?1:2)));
    assert.equal(runs.length,c.seas);
    for(const k of ['homes','strictHomes','nearbyPairs','strictPairs','repairs','restored','crossEra'])
        assert.equal(sum(runs,s=>s[k]),c[k],k);
}
assert.deepEqual(['camera','first','pair'].map(t=>Locations.filter(p=>p.type===t).length),[96,95,24]);
assert.equal(Pairs.length,pairSites.length);

// Reconstruct the historical gate. A repeated visit, a repeated repair
// row for another endpoint or a second disk is not another placement.
function episode(p,id){
    const piecesAtStart=local(Pieces,p).filter(x=>x.episode===id);
    const {epoch,begin,end}=piecesAtStart[0];
    assert(piecesAtStart.every(x=>x.begin===begin&&x.end===end));
    return {episode:id,epoch,begin,end,pieces:piecesAtStart.length,piecesAtStart};
}
const work=new Map();
for(const p of pairSites){
    const [pair]=local(Pairs,p);
    check(pair,p,'a b start enrol allDead cleanScreen');
    const original=[p.a,p.b].map(id=>episode(p,id)),joins=local(Links,p);
    assert.equal(joins.length,sum(original,g=>edges(g).length));
    const makers=contributors(p,original,joins);
    const sources=[...original.flatMap(g=>g.piecesAtStart),...joins];
    assert(sources.every(r=>!r.maker||r.death>0&&r.death<=p.endEra&&(!r.frond||r.eraOfMover===p.epoch)));
    assert.equal(Math.max(...sources.map(r=>r.death)),p.allDead);
    for(const id of makers)assert.equal(count(sources.filter(r=>r.maker===id),r=>r.death),1);
    const visits=local(Use,p),stays=local(Presence,p),life=[];
    assert.equal(visits.length,pair.credited);
    for(const s of stays)life[s.id]=s;
    const residents=residency(life,visits,stays);
    check(residents,p,'residents generations');
    const gaps=vacancy(stays,p.endEra);
    assert.equal(Math.max(0,...gaps.map(g=>g.length)),p.longest);
    assert.equal(gaps.filter(g=>g.length>960).length,p.empty);
    for(const v of visits){
        assert.equal(v.after,+(p.allDead>0&&v.placed>Math.max(p.allDead,p.enrol)));
        if(!v.after||!v.repair||!(v.continuous||v.originalLink))continue;
        const g=episode(p,v.episode);
        edges(g);
        assert(guest(g,v)&&!makers.includes(v.maker));
        const links=local(Repairs,p).filter(j=>j.tick===v.placed&&j.maker===v.maker&&j.p===v.frond&&
            j.bp===v.born&&j.rp===v.revision&&j.repair);
        assert(links.length&&links.every(j=>j.death===v.death&&j.death>=v.placed));
        const key=[v.seed,v.social,v.epoch,v.frond,v.born,v.revision,v.placed].join('/');
        if(!work.has(key))work.set(key,{visits:0,death:v.death===v.placed,fresh:false});
        const item=work.get(key);
        item.visits++;
        if(!item.fresh&&links.some(j=>fresh(g,j,v))){
            item.fresh=true;
            // Check the original members at the placement boundary.
            // A standing group alone cannot tell us how much shade worked.
            item.adjacent=original.some(o=>o.end===v.placed-1&&o.piecesAtStart.every(a=>
                g.piecesAtStart.some(b=>material(a)===material(b)&&a.revision===b.revision&&a.x===b.x&&a.y===b.y)));
            item.generationOverlap=makers.some(id=>life[id]?.gen===v.moverGen);
        }
    }
    const used=visits.find(v=>v.after&&(v.replacement||v.repair&&(v.continuous||v.originalLink)));
    const ready=used&&residents.second?Math.max(used.tick,residents.second):0;
    assert.equal(used?.tick??0,p.firstRenewed);
    assert.equal(ready,p.ready);
    for(const seconds of [30,60,120]){
        const blocked=gaps.some(g=>Math.min(g.to,ready)-g.from+1>16*seconds);
        assert.equal(p['gap'+seconds],+(ready>0&&!blocked));
    }
    assert.equal(p.candidate,+(p.cleanScreen&&p.gap60&&p.better===2&&p.tight===2&&p.equalInput));
}

// The local use of a particular placement and aggregate traffic in the
// two minutes from enrolment are different observations.
assert.equal(Opportunity.length,3*Locations.length);
assert.equal(SamePlace.length,3*Locations.length);
for(const p of Locations){
    const [f,...alternatives]=local(Opportunity,p),copies=local(SamePlace,p);
    assert.deepEqual([f,...alternatives].map(r=>r.kind),[0,1,2]);
    assert.deepEqual(copies.map(r=>r.mode),[0,1,2]);
    const full=p.enrol+1920<=p.endEra;
    for(const r of copies){
        assert(r.matched&&r.enrol===p.enrol&&r.end===Math.min(p.endEra,p.enrol+1920));
        check(r,copies[0],'inputs local pearls');
    }
    assert.equal(f.ticks,copies[0].ticks);
    assert.equal(p.equalInput,+(full&&copies.slice(1).every(r=>r.ticks<f.ticks)));
    for(const a of alternatives){
        assert.equal(a.matched,+(full&&a.found));
        if(a.found)assert(!a.worked&&distance(f,a)>191.999);
        assert.equal(a.balanced,+(a.matched&&Math.abs(a.traffic-f.traffic)<=240&&a.n===f.n&&
            Math.abs(a.food-f.food)<=1&&a.pearls===f.pearls));
    }
    assert.equal(p.tight,sum(alternatives,a=>a.balanced));
    assert.equal(p.better,sum(alternatives,a=>a.matched&&f.ticks>a.ticks));
}
for(const social of [0,1]){
    const sites=pairSites.filter(p=>p.social===social);
    const counts=[sites.length,count(sites,p=>p.seed),sum(sites,p=>p.firstRenewed>0),
        ...[30,60,120].map(s=>sum(sites,p=>p['gap'+s])),sum(sites,p=>p.tight===2),sum(sites,p=>p.candidate)];
    assert.deepEqual(counts,social?[11,4,3,0,1,1,0,0]:[13,6,6,1,2,2,0,0]);
    const complete=sites.filter(p=>p.enrol+1920<=p.endEra);
    const bySeed=Map.groupBy(complete,p=>p.seed);
    const effects=[1,2].map(i=>{
        const delta=p=>{const rows=local(SamePlace,p);return rows[0].ticks-rows[i].ticks;};
        const ticks=sum([...bySeed.values()],a=>sum(a,delta)/a.length)/bySeed.size;
        const comparison=i===1?'pair-unworkedOnly':'pair-noShade';
        const ref=one(tables.Effects,{social,cohort:0,comparison,metric:'ticks'});
        assert.equal(complete.length,ref.rows);
        assert.equal(bySeed.size,ref.seas);
        assert.equal(+ticks.toFixed(8),ref.mean);
        return (ticks/16).toFixed(2);
    });
    const natural=[1,2].map(k=>sum(sites,p=>local(Opportunity,p)[k].matched));
    console.log(social?'Social':'Ordinary',counts[2],'historically renewed of',sites.length,'pairs in',counts[1],
        'seas. Matched shade/food',natural.join('/')+'. Full copies',complete.length,'deltas in Lume-seconds',effects.join(', '));
}
const placements=[...work.values()];
const totals=[sum(placements,x=>x.visits),work.size,sum(placements,x=>x.death),sum(placements,x=>!x.death&&x.fresh)];
assert.deepEqual(totals,[61,12,3,3]);
const living=placements.filter(x=>!x.death&&x.fresh);
assert.equal(living.filter(x=>x.adjacent).length,2);
assert(living.every(x=>x.adjacent||x.generationOverlap));
console.log('Pair records',totals[0],'qualifying use rows,',totals[1],'distinct placements,',
    totals[2],'at death,',totals[3],'living with same-episode credit.');
console.log('Two follow a standing group immediately. The third shares a generation with an original maker.');

// Finn's death and his placement coincide. The matched ticks remove
// wear reduction only. They cannot show a choice or an earlier outage.
const finn=one(Repairs,{seed:71003,social:0,maker:105,tick:12585,p:118,q:115});
const use=one(Use,{seed:71003,social:0,user:148,tick:13894});
assert(fresh(episode(use,96),finn,use)&&finn.death===finn.tick&&finn.grab===9410);
assert(local(Presence,use).some(s=>s.id===148&&s.entry>finn.death&&s.from<=use.tick&&use.tick<=s.to));
for(const r of tables.Handoff)check(r,use,'seed social epoch user maker frond born revision');
const credit=['credit','otherCredit'].map(k=>sum(tables.Handoff,r=>r[k]).toFixed(5));
assert.deepEqual(credit,['0.05894','0.05225']);
const traffic=local(SamePlace,use);
assert.deepEqual(traffic.map(r=>r.ticks),[1008,1336,1289]);
assert(traffic[0].end<use.start);
console.log('71003 death release, guest #148 at',use.tick,'with/without wear reduction',credit.join('/'));

// The midpoint and the selected frond are different fixed centres.
// The archive contains midpoint stays only. Read the other measurement
// from a completed Timeline test if a log is supplied.
const mid=one(pairSites,{seed:71012,social:1,site:3});
const before=episode(mid,256),after=episode(mid,348);
const anchor=one(before.piecesAtStart,{frond:95});
assert(distance(mid,anchor)>0);
const empty=one(vacancy(local(Presence,mid),mid.endEra),{from:19592});
assert.deepEqual([empty.to,empty.length,empty.next],[21713,2122,21714]);
const parent=one(local(Use,mid),{tick:19553,user:214,frond:95});
const child=one(local(Use,mid),{tick:21946,user:234,frond:65});
assert(guest(before,parent)&&guest(after,child)&&child.placed<empty.from);
const signature=g=>g.piecesAtStart.map(p=>[material(p),p.revision,p.placed,p.l1,p.l2,p.l3]);
assert.deepEqual(signature(before),signature(after));
assert(before.end>=empty.to&&before.end<after.begin&&child.continuous===6);
assert.notEqual(one(before.piecesAtStart,{frond:91}).x,one(after.piecesAtStart,{frond:91}).x);
console.log('71012 midpoint vacancy',empty.length,'ticks. Seven surviving pieces, changed episode.');
for(const file of process.argv.slice(2)){
    const log=fs.readFileSync(file,'utf8');
    assert(log.includes('PASS place history, replacement, ambiguous repair, cursor, death, gaps, era and inert replay'));
    const rows=[...log.matchAll(/^Sea 71012 social 1 \[17146,21946\] .* longest gap (\d+) /gm)];
    assert.deepEqual(rows.map(r=>+r[1]),[2067]);
    console.log('71012 selected frond #95 vacancy',rows[0][1],'ticks from existing Timeline log.');
}

// A surviving frond does not carry a prior population's work forward.
const camera=one(tables.Camera,{seed:71009,social:1,tick:7417});
const paid=tables.AfterRestart.filter(r=>same(r,camera)&&r.tick===camera.tick&&r.paid>=.056&&r.foreignTick>=r.joined);
const current=paid.filter(r=>r.makerEra===camera.epoch&&r.placed>=camera.founding&&r.foreignTick>=camera.founding);
assert.equal(one(paid,{frond:122}).makerEra,1);
assert.deepEqual([count(paid,r=>r.maker),count(current,r=>r.maker)],[3,2]);
assert.deepEqual([camera.rawMakers,camera.localMakers,camera.rawAge,camera.age],[3,2,3383,1096]);
assert.equal(camera.age,camera.tick-camera.founding);
assert.equal(camera.rawAge,camera.tick-Math.min(...paid.map(r=>r.joined)));

// Spatial succession and an old endpoint revision both fail attribution.
const replacement=one(tables.Replacements,{seed:71013,social:1,tick:24422});
const old=episode(replacement,42),next=episode(replacement,766);
assert(old.end===7111&&replacement.distance.toFixed(2)==='9.75');
assert(old.piecesAtStart.every(p=>!next.piecesAtStart.some(q=>material(p)===material(q))));
const stale=one(Use,{seed:71028,social:0,site:3,tick:22213});
const link=one(local(Repairs,stale),{tick:21185,p:188,q:102});
const later=episode(stale,stale.episode);
assert(link.rq===3&&one(later.piecesAtStart,{frond:102}).revision===4);
assert(stale.repair&&!fresh(later,link,stale));
console.log('71009 cross-era credit, 71013 spatial replacement and 71028 changed endpoint checked.');
console.log('Checked 288 archived runs, 96 usual endpoints and 215 locations. No functional restoration inferred.');
