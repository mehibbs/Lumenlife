// Seed is the unit for both estimates and uncertainty, never an individual turn.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [dir,countArg,root,check]=process.argv.slice(2);
const count=+countArg, out=path.join(dir,'Summary');
assert(count===0||count===1||count===24);
fs.mkdirSync(out,{recursive:true});
function read(file){
    const [header,...lines]=fs.readFileSync(path.join(dir,file+'.csv'),'utf8').trim().split(/\r?\n/);
    const keys=header.split(',');
    return lines.map(line=>{
        const row=line.split(',');
        assert.equal(row.length,keys.length,file);
        const parsed={};
        keys.forEach((k,i)=>{
            parsed[k]=k==='arm'?row[i]:+row[i];
            if(k!=='arm')assert(row[i]&&Number.isFinite(parsed[k]),k);
        });
        return parsed;
    });
}
function write(file,rows){
    const keys=Object.keys(rows[0]);
    const csv=[keys.join(','),...rows.map(r=>{
        assert.deepEqual(Object.keys(r),keys);
        return keys.map(k=>{
            const v=r[k];
            if(typeof v==='number')assert(Number.isFinite(v));
            return typeof v==='number'&&!Number.isInteger(v)?+v.toFixed(8):v;
        }).join(',');
    })].join('\n')+'\n';
    fs.writeFileSync(path.join(out,file+'.csv'),csv);
    if(+check){
        const expected=fs.readFileSync(path.join(root,'Notes/Data/9.0/Recognition',file+'.csv'),'utf8').replaceAll('\r','');
        if(count===1&&file==='Field')return;
        const reference=count!==1||file.startsWith('Training')?expected:
            expected.split('\n').filter((x,i)=>!i||x.startsWith('71001,')).join('\n')+'\n';
        assert(csv===reference,'Reference mismatch in '+file);
    }
}
const sum=(rows,f=x=>x)=>rows.reduce((n,x)=>n+f(x),0);
const mean=(rows,f)=>sum(rows,f)/rows.length;
function estimate(values){
    const n=values.length;
    if(!n)return {mean:'',low:'',high:''};
    if(n===1)return {mean:values[0],low:'',high:''};
    // Same resampling schedule in every comparison of the same size.
    let state=94151;
    const draws=[];
    for(let k=0;k<10000;k++){
        let x=0;
        for(let i=0;i<n;i++){
            state=(Math.imul(state,1664525)+1013904223)>>>0;
            x+=values[Math.floor(n*state/4294967296)];
        }
        draws.push(x/n);
    }
    draws.sort((a,b)=>a-b);
    return {mean:mean(values),low:draws[249],high:draws[9749]};
}
const training=read('Training');
const firstSeed=count?65001:93001,controllers=count?64:256,label=count?'Training':'Confirmation';
const arms=['active','frozen','affinity','unrelated'];
const blocks=new Map();
for(const r of training){
    assert(arms.includes(r.arm)&&[-1,1].includes(r.mirror)&&[-1,1].includes(r.rule));
    assert.equal(r.stranger,32);
    assert.equal(r.matched+r.swapped,64);
    assert(r.trained>=0&&r.trained<=32&&r.unfamiliar>=0&&r.unfamiliar<=32);
    const key=[r.seed,r.arm,r.phase,r.through].join('/');
    if(!blocks.has(key))blocks.set(key,[]);
    blocks.get(key).push(r);
}
assert.equal(training.length,controllers*2*2*arms.length*3*4);
const summaries=[],individual=[],differences=[];
for(let phase=1;phase<=3;phase++)for(let through=32;through<=128;through+=32){
    const bySeed=[];
    for(let seed=firstSeed;seed<firstSeed+controllers;seed++){
        const result={seed,phase,through};
        for(const arm of arms){
            const sub=blocks.get([seed,arm,phase,through].join('/'));
            assert.equal(sub.length,4);
            assert.equal(new Set(sub.map(x=>x.rule+'/'+x.mirror)).size,4);
            result[arm]=100*mean(sub,x=>x.matched/64);
            result[arm+'Training']=100*mean(sub,x=>x.trained/32);
            if(arm==='active'){
                result.swapped=100*mean(sub,x=>x.swapped/64);
                result.unfamiliar=100*mean(sub,x=>x.unfamiliar/32);
            }else assert.equal(result[arm],50);
        }
        if(through===32||through===128)individual.push(result);
        bySeed.push(result);
    }
    for(const metric of Object.keys(bySeed[0]).slice(3)){
        const values=bySeed.map(row=>row[metric]);
        summaries.push({phase,through,metric,...estimate(values),
            above:values.filter(x=>x>50).length,equal:values.filter(x=>x===50).length,
            below:values.filter(x=>x<50).length,min:Math.min(...values),max:Math.max(...values)});
    }
    for(const other of ['affinity','frozen','swapped','unrelated','affinityTraining','frozenTraining','unfamiliar','unrelatedTraining']){
        const metric=other.endsWith('Training')||other==='unfamiliar'?'activeTraining':'active';
        differences.push({phase,through,metric,other,
            ...estimate(bySeed.map(x=>x[metric]-x[other]))});
    }
}
write(label+'Seeds',individual);
write(label,summaries);
write(label+'Differences',differences);
console.table(summaries.filter(x=>x.metric==='active'&&[32,128].includes(x.through)));
console.table(differences.filter(x=>x.phase===1&&x.through===128));
if(!count)process.exit(0);

const checks=[],seas=[],examples=[],field=[];
const armsField=['cleared','substitute','birth'];
const tap=x=>Math.fround(x)>Math.fround(.28)?1:Math.fround(x)<Math.fround(-.28)?-1:0;
for(let seed=71001;seed<71001+count;seed++){
    const audit=read('Check-'+seed);
    assert.equal(audit.length,1);
    const c=audit[0];
    assert(c.seed===seed&&c.tick===28800&&c.tested<=c.recalled&&c.recalled<=c.returns);
    checks.push(c);
    const rows=read('Returns-'+seed);
    assert.equal(rows.length,4*c.tested);
    const seen=new Set(),first=new Set();
    const totals=armsField.map(arm=>({seed,arm,n:c.tested,turn:0,command:0,either:0,gift:0,take:0,pearl:0,
        realGift:0,otherGift:0,realTake:0,otherTake:0,realAlive:0,otherAlive:0,energy:0}));
    for(let i=0;i<rows.length;i+=4){
        const a=rows[i];
        assert.equal(a.arm,'actual');
        assert(a.seed===seed&&a.last<a.away&&a.away<a.tick&&a.tick-a.last>=160);
        assert(a.peer!==a.donor&&a.id!==a.peer&&a.distance>=40&&a.distance<=100);
        const key=[a.epoch,a.id,a.peer].join('/');
        assert(!seen.has(key));seen.add(key);
        totals.forEach((v,j)=>{
            const b=rows[i+1+j];
            assert.equal(b.arm,v.arm);
            for(const k of Object.keys(a).slice(0,19))assert.equal(a[k],b[k]);
            const flags={turn:Math.sign(a.turn)!==Math.sign(b.turn),command:tap(a.tap)!==tap(b.tap),
                gift:a.give!==b.give,take:a.take!==b.take,pearl:a.pearl!==b.pearl};
            for(const [k,changed] of Object.entries(flags))v[k]+=+changed;
            v.either+=+(flags.turn||flags.command);
            v.realGift+=a.give;v.otherGift+=b.give;
            v.realTake+=a.take;v.otherTake+=b.take;
            v.realAlive+=a.alive;v.otherAlive+=b.alive;
            v.energy+=a.energy-b.energy;
            for(const [event,changed] of Object.entries({...flags,quiet:!Object.values(flags).some(Boolean)})){
                const tag=v.arm+'/'+event;
                if(!changed||first.has(tag))continue;
                first.add(tag);
                examples.push({seed,event,arm:v.arm,epoch:a.epoch,tick:a.tick,id:a.id,peer:a.peer,
                    donor:a.donor,last:a.last,away:a.away,kind:a.kind,distance:a.distance,affinity:a.affinity,
                    familiar:a.familiar,received:a.received,lost:a.lost,shared:a.shared,
                    otherFamiliar:a.otherFamiliar,otherReceived:a.otherReceived,otherLost:a.otherLost,otherShared:a.otherShared,
                    turn:a.turn,otherTurn:b.turn,tap:a.tap,otherTap:b.tap,
                    give:a.give,otherGive:b.give,take:a.take,otherTake:b.take,pearl:a.pearl,otherPearl:b.pearl});
            }
        });
    }
    seas.push(...totals);
}
for(const arm of armsField){
    const sub=seas.filter(v=>v.arm===arm&&v.n);
    for(const metric of ['turn','command','either','gift','take','pearl','netGift','netTake','netAlive','energy']){
        const paired=metric.startsWith('net'),key=metric.slice(3);
        const effect=v=>paired?v['real'+key]-v['other'+key]:v[metric];
        const rate=v=>effect(v)/v.n*(metric==='energy'?1:100);
        field.push({arm,metric,seas:sub.length,nonzero:sub.filter(effect).length,n:sum(sub,v=>v.n),
            total:sum(sub,effect),...estimate(sub.map(rate))});
    }
}
write('Checks',checks);
write('Seas',seas);
write('Examples',examples);
write('Field',field);
console.table(field.filter(x=>x.arm==='substitute'||x.metric==='turn'||x.metric==='command'));
console.log('Returns',sum(checks,v=>v.returns),'retained',sum(checks,v=>v.recalled),'tested',sum(checks,v=>v.tested));
