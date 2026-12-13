'use strict';
const assert=require('node:assert/strict');
const {census,select,read,write,sum,check}=require('./Census.cjs');
const [mode,...sample]=process.argv.slice(2),seeds=sample.map(Number);
assert(['--report','--select'].includes(mode));
assert(seeds.length&&seeds.every((s,i)=>Number.isInteger(s)&&s>=71001&&s<=71048&&(!i||s>seeds[i-1])));
const waters=[],out={};
function add(file,row){(out[file]??=[]).push(row);}
for(const seed of seeds)for(const social of [0,1]){
    for(const arm of ['usual','frozen','noGrip']){
        if(mode==='--select'&&arm!=='usual')continue;
        const r=census(seed,social,arm);
        const {settlements,...rest}=r.stats;
        waters.push({...rest,nearbyPairs:settlements});
        if(arm!=='usual')continue;
        if(mode==='--select'){
            select(r);
            continue;
        }
        const base={seed,social},get=what=>read(what+'-'+seed+'-'+social+'.csv');
        const [replay]=get('replay');
        check(replay,r.stats,'tick hash tideHash socialHash');
        check(get('end')[0],r.stats,'tick hash tideHash socialHash');
        const supply=get('supply');
        assert.equal(supply.length,r.sites.length*3);
        for(const p of r.sites){
            const arms=supply.filter(v=>v.site===p.site);
            assert.deepEqual(arms.map(v=>v.mode),[0,1,2]);
            for(const row of arms){
                check(row,p,'epoch enrol');
                if(row.matched)check(row,arms[0],'inputs local pearls');
                add('SamePlace',{...base,type:p.type,...row});
            }
            p.supply=arms;
        }
        assert.equal(replay.cases,r.trials.length);
        const trials=get('trials');
        assert.equal(trials.length,4*r.trials.length);
        for(const t of r.trials){
            const cases=trials.filter(x=>x.block===t.block);
            assert.deepEqual(cases.map(x=>x.mode),[0,1,2,3]);
            for(const v of cases){
                check(v,t,'block grab tick maker p q');
                assert.equal(v.start,cases[0].start);
                assert.equal(v.alive,+!v.died);
                if(v.mode!==2)assert(Math.abs(v.carrying-t.effort)<1e-6);
                assert(v.saving>=v.guestSaving&&v.guestSaving>=0&&v.applied>0);
                add('Forks',{...base,origin:t.epoch,bp:t.bp,rp:t.rp,bq:t.bq,rq:t.rq,restored:t.restored,...v});
            }
        }
        for(const c of r.camera)add('Camera',{...base,...c});
        for(const c of r.credit)if(c.epoch>1)add('AfterRestart',{...base,...c});
        require('./Sites.cjs').follow(r,get,add);
    }
}
if(seeds.length===48){
    for(const [social,a,b] of [[0,399,283],[1,356,345]]){
        const set=waters.filter(r=>r.social===social&&r.arm==='usual');
        assert.equal(sum(set.slice(0,24),r=>r.homes),a);
        assert.equal(sum(set.slice(24),r=>r.homes),b);
    }
}
console.log('Verified historical episodes, directed encounters and four native checkpoints for',2*seeds.length,'development histories');
if(mode==='--report'){
    out.Seas=waters;
    out.Handoff=read('Handoff.csv');
    require('./Checks.cjs').validate(out,seeds);
    require('./Effects.cjs').summarise(out,add);
    for(const [name,rows] of Object.entries(out))write(name,rows);
}
