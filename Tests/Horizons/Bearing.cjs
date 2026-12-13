'use strict';
const path=require('node:path'),assert=require('node:assert/strict');
const [repo,output]=process.argv.slice(2);
const {read,save,sum,mean,paired}=require(path.resolve(repo,'Tests/Balance/Stats.cjs'));
const families=require(path.resolve(repo,'Tests/Balance/Families.cjs'));
const archive=read(path.relative(output,path.resolve(repo,'Notes/Data/7.1/Survey/Field.csv')));
const seas=[],comparisons=[],screens=[];
for(let seed=71001;seed<=71048;seed++){
    const field=read('angles-'+seed+'.csv'),all=read('lives-'+seed+'.csv');
    const old=archive.find(x=>x.seed===seed&&!x.frozen&&x.tick===28800);
    assert.equal(field.length,3);
    for(const [arm,f] of field.entries()){
        assert(arm===f.arm&&f.seed===seed&&f.calibration===field[0].calibration);
        if(!arm)for(const k of ['hash','tideHash','epoch','births','deaths','drains','bodyTicks','paid'])assert.equal(f[k],old[k]);
        const rows=all.filter(r=>r.arm===arm);
        assert.equal(rows.length,f.epoch*30+f.births);
        assert.equal(sum(rows,r=>!!r.end),f.deaths);
        assert.equal(sum(rows,r=>r.paid),f.paid);
        assert.equal(sum(rows,r=>r.hits),sum(rows,r=>r.pursuits));
        const roles=families(seed,rows).roles;
        for(const group of roles)screens.push({arm,...group});
        const use=rows.filter(r=>r.end&&r.end-r.start>=960&&r.food+r.stolen>=30);
        assert.equal(roles[0].eligible,use.length);
        seas.push({...f,meanNet:f.net/f.paid,paidRate:16000*f.paid/f.bodyTicks,
            returnedPct:f.returned*100/f.paid,costlyPct:f.negative*100/f.paid,
            main:roles[0].percent,broad:roles[1].percent,strict:roles[2].percent,
            drainShare:mean(use,r=>r.stolen/(r.food+r.stolen)),
            fang:mean(use,r=>r.fang),plate:mean(use,r=>r.plate),
            foodRate:f.food*1600/f.bodyTicks,turnPct:f.turnTicks*100/f.bodyTicks,
            extinct:Number(f.epoch>1),seconds:f.bodyTicks/16,empty:f.emptyTicks/16});
    }
}
for(const group of ['first','repeat']){
    const cohort=seas.filter(r=>(r.seed<=71024)===(group==='first'));
    const a=cohort.filter(r=>r.arm===1);
    for(const reference of [0,2]){
        const b=cohort.filter(r=>r.arm===reference);
        assert(a.every((x,i)=>x.seed===b[i].seed));
        for(const metric of ['main','broad','strict','paidRate','meanNet','returnedPct','costlyPct','drainShare','fang','plate',
                             'foodRate','food','turnPct','births','founders','extinct','seconds','empty','gifts','pearls','shared']){
            comparisons.push({group,reference,metric,directional:mean(a,x=>x[metric]),control:mean(b,x=>x[metric]),
                ...paired(a.map((x,i)=>x[metric]-b[i][metric]))});
        }
    }
}
save('Angles',seas);save('Diet',screens);save('AngleEffects',comparisons);
console.log('Matched all 48 reference hash pairs. Comparisons are directional minus ordinary (0) or matched uniform (2).');
