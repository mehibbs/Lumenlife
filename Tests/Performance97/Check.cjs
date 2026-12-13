// No dependencies. Check copied tables against the actual intervals and
// archived endpoints. Print medians of run statistics and paired changes.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const folder = process.argv[2] || path.join(__dirname, '../../Notes/Data/9.7');
const published = !process.argv[2];
const csv = file => {
    const [header,...lines] = fs.readFileSync(file, 'utf8').trim().replaceAll('"','').split(/\r?\n/);
    const fields = header.split(',');
    assert.equal(new Set(fields).size,fields.length);
    return lines.map(line => {
        const values = line.split(',');
        assert.equal(values.length,fields.length,file);
        return Object.fromEntries(fields.map((k,i)=>[k,values[i]]));
    });
};
const read = name => csv(path.join(folder,name+'.csv'));
const archive = csv(path.join(__dirname,'../../Notes/Data/9.0/Timing.csv'));
const sorted = xs => xs.slice().sort((a,b)=>a-b);
function med(values){
    const xs=sorted(values), n=xs.length;
    assert(n && xs.every(Number.isFinite));
    return (xs[(n-1)>>1]+xs[n>>1])/2;
}
const sum = xs => xs.reduce((a,b)=>a+b,0);
const pct = (a,b) => 100*(b/a-1);
const fmt = x => x.toFixed(2);
const field = (rows,k) => med(rows.map(r=>+r[k]));
const range = xs => [Math.min(...xs),Math.max(...xs)].map(fmt).join('..');
const same = (a,b,keys) => keys.forEach(k=>assert.equal(+a[k],+b[k],k));
function reference(r){
    const prior=archive.find(a=>a.seed===r.seed && a.tick===r.tick && (a.build==='social')===!!+r.social);
    assert(prior,'missing endpoint');
    same(prior,r,['world','tide','memory']);
    return prior;
}
function grouped(rows,key){
    const groups=new Map();
    for(const r of rows){
        const id=key(r);
        if(!groups.has(id))groups.set(id,[]);
        groups.get(id).push(r);
    }
    return groups;
}
function frames(name){
    const modes=name==='Modes';
    const rows=read(name), raw=read(name+'-ms'), n=modes?8:name==='Draw'?1:2;
    const mixer=name==='Mixer', reuse=name.endsWith('Reuse');
    assert.equal(raw.length,720);
    assert.equal(Object.keys(raw[0]).length,rows.length);
    const good=[], ids=new Set();
    for(const r of rows){
        const id=[r.round,r.cell,r.attempt,r.order].join('-');
        assert(!ids.has(id)); ids.add(id);
        const ms=sorted(raw.map(f=>+f[id]));
        assert(ms.every(x=>Number.isFinite(x)&&x>0));
        assert(+r.polls>0 && +r.peakWS>0 && +r.maxPrivate>0 && +r.overlap>=0);
        for(const [i,k] of [[360,'p50'],[684,'p95'],[712,'p99']]){
            assert(Math.abs(ms[i]-r[k])<0.0051,id+' '+k);
        }
        assert.equal(ms.filter(x=>x>33).length,+r.above33);
        assert(ms.filter(x=>x>33.333).length<=r.above33_333 &&
               ms.filter(x=>x>=33.333).length>=r.above33_333);
        r.mean=sum(ms)/ms.length;
        assert(Math.abs(1000/r.mean-r.fps)<0.006,id+' fps');
        same(reference(r),r,['scale','tier','min','max','speed']);
        const arm=(+r.round + +r.cell + +r.order - 1)%2;
        assert.equal(+r.seed,modes && r.cell%2?91932:91638);
        assert.equal(+r.speed,modes?[.25,1,3,10][Math.floor((r.cell-1)/2)]:10);
        assert.equal(+r.social,n===2?r.cell-1:arm);
        assert.equal(+r.mix,mixer?arm:0);
        if(reuse)assert.equal(+r.reuse,arm);
    }
    for(const runs of grouped(rows,r=>r.round+'-'+r.cell).values()){
        assert(runs.length>=2 && runs.length<=6 && runs.length%2===0);
        for(let j=0;j<runs.length;j+=2){
            for(let i=0;i<2;i++){
                assert.equal(+runs[j+i].order,i+1);
                assert.equal(+runs[j+i].attempt,j/2+1);
            }
            const clean=+runs[j].overlap + +runs[j+1].overlap===0;
            assert.equal(clean,j+2===runs.length,'retry both and only on overlap');
            if(clean)good.push(runs[j],runs[j+1]);
        }
    }
    const rounds=good.length/(n*2);
    assert(Number.isInteger(rounds) && rounds>0 && rounds<=4);
    if(published)assert.equal(rounds,modes?4:2);
    console.log(name,good.length,'accepted,',rows.length-good.length,'discarded,',sum(rows.map(r=>+r.polls)),'polls');
    const flag=mixer?'mix':reuse?'reuse':'social';
    console.log('  '+flag+' off/on, mean ms, fps, p50, p95, p99, counts >33 and >33.333 ms, ranges and peak memory');
    for(let i=1;i<=n;i++){
        const cell=good.filter(r=>+r.cell===i);
        const arms=[0,1].map(arm=>cell.filter(r=>+r[flag]===arm));
        const changes=[];
        for(let j=0;j<rounds;j++){
            const [a,b]=arms.map(arm=>arm.find(r=>+r.round===j+1));
            assert(a&&b && a.order!==b.order);
            changes.push(pct(+a.p95,+b.p95));
        }
        console.log('cell',i,'paired p95 %',changes.map(fmt).join(' '),'median',fmt(med(changes)),
                    'ratio of medians %',fmt(pct(...arms.map(a=>field(a,'p95')))));
        if(reuse){
            const means=arms[0].map(a=>pct(a.mean,arms[1].find(b=>a.round===b.round).mean));
            console.log('paired mean %',means.map(fmt).join(' '),'median',fmt(med(means)));
        }
        for(const arm of arms){
            assert.equal(arm.length,rounds);
            const stats=['mean','fps','p50','p95','p99'].map(k=>fmt(field(arm,k)));
            console.log(' ',stats.join(' '),'slow',sum(arm.map(r=>+r.above33)),sum(arm.map(r=>+r.above33_333)),
                'p95',range(arm.map(r=>+r.p95)),'ticks/s',range(arm.map(r=>r.speed*16/60*1000/r.mean)),
                'MiB',range(arm.map(r=>r.peakWS/1048576)),range(arm.map(r=>r.maxPrivate/1048576)));
        }
    }
}
function native(){
    const jobs=read('NativeJobs');
    for(const app of ['Plain97','Profile97']){
        const runs=jobs.filter(j=>j.app===app);
        assert(runs.length>=1 && runs.length<=3);
        runs.forEach((r,i)=>{
            assert.equal(+r.attempt,i+1);
            assert(+r.polls>0 && +r.peakWS>0 && +r.maxPrivate>0);
            assert.equal(+r.overlap===0,i===runs.length-1);
        });
    }
    const plain=read('Plain97'), prof=read('Profile97');
    const keys=['rawUs','historyUs','p50Us','p95Us','p99Us','copyUs','replay159Us'];
    const phases=['totalUs','gridUs','senseUs','respondUs','contactsUs'];
    console.log('Native by seed and social flag',keys.join(' '),'and phases',phases.join(' '));
    assert.equal(plain.length,32);
    assert.equal(prof.length,32);
    for(let i=0;i<32;i++){
        const a=plain[i],b=prof[i];
        same(a,b,['seed','social','round','order','tick','world','tide','memory','rng']);
        assert.equal(+a.seed,i<16?91932:91638);
        assert.equal(+a.round,1+Math.floor(i%16/2));
        assert.equal(+a.order,1+i%2);
        assert.equal(+a.social,(+a.round + +a.order + +(i>=16))%2);
        assert.equal(+a.tick,11760);
        same(reference(a),a,['min','max']);
        assert(keys.every(k=>a[k]>0) && phases.every(k=>b[k]>0));
        assert(+a.p50Us<=+a.p95Us && +a.p95Us<=+a.p99Us);
    }
    for(const seed of [91932,91638]){
        const changes=[];
        for(let j=0;j<2;j++){
            const arm=rows=>rows.filter(r=>+r.seed===seed && +r.social===j);
            const p=arm(plain), q=arm(prof);
            for(const r of q)same(q[0],r,['rng','decisions']);
            console.log(seed,j,keys.map(k=>field(p,k).toFixed(3)).join(' '),'raw range',range(p.map(r=>+r.rawUs)),
                        'phases',phases.map(k=>field(q,k).toFixed(3)).join(' '),'decisions',q[0].decisions);
        }
        for(let j=1;j<=8;j++){
            const [a,b]=[0,1].map(mode=>plain.find(r=>+r.seed===seed && +r.social===mode && +r.round===j));
            changes.push(pct(+a.rawUs,+b.rawUs));
        }
        console.log('paired native %',fmt(med(changes)),range(changes));
    }
}

function probe(){
    const jobs=read('Jobs'), rows=read('Frames'), ops=read('Operations'), ends=read('Endpoints');
    const id=r=>[r.round,r.attempt,r.order].join('-');
    const endpoints=new Set(ends.map(e=>[e.seed,e.social,e.tick].join('-')));
    assert.equal(endpoints.size,ends.length);
    if(published)assert.equal(ends.length,31);
    for(const r of [...rows,...ops]){
        const endpoint=ends.filter(e=>e.seed===r.seed && e.social===r.social && e.tick===(r.last??r.tick));
        assert.equal(endpoint.length,1);
        same(endpoint[0],r,['world','tide','memory']);
        assert.equal(jobs.filter(j=>id(j)===id(r) && j.social===r.social).length,1);
    }
    const keep=new Set();
    for(const rounds of grouped(jobs,j=>j.round).values()){
        assert(rounds.length>=2 && rounds.length<=6 && rounds.length%2===0);
        for(let k=0;k<rounds.length;k+=2){
            const pair=rounds.slice(k,k+2);
            const clean=pair.every(j=>+j.overlap===0);
            assert.equal(clean,k+2===rounds.length);
            pair.forEach((j,i)=>{
                assert.equal(+j.attempt,k/2+1);
                assert.equal(+j.order,i+1);
                assert.equal(+j.social,(+j.round + +j.order)%2);
                assert(+j.polls && +j.peakWS>0 && +j.maxPrivate>0);
                if(clean)keep.add(id(j));
            });
        }
    }
    if(published)assert.equal(keep.size,4);
    console.log('Probes',keep.size,'accepted,',jobs.length-keep.size,'discarded,',sum(jobs.map(j=>+j.polls)),'polls');
    const metrics=['frame','game','render','rhi','gpu','advance','sound'];
    for(const j of jobs){
        const scenes={quiet:720,busy:720,normal:720,triple:720,fast:720,wall:720,dawn:1170,old:240,
            family:120,siblings:120,light:120,route:120,timeline:120};
        if(+j.social)scenes.faces=120;
        const list=rows.filter(r=>id(j)===id(r));
        assert.equal(list.length,metrics.length*Object.keys(scenes).length);
        for(const [key,n] of Object.entries(scenes)){
            const group=list.filter(r=>r.scene===key);
            assert.deepEqual(group.map(r=>r.metric),metrics);
            const r=group[0];
            assert(+r.seconds>0 && Math.abs(r.mean*n-1000*r.seconds)<.02);
            assert(+r.scale===(['fast','wall','old'].includes(key)?75:key==='triple'?87:100),key+' scale');
            for(const sample of group){
                same(r,sample,['first','last','seed','scale','world','tide','memory','seconds','delta']);
                assert.equal(+sample.n,n);
                assert(+sample.p50>=0 && +sample.p50<=+sample.p95 && +sample.p95<=+sample.p99);
                assert(+sample.above33>=0 && +sample.above33<=n);
            }
            if(['quiet','busy','normal','triple','fast'].includes(key)){
                reference({...r,tick:r.last});
                assert.equal(+r.last,key==='fast'?11760:key==='normal'?9816:key==='triple'?10248:9654);
            }
            if(key==='wall'){
                assert(Math.abs(r.last-r.first-160*r.delta)<1.01);
                console.log('wall',id(j),'social',j.social,'ticks/s',((r.last-r.first)/r.seconds).toFixed(3));
            }
            if(['family','siblings','light','route','timeline','faces'].includes(key))assert.equal(+r.first,+r.last);
            if(key==='dawn')assert.equal(+r.last,277);
            if(key==='old')assert.equal(+r.last,116080);
        }
        const events=ops.filter(r=>id(r)===id(j));
        for(const event of ['start','afterLive','firstRewind','family','siblings','light','map','history','memory','encounters']){
            const expected=['memory','encounters'].includes(event)?+j.social:1;
            assert.equal(events.filter(r=>r.event===event).length,expected,event);
        }
        const seeks=events.filter(r=>r.event==='seek');
        assert.deepEqual(seeks.map(r=>+r.tick),[9600,28800,115200]);
        assert(seeks.every(r=>r.ringBytes===seeks[0].ringBytes));
        for(const tick of ['9600','115200']){
            const pair=events.filter(r=>r.tick===tick && ['save','restore'].includes(r.event));
            assert.deepEqual(pair.map(r=>r.event),['save','restore']);
            same(pair[0],pair[1],['world','tide','memory','lives']);
        }
        assert.equal(events.filter(r=>r.event==='rewind').length,8);
        assert(events.every(r=>+r.ms>=0 && +r.workingSet>0 && +r.ringBytes>0));
    }
    console.log('  means in ms',metrics.join(' '),'then frame p50 p95 p99 and slow count');
    console.log('  operations in ms, range, lives, MiB of ring, ledger, portraits, working set and private memory');
    for(const social of [0,1]){
        const valid=r=>keep.has(id(r)) && +r.social===social;
        const groups=grouped(rows.filter(valid),r=>r.scene);
        for(const [scene,group] of groups){
            const stats=metrics.map(m=>group.filter(r=>r.metric===m));
            console.log(social,scene,stats.map(a=>fmt(field(a,'mean'))).join(' '),'tails',
                ['p50','p95','p99'].map(k=>fmt(field(stats[0],k))).join(' '),
                'slow',sum(stats[0].map(r=>+r.above33)));
        }
        for(const [key,group] of grouped(ops.filter(valid),r=>r.event+'-'+r.tick)){
            const r=group[0];
            console.log(social,key,field(group,'ms').toFixed(3),range(group.map(r=>+r.ms)),r.lives,
                ['ringBytes','ledgerBytes','portraitBytes','workingSet','privateBytes'].map(k=>fmt(field(group,k)/1048576)).join(' '));
        }
    }
}
function draw(name){
    frames(name);
    const rows=read(name), data=read(name+'-stages'), raw=read(name+'-ms');
    assert.equal(data.length,rows.length*720);
    console.log('  build upload habitat works animals draw frameMs vertices');
    for(const r of rows){
        const key=[r.round,r.cell,r.attempt,r.order].join('-');
        const run=data.filter(d=>d.run===key);
        assert.equal(run.length,720);
        run.forEach((d,i)=>{
            assert.equal(+d.frame,i);
            assert(+d.rebuilt>=0 && +d.rebuilt<=4 && +d.vertices>0);
            d.animals=+d.build + +d.upload;
            d.draw=d.animals + +d.habitat + +d.works;
            d.frameMs=+raw[i][key];
            assert(d.draw<d.frameMs+.001);
        });
        const mean=(a,k)=>sum(a.map(t=>+t[k]))/a.length;
        const costs=['build','upload','habitat','works','animals','draw','frameMs','vertices'].map(k=>fmt(mean(run,k)));
        const tail=sorted(run.map(t=>t.frameMs))[684];
        const slow=run.filter(t=>t.frameMs>=tail);
        const rebuild=run.filter(t=>+t.rebuilt);
        console.log('  stages',key,'social',r.social,costs.join(' '),'slowest 5% animals',fmt(mean(slow,'animals')),
            'recreated',rebuild.length,'in tail',slow.filter(t=>+t.rebuilt).length,'of',slow.length);
    }
}
function menu(){
    const rows=read('Menu');
    assert.equal(rows.length,81);
    rows.forEach((r,i)=>{
        assert.equal(+r.run,i);
        assert.equal(+r.lives,150000);
        assert.equal(+r.row_bytes,88);
        assert(+r.first_paint_ms>0);
    });
    for(const name of ['first','open','filter','page','population']){
        const xs=sorted(rows.filter(r=>r.view===name).map(r=>+r.first_paint_ms));
        assert.equal(xs.length,name==='first'?1:20);
        console.log('Menu',name,xs.length,'samples, p95 ms',xs[Math.ceil(xs.length*.95)-1]);
    }
}
const tests={Modes:()=>frames('Modes'),Mixer:()=>frames('Mixer'),Native:native,Probe:probe,
             Draw:()=>draw('Draw'),Reuse:()=>draw('Reuse'),Repeat:()=>draw('Repeat/Reuse'),Menu:menu};
if(process.argv[3])tests[process.argv[3]]();
else for(const test of Object.values(tests))test();
console.log('PASS');
