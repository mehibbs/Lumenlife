'use strict';
const assert=require('node:assert/strict');
const {read,save}=require('./Files.cjs');
const departures=read('Departures.csv'),results=read('Results.csv');
const tasks=['reliable','depleted','standing','moved','removed'];
const arms=['intact','cleared','rotated','precise','drift'];
const sum=(a,f=x=>x)=>a.reduce((n,x)=>n+Number(f(x)),0);
const mean=(a,f)=>{assert(a.length);return sum(a,f)/a.length;};
const pilots=[],outcomes=[],contrasts=[],cases=[],errors=[],overlap=[];
const metrics={
    returnPct:r=>100*(r.first>0),
    benefitPct:r=>100*r.benefit,
    efficiency:r=>r.efficiency,
    againPct:r=>100*r.again,
    lateSeconds:r=>r.late/16,
    loopSeconds:r=>r.loop/16,
    awayPct:r=>100*r.away,
    energy:r=>r.energy,
    gain:r=>r.gain,
    distance:r=>r.distance
};

// Same whole-seed resampling scheme as the earlier paired studies.
function paired(d){
    let rng=90593;
    const draws=new Float64Array(10000);
    for(let i=0;i<draws.length;i++){
        let total=0;
        for(let j=0;j<d.length;j++){
            rng=(Math.imul(rng,1664525)+1013904223)>>>0;
            total+=d[Math.floor(rng*d.length/4294967296)];
        }
        draws[i]=total/d.length;
    }
    draws.sort();
    return {diff:mean(d),low:draws[249],high:draws[9749],positive:sum(d,x=>x>0),negative:sum(d,x=>x<0)};
}

// Each enrolled founder has one outbound course per terrain. Require the
// complete matched set after departure, including unsuccessful searches.
let di=0,ri=0;
for(let seed=71001;seed<=71048;seed++)for(const terrain of [0,1]){
    const rows=tasks.map(()=>arms.map(()=>[])),forks=[];
    for(let id=1;id<=30;id++){
        const d=departures[di++];
        assert(d.seed===seed&&d.terrain===terrain&&d.id===id);
        if(!d.fork)continue;
        assert(d.age>96&&d.fork<=288&&d.fork>d.age&&d.range>(terrain?180:132));
        forks.push(d);
        for(const task of terrain?[2,3,4]:[0,1])for(let arm=0;arm<arms.length;arm++){
            const r=results[ri++];
            assert(r.seed===seed&&r.id===id&&r.task===task&&r.arm===arm);
            assert(r.alive===1&&r.distance>0&&r.energy>0&&r.first>=0&&r.first<=384);
            assert(r.benefit===+(r.gain>=.056));
            assert(![1,4].includes(task)||r.gain===0);
            assert((r.first>0)===(r.efficiency>0));
            assert(!r.again||r.first);
            const first=rows[terrain?2:0][arm].at(-1);
            if(task!==(terrain?2:0))assert.equal(r.turn,first.turn);
            rows[task][arm].push(r);
        }
    }
    assert(forks.length);
    errors.push({seed,terrain:terrain?'cover':'patch',started:30,departed:forks.length,age:mean(forks,d=>d.age/16),
        travel:mean(forks,d=>d.travel),range:mean(forks,d=>d.range),error:mean(forks,d=>d.error),
        precise:mean(forks,d=>d.precise),drift:mean(forks,d=>d.drift)});
    for(const task of terrain?[2,3,4]:[0,1])for(let arm=0;arm<arms.length;arm++){
        const a=rows[task][arm],ref=rows[task][1],intact=rows[task][0];
        assert(a.every((v,i)=>v.id===ref[i].id&&v.id===intact[i].id));
        const totals={seed,task:tasks[task],arm:arms[arm],departed:a.length,
            reached:sum(a,r=>r.first>0),benefited:sum(a,r=>r.benefit),again:sum(a,r=>r.again),
            changed:a.filter((r,i)=>r.turn!==ref[i].turn).length,
            sign:a.filter((r,i)=>Math.sign(r.turn)!==Math.sign(ref[i].turn)).length};
        for(const [key,f] of Object.entries(metrics))totals[key]=mean(a,f);
        pilots.push(totals);
        if(arm){
            for(const metric of ['first','benefit']){
                if(metric==='benefit'&&[1,4].includes(task))continue;
                let counts=overlap.find(c=>c.task===tasks[task]&&c.control===arms[arm]&&c.metric===metric);
                if(!counts){
                    counts={task:tasks[task],control:arms[arm],metric,both:0,intactOnly:0,controlOnly:0,neither:0};
                    overlap.push(counts);
                }
                a.forEach((r,i)=>{
                    counts[intact[i][metric]?(r[metric]?'both':'intactOnly'):(r[metric]?'controlOnly':'neither')]++;
                });
            }
            continue;
        }
        const event=task===0||task===2||task===3?r=>r.benefit:r=>+(r.first>0);
        for(const difference of [-1,1]){
            if(cases.some(r=>r.task===tasks[task]&&r.difference===difference))continue;
            const idx=a.findIndex((r,i)=>event(r)-event(ref[i])===difference);
            if(idx>=0){
                const v=a[idx],q=ref[idx],d=forks[idx];
                cases.push({seed,task:tasks[task],id:v.id,difference,fork:d.fork,error:d.error,range:d.range,
                    first:v.first,clearFirst:q.first,gain:v.gain,clearGain:q.gain,energy:v.energy,clearEnergy:q.energy});
            }
        }
    }
}
assert.equal(di,departures.length);assert.equal(ri,results.length);
for(const [block,start,end] of [['initial',71001,71024],['repeat',71025,71048],['all',71001,71048]]){
    const n=end-start+1;
    for(const task of tasks){
        const subset=pilots.filter(r=>r.task===task&&r.seed>=start&&r.seed<=end);
        const reference=subset.filter(r=>r.arm==='intact');
        for(const arm of arms){
            const a=subset.filter(r=>r.arm===arm);
            assert.equal(a.length,n);
            assert(a.every((r,i)=>r.seed===start+i&&r.departed===reference[i].departed));
            const totals={block,task,arm,started:n*30};
            for(const key of ['departed','reached','benefited','again','changed','sign'])totals[key]=sum(a,r=>r[key]);
            for(const k of Object.keys(metrics)){
                totals[k]=mean(a,r=>r[k]);
                if(arm!=='intact')contrasts.push({block,task,control:arm,metric:k,...paired(a.map((r,i)=>reference[i][k]-r[k]))});
            }
            // Also retain differences per starter, so failures to leave stay visible.
            if(arm!=='intact')for(const key of ['reached','benefited']){
                contrasts.push({block,task,control:arm,metric:key+'Per100Starts',
                    ...paired(a.map((r,i)=>100*(reference[i][key]-r[key])/30))});
            }
            outcomes.push(totals);
        }
    }
}
save('BySeed',pilots);save('Odometry',errors);save('Courses',outcomes);save('Differences',contrasts);save('Examples',cases);save('Overlap',overlap);
console.log('Verified',di,'starts and',ri,'matched follow-up rows');
console.table(outcomes.filter(r=>r.block==='all'&&['intact','cleared'].includes(r.arm))
    .map(({task,arm,departed,reached,benefited,again,sign})=>({task,arm,departed,reached,benefited,again,sign})));

// The missed-site drill is a follow-up on a selected subset. Never pool its
// trajectories with the original courses or condition on clearing succeeding.
const details=read('Misses.csv'),out=[],pairs=[];
const seen=new Set();
for(let i=0;i<details.length;i+=3){
    const d=details[i],key=[d.seed,d.task,d.id].join('/');
    assert(!seen.has(key)&&[1,4].includes(d.task));
    seen.add(key);
    const before=results.find(r=>r.seed===d.seed&&r.task===d.task&&r.id===d.id&&!r.arm);
    assert(before.first&&before.first<d.decision&&d.decision<=384);
    for(let j=0;j<3;j++){
        const r=details[i+j];
        for(const k of ['seed','task','id','decision','expiry'])assert.equal(r[k],d[k]);
        assert.equal(r.arm,j);
        assert(!r.back||(r.escaped&&r.escaped<r.back));
        assert(!r.away||(r.alive&&r.escaped));
    }
}
for(const task of [1,4]){
    const group=details.filter(r=>r.task===task);
    const seeds=Array.from(new Set(group.map(r=>r.seed)));
    for(const arm of [0,1,2]){
        const a=group.filter(r=>r.arm===arm);
        out.push({task:tasks[task],arm:arms[arm],seeds:seeds.length,visits:a.length,escaped:sum(a,r=>r.escaped>0),
            back:sum(a,r=>r.back>0),alive:sum(a,r=>r.alive),away:sum(a,r=>r.away),
            nearbySeconds:mean(a,r=>r.nearby/16),lateSeconds:mean(a,r=>r.late/16)});
        if(!arm)continue;
        for(const [metric,f] of Object.entries({awayPct:r=>r.away*100,backPct:r=>100*(r.back>0),nearbySeconds:r=>r.nearby/16})){
            const d=seeds.map(seed=>{
                const byArm=i=>mean(group.filter(r=>r.seed===seed&&r.arm===i),f);
                return byArm(0)-byArm(arm);
            });
            pairs.push({task:tasks[task],control:arms[arm],metric,seeds:seeds.length,...paired(d)});
        }
    }
}
save('Misses',details);save('AfterMiss',out);save('MissDifferences',pairs);
console.table(out);
