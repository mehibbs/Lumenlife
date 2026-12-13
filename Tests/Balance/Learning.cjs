'use strict';
const path=require('node:path'),assert=require('node:assert/strict');
const {root,dir,read,save,sum,mean,paired}=require('./Stats.cjs');
const records=read('Probe.csv');
const historical=read(path.relative(dir,path.join(root,'Notes/Data/6.0/Probe.csv')));
const refs=['active','frozen','readout','long'];
const old=rows=>rows.filter(x=>refs.includes(x.arm));
assert.equal(records.length,64*2*11*8*4);
const original=old(historical),checked=old(records);
assert.equal(checked.length,original.length);
checked.forEach((row,i)=>assert.deepEqual(row,original[i]));
console.log('Matched '+old(records).length+' archived learning records.');
const sets=Object.groupBy(records,r=>r.arm);
const scores=[],table=[];
for(const [arm,rows] of Object.entries(sets)){
    for(const [seed,trials] of Object.entries(Object.groupBy(rows,r=>r.seed))){
        const score=(task,gap,through)=>{
            const pair=trials.filter(r=>r.task===task&&r.through===through&&r.gap===gap);
            assert(pair.length===2&&pair[0].mapping===-pair[1].mapping&&pair[0].attempts===pair[1].attempts);
            return 100*mean(pair,r=>r.correct/r.attempts);
        };
        const end=trials.filter(r=>r.task==='credit'&&r.through===256);
        scores.push({arm,seed:+seed,delay2:score('credit',2,256),delay8:score('credit',8,256),
            delay16:score('credit',16,256),reverse:score('reversal',0,128),restore:score('reversal',0,192),
            remember8:score('remember',8,256),update:mean(end,r=>r.updateL1/256)});
    }
}
for(const key of Object.keys(scores[0]).slice(2)){
    for(const arm of Object.keys(sets)){
        const base=scores.filter(r=>r.arm==='active'),group=scores.filter(r=>r.arm===arm);
        assert.equal(base.length,64);
        const changes=group.map((r,i)=>{assert.equal(r.seed,base[i].seed);return r[key]-base[i][key];});
        table.push({key,arm,control:mean(base,r=>r[key]),value:mean(group,r=>r[key]),...paired(changes)});
    }
}
save('LearningSeeds',scores);
save('Learning',table);
console.table(table.filter(r=>r.arm==='scaled88'||r.key==='delay8').map(r=>
    [r.key,r.arm,...[r.control,r.value,r.diff,r.lower,r.upper].map(v=>v.toFixed(3))]));
