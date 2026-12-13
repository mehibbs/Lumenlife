'use strict';
const assert=require('node:assert/strict');
const {read,save,mean,sum}=require('../Balance/Stats.cjs');

module.exports=function analyse(settings){
    const {score,groups,seeds,worlds,contrast}=settings;
    if(!score)return require('./Choices.cjs')(settings);
    const raw=read('Scores.csv'),bins=read('Bins.csv'),examples=read('Examples.csv');
    const targets=['range','contact','hit','food','energy'];
    const models=['online','pooled','shuffled','neutral','fixed','persistence'];
    const accuracy=[],effects=[],calibration=[];
    assert.equal(raw.length,seeds.length*groups.length*2*2*targets.length*models.length);
    assert(raw.every(r=>r.n>0&&r.squared>=0&&r.absolute>=0));
    for(const social of groups)for(const ticks of [6,24])for(const target of targets){
        const key={social,ticks,target},h=ticks===6?'short':'long';
        const inBlock=r=>r.social===social&&r.ticks===ticks&&r.target===target;
        const block=raw.filter(inBlock);
        const grouped=bins.filter(inBlock);
        const binary=target==='contact'||target==='hit';
        for(const warm of [0,1]){
            const rows=model=>block.filter(r=>r.warm===warm&&r.model===model).sort((a,b)=>a.seed-b.seed);
            const primary=rows('online');
            const loss=r=>r.squared/r.n;
            for(const r of primary){
                const last=worlds.find(w=>w.seed===r.seed&&w.social===social&&w.tick===28800);
                assert.equal(last[h+'Done']+last[h+'Pending'],last.decisions);
                const expected=last[h+'Done']-(target==='range'?last[h+'Dead']:0);
                if(warm)assert(r.n<expected);
                else assert.equal(r.n,expected);
                const totals=grouped.filter(b=>b.seed===r.seed&&b.warm===warm);
                assert.equal(sum(totals,b=>b.n),r.n);
                for(const field of ['truth','estimate'])assert(Math.abs(sum(totals,b=>b[field])-r[field])<1e-4);
            }
            for(const model of models){
                const values=rows(model);
                assert.deepEqual(values.map(r=>r.seed),seeds);
                for(const [i,r] of values.entries()){
                    assert(r.n===primary[i].n&&r.truth===primary[i].truth);
                    if(binary)assert(r.estimate>=0&&r.estimate<=r.n&&r.truth>=0&&r.truth<=r.n);
                }
                accuracy.push({...key,warm,model,n:sum(values,r=>r.n),
                    observed:mean(values,r=>r.truth/r.n),predicted:mean(values,r=>r.estimate/r.n),
                    mae:mean(values,r=>r.absolute/r.n),mse:mean(values,loss)});
                if(model!=='online')effects.push({...key,warm,control:model,
                    ...contrast(values.map(loss),primary.map(loss))});
            }
        }
        for(const warm of [0,1])for(let bucket=0;bucket<7;bucket++){
            const values=grouped.filter(r=>r.bucket===bucket&&r.warm===warm);
            if(!values.length)continue;
            const n=sum(values,r=>r.n);
            calibration.push({...key,warm,bucket,seas:values.length,n,predicted:sum(values,r=>r.estimate)/n,
                observed:sum(values,r=>r.truth)/n});
        }
    }
    for(const r of examples){
        assert.equal(r.run,'score-'+r.seed+'-'+r.social);
        assert(r.epoch>0&&r.id>0&&r.issue>0&&[6,24].includes(r.ticks));
        if(r.died){
            assert(r.revealed>=r.issue&&r.revealed<r.issue+r.ticks);
            assert(r.actualRange==='NA'&&r.actualEnergy===-r.startEnergy);
        }else assert.equal(r.revealed,r.issue+r.ticks);
        assert((r.actualFood>0)===!!r.actualHit);
    }
    for(const social of groups)for(const ticks of [6,24]){
        const sample=examples.filter(r=>r.seed===709&&r.social===social&&r.ticks===ticks);
        assert(sample.some(r=>r.died)&&sample.some(r=>r.kind===0&&r.id===1));
    }
    save('Scores',raw);save('Accuracy',accuracy);save('Contrasts',effects);
    save('Calibration',calibration);save('Examples',examples);
    require('./Inspect.cjs')(settings,examples,accuracy);
    console.table(accuracy.filter(r=>!r.warm&&r.model==='online'));
};
