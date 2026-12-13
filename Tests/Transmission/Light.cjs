'use strict';
const assert = require('node:assert/strict');
const names = ['intact','mask','partner','lag'];
const flip = (a,b) => (a.turn>0)!==(b.turn>0);
const shared=['window','epoch','tick','receiver','sender','donor','history','previous','current','distance',
              'solitary','paired','crowd','pulse','cost','teacher'];
function opportunities(rows,group) {
    return group(rows,r=>r.window).map(parts=>{
        const [a,b]=parts;
        assert(a.arm===0 && b.arm===1 && b.substitute===0 && !b.signed);
        assert(a.sender!==a.receiver && (!a.donor || (a.donor!==a.sender && a.donor!==a.receiver)));
        const within=a.tick-a.window*240;
        assert(within>=17 && within<=144 && a.window>=0 && a.window<120);
        assert(Math.abs(a.cost-.18*a.pulse*a.pulse/16)<1e-8 && a.pulse===a.substitute);
        assert(b.positive<=a.positive && b.negative<=a.negative);
        assert(a.pulse<0 ? a.positive===b.positive : a.negative===b.negative);
        const arms=[];
        // Undo band saturation. Every substitute has to pass through the
        // same geometric gain, even when it switches to the other band.
        const raw=x=>.5*x/(1-x);
        const extra=r=>raw(r.positive)-raw(b.positive)-raw(r.negative)+raw(b.negative);
        for (const r of parts) {
            assert(names[r.arm] && !arms[r.arm]);
            arms[r.arm]=r;
            for(const k of shared)assert.equal(a[k],r[k]);
            assert(r.alive||r.energy===0);
            assert(r.substitute>=0 ? r.negative===b.negative : r.positive===b.positive);
            assert(Math.abs(extra(r)*a.pulse-extra(a)*r.substitute)<.0001);
            assert(Math.abs(r.signed*a.pulse-a.signed*r.substitute)<.000001);
            if(r.substitute===a.pulse)for(const k of ['positive','negative','signed','turn','food','energy','alive','senderAlive'])
                assert.equal(r[k],a[k]);
        }
        assert.equal(!!arms[2],!!a.donor); assert.equal(!!arms[3],!!a.history);
        return {seed:a.seed,a,b,arms};
    });
}

// External diagnostic of local change. The held-out response and sender
// identity never enter the fit. Each version has the same baseline covariates.
function features({a,arms},arm) {
    const base=[1,a.previous,a.solitary,a.paired,a.crowd,a.distance/100];
    if(arm===1)return base;
    const x=arms[arm].substitute;
    return [...base,x,Math.abs(x)];
}
function fit(rows,arm) {
    const n=features(rows[0],arm).length;
    const m=Array.from({length:n},(_,i)=>Array.from({length:n+1},(_,j)=>+(i===j&&i!==0)));
    for(const row of rows){
        const x=features(row,arm), y=row.a.current-row.a.previous;
        for(let i=0;i<n;i++){
            for(let j=0;j<n;j++)m[i][j]+=x[i]*x[j];
            m[i][n]+=x[i]*y;
        }
    }
    // Positive definite normal equations with a unit ridge except on the intercept.
    for(let k=0;k<n;k++){
        const pivot=m[k][k];assert(pivot>0);
        for(let j=k;j<=n;j++)m[k][j]/=pivot;
        for(let i=0;i<n;i++)if(i!==k){
            const scale=m[i][k];
            for(let j=k;j<=n;j++)m[i][j]-=scale*m[k][j];
        }
    }
    const weights=m.map(r=>r[n]);
    return row=>{
        const x=features(row,arm);
        const predicted=weights.reduce((v,w,i)=>v+w*x[i],0);
        return (row.a.current-row.a.previous-predicted)**2;
    };
}
function lightReport(worlds,{count,mean,group,paired,write}) {
    const bySea=[],effects=[],cases=[];
    for(const w of worlds){
        const events=w.events=opportunities(w.load('Light'),group);
        const {seed,social}=w;
        Object.assign(w.summary,{
            windows:events.length,emptyWindows:120-events.length,receivers:new Set(events.map(x=>x.a.receiver)).size,
            silent:count(events,x=>!x.a.pulse),otherLight:count(events,x=>x.b.positive||x.b.negative),
            noDonor:count(events,x=>!x.a.donor),noLag:count(events,x=>!x.a.history),
            flips:count(events,x=>flip(x.a,x.b)),sameTurn:count(events,x=>x.a.turn===x.b.turn),
            noFoodChange:count(events,x=>x.a.food===x.b.food),
            receiverDead:count(events,x=>!x.a.alive),senderDead:count(events,x=>!x.a.senderAlive)
        });
        for(let k=1;k<=3;k++){
            const rows=events.filter(x=>x.arms[k]);
            const diff=field=>mean(rows,x=>x.a[field]-x.arms[k][field]);
            bySea.push({seed,social,arm:names[k],n:rows.length,receivers:new Set(rows.map(x=>x.a.receiver)).size,
                sameTurn:count(rows,x=>x.a.turn===x.arms[k].turn),flips:count(rows,x=>flip(x.a,x.arms[k])),
                moreFood:count(rows,x=>x.a.food>x.arms[k].food),lessFood:count(rows,x=>x.a.food<x.arms[k].food),
                food:mean(rows,x=>x.a.food),controlFood:mean(rows,x=>x.arms[k].food),foodChange:diff('food'),
                energyChange:diff('energy'),factualDeaths:count(rows,x=>!x.a.alive),controlDeaths:count(rows,x=>!x.arms[k].alive),
                senderDeaths:count(rows,x=>!x.a.senderAlive),controlSenderDeaths:count(rows,x=>!x.arms[k].senderAlive)});
        }
    }
    for(const social of [0,1]){
        const all=worlds.filter(w=>w.social===social).flatMap(w=>w.events);
        const matched=all.filter(x=>x.a.donor&&x.a.history);
        const train=matched.filter(x=>x.seed<=71024),test=matched.filter(x=>x.seed>71024);
        if(test.length){
            const models=names.map((_,k)=>fit(train,k));
            for(let k=1;k<=3;k++)effects.push({social,sample:'secondMatched',arm:names[k],measure:'localMSE',
                ...paired(test,x=>[models[0](x),models[k](x)])});
        }
        const once=group(all,x=>x.seed+'/'+x.a.receiver).map(rows=>rows[0]);
        for(const [sample,list] of [['all',all],['matched',matched],['first',all.filter(x=>x.seed<=71024)],
                                   ['second',all.filter(x=>x.seed>71024)],['once',once],
                                   ['noOffer',all.filter(x=>!x.a.teacher)]]){
            if(!list.length)continue;
            for(let k=1;k<=3;k++){
                const rows=list.filter(x=>x.arms[k]);
                const compare=(measure,f)=>effects.push({social,sample,arm:names[k],measure,
                    ...paired(rows,x=>f(x.a,x.arms[k]))});
                compare('turnSign',(a,b)=>[+flip(a,b),0]);
                compare('clearTurn',(a,b)=>[+(flip(a,b)&&Math.min(Math.abs(a.turn),Math.abs(b.turn))>=.05),0]);
                for(const field of ['food','energy','alive','senderAlive'])compare(field,(a,b)=>[a[field],b[field]]);
            }
        }
        for(const [label,predicate] of [
            ['flip',(a,b)=>flip(a,b)&&Math.abs(a.turn-b.turn)>.1],
            ['crowd',(a,b)=>flip(a,b)&&(b.positive||b.negative)],
            ['silent',a=>!a.pulse],['tie',(a,b)=>a.pulse&&a.food===b.food&&!flip(a,b)],
            ['more',(a,b)=>a.food>b.food+5],['less',(a,b)=>a.food+5<b.food],
            ['receiverDeath',a=>!a.alive],['senderDeath',a=>!a.senderAlive],
            ['noLag',a=>!a.history],['noDonor',a=>!a.donor]
        ]){
            const event=all.find(x=>predicate(x.a,x.b));
            if(!event)continue;
            for(const r of event.arms)if(r)cases.push({label,...r,arm:names[r.arm]});
        }
    }
    write('LightBySea',bySea);write('LightEffects',effects);write('LightExamples',cases);
}
module.exports={lightReport};
