'use strict';
const assert=require('node:assert/strict');
const {rows,write,ticks}=require('../WorkingShore/Tables.cjs');
const {arms,comparisons,check,compare}=require('./Budget.cjs');
const {score}=require('./Score.cjs');
const last=Number(process.argv[2]||71004);
assert([71004,71024,71048].includes(last));
const seeds=[709,...Array.from({length:last-71000},(_,i)=>71001+i)];
const states=[],hits=[],cases=[],supplies=[],paths=[];
const kinds=['none','untouched','linked','handled','placed'];
function read(seed,rules,file){return [...rows([seed,rules,file].join('-')+'.csv')]}
function arm(r,k){
    const out={};
    for(const name of ['X','Y','Eater','Energy','Common','Expired','Missing','Interrupt','Other'])
        out[name.toLowerCase()]=r[k+name];
    return out;
}
for(const seed of seeds){
    const input=new Map();
    for(const rules of arms){
        const world=read(seed,rules,'Field'),stock=read(seed,rules,'Stock');
        assert.equal(stock.length,4);assert.equal(world.length,4);
        for(const [i,r] of world.entries()){
            const v=stock[i];
            assert(r.seed===seed&&r.rules===rules&&v.seed===seed&&v.rules===rules&&r.tick===ticks[i]&&r.tick===v.tick);
            states.push({...r,...v,unresolved:0});
        }
        const supply=read(seed,rules,'Supply');
        input.set(rules,supply);
        for(const r of stock){
            const before=supply.filter(v=>v.tick>0&&v.tick<=r.tick);
            assert.equal(before.filter(v=>v.type===1).length,r.arrivals);
            assert.equal(before.filter(v=>v.type===2).length,r.pearlsIn);
        }
        const contacts=read(seed,rules,'Hits');
        assert.equal(contacts.filter(r=>r.first).length,stock[3].primary);
        assert.equal(contacts.filter(r=>r.streak===16).length,stock[3].traps);
        const data=read(seed,rules,'Trace');
        const grouped=Map.groupBy(data,r=>[r.start,r.light,r.generation,r.once].join('/'));
        for(const r of contacts){
            const c={...r,kind:kinds[r.kind]};
            hits.push(c);
            if(!r.eligible)continue;
            for(const once of [0,1]){
                const key=[r.tick,r.light,r.generation,once].join('/');
                if(once&&!grouped.has(key))continue;
                const sample=grouped.get(key);
                assert(sample,'Missing replay '+key);
                const trace=sample.map(v=>({...v,sameStart:1,on:arm(v,'on'),off:arm(v,'off')}));
                const out=score(c,trace,once?'once':'continuous');
                cases.push({seed,rules,epoch:r.epoch,tick:r.tick,light:r.light,birth:r.birth,generation:r.generation,
                    piece:r.piece,born:r.born,revision:r.revision,grab:r.grab,kind:c.kind,holder:r.holder,
                    release:r.release,releaseAge:r.release?r.tick-r.release:0,...out});
                for(const v of sample)paths.push({seed,...v});
                grouped.delete(key);
            }
        }
        assert.equal(grouped.size,0);
    }
    for(const [control,candidate] of comparisons){
        const a=input.get(control),b=input.get(candidate);
        let i=0;
        while(i<a.length&&i<b.length&&JSON.stringify(a[i])===JSON.stringify(b[i]))i++;
        const firstMismatch=i===a.length&&i===b.length?0:Math.min(a[i]?.tick??Infinity,b[i]?.tick??Infinity);
        supplies.push({seed,control,candidate,matchedPrefix:i,firstMismatch,controlRows:a.length,candidateRows:b.length});
    }
}
check(states,seeds);
const {tests,means}=compare(states,71001,last-71000);
for(const [name,data] of Object.entries({Field:states,Contacts:hits,Cases:cases,Supply:supplies,Margins:tests,Effects:means,Paths:paths}))
    write(name+'.csv',data);
for(const seed of seeds){
    const trial=cases.filter(r=>r.seed===seed&&r.mode==='continuous');
    console.log(seed,trial.length,'first contacts,',trial.filter(r=>r.worked).length,'worked,',
        trial.filter(r=>r.retained).length,'retentions,',trial.filter(r=>r.benefit).length,'guest benefits');
}
