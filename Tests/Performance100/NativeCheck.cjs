// Audit paired order, reference endpoints and all repeated fingerprints before
// deciding the native gate. Input tables are deliberately simple numeric CSV.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
function read(dir,file){
    const [head,...lines]=fs.readFileSync(path.join(dir,file+'.csv'),'utf8').trim().split(/\r?\n/);
    const keys=head.split(',');
    assert.equal(new Set(keys).size,keys.length);
    return lines.map(line=>{
        const items=line.split(',');
        assert.equal(items.length,keys.length,file);
        return Object.fromEntries(items.map((v,i)=>{
            if(['arm','operation'].includes(keys[i]))return [keys[i],v];
            assert(v.trim()&&Number.isFinite(+v),file+' invalid '+keys[i]);
            return [keys[i],+v];
        }));
    });
}
const archive=path.resolve(__dirname,'../../Notes/Data/9.7');
const old=read(archive,'Plain97'),ends=read(archive,'Endpoints');
const seeds=[91932,91638];
const pairs=[['wild97','wild100'],['social97','social100'],['wild100','working']];
const arms=['wild97','wild100','working','social97','social100'];
const fmt=n=>n.toFixed(3);
function median(xs){
    assert(xs.length&&xs.every(Number.isFinite));
    const sorted=[...xs].sort((a,b)=>a-b),n=xs.length;
    return (sorted[(n-1)>>1]+sorted[n>>1])/2;
}
const mid=(rows,key)=>median(rows.map(r=>r[key]));
const same=(a,b,keys)=>keys.forEach(k=>assert.equal(a[k],b[k],k+' at '+a.tick));
const known=['tick','rng','world','tide','memory'];
const state=[...known,'rules','body','lights','history'];
const ref=(seed,arm,tick)=>(seed===709?ends:old).find(r=>
    r.seed===seed&&r.social===+arm.startsWith('social')&&r.tick===tick);
function checkLoad(jobs){
    assert(jobs.length>=1&&jobs.length<=3);
    jobs.forEach((r,i)=>{
        assert.equal(r.attempt,i+1);
        assert.equal(r.exitCode,0);
        assert(r.polls>0&&r.peakWS>0&&r.maxPrivate>0&&r.overlap>=0&&r.overlap<=r.polls);
        assert.equal(r.overlap===0,i===jobs.length-1,'retry whole contaminated block');
    });
}
function audit(windows,held,replay){
    assert.equal(windows.length,96);
    assert.equal(held.length,16);
    assert.equal(replay.length,110);
    const seen=new Map();
    function checkState(r,seed,arm,tick){
        assert.equal(r.tick,tick);
        assert(state.every(k=>Number.isSafeInteger(r[k])&&r[k]>=0&&r[k]<=4294967295));
        const rule=arm.replace(/97|100/,'');
        if(rule==='working'){
            assert.equal(r.rules,89986737);
            assert.equal(r.memory,0);
        }else{
            same(r,ref(seed,arm,tick),known);
            assert(!r.rules&&!r.body&&!r.lights);
        }
        const key=[seed,rule,tick].join('/');
        if(seen.has(key))same(r,seen.get(key),state);
        else seen.set(key,r);
    }
    let index=0;
    for(const [scene,seed] of seeds.entries())for(let round=1;round<=8;round++){
        for(const [cell,pair] of pairs.entries())for(const order of [1,2]){
            const r=windows[index++],arm=pair[(round+order+scene)%2];
            assert.deepEqual([r.seed,r.cell,r.round,r.order,r.arm],[seed,cell,round,order,arm]);
            assert.equal(r.historyFirst,(round+cell)%2);
            assert.equal(r.batches,scene?2:8);
            checkState(r,seed,arm,11760);
            assert(r.rawUs>0&&r.historyUs>0&&r.copyUs>0&&r.replay159Us>0);
            assert(r.p50Us>0&&r.p50Us<=r.p95Us&&r.p95Us<=r.p99Us&&r.p99Us<=r.maxUs);
            assert(r.min>=0&&r.min<=r.max&&r.max<=256&&r.bodies>=0&&r.bodies<=2160*256);
            if(arm!=='working')same(r,ref(seed,arm,11760),['min','max']);
            same(r,windows.find(t=>t.seed===seed&&t.arm===arm),['bodies','min','max']);
            if(cell<2&&order===2)same(r,windows[index-2],['bodies','min','max']);
        }
    }
    for(const [i,r] of held.entries()){
        const scene=Math.floor(i/8),round=i%8+1;
        assert.deepEqual([r.seed,r.round,r.contactFirst],[seeds[scene],round,(round+1+scene)%2]);
        checkState(r,r.seed,'working',11760);
        assert(r.heldTicks>=0&&r.heldTicks<=2160&&r.heldReeds>=r.heldTicks&&r.heldReeds<=192*r.heldTicks);
        assert(r.moved>=0&&r.moved<=320*r.heldTicks);
        if(r.heldTicks)assert(r.baseUs>0&&r.contactUs>0);
        else assert.equal(r.baseUs+r.contactUs,0);
        same(r,held[scene*8],['heldTicks','heldReeds','moved']);
    }
    index=0;
    for(const round of [1,2])for(let order=1;order<=5;order++){
        const arm=arms[round===1?order-1:5-order];
        for(let i=0;i<11;i++){
            const r=replay[index++],operation=i<2?'restore':i<10?'rewind':'continue';
            const tick=i===0?9600:i===1?115200:i<10?115199:116080;
            assert.deepEqual([r.round,r.order,r.arm,r.operation,r.repeat],
                             [round,order,arm,operation,operation==='rewind'?i-1:0]);
            checkState(r,709,arm,tick);
            assert(i===10?r.us===0:r.us>0);
        }
    }
}
function gate(windows){
    const results=[];
    for(const seed of seeds)for(const [cell,[base,test]] of pairs.entries()){
        const rows=windows.filter(r=>r.seed===seed&&r.cell===cell);
        const a=rows.filter(r=>r.arm===base),b=rows.filter(r=>r.arm===test);
        assert(a.length===8&&b.length===8);
        for(const key of ['rawUs','historyUs']){
            const changes=a.map((v,i)=>100*(b[i][key]-v[key])/v[key]);
            const change=median(changes);
            const byOrder=order=>median(changes.filter((_,i)=>a[i].order===order));
            results.push({seed,base,test,key,baseUs:mid(a,key),testUs:mid(b,key),
                medianPct:change,minPct:Math.min(...changes),maxPct:Math.max(...changes),
                baseFirstPct:byOrder(1),testFirstPct:byOrder(2),
                baseMeanLiving:a[0].bodies/2160,testMeanLiving:b[0].bodies/2160,
                pass:change<=20});
        }
    }
    return results;
}
function report(folder){
    const build=JSON.parse(fs.readFileSync(path.join(folder,'Build.json'),'utf8'));
    assert.equal(build.reference,'fb4f3cc089a2f5649204a9ba0d11eb055074f2b6');
    assert(build.measure===true&&/^[0-9a-f]{40}$/.test(build.candidate));
    const jobs=read(folder,'NativeJobs');
    checkLoad(jobs);
    const dir=path.join(folder,'Trial'+jobs.length);
    const windows=read(dir,'Windows'),held=read(dir,'Held'),replay=read(dir,'Replay');
    audit(windows,held,replay);
    const results=gate(windows);
    const lines=[Object.keys(results[0]).join(','),...results.map(r=>Object.values(r).join(','))];
    fs.writeFileSync(path.join(dir,'Gate.csv'),lines.join('\n')+'\n');
    console.log('Paired median change in percent, range and medians by first arm');
    for(const r of results)console.log(r.seed,r.base,r.test,r.key,fmt(r.medianPct),
        fmt(r.minPct)+'..'+fmt(r.maxPct),fmt(r.baseFirstPct),fmt(r.testFirstPct),r.pass?'PASS':'FAIL');
    console.log('Microseconds per tick and history tails p50 p95 p99 max, copy, rewind159, population min/max/mean');
    for(const seed of seeds){
        for(const [cell,pair] of pairs.entries())for(const arm of pair){
            const rows=windows.filter(r=>r.seed===seed&&r.cell===cell&&r.arm===arm);
            console.log(seed,cell,arm,...['rawUs','historyUs','p50Us','p95Us','p99Us','maxUs','copyUs','replay159Us']
                .map(k=>fmt(mid(rows,k))),rows[0].min,rows[0].max,fmt(rows[0].bodies/2160));
        }
        const rows=held.filter(r=>r.seed===seed),h=rows[0];
        const delta=median(rows.map(r=>r.contactUs-r.baseUs));
        console.log(seed,'held ticks/reeds/moves',h.heldTicks,h.heldReeds,h.moved,
            'same-state extra us per held tick',h.heldTicks?fmt(delta/h.heldTicks):'unavailable',
            'per window tick',fmt(delta/2160));
    }
    console.log('Working Shore and ordinary populations can diverge. The total-cost gate includes that difference.');
    console.log('Sea 709 native history replay ms at 9600 and 115200, rewind to 115199, continuation to 116080 checked');
    for(const arm of arms)console.log(arm,...[9600,115200,115199].map(tick=>
        fmt(mid(replay.filter(r=>r.arm===arm&&r.tick===tick),'us')/1000)));
    assert(results.every(r=>r.pass),'At least one paired native increase exceeded 20%');
    console.log('PASS 12 paired gates, archived endpoints, history, matched contacts and long replay');
}
function selfTest(){
    // In-memory synthetic numbers only. No trial files or measurements.
    const windows=[],held=[],replay=[];
    function synthetic(seed,arm,tick){
        const r=ref(seed,arm,tick);
        return {...r,tick,arm,seed,history:1,body:0,lights:0,rules:arm==='working'?89986737:0};
    }
    for(const [scene,seed] of seeds.entries())for(let round=1;round<=8;round++){
        for(const [cell,pair] of pairs.entries())for(const order of [1,2]){
            const arm=pair[(round+order+scene)%2];
            windows.push({...synthetic(seed,arm,11760),round,order,cell,batches:scene?2:8,historyFirst:(round+cell)%2,
                rawUs:arm.endsWith('97')?10:12,historyUs:10,p50Us:1,p95Us:2,p99Us:3,maxUs:4,copyUs:2,replay159Us:3,bodies:12345});
        }
        held.push({...synthetic(seed,'working',11760),round,contactFirst:(round+1+scene)%2,
            heldTicks:scene,heldReeds:scene,moved:scene,baseUs:scene,contactUs:2*scene});
    }
    for(const round of [1,2])for(let order=1;order<=5;order++){
        const arm=arms[round===1?order-1:5-order];
        for(const tick of [9600,115200,...Array(8).fill(115199),116080]){
            const repeat=tick===115199?replay.length%11-1:0;
            replay.push({...synthetic(709,arm,tick),order,round,repeat,
                operation:repeat?'rewind':tick===116080?'continue':'restore',us:tick===116080?0:10});
        }
    }
    audit(windows,held,replay);
    assert(gate(windows).every(r=>r.pass));
    for(const [arm,key] of [['working','historyUs'],['wild100','rawUs'],['social100','historyUs']]){
        const slow=windows.map(r=>r.arm===arm?{...r,[key]:12.001}:r);
        assert.equal(gate(slow).filter(r=>!r.pass).length,2);
    }
    for(const [rows,k] of [[windows,'order'],[windows,'rng'],[held,'world'],[replay,'history']]){
        rows[0][k]++;
        assert.throws(()=>audit(windows,held,replay));
        rows[0][k]--;
    }
    assert.throws(()=>audit(windows.slice(1),held,replay));
    const job={attempt:1,polls:10,overlap:1,peakWS:2,maxPrivate:3,exitCode:0};
    assert.throws(()=>checkLoad([job]));
    checkLoad([job,{...job,attempt:2,overlap:0}]);
    console.log('PASS synthetic report, 20% boundary, overrun, drift, order, coverage and contaminated trials');
}
if(process.argv[2]==='--self-test')selfTest();
else report(process.argv[2]);
