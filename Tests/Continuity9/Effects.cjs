'use strict';
const {sum,unique}=require('./Census.cjs');
const mean=(rows,f)=>sum(rows,f)/rows.length;
// Percentile resampling of seas. Repeated events, matched locations and
// control branches in one sea are never additional independent observations.
function contrast(add,cohort,social,comparison,metric,rows,f){
    if(!rows.length)return;
    const by=Map.groupBy(rows,r=>r.seed);
    const values=Array.from(by.values(),x=>mean(x,f));
    const n=values.length;
    let state=906123;
    const draws=new Float64Array(10000);
    for(let i=0;i<draws.length;i++){
        let total=0;
        for(let j=0;j<n;j++){
            state=(Math.imul(state,1664525)+1013904223)>>>0;
            total+=values[Math.floor(n*state/4294967296)];
        }
        draws[i]=total/n;
    }
    draws.sort();
    add('Effects',{cohort,social,comparison,metric,seas:n,rows:rows.length,mean:mean(values),
        low:draws[249],high:draws[9749],above:sum(values,x=>x>0),below:sum(values,x=>x<0)});
}
function summarise(out,add){
    for(const cohort of [1,2,0])for(const social of [0,1]){
        const sub=rows=>rows.filter(r=>r.social===social&&(!cohort||cohort===(r.seed<=71024?1:2)));
        const estimate=(...args)=>contrast(add,cohort,social,...args);
        const seas=sub(out.Seas),base=seas.filter(r=>r.arm==='usual');
        if(!base.length)continue;
        for(const arm of ['usual','frozen','noGrip']){
            const set=seas.filter(r=>r.arm===arm);
            const fields=['empty','deaths','repairs','restored','crossEra','mixed','stableVisits','cleanGuests','shelters','returning','homes','strictHomes','nearbyPairs','strictPairs'];
            add('Counts',{cohort,social,arm,seas:set.length,restarts:sum(set,r=>r.epoch-1),
                camera:sum(set,r=>r.firstSite>0),anyHome:sum(set,r=>r.homes>0),anyPair:sum(set,r=>r.nearbyPairs>0),
                ...Object.fromEntries(fields.map(f=>[f,sum(set,r=>r[f])]))});
            if(arm==='usual')continue;
            const ref=r=>set.find(v=>v.seed===r.seed);
            for(const key of ['births','homes','strictHomes','nearbyPairs','repairs','restored'])
                estimate('usual-'+arm,key,base,r=>r[key]-ref(r)[key]);
            estimate('usual-'+arm,'strictPer1000',base,r=>16000*(r.strictHomes/r.bodyTicks-ref(r).strictHomes/ref(r).bodyTicks));
        }
        const trials=sub(out.Forks),originals=trials.filter(v=>v.mode===0);
        for(const [k,fn] of Object.entries({
            effort:v=>v.carrying,saved:v=>v.saving,guestSaved:v=>v.guestSaving,
            excess:v=>v.saving-v.carrying,paid:v=>+(v.saving>=v.carrying)
        }))estimate('fixedRoute',k,originals,fn);
        for(const mode of [1,2,3]){
            const ref=v=>trials.find(w=>v.seed===w.seed&&v.block===w.block&&w.mode===mode);
            for(const k of ['alive','energy','kids','totalEnergy','deaths'])
                estimate(['','usual-noRenewal','usual-noPull','usual-fee'][mode],k,originals,r=>r[k]-ref(r)[k]);
        }
        const opportunities=sub(out.Opportunity);
        const equal=sub(out.SamePlace);
        for(const type of ['first','camera','pair'])for(const kind of [1,2]){
            const id=type+(kind===1?'-unworkedOnly':'-noShade');
            const ref=r=>equal.find(w=>w.seed===r.seed&&w.site===r.site&&w.mode===kind);
            const complete=equal.filter(v=>v.type===type&&v.mode===0&&v.matched&&ref(v).matched&&v.end-v.enrol===1920);
            for(const f of ['ticks','occupied','deaths'])
                estimate(id,f,complete,r=>r[f]-ref(r)[f]);
        }
        for(const type of ['first','camera','pair'])for(const kind of [1,2]){
            const id=type+(kind===1?'-shade':'-food');
            const valid=opportunities.filter(v=>v.type===type&&v.kind===kind&&v.matched);
            const focal=r=>opportunities.find(w=>w.seed===r.seed&&w.site===r.site&&w.kind===0);
            const tight=valid.filter(v=>v.balanced);
            const supply=valid.filter(v=>v.food===focal(v).food&&v.pearls===focal(v).pearls&&
                v.solo===focal(v).solo&&v.paired===focal(v).paired);
            for(const f of ['traffic','food','pearls','n','solo','paired','shade','ticks','returns','sustained'])
                estimate(id,f,valid,r=>focal(r)[f]-r[f]);
            estimate(id,'cleanPerMinute',valid.filter(r=>r.until>=480),r=>60*(r.focalTicks-r.cleanTicks)/r.until);
            estimate(id,'balancedTicks',tight,r=>focal(r).ticks-r.ticks);
            estimate(id,'equalSupplyTicks',supply,r=>focal(r).ticks-r.ticks);
        }
    }
    if(unique(out.Seas,r=>r.seed).length===48){
        console.table(out.Counts.filter(r=>r.cohort===0));
        console.table(out.Effects.filter(r=>!r.cohort&&['saved','excess','energy','ticks'].includes(r.metric)));
    }
}
module.exports={summarise,contrast};
