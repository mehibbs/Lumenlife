'use strict';
const assert = require('node:assert/strict');
const end=28800, gap=120*16, length=12*16, cutoff=end-gap-length;
const names=['full','omit','single','shuffle','reverse','upstreamOmit','upstreamShuffle'];
const bits=Array.from({length:256},(_,i)=>i.toString(2).split('1').length-1);
const multiple=x=>x.b.n>=2 && x.c.n>=2;
const pairedBouts=x=>x.b.last<=cutoff && x.b.donor && x.c.donor;
const complete=x=>multiple(x) && pairedBouts(x);
const cross=x=>x.b.root!==x.b.teacherRoot || x.c.root!==x.b.root;
const newLine=x=>x.c.root!==x.b.root && x.c.root!==x.b.teacherRoot;
const alone=x=>!x.b.other || x.b.other>x.c.events.at(-1).gain;
const after=x=>x.b.teacherDeath && x.b.teacherDeath<x.c.first;
const hit=(p,k,key)=>bits[p.arms[k][key]];
const advantage=(p,key)=>p.scored&&hit(p,0,key)>Math.max(hit(p,1,key),hit(p,3,key));
function collect(w,{count,sum}) {
    const people=w.load('Pupils'),byId=new Map(people.map(p=>[p.id,p]));
    assert.equal(byId.size,w.summary.births);assert.equal(people.length,byId.size);
    for(const p of people){p.events=[];p.arms=[];}
    for(const e of w.load('Displays')){
        const p=byId.get(e.id);
        assert.equal(e.epoch,p.epoch);assert.equal(e.teacher,p.teacher);
        assert.equal(e.ordinal,p.events.length+1);
        assert(e.decision>0 && e.decision<=e.gain && e.gain<e.tick && e.tick<e.gain+32);
        assert(e.tick>=p.first && e.tick<=p.last && e.kind>=1 && e.kind<=4);
        assert(!p.events.length || (e.decision>p.events.at(-1).decision && e.tick>p.events.at(-1).tick));
        p.events.push(e);
    }
    for(const r of w.load('Courses')){
        const p=byId.get(r.id);
        assert(p.scored && r.tick===p.last && p.epoch===r.epoch && names[r.arm] && !p.arms[r.arm]);
        for(const [first,finish] of [['first','now'],['delayFirst','delay'],['rotateFirst','rotate']]){
            assert(bits[r[finish]]!==undefined && bits[r[first]]!==undefined && !(r[finish]&~r[first]));
        }
        p.arms[r.arm]=r;
    }
    const chains=[];
    for(const p of people){
        assert(p.parent && p.parent<p.id && p.birth>0 && (!p.death||p.death>p.birth));
        const parent=byId.get(p.parent);
        assert.equal(p.root,parent?parent.root:p.parent);
        if(parent)assert.equal(parent.epoch,p.epoch);
        assert.equal(p.n,p.checked);assert.equal(p.n,p.events.length);
        assert(p.n<=3 && p.n<=p.copies && !!p.copies===!!p.n);
        if(!p.n){assert(!p.scored&&!p.teacher&&!p.chain&&!p.arms.length);continue;}
        assert(p.first>p.birth && p.first===p.events[0].tick && p.last===p.events.at(-1).tick);
        assert(p.last<=p.first+length && (!p.other||p.other>p.last));
        assert((!p.death || p.death>=p.last) && (!p.teacherDeath || p.teacherDeath>=p.last));
        assert.equal(!!p.scored,p.last!==p.death);
        if(p.donor){
            const d=byId.get(p.donor);
            assert(d.epoch===p.epoch&&d.teacher!==p.teacher&&d.teacher!==p.id);
            assert(d.n>=p.n&&d.events[p.n-1].tick<p.first);
        }
        const b=byId.get(p.teacher);
        assert.equal(p.teacherRoot,b?b.root:p.teacher);
        if(b)assert(b.epoch===p.epoch && b.death===p.teacherDeath);
        const chain=!!(b?.n && b.teacher!==p.id && p.events[0].decision>=b.last && p.first<=b.last+gap);
        assert.equal(!!p.chain,chain);
        const active=[1,1,p.n>1,p.donor,p.n>1,chain,chain&&b.donor];
        for(const [k,on] of active.entries())assert.equal(!!p.arms[k],!!(on&&p.scored));
        if(chain)chains.push({seed:p.seed,social:p.social,b,c:p});
    }
    const taught=people.filter(p=>p.n);
    const opportunities=taught.filter(p=>p.last<=cutoff);
    const links=chains.filter(x=>x.b.last<=cutoff);
    const teachers=new Set(links.map(x=>x.b.id));
    const matched=chains.filter(complete);
    Object.assign(w.summary,{
        budCopies:sum(people,p=>p.copies),budDeaths:count(people,p=>p.death),
        none:count(people,p=>!p.n),noneDead:count(people,p=>!p.n&&p.death),
        one:count(people,p=>p.n===1),two:count(people,p=>p.n===2),three:count(people,p=>p.n===3),
        noShuffle:count(taught,p=>!p.donor),noAssay:count(taught,p=>!p.scored),
        deadWithin6:count(taught,p=>p.death&&p.death<=p.last+96),
        cutWithin6:count(taught,p=>!p.death&&p.last+96>end),
        parentFirst:count(taught,p=>p.teacher===p.parent),outsideFirst:count(taught,p=>p.teacherRoot!==p.root),
        opportunities:opportunities.length,censored:taught.length-opportunities.length,
        diedWithin120:count(opportunities,p=>p.death&&p.death<=p.last+gap),
        noNext:count(opportunities,p=>!teachers.has(p.id)),teachers:teachers.size,
        links:links.length,lateLinks:chains.length-links.length,
        eitherOutside:count(links,cross),newLine:count(links,newLine),
        threeLines:count(links,x=>new Set([x.b.teacherRoot,x.b.root,x.c.root]).size===3),
        afterDeath:count(links,after),twoSequences:count(links,multiple),
        matched:matched.length,unrelated:count(matched,cross),unrelatedAfter:count(matched,x=>cross(x)&&after(x)),
        unrelatedOnly:count(matched,x=>cross(x)&&alone(x)),unrelatedLast:count(matched,newLine),
        unscoredPairs:count(matched,x=>!x.b.scored||!x.c.scored),
        unrelatedBothWin:count(matched,x=>cross(x)&&advantage(x.b,'now')&&advantage(x.c,'now'))
    });
    return {taught,chains};
}
function record(x) {
    const {seed,social,b,c}=x;
    const r={seed,social,epoch:b.epoch,a:b.teacher,b:b.id,c:c.id,aRoot:b.teacherRoot,bRoot:b.root,cRoot:c.root,
        aDeath:b.teacherDeath,bDeath:b.death,cDeath:c.death,eligible:+(b.last<=cutoff),otherBeforeGain:+!alone(x)};
    for(const p of [b,c]){
        const prefix=p===b?'b':'c';
        r[prefix+'Birth']=p.birth;r[prefix+'Parent']=p.parent;r[prefix+'Donor']=p.donor;
        for(let i=0;i<3;i++)for(const field of ['decision','gain','tick'])r[prefix+(i+1)+field]=p.events[i]?.[field]??null;
        for(const [k,name] of names.entries()){
            if(p===b&&k>=5)continue;
            for(const key of ['now','delay','rotate'])
                r[prefix+'_'+name+'_'+key]=p.arms[k]?hit(p,k,key):null;
        }
    }
    return r;
}
function outcomes(rows,which,k,key,paired) {
    const result=paired(rows,x=>{
        const p=which(x);
        return [hit(p,0,key)/8,hit(p,k,key)/8];
    });
    const laneChanges=rows.reduce((v,x)=>{
        const p=which(x);
        return v+bits[p.arms[0][key]^p.arms[k][key]];
    },0);
    return {...result,laneChanges};
}
function teachingReport(worlds,stats) {
    const {write,paired}=stats;
    const links=[],lessons=[],sequences=[],displays=[];
    for(const w of worlds){
        const {taught,chains}=collect(w,stats);
        w.taught=taught;w.chains=chains;
        const byId=new Map(taught.map(p=>[p.id,p]));
        for(const x of chains){
            if(multiple(x))sequences.push(record(x));
            if(!complete(x)||!cross(x))continue;
            for(const p of [x.b,x.c])for(const [i,e] of p.events.entries()){
                const d=byId.get(p.donor).events[i];
                displays.push({...e,finalPupil:x.c.id,link:p===x.b?'b':'c',donorPupil:d.id,
                    donorTeacher:d.teacher,donorTick:d.tick,donorGain:d.gain,donorTurn:d.turn});
            }
        }
    }
    for(const social of [0,1]){
        const set=worlds.filter(w=>w.social===social);
        const pupils=set.flatMap(w=>w.taught).filter(p=>p.scored),chains=set.flatMap(w=>w.chains);
        const many=pupils.filter(p=>p.n>1);
        for(const [sample,list] of [['all',pupils],['sequences',many],['outside',many.filter(p=>p.root!==p.teacherRoot)]]){
            for(const k of [1,2,3,4]){
                if(sample==='all'&&(k===2||k===4))continue;
                const rows=list.filter(x=>k!==3||x.donor);
                for(const measure of ['first','now','delay','rotate']){
                    lessons.push({social,sample,controlArm:names[k],measure,
                        ...outcomes(rows,x=>x,k,measure,paired)});
                }
            }
        }
        const observed=chains.filter(x=>pairedBouts(x)&&x.b.scored&&x.c.scored);
        const matched=observed.filter(multiple),different=matched.filter(cross);
        const once=stats.group(different,x=>x.seed+'/'+x.b.id)
            .map(g=>g.sort((x,y)=>x.c.first-y.c.first||x.c.id-y.c.id)[0]);
        for(const [sample,rows] of [
            ['anyLength',observed],['bothSingle',observed.filter(x=>x.b.n===1&&x.c.n===1)],
            ['matched',matched],['unrelated',different],['newLine',matched.filter(newLine)],
            ['once',once],['only',different.filter(alone)],['after',different.filter(after)],
            ['afterBeforeBirth',different.filter(x=>after(x)&&x.b.teacherDeath<x.c.birth)],
            ['threeLines',matched.filter(x=>newLine(x)&&x.b.root!==x.b.teacherRoot)]
        ]){
            for(const link of ['b','c','throughB']){
                const arms=link==='throughB'?[5,6]:sample==='unrelated'?[1,3,2,4]:[1,3];
                for(const k of arms)for(const measure of ['now','delay','rotate']){
                    const result=outcomes(rows,x=>link==='b'?x.b:x.c,k,measure,paired);
                    const clearsComparison=result.lower===null?null:+(result.difference>=.10&&result.lower>0);
                    links.push({social,sample,link,controlArm:names[k],measure,...result,clearsComparison});
                }
            }
        }
    }
    write('Sequences',sequences);write('Demonstrations',displays);
    write('LessonEffects',lessons);write('LinkEffects',links);
}
module.exports={teachingReport};
