'use strict';
// Compare every start with the original rule 100 schedule. No simulation.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {createHash}=require('node:crypto');
const {parse}=require('./Check.cjs');
const archive=path.resolve(__dirname,'../../Notes/Data/10.2/Practice');
const read=(dir,file)=>fs.readFileSync(path.join(dir,file),'utf8').replaceAll('\r\n','\n');
const modes=['original','contact','nuisance','lateShuffle','frozen','reset'];
const paid=r=>r.absorbed>0;
const count=(rows,condition)=>rows.filter(condition).length;
const mean=(rows,value)=>Number((rows.reduce((s,r,i)=>s+value(r,i),0)/rows.length).toFixed(6));
const key=r=>[r.id,r.block,r.phase,r.rotated,r.side,r.route].join('/');

function check(rows){
    assert.equal(rows.length,1064);
    const groups=new Map(),draws=new Map();
    for(const r of rows){
        const k=key(r);
        if(!groups.has(k))groups.set(k,new Map());
        const group=groups.get(k);
        assert(!group.has(r.arm)&&modes.includes(r.arm));
        group.set(r.arm,r);
        if(draws.has(r.block))assert.equal(r.rng,draws.get(r.block));
        draws.set(r.block,r.rng);
        assert.equal(paid(r),r.mealTick>0);
        if(r.pushes)assert(r.firstHeld&&r.firstPush>=r.firstHeld&&r.firstPush+r.pushes<=(r.mealTick||97));
        else assert(!r.firstPush&&!r.firstPulse);
        if(r.firstPulse)assert(r.firstPulse>=r.firstPush);
        assert.equal(!!r.firstRead,!!r.reads);
        if(r.firstRead){
            assert(r.firstRead>=7&&r.firstRead%6===1&&r.firstRead<=91);
            if(r.arm!=='nuisance')assert(r.firstPulse&&r.firstPulse<r.firstRead);
            if(r.arm==='lateShuffle')assert(r.firstRead>=25);
        }
        if(r.arm==='original')assert.equal(r.firstRead,0);
        if(['original','frozen','reset'].includes(r.arm))assert.equal(r.weightL1,0);
        const next=r.mealTick?1+6*Math.ceil(r.mealTick/6):0;
        assert.equal(r.feedbackTick,next<=96?next:0);
        if(r.priorEligibility)assert(r.firstRead&&r.firstRead<r.feedbackTick);
    }
    const results=[];
    function matched(start,test){
        const g=groups.get(key(start));
        assert(g,'Missing '+key(start));
        assert.equal(g.size,test?6:5);
        assert.equal(g.has('reset'),test);
        for(const [arm,base] of [['original','practiced'],['frozen','frozen']]){
            const r=g.get(arm);
            assert.equal(r.firstHeld,start[base+'Held']);
            assert.equal(r.pushes,start[base+'Moves']);
            assert.equal(r.mealTick,start[base+'Meal']);
            assert.equal(r.effort,start[base+'Effort']);
            assert.equal(r.net,start[base+'Net']);
        }
        groups.delete(key(start));
        results.push(g);
    }
    for(const r of parse(read(archive,'Training.csv'))){
        matched({...r,phase:r.route==='edge'?'distract':'practice',rotated:0},false);
    }
    for(const r of parse(read(archive,'Pairs.csv'))){
        const phase=r.context==='immediate'?(r.reverse?'reversed':'immediate'):(r.reverse?'reversedDelay':'delay');
        matched({...r,phase,rotated:+(r.context==='rotated'),block:10+['inward','outward','direct'].indexOf(r.route)},true);
    }
    assert.equal(groups.size,0);
    return results;
}

function report(groups){
    const lines=[];
    for(const arm of modes)for(const phase of ['practice','distract','immediate','delay','reversed','reversedDelay'])
        for(const rot of [0,1])for(const route of ['inward','outward','direct','edge']){
            const set=groups.filter(g=>{
                const r=g.get(arm);
                return r&&r.phase===phase&&r.rotated===rot&&r.route===route;
            });
            if(!set.length)continue;
            const rows=set.map(g=>g.get(arm)),contact=set.map(g=>g.get('contact'));
            lines.push({arm,phase,rot,route,starts:rows.length,pushed:count(rows,r=>r.pushes),
                paid:count(rows,paid),paidAfterPush:count(rows,r=>paid(r)&&r.pushes),
                read:count(rows,r=>r.firstRead),readByMeal:count(rows,r=>r.firstRead&&r.firstRead<=r.mealTick),
                eligibleAtFeedback:count(rows,r=>r.priorEligibility>0),
                onlyContact:count(rows,(r,i)=>paid(contact[i])&&!paid(r)),
                onlyArm:count(rows,(r,i)=>paid(r)&&!paid(contact[i])),
                meanNet:mean(rows,r=>r.net),contactMinusArm:mean(rows,(r,i)=>contact[i].net-r.net)});
        }
    return lines;
}
if(require.main===module){
    const dir=process.argv[2];
    assert(dir,'Supply the directory printed by Run.ps1 -Pressure');
    const raw=read(dir,'Pressure.csv'),rows=parse(raw);
    const groups=check(rows);
    const hash=createHash('sha256').update(raw).digest('hex');
    assert.equal(hash,'dbc9c3d1bfec7a1645a4a91d62aa5c638b2bab2dbadd3011db52d1d2227045e3');
    const results=report(groups),keys=Object.keys(results[0]);
    console.log(keys.join(','));
    for(const r of results)console.log(keys.map(k=>r[k]).join(','));
    console.error('PASS 1,064 starts, 368 matched baseline paths, LF SHA-256',hash);
}
module.exports={check,report};
