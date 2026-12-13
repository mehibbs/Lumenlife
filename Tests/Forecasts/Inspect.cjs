'use strict';
const assert=require('node:assert/strict');
const {read,save,mean,sum}=require('../Balance/Stats.cjs');
const {key,index}=require('./View.cjs');
const close=(a,b)=>assert(Math.abs(a-b)<1e-6,a+' differs from '+b);
module.exports=function inspect({groups,seeds,contrast},examples,accuracy){
    const starts=read('Issued.csv'),ends=read('Revealed.csv'),contacts=read('Contacts.csv');
    const view=index(starts,ends);
    assert.equal(starts.length,ends.length);
    assert(!index(starts,[])(starts[0],9600).actual);
    for(const p of starts){
        const e=view(p,p.issue+p.ticks).actual;
        assert(p.run==='score-709-'+p.social&&p.seed===709&&p.epoch===1);
        assert(p.priorN===Math.max(p.ordinal-p.ticks/6,0)&&p.binN<=p.priorN);
        close(p.pooled,p.priorTouches/(p.priorN||1));
        close(p.contact,(p.binTouches+6*p.pooled)/(p.binN+6));
        if(e.died)assert(e.revealed>=p.issue&&e.revealed<p.issue+p.ticks&&e.actualRange==='NA');
        else assert.equal(e.revealed,p.issue+p.ticks);
        assert.equal(view(p,p.issue-1),null);
        assert(!view(p,e.revealed-1)?.actual);
        assert.equal(view(p,e.revealed).actual,e);
        assert.equal(view({...p,epoch:2},e.revealed),null);
        assert.equal(view({...p,run:p.run+'-restart'},e.revealed),null);
        assert.equal(view({...p,social:1-p.social},e.revealed),null);
        const prior=examples.find(x=>key(x)===key(p));
        if(prior){
            close(prior.contact,p.contact);
            assert.equal(prior.actualContact,e.actualContact);
            assert.equal(prior.revealed,e.revealed);
        }
    }
    for(const [id,tick,ticks,hit] of [[1,1744,6,1],[2,1760,6,0],[2,1730,24,1],[2,1760,24,0]]){
        const p=starts.find(r=>r.social===1&&r.id===id&&r.issue===tick&&r.ticks===ticks);
        assert(p.contact>.5&&view(p,tick+ticks).actual.actualContact===hit);
    }
    assert(ends.some(r=>r.died));
    const summary=[];
    assert.equal(contacts.length,seeds.length*groups.length*8);
    for(const social of groups)for(const ticks of [6,24]){
        for(const state of ['all','clear','recent','close','both']){
            const index=['clear','recent','close','both'].indexOf(state);
            const sample=seeds.map(seed=>{
                const rows=contacts.filter(r=>r.seed===seed&&r.social===social&&r.ticks===ticks&&
                    (index<0||2*r.closeNow+r.recent===index));
                assert.equal(rows.length,index<0?4:1);
                const n=sum(rows,r=>r.n);
                assert(n>0);
                return {n,hits:sum(rows,r=>r.hits),forecast:sum(rows,r=>r.forecast)/n,
                    simple:sum(rows,r=>r.simple)/n,mse:sum(rows,r=>r.forecastSquared)/n,
                    baseline:sum(rows,r=>r.simpleSquared)/n};
            });
            const n=sum(sample,r=>r.n);
            if(index<0){
                const result=accuracy.find(r=>r.social===social&&r.ticks===ticks&&r.warm&&r.model==='online'&&r.target==='contact');
                assert.equal(result.n,n);
                close(result.mse,mean(sample,r=>r.mse));
            }
            summary.push({social,ticks,state,n,hits:sum(sample,r=>r.hits),observed:mean(sample,r=>r.hits/r.n),
                forecast:mean(sample,r=>r.forecast),simple:mean(sample,r=>r.simple),
                ...contrast(sample.map(r=>r.baseline),sample.map(r=>r.mse))});
        }
    }
    save('Issued',starts);save('Revealed',ends);save('Contacts',contacts);save('Proximity',summary);
};
