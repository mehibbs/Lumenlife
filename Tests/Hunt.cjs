// node Tests/Hunt.cjs <native output folder> <first seed> <count> <minutes> [1 to include forks]
// No libraries or model fitting. A paired seed is the unit of uncertainty.
"use strict";
const fs=require("node:fs"),path=require("node:path"),assert=require("node:assert/strict");
const dir=process.argv[2],first=Number(process.argv[3]),count=Number(process.argv[4]),minutes=Number(process.argv[5]);
assert(dir&&count>0&&first>0&&minutes>=30&&minutes%30===0);
const maxTick=minutes*960,period=30*960;
const field=[],probe=[],roles=[],cohorts=[],examples=[],results=[],forks=[];
const encounters=[],experience=[],generations=[],caseStudy=[];
const includeForks=process.argv[6]==="1";
const read=(file,seed)=>{
    const [header,...lines]=fs.readFileSync(path.join(dir,file+"-"+seed+".csv"),"utf8").trim().split(/\r?\n/);
    const keys=header.split(",");
    return lines.map(line=>{
        const raw=line.split(","),row={};
        assert.equal(raw.length,keys.length);
        keys.forEach((k,i)=>{assert(raw[i]&&Number.isFinite(+raw[i]));row[k]=+raw[i];});
        return row;
    });
};
const save=(file,data,fields=Object.keys(data[0]))=>{
    const rows=data.map(row=>fields.map(k=>{
        const v=row[k];
        assert(typeof v==="string"||Number.isFinite(v),file+" "+k);
        return typeof v==="number"?Number(v.toFixed(8)):v;
    }).join(","));
    fs.writeFileSync(path.join(dir,file+".csv"),[fields.join(","),...rows,""].join("\n"));
};
const sum=(a,k)=>a.reduce((n,r)=>n+r[k],0);
const mean=a=>a.reduce((x,y)=>x+y,0)/a.length;
function classify(l,screen){
    const food=l.stolen+l.otherFood;
    if(!l.end||l.end-l.start<960||food<30)return 0;
    const min=screen==="broad"?1:2;
    if(l.paid>=min&&(screen==="strict"?l.pursuitEnergy:l.stolen)>=food*(screen==="broad"?.35:.5))return 1;
    if(l.hit>=min&&!l.pursuits&&l.stolen<=food*(screen==="broad"?.2:.1))return 2;
    return 3;
}
// Longest overlap of retrospectively classified adults. Equal tick exits
// precede entries. Empty epochs cannot bridge an interval or an ancestry.
function overlap(events,number,depth){
    let start=-1,longest=0;
    const alive=[0,0,0];
    for(const [t,role,delta,chain] of events){
        if(chain<depth)continue;
        alive[role]+=delta;
        if(alive[1]>=number&&alive[2]>=number){if(start<0)start=t;}
        else if(start>=0){longest=Math.max(longest,t-start);start=-1;}
    }
    assert(!alive[1]&&!alive[2]);
    return longest/16;
}
function screenRoles(seed,frozen,ls,edges,screen){
    const byId=[],events=[],groups=new Map();
    const r={seed,frozen,screen,eligible:0,hunter:0,prey:0,bothDirections:0,attackedHunters:0,
        grazer:0,dominant:0,paidTwice:0,h2:0,p2:0,h3:0,p3:0,hLongest:0,pLongest:0,
        hToP:0,hToH:0,hTargets:0,hParents:0,pParents:0,hNull:0,pNull:0};
    const byAge=Array.from({length:minutes/30},(_,i)=>({
        seed,frozen,bornByMinute:30*(i+1),eligible:0,hunter:0,prey:0,bothDirections:0,
        share:0,fang:0,plate:0,fromPursuit:0,low:0,medium:0,high:0,veryHigh:0
    }));
    for(const l of ls){
        byId[l.id]=l;
        const parent=byId[l.parent];
        if(l.parent)assert(parent&&parent.epoch===l.epoch&&parent.generation+1===l.generation);
        l.role=classify(l,screen);
        l.chain=0;
        if(!l.role)continue;
        const total=l.stolen+l.otherFood,share=l.stolen/total;
        const a=byAge[Math.floor(l.start/period)];
        r.eligible++;a.eligible++;a.share+=share;a.fang+=l.fang;a.plate+=l.plate;
        a.fromPursuit+=l.pursuitEnergy/total;
        a[share<.1?"low":share<.25?"medium":share<.5?"high":"veryHigh"]++;
        if(l.hit&&l.pursuits){r.bothDirections++;a.bothDirections++;}
        if(!l.drains)r.grazer++;
        if(share>=.5)r.dominant++;
        if(l.paid>=2)r.paidTwice++;
        const key=l.epoch+"/"+l.generation;
        if(!groups.has(key))groups.set(key,[0,0,0,0]);
        const group=groups.get(key);group[0]++;group[l.role]++;
        if(l.role===3)continue;
        l.chain=1+(parent?.role===l.role?parent.chain:0);
        const h=l.role===1,initial=h?"h":"p";
        r[h?"hunter":"prey"]++;a[h?"hunter":"prey"]++;
        if(h&&l.hit)r.attackedHunters++;
        if(l.chain>=2)r[initial+"2"]++;
        if(l.chain>=3)r[initial+"3"]++;
        r[initial+"Longest"]=Math.max(r[initial+"Longest"],l.chain);
        events.push([l.start+960,l.role,1,l.chain],[l.end,l.role,-1,l.chain]);
        if(screen==="primary"&&!frozen&&l.chain>=3)
            examples.push({seed,epoch:l.epoch,role:h?"hunter":"prey",depth:l.chain,id:l.id,parent:l.parent,
                grandparent:parent.parent,generation:l.generation,start:l.start,end:l.end,paid:l.paid,hit:l.hit,share});
    }
    // Expected same-role edges under independent shuffles within each
    // epoch and generation. Hold focal parents and observed progeny counts fixed.
    for(const l of ls){
        const parent=byId[l.parent];
        if(!l.role||!parent||!parent.role||parent.role===3)continue;
        const g=groups.get(l.epoch+"/"+l.generation);
        const k=parent.role===1?"h":"p";
        r[k+"Parents"]++;r[k+"Null"]+=g[parent.role]/g[0];
    }
    for(const e of edges)if(e.pursuit&&byId[e.a].role===1){
        r.hTargets++;r.hToP+=byId[e.b].role===2;r.hToH+=byId[e.b].role===1;
    }
    events.sort((a,b)=>a[0]-b[0]||a[2]-b[2]);
    r.pairSeconds=overlap(events,1,1);
    r.groupSeconds=overlap(events,3,1);
    r.lineSeconds=overlap(events,1,3);
    roles.push(r);
    if(screen==="primary")cohorts.push(...byAge);
}
// Secondary questions prompted by the aggregate and the filmed encounter.
// Contact can allow two drains on the same tick. Check each directed pair.
function examine(seed,frozen,ls,edges,tests){
    const row={seed,frozen,paid:0,returned:0,oneWay:0,otherPursuit:0,oneWayEnergy:0};
    for(let i=0;i<edges.length;){
        let j=i+1;
        while(j<edges.length&&edges[j].tick===edges[i].tick)j++;
        for(let k=i;k<j;k++){
            const e=edges[k];
            if(!e.pursuit||e.energy<=0)continue;
            row.paid++;
            let back=null;
            for(let t=i;t<j;t++)if(edges[t].a===e.b&&edges[t].b===e.a)back=edges[t];
            if(back){row.returned++;row.otherPursuit+=back.pursuit;}
            else {row.oneWay++;row.oneWayEnergy+=e.energy;}
            if(!frozen&&seed===71044&&(e.a===539||e.b===539))
                caseStudy.push({seed,tick:e.tick,pursuer:e.a,target:e.b,gain:e.energy,
                    returnDrain:Number(!!back),returnGain:back?.energy||0});
        }
        i=j;
    }
    assert.equal(row.paid,sum(ls,"paid"));
    assert.equal(row.paid,row.returned+row.oneWay);
    encounters.push(row);
    for(const prior of [0,1]){
        const sampled=tests.filter(t=>Number(t.priorPursuits>0)===prior);
        const b={seed,frozen,prior,samples:sampled.length};
        for(const key of ["trials","pursuit","birthPursuit","won","lost"])b[key]=sum(sampled,key);
        experience.push(b);
    }
    const bands=new Map();
    for(const l of ls){
        const role=classify(l,"primary");
        if(!role)continue;
        const firstGen=1+25*Math.floor((l.generation-1)/25);
        if(!bands.has(firstGen))bands.set(firstGen,{seed,frozen,firstGen,lastGen:firstGen+24,
            eligible:0,hunter:0,prey:0,mixed:0,low:0,middle:0,high:0,share:0,fang:0,plate:0});
        const band=bands.get(firstGen),share=l.stolen/(l.stolen+l.otherFood);
        band.eligible++;band.hunter+=role===1;band.prey+=role===2;
        band.mixed+=Number(l.hit>0&&l.pursuits>0);
        band[share<.10?"low":share<.5?"middle":"high"]++;
        band.share+=share;band.fang+=l.fang;band.plate+=l.plate;
    }
    for(const b of bands.values()){
        for(const k of ["share","fang","plate"])b[k]/=b.eligible;
        assert.equal(b.low+b.middle+b.high,b.eligible);
        generations.push(b);
    }
}
for(let seed=first;seed<first+count;seed++){
    const files=["field","life","links","test"].map(file=>read(file,seed));
    if(includeForks){
        const rerun=read("fork",seed);
        assert.equal(rerun.length,minutes/30);
        for(const [i,q] of rerun.entries()){
            const ref=files[0][i];
            assert(q.seed===seed&&!ref.frozen&&q.tick===ref.tick&&q.hash===ref.hash&&q.tideHash===ref.tideHash);
            assert(q.any-q.birthAny===q.won-q.lost&&q.target<=q.any&&q.birthTarget<=q.birthAny);
            forks.push(q);
        }
    }
    for(const frozen of [0,1]){
        const [observations,lives,edges,tests]=files.map(rows=>rows.filter(r=>r.frozen===frozen));
        const last=observations.at(-1);
        assert.equal(observations.length,minutes/30);assert.equal(last.tick,maxTick);
        assert.equal(lives.length,last.births+30*last.epoch);
        assert.equal(lives.filter(l=>l.end).length,last.deaths);
        assert.equal(lives.length-last.deaths,last.population);
        assert.equal(sum(lives,"children"),last.births);
        assert.equal(sum(lives,"drains"),last.drains);assert.equal(edges.length,last.drains);
        assert.equal(sum(lives,"hit"),last.pursuits);assert.equal(sum(lives,"paid"),last.paid);
        assert.equal(sum(edges,"pursuit"),last.pursuits);
        assert(Math.abs(sum(lives,"pursuitEnergy")-last.pursuitEnergy)<.001);
        let previous=0;
        for(const row of observations){
            assert.equal(row.seed,seed);assert.equal(row.tick,previous+period);
            const block=tests.filter(x=>x.tick>previous&&x.tick<=row.tick);
            const totals={seed,frozen,tick:row.tick,samples:block.length,experienced:block.filter(x=>x.priorPursuits>0).length};
            for(const k of ["trials","contact","drain","pursuit","energy","birthContact","birthDrain","birthPursuit","birthEnergy",
                "won","lost","stillContact","stillBirthContact","stillDrain","stillBirthDrain"])totals[k]=sum(block,k);
            assert.equal(totals.pursuit-totals.birthPursuit,totals.won-totals.lost);
            assert.equal(totals.trials,16*block.length);
            if(frozen)assert(!totals.won&&!totals.lost);
            for(const q of block){
                const l=lives[q.id-1];
                assert(q.seed===seed&&q.generation===l.generation&&q.tick-l.start>=960&&(!l.end||l.end>q.tick));
            }
            probe.push(totals);
            field.push(row);
            previous=row.tick;
        }
        examine(seed,frozen,lives,edges,tests);
        for(const screen of ["primary","broad","strict"])screenRoles(seed,frozen,lives,edges,screen);
    }
}
save("Field",field);save("Probes",probe);save("Roles",roles);save("Cohorts",cohorts);
save("Chains",examples,"seed,epoch,role,depth,id,parent,grandparent,generation,start,end,paid,hit,share".split(","));
save("Encounters",encounters);save("Experience",experience);save("Generations",generations);
if(caseStudy.length)save("Tara",caseStudy);
if(includeForks)save("Forks",forks);

// Equal seed weighting. Resample the within-seed contrasts as intact units.
function contrast(metric,pairs){
    assert.equal(pairs.length,count);
    let state=71071;
    const diff=pairs.map(([a,b])=>a-b),boot=[];
    for(let i=0;i<10000;i++){
        let d=0;
        for(let j=0;j<count;j++){
            state=(Math.imul(1664525,state)+1013904223)>>>0;
            d+=diff[Math.floor(state/4294967296*count)];
        }
        boot.push(d/count);
    }
    boot.sort((a,b)=>a-b);
    results.push({metric,seeds:count,active:mean(pairs.map(x=>x[0])),comparison:mean(pairs.map(x=>x[1])),
        difference:mean(diff),lower:boot[249],upper:boot[9749],higher:diff.filter(d=>d>0).length,lowerSeeds:diff.filter(d=>d<0).length});
}
const seeds=Array.from({length:count},(_,i)=>first+i);
const at=(seed,frozen,t)=>field.find(r=>r.seed===seed&&r.frozen===frozen&&r.tick===t);
function rate(seed,frozen,key,t=maxTick,start=0){
    const a=at(seed,frozen,t),b=start?at(seed,frozen,start):null;
    return 16000*(a[key]-(b?.[key]||0))/(a.bodyTicks-(b?.bodyTicks||0));
}
for(const key of ["paid","pursuitEnergy","drains","finalDrains"]){
    contrast(key+"Per1000",seeds.map(seed=>[0,1].map(f=>rate(seed,f,key))));
}
contrast("oneWayPer1000",seeds.map(seed=>[0,1].map(f=>
    16000*encounters.find(r=>r.seed===seed&&r.frozen===f).oneWay/at(seed,f,maxTick).bodyTicks)));
for(const prior of [0,1]){
    const rows=experience.filter(r=>!r.frozen&&r.prior===prior);
    if(rows.every(r=>r.trials>0))contrast(prior?"experienced":"noPrior",rows.map(r=>
        [100*r.pursuit/r.trials,100*r.birthPursuit/r.trials]));
}
contrast("lateVsEarly",seeds.map(seed=>[rate(seed,0,"paid",maxTick,maxTick-period),rate(seed,0,"paid",period)]));
contrast("changeVsFrozen",seeds.map(seed=>[0,1].map(f=>rate(seed,f,"paid",maxTick,maxTick-period)-rate(seed,f,"paid",period))));
contrast("paidShare",seeds.map(seed=>[0,1].map(f=>{
    const row=at(seed,f,maxTick);return 100*row.paid/row.drains;
})));
contrast("inheritedLateVsEarly",seeds.map(seed=>{
    const m=probe.filter(p=>p.seed===seed&&!p.frozen);
    return [m.at(-1),m[0]].map(p=>100*p.birthPursuit/p.trials);
}));
if(includeForks)for(const k of ["any","target","drain","energy"]){
    contrast("fork_"+k,seeds.map(seed=>{
        const m=forks.filter(p=>p.seed===seed);
        return [k,"birth"+k[0].toUpperCase()+k.slice(1)].map(n=>100*sum(m,n)/sum(m,"samples"));
    }));
}
for(const [a,b] of [["pursuit","birthPursuit"],["drain","birthDrain"],["contact","birthContact"],
    ["stillDrain","stillBirthDrain"],["stillContact","stillBirthContact"],["energy","birthEnergy"],["movingMinusStill",""]]){
    contrast(a,seeds.map(seed=>{
        const rows=probe.filter(p=>p.seed===seed&&!p.frozen),trials=sum(rows,"trials");assert(trials>0);
        const freq=k=>100*sum(rows,k)/trials;
        return b?[freq(a),freq(b)]:[freq("drain")-freq("stillDrain"),freq("birthDrain")-freq("stillBirthDrain")];
    }));
}
for(const k of ["h","p"])contrast(k+"RepeatVsMatched",seeds.map(seed=>{
    const r=roles.find(x=>x.seed===seed&&!x.frozen&&x.screen==="primary");
    return [r[k+"2"],r[k+"Null"]];
}));
save("Intervals",results);
const windows=[];
for(let t=period;t<=maxTick;t+=period){
    for(const frozen of [0,1]){
        const values=key=>mean(seeds.map(seed=>rate(seed,frozen,key,t,t-period)));
        const rows=probe.filter(p=>p.frozen===frozen&&p.tick===t);
        windows.push({minute:t/960,frozen,paid:values("paid"),energy:values("pursuitEnergy"),
            drains:values("drains"),current:mean(rows.map(p=>100*p.pursuit/p.trials)),
            inherited:mean(rows.map(p=>100*p.birthPursuit/p.trials))});
    }
}
save("Windows",windows);
if(first===71001&&count===48&&minutes===180){
    const row=results.find(r=>r.metric==="pursuit");
    const paid=results.find(r=>r.metric==="paidPer1000"),solo=results.find(r=>r.metric==="oneWayPer1000");
    const active=encounters.filter(r=>!r.frozen);
    const primary=roles.filter(r=>!r.frozen&&r.screen==="primary");
    const series=b=>windows.filter(r=>r.frozen===b).map(r=>r.paid.toFixed(4)+"f").join(",");
    fs.writeFileSync(path.join(dir,"HuntResults.h"),[
        "#pragma once",
        "// Generated by Tests/Hunt.cjs from the 48 paired three-hour worlds.",
        "namespace HuntResults {",
        "constexpr float Active[]={"+series(0)+"};",
        "constexpr float Frozen[]={"+series(1)+"};",
        "constexpr float Current="+row.active.toFixed(4)+"f, Inherited="+row.comparison.toFixed(4)+"f;",
        "constexpr float AllRates[]={"+[paid.active,paid.comparison].map(x=>x.toFixed(5)+"f").join(",")+"};",
        "constexpr float OneWay[]={"+[solo.active,solo.comparison].map(x=>x.toFixed(5)+"f").join(",")+"};",
        "constexpr int Paid="+sum(active,"paid")+", Returned="+sum(active,"returned")+";",
        "constexpr int Eligible="+sum(primary,"eligible")+", Hunters="+sum(primary,"hunter")+
            ", Victims="+sum(primary,"prey")+", Reversed="+sum(primary,"attackedHunters")+";",
        "}",""].join("\n"));
}
console.table(results.map(row=>Object.fromEntries(Object.entries(row).map(([k,v])=>[k,typeof v==="number"?+v.toFixed(4):v]))));
for(const screen of ["primary","broad","strict"]){
    const rows=roles.filter(r=>r.screen===screen&&!r.frozen);
    console.log(screen,Object.fromEntries(Object.keys(rows[0]).slice(3).map(k=>
        [k,k.endsWith("Longest")?Math.max(...rows.map(r=>r[k])):+sum(rows,k).toFixed(3)])));
    console.log("worlds with three adults on both sides, three generations overlapping, max depths",
        rows.filter(r=>r.groupSeconds>0).length,rows.filter(r=>r.lineSeconds>0).length,
        Math.max(...rows.map(r=>r.hLongest)),Math.max(...rows.map(r=>r.pLongest)));
}
