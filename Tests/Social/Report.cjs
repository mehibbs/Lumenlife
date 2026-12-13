// node Tests/Social/Report.cjs <survey folder> [first count | timing]
// Pair whole seeds. Each cumulative horizon is a separate analysis.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [folder,mode='71001',count='48']=process.argv.slice(2);
const read=file=>{
    const [header,...lines]=fs.readFileSync(file,'utf8').trim().split(/\r?\n/);
    const fields=header.split(',');
    assert.equal(new Set(fields).size,fields.length,'Duplicate field');
    return lines.map(line=>{
        const values=line.split(',');
        assert.equal(values.length,fields.length,file);
        return Object.fromEntries(fields.map((field,i)=>{
            assert(values[i].trim()&&Number.isFinite(+values[i]),field);
            return [field,+values[i]];
        }));
    });
};
const archive=file=>read(path.join(__dirname,'../../Notes/Data',file));
const save=(name,rows)=>{
    const keys=Object.keys(rows[0]);
    fs.writeFileSync(path.join(folder,name+'.csv'),[keys.join(','),...rows.map(row=>keys.map(key=>{
        const v=row[key];
        if(typeof v==='string')return v;
        assert(Number.isFinite(v),key);
        return +v.toFixed(8);
    }).join(',')),''].join('\n'));
};
const sum=values=>values.reduce((a,b)=>a+b,0);
const mean=values=>sum(values)/values.length;
const median=values=>{
    const sorted=values.slice().sort((a,b)=>a-b);
    return (sorted[(sorted.length-1)>>1]+sorted[sorted.length>>1])/2;
};
if(mode==='timing'){
    const times=read(path.join(folder,'Timing.csv'));
    assert.equal(times.length,80);
    const wild=archive('7.0/Wild.csv');
    for(const seed of [70037,70057,71003,71008,71046])for(const social of [0,1]){
        const sample=times.filter(r=>r.seed===seed&&r.social===social);
        assert.equal(sample.length,8);
        for(const [i,r] of sample.entries()){
            assert(r.pass===i+1&&r.first===+((i&1)===social)&&r.start===9600&&r.tick===11520);
            for(const k of ['hash','tideHash','socialHash','min','max','bodyTicks','bytes'])assert.equal(r[k],sample[0][k],k);
            assert(r.meanUs>0&&r.p95Us>=r.p50Us&&r.max>=r.min&&r.min>=0);
            if(!social&&seed<71001){
                const old=wild.find(v=>v.seed===seed);
                assert(r.hash===old.hash&&r.tideHash===old.tideHash);
            }
        }
        console.log({seed,social,min:sample[0].min,max:sample[0].max,
            ...Object.fromEntries(['meanUs','p95Us','usPerLumeTick','ticksPerSecond'].map(k=>[k,median(sample.map(r=>r[k]))]))});
    }
    process.exit(0);
}
const first=Number(mode),n=Number(count),ticks=[1920,9600,11520,28800];
assert(Number.isInteger(first)&&first>0&&Number.isInteger(n)&&n>0);
const fields=read(path.join(folder,'Field.csv'));
const reference=archive('7.1/Survey/Field.csv').filter(r=>!r.frozen&&r.tick===28800);
assert.equal(fields.length,n*2*ticks.length);
const paired=[];
let verified=0;
for(let i=0;i<n;i++){
    const seed=first+i;
    const pair=[0,1].map(arm=>ticks.map((tick,j)=>{
        const r=fields[(i*2+arm)*ticks.length+j];
        assert(r.seed===seed&&r.social===arm&&r.tick===tick,JSON.stringify({seed,arm,tick}));
        assert(r.epoch*30+r.births-r.deaths===r.population&&r.population>=0&&r.population<=256);
        assert(r.firstEmpty<=tick&&r.firstSite<=tick&&r.lines<=30&&r.effective<=r.lines);
        assert(!r.firstEmpty||(!r.lines&&!r.effective));
        assert(r.shared<=r.uses&&r.paid<=r.pursuits&&r.pursuits<=r.drains&&r.eligible60>=r.survived60);
        assert(r.decisions>=r.observed&&r.observed>=r.visible&&r.observed>=r.remembered&&r.remembered>=r.drive);
        assert(r.bodyTicks>0&&r.observed>0&&r.food>=r.pearlEnergy&&r.removed>=r.absorbed);
        if(!arm){
            assert(!r.socialHash&&!r.drive&&!r.remembered&&!r.motorL1);
            if(tick===28800&&seed>=71001&&seed<=71048){
                const old=reference.find(v=>v.seed===seed);
                for(const key of Object.keys(old)){
                    if(key==='frozen')continue;
                    if(key==='pursuitEnergy')assert(Math.abs(r[key]-old[key])<1e-7);
                    else assert.equal(r[key],old[key],seed+' '+key);
                }
                verified++;
            }
        }
        return {...r,lumeSeconds:r.bodyTicks/16,foodRate:1600*r.food/r.bodyTicks,
            survival60Pct:r.eligible60?100*r.survived60/r.eligible60:null,
            extinctPct:100*Number(r.firstEmpty>0),sitePct:100*Number(r.firstSite>0),
            sustainedPct:100*r.turnTicks/r.bodyTicks,overlapPct:100*r.overlapTicks/tick,
            drivePct:100*r.drive/r.observed,recallPct:100*r.remembered/r.observed,
            meanDrive:r.motorL1/r.observed,giftsRate:1600*r.gifts/r.bodyTicks,
            drainsRate:1600*r.drains/r.bodyTicks,quietSeconds:r.longestQuietTicks/16};
    }));
    for(const arm of pair)for(let j=1;j<ticks.length;j++){
        for(const key of ['births','deaths','bodyTicks','emptyTicks','food','gifts','firstSite','decisions','drive','shared']){
            assert(arm[j][key]>=arm[j-1][key],seed+' '+key);
        }
    }
    paired.push(pair);
}
console.log('Verified paired seas',n,'including all archived fields at 30 minutes for',verified,'ordinary references');

// Percentile intervals with a shared deterministic stream of paired indices.
function bootstrap(d){
    let rng=90317;
    const draws=new Float64Array(10000);
    for(let i=0;i<draws.length;i++){
        let total=0;
        for(let j=0;j<d.length;j++){
            rng=(Math.imul(1664525,rng)+1013904223)>>>0;
            total+=d[Math.floor(rng*d.length/4294967296)];
        }
        draws[i]=total/d.length;
    }
    draws.sort();
    return [draws[249],draws[9749]];
}
// Conservative paired binary limits. Bound the probabilities of positive
// and negative discordance separately with Clopper-Pearson, using 0.0125
// per tail. This keeps uncertainty even when both observed counts are zero.
function upper(k,total){
    if(k===total)return 1;
    if(k===0)return 1-Math.pow(.0125,1/total);
    let lo=0,hi=1;
    for(let step=0;step<55;step++){
        const p=(lo+hi)/2;
        let term=total*Math.log1p(-p),cdf=Math.exp(term);
        for(let j=1;j<=k;j++){
            term+=Math.log((total-j+1)*p/(j*(1-p)));
            cdf+=Math.exp(term);
        }
        if(cdf>.0125)lo=p;else hi=p;
    }
    return hi;
}
function binary(pos,neg,total){
    return [100*(1-upper(total-pos,total)-upper(neg,total)),
        100*(upper(pos,total)-1+upper(total-neg,total))];
}
assert(binary(0,0,48)[1]>5&&binary(0,0,48)[0]<-5);
assert(Math.abs(upper(1,2)-Math.sqrt(1-.0125))<1e-12);
const samples=[paired];
if(first===71001&&n===48)samples.push(paired.slice(0,24),paired.slice(24));
const estimates=[],checks=[];
for(const cohort of samples)for(const [j,tick] of ticks.entries()){
    const label={first:cohort[0][0][j].seed,n:cohort.length,minutes:tick/960};
    const both=cohort.map(arms=>arms.map(rows=>rows[j]));
    for(const metric of ['food','foodRate','lumeSeconds','births','deaths','population','generation','lines','effective',
        'survived60','survival60Pct','extinctPct','emptyTicks','sustainedPct','quietSeconds','sitePct','uses','shared',
        'returns','saved','gifts','giftEnergy','giftsRate','pearls','pearlEnergy','drains','drainsRate','removed','absorbed',
        'pursuits','paid','finalDrains','overlapPct','lessons','decisions','recallPct','drivePct','meanDrive']){
        // No survivor-only ratios if a sea has no eligible births.
        if(both.some(arms=>arms.some(r=>r[metric]===null)))continue;
        const x=both.map(([a])=>a[metric]),y=both.map(([,b])=>b[metric]);
        const delta=y.map((v,i)=>v-x[i]);
        const higher=delta.filter(d=>d>0).length,lower=delta.filter(d=>d<0).length;
        const sparse=metric==='extinctPct'||metric==='sitePct';
        const [low,high]=sparse?binary(higher,lower,x.length):bootstrap(delta);
        estimates.push({...label,metric,ordinary:mean(x),social:mean(y),difference:mean(delta),low,high,
            higher,lower,tied:x.length-higher-lower,interval:sparse?'pairedExactBounds':'pairedBootstrap'});
        // Positive margins are on the acceptable side. A zero lower bound
        // or a zero control denominator cannot establish preservation.
        let margin;
        if([10,30].includes(label.minutes)){
            if(['food','lumeSeconds','births','effective','shared'].includes(metric)){
                const d=y.map((v,i)=>v-.9*x[i]);
                const [bottom,top]=bootstrap(d);
                margin=['above90pct',mean(d),bottom,top];
            }
            if(metric==='extinctPct')margin=['under5pp',5-mean(delta),5-high,5-low];
            if(metric==='sustainedPct')margin=['under0.10pp',.1-mean(delta),.1-high,.1-low];
        }
        if(label.minutes===12&&metric==='sitePct')margin=['lossUnder5pp',5+mean(delta),5+low,5+high];
        if(margin){
            const [test,gap,bottom,top]=margin;
            const clear=bottom>0&&(test!=='above90pct'||mean(x)>0);
            checks.push({...label,metric,test,gap,bottom,top,clear:Number(clear)});
        }
    }
}
save('Effects',estimates);
save('Margins',checks);
for(const row of checks.filter(r=>r.n===n))console.log(row.minutes,row.metric,row.clear?'clear':'unresolved',row.bottom.toFixed(4));
