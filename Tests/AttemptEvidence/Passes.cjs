// Group only real held motions. Keep motion history separate from the
// earlier single-write replay, which stops attribution on any later push.
'use strict';
const assert=require('node:assert/strict');
const life=r=>[r.epoch,r.holder,r.actorBirth].join('/');
const light=r=>[r.light,r.birth,r.generation].join('/');
const grip=r=>[r.epoch,r.holder,r.reed,r.born,r.grab].join('/');
const subject=r=>grip(r)+'/'+light(r);
const expires=r=>16*(Math.floor(r.birth/16)+87);
const sum=(rows,k)=>rows.reduce((v,r)=>v+Math.fround(r[k]),0);
const cost=rows=>({grip:sum(rows,'grip'),carry:sum(rows,'carry')});
const inside=(t,start,end)=>t>=start&&t<=end;
const same=(a,b)=>a.epoch===b.epoch&&a.holder===b.holder&&a.reed===b.reed&&a.born===b.born;
function groups(moves){
    const found=new Map(),list=[];
    for(const r of moves){
        if(!r.valid)continue;
        const key=subject(r);
        const prior=found.get(key);
        if(prior&&r.tick<=prior[0].tick+96){
            assert(r.tick>prior.at(-1).tick,'Duplicate movement');
            prior.push(r);
        }else{
            const group=[r];
            list.push(group);
            found.set(key,group);
        }
    }
    return list;
}
function result(r,feed,through,cut){
    if(feed&&feed.tick<=through){
        if(feed.epoch!==r.epoch)return 'era';
        if(!feed.absorbed)return 'zero';
        return feed.eater===r.holder?'holder':'other';
    }
    if(expires(r)<=through)return 'expiry';
    return cut?'censored':'uneaten';
}
function pass(seed,group,history,feed,hauls,death,horizon=28800){
    const a=group[0],z=group.at(-1),first=a.tick,last=z.tick;
    const through=Math.min(first+96,horizon),cut=through<first+96;
    assert(a.valid&&first<=last&&last<=through&&first>a.birth);
    assert(group.every(r=>r.valid&&subject(r)===subject(a)));
    const window=history.filter(r=>inside(r.tick,first,through));
    const foreign=window.find(r=>r.holder!==a.holder||r.epoch!==a.epoch);
    const changed=window.find(r=>grip(r)!==grip(a)&&r.holder===a.holder);
    const missing=window.find(r=>!r.valid);
    const start=hauls.find(r=>r.tick===first);
    assert(start&&start.release===1&&grip(start)===grip(a));
    const release=hauls.find(r=>r.release!==1&&inside(r.tick,first,through));
    const work=hauls.filter(r=>inside(r.tick,first,last));
    assert(work.length===last-first+1&&work.every(r=>r.release===1&&r.known));
    const all=hauls.filter(r=>inside(r.tick,first,through));
    const end=release?release.tick:through;
    assert(all.length===end-first+1,'Missing haul');
    const funds=cost(work),effort=all.every(r=>r.known)?cost(all):null;
    if(feed)assert(feed.tick>last&&feed.tick<expires(a),'Invalid meal');
    const outcome=result(a,feed,through,cut);
    const ate=feed&&feed.tick<=through&&feed.epoch===a.epoch;
    const interrupted=foreign||changed||missing||outcome==='era';
    const observed=!!ate||outcome==='expiry'||!cut;
    const usable=observed&&!interrupted;
    const firstPush=a.paired;
    const singleInterrupted=!!firstPush.again||!!firstPush.offAgain;
    const recipientChanged=!singleInterrupted&&firstPush.food>0&&firstPush.offFood>0&&firstPush.eater!==firstPush.offEater;
    return {seed,rules:100,epoch:a.epoch,holder:a.holder,actorBirth:a.actorBirth,
        reed:a.reed,born:a.born,grab:a.grab,revision:a.revision,
        light:a.light,birth:a.birth,generation:a.generation,first,last,pushes:group.length,
        start:first-1,through,band:a.band,walking:a.walking,hx:a.hx,hy:a.hy,x:a.x0,y:a.y0,
        radius:a.radius,gap:a.gap,finalX:z.x1,finalY:z.y1,pressure:start.pressure,
        grip:funds.grip,carry:funds.carry,effortThrough:end,effortKnown:+!!effort,
        gripThrough:effort?.grip??null,carryThrough:effort?.carry??null,
        release:release?.tick??0,cause:release?.release??0,
        death:death&&death<=through?death:0,prior:history.filter(r=>r.tick<first).length,
        foreign:foreign?.tick??0,changedGrip:changed?.tick??0,missing:missing?.tick??0,
        complete:+!cut,usable:+usable,outcome,eater:ate?feed.eater:0,meal:ate?feed.tick:0,
        absorbed:ate?feed.absorbed:0,holderPaid:+(usable&&outcome==='holder'),
        firstInterrupted:+singleInterrupted,firstMiss:+firstPush.missed,
        recipientChanged:+recipientChanged};
}
function fixtures(){
    const a={tick:100,epoch:1,holder:9,actorBirth:23,reed:4,born:20,grab:90,light:3,birth:0,generation:1,
        valid:1,release:1,grip:.001,carry:.002,known:1,paired:{again:101,missed:true}};
    const b={...a,tick:101};
    const feed={epoch:1,eater:9,tick:103,absorbed:12};
    const h=[a,b,{...b,tick:102,release:2}];
    const paid=pass(709,[a,b],[a,b],feed,h);
    assert(paid.holderPaid&&paid.firstInterrupted&&paid.pushes===2&&paid.release===102);
    const other={...a,tick:102,holder:8,grab:102};
    const mixed=pass(709,[a,b],[a,b,other],feed,h);
    assert(!mixed.usable&&mixed.foreign===102&&!mixed.holderPaid&&mixed.eater===9);
    assert(!pass(709,[a,b],[a,b,{...other,holder:9}],feed,h).usable);
    assert.equal(pass(709,[a,b],[a,b],null,h,0,191).outcome,'censored');
    assert.equal(pass(709,[a,b],[a,b],{...feed,absorbed:0},h).outcome,'zero');
    assert.equal(pass(709,[a,b],[a,b],{...feed,epoch:2},h).usable,0);
    assert.equal(groups([a,b,{...b,tick:196},{...b,tick:197}]).length,2);
    assert.equal(groups([a,b,{...b,tick:102,generation:2},{...b,tick:103,grab:103}]).length,3);
    assert.equal(groups([{...a,valid:0}]).length,0);
    assert.throws(()=>groups([a,a]),/Duplicate/);
    assert.throws(()=>pass(709,[a,b],[a,b],feed,h.slice(0,2)),/Missing haul/);
    console.log('PASS repeated motion, release, generation, missing history, foreign push, era change, cap and censoring');
}
module.exports={life,light,grip,subject,same,expires,groups,result,pass,fixtures};
