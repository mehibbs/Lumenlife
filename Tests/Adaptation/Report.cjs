// Paired estimates use whole controller seeds or seas as the sampling unit.
'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const [dir,study,n,check]=process.argv.slice(2);
const count=+n;
assert([1,48].includes(count)&&['All','Field','Task'].includes(study));
const out=path.join(dir,'Summary');
fs.mkdirSync(out,{recursive:true});
function read(file,base=dir){
    const [header,...lines]=fs.readFileSync(path.join(base,file+'.csv'),'utf8').trim().split(/\r?\n/);
    const keys=header.split(',');
    assert.equal(new Set(keys).size,keys.length);
    return lines.map(line=>{
        const row=line.split(',');
        assert.equal(row.length,keys.length,file);
        return Object.fromEntries(keys.map((key,i)=>{
            if(['arm','task'].includes(key))return [key,row[i]];
            assert(row[i].length&&Number.isFinite(+row[i]),file+' '+key);
            return [key,+row[i]];
        }));
    });
}
const archive=file=>read(file,path.join(__dirname,'../../Notes/Data/9.0'));
function write(name,rows){
    const keys=Object.keys(rows[0]);
    const csv=[keys.join(','),...rows.map(r=>{
        assert.deepEqual(Object.keys(r),keys);
        return keys.map(k=>{
            const v=r[k];
            if(typeof v==='string')return v;
            assert(Number.isFinite(v),k);
            return +v.toFixed(8);
        }).join(',');
    }),''].join('\n');
    fs.writeFileSync(path.join(out,name+'.csv'),csv);
    if(+check){
        const file=path.join(__dirname,'../../Notes/Data/9.1/Adaptation',name+'.csv');
        const expected=fs.readFileSync(file,'utf8').replaceAll('\r','');
        const ref=count===1&&rows[0].seed===71001?
            expected.split('\n').filter((line,i)=>!i||line.split(',')[keys.indexOf('seed')]==='71001').join('\n')+'\n':expected;
        assert(csv===ref,'Archive mismatch in '+name);
    }
}
const sum=(rows,f=x=>x)=>rows.reduce((total,x)=>total+f(x),0);
const mean=(rows,f)=>sum(rows,f)/rows.length;
function estimate(values){
    const n=values.length;
    assert(n>0);
    const average=mean(values);
    if(n===1)return {mean:average,low:'',high:''};
    let state=94151;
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
    return {mean:average,low:draws[249],high:draws[9749]};
}
function audit(){
    const field=archive('Field/Field').filter(r=>r.social&&r.tick===28800);
    const old=archive('Recognition/Checks');
    const checks=[];
    for(let seed=71001;seed<71001+count;seed++){
        const rows=read('Audit-'+seed);
        assert.equal(rows.length,1);
        const a=rows[0],baseline=field.find(r=>r.seed===seed);
        for(const k of ['seed','tick','epoch','births','deaths','population','hash','tideHash','socialHash'])
            assert.equal(a[k],baseline[k],seed+' '+k);
        assert.equal(a.exchanges,baseline.gifts+baseline.drains+baseline.pearls);
        assert(a.tested<=a.retained&&a.retained<=a.returns);
        assert(a.familyTested<=a.familyRetained&&a.familyRetained<=a.familyReturns);
        if(seed<=71024){
            const ref=old.find(r=>r.seed===seed);
            assert.equal(a.returns,ref.returns);
            assert.equal(a.retained,ref.recalled);
        }
        checks.push(a);
    }
    write('Checks',checks);
    console.log('Verified native hashes, transfers and census for',checks.length,'development seas');
    return checks;
}
function controllers(){
    const tasks=['fixed','stable','cross','donor','diner'];
    const arms=['slow','short','both','duplicate','shuffle'];
    const rows=read('Choices'),blocks=new Map(),keys=new Map();
    assert.equal(rows.length,64*4*tasks.length*arms.length*12);
    for(const r of rows){
        assert(tasks.includes(r.task)&&arms.includes(r.arm));
        assert([-1,1].includes(r.mirror)&&[-1,1].includes(r.rule));
        for(const k of ['trained','first','second','swapped','stranger','delayed','before']){
            const max=k==='before'?(r.phase>1&&r.through===32?2:0):['swapped','delayed'].includes(k)?64:32;
            assert(Number.isInteger(r[k])&&r[k]>=0&&r[k]<=max);
        }
        const pair=r.first+r.second;
        const same=r.phase===2&&['donor','diner'].includes(r.task);
        assert.equal(r.swapped,same?pair:64-pair);
        const key=[r.seed,r.task,r.phase,r.through,r.arm].join('/');
        const id=key+'/'+r.mirror+'/'+r.rule;
        assert(!keys.has(id));keys.set(id,r);
        if(!blocks.has(key))blocks.set(key,[]);
        blocks.get(key).push(r);
    }
    for(const r of rows){
        if(r.task==='fixed'||r.task==='stable')continue;
        const lookup=task=>keys.get([r.seed,task,r.phase,r.through,r.arm,r.mirror,r.rule].join('/'));
        if(r.phase===1)assert.deepEqual({...r,task:'stable'},lookup('stable'));
        if(r.phase===2&&r.through===32){
            // Same actions before evidence, scored against opposite labels.
            if(r.task==='cross')assert.equal(r.before+lookup('stable').before,2);
            if(r.task==='donor')assert.equal(r.before+lookup('diner').before,2);
        }
    }
    const ref=archive('Recognition/TrainingSeeds');
    const summary=[],contrasts=[],seeds=[];
    for(const task of tasks)for(let phase=1;phase<=3;phase++)for(let through=32;through<=128;through+=32){
        const sample=[];
        for(let seed=65001;seed<=65064;seed++){
            const group={};
            for(const arm of arms){
                const b=blocks.get([seed,task,phase,through,arm].join('/'));
                assert.equal(b.length,4);
                group[arm]={
                    matched:100*mean(b,r=>(r.first+r.second)/64),
                    trained:100*mean(b,r=>r.trained/32),swapped:100*mean(b,r=>r.swapped/64),
                    stranger:100*mean(b,r=>r.stranger/32),delayed:100*mean(b,r=>r.delayed/64),
                    first:100*mean(b,r=>r.first/32),second:100*mean(b,r=>r.second/32),
                    before:100*mean(b,r=>r.before/2)
                };
            }
            if(task==='fixed'||phase===1||task==='stable')assert.deepEqual(group.both,group.shuffle);
            if(through===32||through===128){
                if(task==='fixed'){
                    const old=ref.find(r=>r.seed===seed&&r.phase===phase&&r.through===through);
                    for(const [metric,baseline] of Object.entries({matched:'active',trained:'activeTraining',swapped:'swapped',stranger:'unfamiliar'}))
                        assert.equal(group.slow[metric],old[baseline],'Fixed regression '+seed+' '+metric);
                }
                if(task==='cross'){
                    const row={seed,phase,through};
                    for(const arm of arms)row[arm]=group[arm].matched;
                    seeds.push({...row,slowTrained:group.slow.trained,bothTrained:group.both.trained,
                        slowDelayed:group.slow.delayed,bothDelayed:group.both.delayed});
                }
            }
            sample.push(group);
        }
        for(const arm of arms){
            const avg=k=>mean(sample,g=>g[arm][k]);
            summary.push({task,phase,through,arm,...estimate(sample.map(g=>g[arm].matched)),
                trained:avg('trained'),swapped:avg('swapped'),stranger:avg('stranger'),delayed:avg('delayed'),
                first:avg('first'),second:avg('second'),before:phase>1&&through===32?avg('before'):''});
            if(arm==='both'||(through!==32&&through!==128))continue;
            const diff=k=>sample.map(g=>g.both[k]-g[arm][k]);
            const d=diff('matched'),actual=estimate(diff('trained')),gap=estimate(diff('delayed'));
            contrasts.push({task,phase,through,other:arm,...estimate(d),
                better:d.filter(x=>x>0).length,tied:d.filter(x=>!x).length,worse:d.filter(x=>x<0).length,
                trained:actual.mean,trainedLow:actual.low,trainedHigh:actual.high,
                delayed:gap.mean,delayLow:gap.low,delayHigh:gap.high});
        }
    }
    write('Controllers',summary);write('Differences',contrasts);write('Seeds',seeds);
    const main=contrasts.filter(r=>r.task==='cross'&&r.other==='slow');
    console.table(main);
    const primary=main.find(r=>r.phase===2&&r.through===32);
    const preserved=main.filter(r=>r.phase!==2&&r.through===128).every(r=>r.low>-2);
    console.log('Pilot threshold',primary.mean>=3&&primary.low>0&&preserved?'met':'missed');
}
function field(checks){
    const groups=['other','parent','child','juvenile','giftMeal','giftDrain'];
    const rates=['give','receive','take','lose','share','alive','peerAlive'];
    const quantities=['forward','closing','given','received','taken','lost','food','peerFood','energy','peerEnergy'];
    const metrics=[...rates,...quantities];
    const seas=[],places=[],examples=[],picked=new Set();
    const command=x=>Math.fround(x) < Math.fround(-.28)?-1:Math.fround(x)>Math.fround(.28)?1:0;
    const events=r=>({...r,give:+(r.given>0),receive:+(r.received>0),take:+(r.taken>0),
        lose:+(r.lost>0),share:+(r.meals>0)});
    for(const c of checks){
        const seed=c.seed;
        const rows=read('Scenes-'+seed),seen=new Set();
        assert.equal(rows.length,2*(c.tested+c.familyTested));
        const totals=groups.map(group=>{
            const r={seed,group,n:0,different:0,turn:0,tap:0,either:0};
            for(const k of metrics){
                r[k]=r['swap_'+k]=0;
                if(rates.includes(k))r['changed_'+k]=0;
            }
            return r;
        });
        for(let i=0;i<rows.length;i+=2){
            const a=events(rows[i]),b=events(rows[i+1]);
            assert(a.seed===seed&&a.swap===0&&b.swap===1);
            const fields=Object.keys(a);
            for(const k of fields.slice(0,fields.indexOf('swap')))assert.equal(a[k],b[k],k);
            assert(a.last<a.away&&a.away<a.tick&&a.tick-a.last>=160&&a.tick<=28800);
            assert(a.distance>=40&&a.distance<=100&&new Set([a.id,a.peer,a.donor]).size===3);
            assert([-1,0,1].includes(a.relation)&&(!a.young||a.relation));
            const key=[a.epoch,a.id,a.peer].join('/');
            assert(!seen.has(key));seen.add(key);
            const different=+(a.gift!==a.otherGift||a.loss!==a.otherLoss||a.shared!==a.otherShared);
            const turn=+(Math.sign(a.turn)!==Math.sign(b.turn)),tap=+(command(a.tap)!==command(b.tap));
            if(!different)assert.deepEqual({...a,swap:1},b);
            for(const r of [a,b]){
                assert(r.closing>=0&&r.closing<=r.distance);
                assert((!r.given||r.given>=1)&&(!r.received||r.received>=1));
                assert((r.alive||!r.energy)&&(r.peerAlive||!r.peerEnergy));
            }
            const eligible=[a.relation>0?'parent':a.relation<0?'child':'other'];
            if(a.young)eligible.push('juvenile');
            // Last two exchange ticks. Ignore outgoing transfers for this
            // classification. Retain mixed receipts in the overall sample.
            const kinds=[a.kind&22,a.previous&22];
            if(!a.relation&&kinds.includes(2)){
                if(kinds.includes(4))eligible.push('giftMeal');
                if(kinds.includes(16))eligible.push('giftDrain');
            }
            for(const v of totals.filter(r=>eligible.includes(r.group))){
                v.n++;v.different+=different;v.turn+=turn;v.tap+=tap;v.either+=+(turn||tap);
                for(const k of metrics){
                    v[k]+=a[k];v['swap_'+k]+=b[k];
                    if(rates.includes(k))v['changed_'+k]+=+(a[k]!==b[k]);
                }
            }
            const cohort=seed<71025?1:2;
            const cases={quiet:!turn&&!tap&&rates.every(k=>a[k]===b[k]),motor:turn||tap,
                gift:a.give>b.give,swapGift:b.give>a.give,meal:a.share!==b.share,
                harm:a.take!==b.take,death:a.alive!==b.alive,family:a.relation&&a.give!==b.give};
            for(const [event,flag] of Object.entries(cases)){
                if(!flag||picked.has(cohort+event))continue;
                picked.add(cohort+event);
                examples.push({event,...a},{event,...b});
            }
        }
        assert(totals[0].n===c.tested&&totals[1].n+totals[2].n===c.familyTested);
        seas.push(...totals);
        const sites=read('Places-'+seed);
        assert.equal(sites.length,c.places);
        assert.equal(new Set(sites.map(r=>r.epoch+'/'+r.id)).size,c.places);
        for(const r of sites){
            assert(r.seed===seed&&r.last<r.away&&r.away<=r.tick&&r.tick<=28800-480&&r.distance>300);
            for(const t of [r.visit,r.control,r.death])assert(!t||(t>r.tick&&t<=r.tick+480));
            if(r.death)assert(r.visit<r.death&&r.control<r.death);
        }
        places.push({seed,group:'place',n:c.places,visit:sum(sites,r=>+!!r.visit),swap_visit:sum(sites,r=>+!!r.control),
            changed_visit:sum(sites,r=>+(!!r.visit!==!!r.control)),deaths:sum(sites,r=>+!!r.death)});
    }
    write('Seas',seas);write('Places',places);write('Examples',examples);
    if(count===1)return;
    const effects=[];
    for(const first of [71001,71025])for(const group of [...groups,'place']){
        const sub=(group==='place'?places:seas).filter(v=>v.seed>=first&&v.seed<first+24&&v.group===group&&v.n);
        if(!sub.length)continue;
        for(const metric of group==='place'?['visit']:['either',...metrics]){
            const scale=quantities.includes(metric)?1:100;
            const values=sub.map(v=>scale*v[metric]/v.n);
            const changed=metric==='either';
            const other=sub.map(v=>changed?0:scale*v['swap_'+metric]/v.n);
            const delta=values.map((x,i)=>x-other[i]);
            effects.push({first,group,metric,seas:sub.length,n:sum(sub,v=>v.n),
                intact:mean(values),alternate:changed?'':mean(other),...estimate(delta),
                total:sum(sub,v=>v[metric]),otherTotal:changed?'':sum(sub,v=>v['swap_'+metric]),
                discordant:scale===100?sum(sub,v=>changed?v.either:v['changed_'+metric]):''});
        }
    }
    write('Field',effects);
    console.table(effects.filter(r=>r.group==='place'||(r.group==='other'&&
        ['either','give','take','share','alive','energy'].includes(r.metric))));
}
if(study!=='Field')controllers();
if(study!=='Task')field(audit());
