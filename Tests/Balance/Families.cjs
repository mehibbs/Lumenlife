'use strict';
const assert=require('node:assert/strict');
const {sum,mean}=require('./Stats.cjs');
const ratio=l=>l.stolen/(l.food+l.stolen);
const habitat=l=>{
    const times=[l.deep,l.shallows,l.coast,l.high];
    return times.indexOf(Math.max(...times));
};
function roles(seed,eligible,screen){
    const events=[],chain=new Map(),minimum=screen==='broad'?1:2;
    const counts=[0,0,0],max=[0,0,0];
    for(const l of eligible){
        const intake=l.food+l.stolen;
        const role=l.paid>=minimum&&(screen==='strict'?l.pursued:l.stolen)>=intake*(screen==='broad'?.35:.5)?1:
            l.hits>=minimum&&!l.pursuits&&l.stolen<=intake*(screen==='broad'?.20:.10)?2:0;
        if(!role)continue;
        const p=chain.get(l.parent),depth=p?.role===role?p.depth+1:1;
        chain.set(l.id,{role,depth});
        max[role]=Math.max(max[role],depth);
        counts[role]++;
        events.push([l.start+960,role,1],[l.end,role,-1]);
    }
    events.sort((a,b)=>a[0]-b[0]||a[2]-b[2]);
    let prior=0,total=0,longest=0,run=0;
    const n=[0,0,0];
    for(const [t,role,delta] of events){
        if(t>prior){
            if(n[1]>=3&&n[2]>=3){
                total+=t-prior;run+=t-prior;
                longest=Math.max(longest,run);
            }else run=0;
        }
        n[role]+=delta;
        prior=t;
    }
    assert(!n[1]&&!n[2]);
    return {seed,screen,eligible:eligible.length,hunter:counts[1],prey:counts[2],hLongest:max[1],pLongest:max[2],
        seconds:total/16,percent:100*total/57600,longest:longest/16};
}
module.exports=function families(seed,rows){
    const accepted=rows.filter(l=>l.end&&l.end-l.start>=960&&l.food+l.stolen>=30);
    const lookup=new Map(),groups=new Map();
    for(const l of rows){
        const parent=lookup.get(l.parent);
        if(l.parent)assert(parent.epoch===l.epoch&&parent.root===l.root&&parent.gen+1===l.gen);
        else assert(l.root===l.id&&l.gen===1);
        lookup.set(l.id,l);
    }
    const peers=Object.groupBy(accepted,l=>[l.epoch,l.gen,habitat(l)].join('/'));
    for(const l of accepted)groups.set(l.id,l);
    const contrasts=[];
    for(const l of accepted){
        const p=groups.get(l.parent);
        if(!p)continue;
        const candidates=peers[[l.epoch,l.gen,habitat(l)].join('/')].filter(x=>x.parent!==l.parent);
        if(!candidates.length)continue;
        const compare=fn=>mean(candidates,x=>Math.abs(fn(p)-fn(x)))-Math.abs(fn(p)-fn(l));
        contrasts.push({diet:compare(ratio),fang:compare(x=>x.fang),plate:compare(x=>x.plate)});
    }
    const groupsByGen=[];
    for(const first of [1,11,21,31]){
        const cohort=accepted.filter(l=>l.gen>=first&&l.gen<first+10);
        if(cohort.length)groupsByGen.push({seed,first,n:cohort.length,fang:mean(cohort,x=>x.fang),
            plate:mean(cohort,x=>x.plate),drain:mean(cohort,ratio),pursuit:mean(cohort,x=>x.pursued/(x.food+x.stolen)),
            mixed:mean(cohort,l=>ratio(l)>=.1&&ratio(l)<.5),buds:mean(cohort,l=>l.buds)});
    }
    const resemblance={seed,pairs:contrasts.length};
    for(const key of ['diet','fang','plate'])resemblance[key]=contrasts.length?mean(contrasts,r=>r[key]):null;
    return {roles:['primary','broad','strict'].map(screen=>roles(seed,accepted,screen)),groupsByGen,resemblance};
};
