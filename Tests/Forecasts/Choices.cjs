'use strict';
const assert=require('node:assert/strict');
const {read,save,mean,sum}=require('../Balance/Stats.cjs');
const tasks=['natural','crossing','hidden','shared','switched'];
const columns=['food24','energy24','alive24','food','energy','alive','births','received','joined','hidden'];
module.exports=function analyse({seeds,groups,arms,worlds,contrast}){
    const choices=read('Choices.csv');
    const cases=[],keys=new Set(),counts=[],blocks=new Map();
    for(let i=0;i<choices.length;i+=arms.length){
        const group=choices.slice(i,i+arms.length);
        assert.deepEqual(group.map(r=>r.arm),arms.map((_,j)=>j));
        const x=group[0],{run,seed,social,epoch,tick,id,task,side,peer}=x;
        const key={run,seed,social,epoch,tick,id,task,side,peer};
        assert(run==='steer-'+seed+'-'+social&&seeds.includes(seed)&&groups.includes(social));
        assert(tick>=961&&(tick-1)%192===0&&tick+95<=28800&&id>0&&epoch>0);
        assert(tasks[task]&&(task?Math.abs(side)===1&&((tick-1)%960===0):!side));
        assert((task===2||task===3)===(peer>0)&&peer!==id);
        const unique=JSON.stringify(key);
        assert(!keys.has(unique));keys.add(unique);
        for(const r of group){
            for(const k in key)assert.equal(r[k],key[k]);
            assert(Math.abs(r.turn)<=1&&r.food24>=0&&r.food>=r.food24);
            assert(r.alive<=r.alive24&&(!r.energy||r.alive)&&(!r.energy24||r.alive24));
            if(task)assert(r.energy===r.energy24&&r.food===r.food24);
            if(!r.arm)assert(!r.rng24&&!r.rng);
        }
        const name=[seed,social,task].join('/');
        if(!blocks.has(name))blocks.set(name,[]);
        blocks.get(name).push(group);
        // Keep all non-tied natural food results and one tie per seed for inspection.
        if(!task&&(x.food24!==group[1].food24||x.food!==group[1].food||blocks.get(name).length===1))cases.push(...group);
    }
    const paired=[];
    for(const social of groups)for(const [task,label] of tasks.entries()){
        const sample=seeds.map(seed=>blocks.get([seed,social,task].join('/'))??[]);
        const perArm=arms.map(()=>[]);
        for(const [index,rows] of sample.entries()){
            const seed=seeds[index];
            const baseline=worlds.find(r=>r.seed===seed&&r.social===social&&r.tick===28800&&!r.variant);
            if(!task){
                assert(baseline.slots===145&&baseline.sampled===rows.length&&baseline.verified===rows.length);
            }else{
                assert.equal(sum(rows,g=>g[0].side),0);
                assert.equal(rows.length,blocks.get([seed,social,1].join('/')).length);
                for(let i=0;i<rows.length;i+=2){
                    assert(rows[i][0].side===-1&&rows[i+1][0].side===1);
                    for(const k of ['tick','epoch','id','peer'])assert.equal(rows[i][0][k],rows[i+1][0][k]);
                }
            }
            assert(rows.length>0);
            for(const [arm,name] of arms.entries()){
                const values=rows.map(g=>g[arm]);
                const record={seed,social,task:label,arm:name,n:rows.length,
                    changed:sum(rows,g=>g[0].turn!==g[arm].turn),
                    meanTurnChange:mean(rows,g=>Math.abs(g[0].turn-g[arm].turn)),
                    rng24:sum(values,r=>r.rng24),rng:sum(values,r=>r.rng)};
                for(const metric of columns)record[metric]=mean(values,r=>r[metric]);
                counts.push(record);
                perArm[arm].push(record);
            }
        }
        for(const arm of [0,2,3,4]){
            const pairs=sample.flat();
            for(const metric of columns){
                if(task&&['food','energy','alive'].includes(metric))continue;
                if(task!==2&&metric==='hidden')continue;
                const wins=sum(pairs,g=>g[1][metric]>g[arm][metric]);
                const losses=sum(pairs,g=>g[1][metric]<g[arm][metric]);
                const stats=contrast(perArm[arm].map(r=>r[metric]),perArm[1].map(r=>r[metric]));
                paired.push({social,task:label,control:arms[arm],metric,
                    pairs:pairs.length,higher:wins,lowerCount:losses,tied:pairs.length-wins-losses,...stats});
            }
        }
    }
    save('Trials',counts);save('Pairs',paired);save('Cases',cases);
    console.table(paired.filter(r=>r.task==='natural'&&r.metric==='food24'));
};
