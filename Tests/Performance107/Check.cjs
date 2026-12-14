// Offline verification. Zero timings and synthetic examples are never
// accepted as a measured run. Hash files with LF so Git checkout style is immaterial.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'), path=require('node:path'), crypto=require('node:crypto');
const {execFileSync}=require('node:child_process');
const root=path.join(__dirname,'../../Notes/Data');
const dir=process.argv[2]||path.join(root,'10.7/Review');
const phase=process.argv[3]||'Clock';
const modes=[3,4,100,101], labels=['Ordinary','Social','Working','Load'], seeds=[91932,91638];
const state='tick,rng,world,tide,memory,rules,body,lights', hashes=state+',history';
const txt=file=>fs.readFileSync(file,'utf8').replace(/\r\n/g,'\n');
const digest=file=>crypto.createHash('sha256').update(txt(file)).digest('hex').toUpperCase();
const median=xs=>{
    const v=xs.slice().sort((a,b)=>a-b);
    assert(v.length&&v.every(Number.isFinite));
    return (v[(v.length-1)>>1]+v[v.length>>1])/2;
};
const mid=xs=>median(xs).toFixed(3);
const span=xs=>[Math.min(...xs),median(xs),Math.max(...xs)].map(n=>n.toFixed(3)).join('/');
function parse(data,header,text=[]){
    const [head,...lines]=data.trimEnd().split('\n');
    if(header)assert.equal(head,header);
    const fields=head.split(',');
    assert.equal(new Set(fields).size,fields.length);
    return lines.map(line=>{
        const values=line.split(',');
        assert.equal(values.length,fields.length,line);
        return Object.fromEntries(fields.map((k,i)=>{
            const s=values[i];
            if(text.includes(k))return [k,s];
            assert(/^-?\d+(\.\d+)?$/.test(s)&&Number.isFinite(+s),k+' '+s);
            return [k,+s];
        }));
    });
}
const read=(name,...args)=>parse(txt(path.join(dir,name+'.csv')),...args);
const archived=(name,...args)=>parse(txt(path.join(root,name+'.csv')),...args);
function same(r,base,keys){
    assert(r&&base,'missing observation');
    for(const k of keys.split(',')){
        assert(Object.hasOwn(r,k)&&Object.hasOwn(base,k),k);
        assert.equal(r[k],base[k],k+' changed on '+JSON.stringify(r));
    }
}
function positive(row,keys){
    for(const k of keys.split(','))assert(row[k]>0&&Number.isFinite(row[k]),k+' '+row[k]);
}
const reference=archived('10.0/Performance/Endpoints',null,['mode']);
const legacy=archived('9.7/Endpoints');
const replay=archived('10.0/Performance/Replay',null,['arm','operation']);
const oldWindows=archived('10.0/Performance/Windows',null,['arm']);
const oldPoses=archived('10.1/Performance/Native');
const match=(rows,row,fields)=>rows.find(r=>fields.split(',').every(k=>r[k]===row[k]));
function identity(r){
    for(const k of hashes.split(',').slice(1)){
        if(k==='history'&&!Object.hasOwn(r,k))continue;
        assert(Number.isSafeInteger(r[k])&&r[k]>=0&&r[k]<=4294967295,k);
    }
    assert(modes.includes(r.rule));
    assert.equal(r.rules,({3:0,4:0,100:89986737,101:3039877024})[r.rule]);
    if(r.rule<100)assert(!r.body&&!r.lights);
    else assert(r.body&&r.lights);
    if(r.rule!==4)assert.equal(r.memory,0);
}
function jobs(rows,names,lookup){
    let i=0;
    for(const app of names){
        for(let n=1;n<=3;n++){
            const r=rows[i++];
            assert(r&&r.app===app&&r.attempt===n&&r.exitCode===0);
            assert(Number.isInteger(r.polls)&&r.polls>=2&&Number.isInteger(r.overlap)&&r.overlap>=0&&r.overlap<=r.polls);
            assert.equal(r.accepted,Number(r.overlap===0));
            assert.equal(r.sha256,lookup(r.accepted?app:app+'-'+n));
            if(r.accepted)break;
            assert(n<3);
        }
    }
    assert.equal(i,rows.length);
}
function endpoints(rows){
    assert.equal(rows.length,32);
    assert.equal(reference.length,24);
    for(const [i,r] of rows.entries()){
        const m=labels.indexOf(r.mode);
        const speed=[.25,1,3,10][i%4];
        assert.equal(m,i<24?Math.floor(i/4)%3:3);
        assert.equal(r.seed,seeds[i<24?Math.floor(i/12):Math.floor((i-24)/4)]);
        assert.equal(r.speed,speed);
        assert.equal(r.tick,9600+216*speed);
        identity({...r,rule:modes[m]});
        if(m<3)same(r,reference[i],state+',min,max,mode,seed,speed');
        if(m===3){
            assert(r.min>=0&&r.min<=r.max&&r.max<=256);
            const anchor=({'91638/9654':[58,59,2359451456,747772559,3362734711,2498132399],
                '91638/9816':[58,60,1178546879,3538731856,132634729,3770002346],
                '91932/11760':[30,36,677893349,2157500777,2538618665,3718153057]})[r.seed+'/'+r.tick];
            if(anchor)assert.deepEqual([r.min,r.max,r.world,r.tide,r.body,r.lights],anchor);
        }
    }
}
const cells=[[97,3,3],[97,4,4],[105,3,3],[105,4,4],[105,100,100],[105,101,101],[106,3,100],[106,100,101]];
function windows(rows,stages,ends){
    assert.equal(rows.length,256);
    assert.equal(stages.length,64);
    let i=0,j=0;
    for(const [scene,seed] of seeds.entries()){
        const stats=cells.map(()=>[]);
        for(let round=1;round<=8;round++){
            for(const [cell,[v,a,b]] of cells.entries()){
                const pair=[];
                for(const order of [1,2]){
                    const r=rows[i++],arm=(round+order+scene)%2;
                    same(r,{seed,round,cell,order,arm,version:arm?106:v,batches:scene?2:8,rule:arm?b:a,
                        historyFirst:(round+cell)%2,tick:11760},'seed,round,cell,order,arm,version,batches,rule,historyFirst,tick');
                    positive(r,'rawUs,historyUs,copyUs,replay159Us,p50Us,p95Us,p99Us,maxUs,bodies');
                    assert(r.p50Us<=r.p95Us&&r.p95Us<=r.p99Us&&r.p99Us<=r.maxUs);
                    assert(r.holds>=0&&r.holds<=r.bodies);
                    identity(r);
                    const mode=labels[modes.indexOf(r.rule)];
                    same(r,match(ends,{...r,mode},'seed,mode,tick'),state+',min,max');
                    const old=match(oldWindows,r,'seed,tick,world');
                    if(r.rule!==101)same(r,old,hashes+',bodies,min,max');
                    same(r,match(rows,r,'seed,rule'),hashes+',bodies,holds,min,max');
                    pair[arm]=r;
                }
                stats[cell].push(pair);
            }
            for(let order=1;order<=4;order++){
                const r=stages[j++],rule=modes[(round+scene)%2?order-1:4-order];
                same(r,{seed,round,order,rule},'seed,round,order,rule');
                same(r,match(rows,r,'seed,rule'),hashes);
                positive(r,'totalUs,gridUs,senseUs,respondUs,contactsUs,materialsUs,decisions');
                same(r,match(stages,r,'seed,rule'),'decisions');
                if(rule<100){
                    const old=archived('9.7/Profile97').find(x=>x.seed===seed&&x.social===rule-3);
                    same(r,old,'decisions');
                }
            }
        }
        console.log(seed,'native raw/history % change min/median/max and paired 20% decisions');
        stats.forEach((pairs,c)=>{
            const ds=['rawUs','historyUs'].map(k=>pairs.map(([a,b])=>100*(b[k]/a[k]-1)));
            console.log(c,cells[c].join('/'),...ds.map(span),ds.some(v=>median(v)>20)?'over20':'within20');
        });
        for(const rule of modes){
            const v=rows.filter(r=>r.rule===rule&&r.seed===seed&&r.arm===1&&r.cell===2+modes.indexOf(rule));
            const w=stages.filter(r=>r.rule===rule&&r.seed===seed);
            console.log(seed,rule,'raw/history/p50/p95/p99/copy/replay159 us',
                ...['rawUs','historyUs','p50Us','p95Us','p99Us','copyUs','replay159Us'].map(k=>mid(v.map(r=>r[k]))),
                'body and held ticks',v[0].bodies,v[0].holds,'grid/sense/respond/contact/finish us',
                ...['gridUs','senseUs','respondUs','contactsUs','materialsUs'].map(k=>mid(w.map(r=>r[k]))));
        }
    }
}
function poses(rows,verbose){
    assert.equal(rows.length,384);
    rows.forEach((r,i)=>{
        same(r,oldPoses[i],'seed,rule,tick,loaded,pop,held,heldA,heldB,rng,worldA,worldB,round,cycles,first,calls');
        assert(Object.values(r).every(n=>Number.isSafeInteger(n)&&n>=0));
        assert(r.hz>0&&r.hz===rows[0].hz);
    });
    for(const rule of modes)for(const loaded of [0,1]){
        const changes=[];
        for(const cycles of [2,4]){
            const ds=[];
            for(let round=1;round<=4;round++){
                const block=rows.filter(r=>r.rule===rule&&r.loaded===loaded&&r.cycles===cycles&&r.round===round);
                const sum=k=>block.reduce((n,r)=>n+r[k]-r.empty,0);
                assert(sum('a')>0&&sum('b')>0);
                ds.push(100*(sum('b')/sum('a')-1));
            }
            changes.push(ds);
        }
        const flags=changes.map(v=>median(v)>20);
        if(verbose)console.log('pose',rule,loaded,...changes.map(span),
            flags[0]!==flags[1]?'sensitive':flags[0]?'over20':'within20');
    }
}
function dense(rows){
    assert.equal(rows.length,16);
    rows.forEach((r,i)=>{
        const round=1+(i>>1),order=1+i%2,lights=(round+order)%2?320:1;
        same(r,{round,order,lights,calls:128,moved:128*lights,hz:rows[0].hz},'round,order,lights,calls,moved,hz');
        positive(r,'hz,evaluations,worst,elapsed');
        assert.equal(r.evaluations,rows[0].evaluations*lights);
        assert.equal(r.worst,rows[0].worst);
    });
    for(const count of [1,320])console.log('lights',count,'us',span(rows.filter(r=>r.lights===count).map(r=>1e6*r.elapsed/r.hz/r.calls)));
}
function synthetic(rows){
    assert.equal(rows.length,41);
    rows.forEach((r,i)=>{
        const trial=Math.ceil(i/2),filtered=Number(i>0&&i%2===0);
        let results=150000;
        if(filtered){
            results=0;
            for(let id=1;id<=149950;id++)if((id*17+41)%101>=50+(trial*4-2)%17&&(id*17+82)%101<=85)results++;
        }
        same(r,{trial,filtered,rows:150000,results,rowBytes:112},'trial,filtered,rows,results,rowBytes');
        positive(r,'us');
    });
    console.log('150000 first/open/filter us',rows[0].us,...[0,1].map(f=>span(rows.filter(r=>r.trial&&r.filtered===f).map(r=>r.us))));
}
function stories(rows){
    const sites=[
        [[71003,3,13894,1435487098,1323086949,0],[71003,3,12584,3372576946,3923410349,0]],
        [[71028,4,9720,953881427,871796518,75939213]],
        [[71012,4,21946,4273049259,1511213744,221672438],[71012,4,19644,1850964312,3909348757,2855673170]],
        [[71014,3,23203,1378572696,3795883976,0],[71014,3,22017,908631804,552554427,0]]
    ];
    assert.equal(rows.length,14);
    let i=0;
    for(const round of [1,2])for(let order=1;order<=4;order++){
        const block=sites[round===1?order-1:4-order];
        for(const [past,[seed,rule,tick,world,tide,memory]] of block.entries()){
            const r=rows[i++];
            same(r,{round,order,past,seed,rule,tick,world,tide,memory},'round,order,past,seed,rule,tick,world,tide,memory');
            same(r,match(rows,r,'seed,tick'),'startJson,endJson,tracks,sites,trips,complete,slices,entries,longest,causeGap,trackCapacity');
            same(r,match(rows,r,'seed'),'startJson,endJson');
            positive(r,'tracks,trackCapacity,slices,placesUs,mapUs,familyUs');
            assert(r.slices<=640&&[-1,0,1].includes(r.complete));
            if(seed!==71014)positive(r,'entries,historyUs');
            if(seed===71028)assert.equal(r.longest,1043);
            if(seed===71012&&!past)assert.equal(r.longest,2067);
            if(seed===71014)positive(r,'jumpUs');
            if(seed===71014&&!past){
                same(r,{receipts:28,recorded:8,stampBytes:42499200},'receipts,recorded,stampBytes');
                positive(r,'archiveUs,buildUs,clipUs');
            }else assert(!r.receipts&&!r.recorded&&!r.stampBytes&&!r.archiveUs&&!r.buildUs&&!r.clipUs);
            if(!past)console.log('history',round,seed,'places/site/map/jump/recording us',r.placesUs,r.historyUs,r.mapUs,r.jumpUs,r.archiveUs,
                'live sites/trips/completeness',r.sites,r.trips,r.complete);
        }
    }
}
function clock(rows){
    const schedule=[0,9600,28800,115200,...Array(8).fill(115199),116080];
    assert.equal(rows.length,104);
    let i=0;
    for(const round of [1,2])for(let order=1;order<=4;order++){
        const rule=modes[round===1?order-1:4-order];
        for(const [j,tick] of schedule.entries()){
            const r=rows[i++],repeat=tick===115199?j-3:0,present=repeat?115200:tick;
            same(r,{round,order,tick,repeat,present,rule,oldest:Math.max(0,present-4800)},
                'round,order,tick,repeat,present,rule,oldest');
            identity(r);
            same(r,match(rows,r,'rule,tick'),hashes+',pop,lives,epoch,focus,json,saveBytes,ringBytes,reelBytes,ledgerPayload,branch,tracks,trips,sites,slices,complete');
            const history=legacy.find(x=>x.seed===709&&x.social===rule-3&&x.tick===tick);
            if(rule<100)same(r,history,'tick,rng,world,tide,memory');
            if(rule!==101&&[9600,115199,115200,116080].includes(tick)){
                const arm=({3:'wild97',4:'social97',100:'working'})[rule];
                same(r,match(replay,{tick,arm},'tick,arm'),hashes);
            }
            same(r,{rowBytes:112,contextBytes:2833280,historyBytes:53660},'rowBytes,contextBytes,historyBytes');
            const stamp=r.contextBytes+r.historyBytes;
            assert.equal(r.ringBytes,stamp*(tick?32:1));
            assert.equal(r.reelBytes%stamp,0);
            assert(r.ledgerPayload>=r.lives*r.rowBytes&&r.ledgerPayload%r.rowBytes===0);
            assert(r.bufferBytes>=2*stamp&&r.peakWS>=r.workingSet&&r.lives>=r.pop&&r.pop<=256);
            positive(r,'lives,workingSet,privateBytes,peakWS');
            if(tick)positive(r,'advanceUs');
            if([9600,115200].includes(tick)){
                positive(r,'saveUs,restoreUs,saveBytes');
                assert(r.saveBytes>3476112&&r.saveBytes<3477112);
            }else assert(!r.saveUs&&!r.restoreUs&&!r.saveBytes&&!r.json);
            if([9600,115200,116080].includes(tick)){
                positive(r,'familyUs,placesUs,mapUs,slices,tracks,trackCapacity');
                assert(r.slices<=640&&[-1,0,1].includes(r.complete));
            }else assert(!r.slices&&!r.tracks&&!r.trackCapacity&&!r.mapUs&&!r.placesUs&&!r.familyUs);
        }
        const block=rows.slice(i-schedule.length,i);
        console.log('709',round,rule,'save/restore us at ten minutes and two hours',
            ...[block[1],block[3]].flatMap(r=>[r.saveUs,r.restoreUs]),'159 replay us',span(block.slice(4,12).map(r=>r.advanceUs)),
            'lives',block[1].lives,block[3].lives,'ring/ledger/peak bytes',block[3].ringBytes,block[3].ledgerPayload,block[3].peakWS);
    }
}
function baseline(folder){
    execFileSync(process.execPath,[path.join(__dirname,'../Performance97/Check.cjs'),folder,'Native'],{stdio:'inherit'});
    for(const name of ['Plain97','Profile97']){
        const saved=archived('9.7/'+name);
        parse(txt(path.join(folder,name+'.csv'))).forEach((r,i)=>{
            same(r,saved[i],'seed,social,round,order,tick,rng,world,tide,memory,'+(name==='Plain97'?'min,max':'decisions'));
        });
    }
}
function selfTest(){
    baseline(path.join(root,'9.7'));
    poses(oldPoses,false);
    const bad=oldPoses.map(r=>({...r}));
    bad[11].rng++;
    assert.throws(()=>poses(bad,false));
    assert.throws(()=>poses(bad.slice(1),false));
    assert.throws(()=>parse('x,x\n2,3'));
    assert.throws(()=>parse('x\nNaN'));
    assert.throws(()=>parse('x,y\n1'));
    const row={app:'Plain97',attempt:1,polls:2,overlap:1,accepted:0,exitCode:0,sha256:'a'};
    const ok={...row,attempt:2,overlap:0,accepted:1,sha256:'b'};
    const verify=list=>jobs(list,['Plain97'],k=>k==='Plain97'?'b':'a');
    verify([row,ok]);
    assert.throws(()=>verify([ok]));
    assert.throws(()=>verify([row,{...ok,overlap:1}]));
    assert.throws(()=>verify([row,{...ok,sha256:'a'}]));
    assert.throws(()=>verify([row,ok,ok]));
    for(const r of reference)identity({...r,rule:modes[labels.indexOf(r.mode)]});
    assert.throws(()=>identity({...reference[0],rule:101}));
    console.log('PASS archived 9.7 and 10.1 controls, malformed rows, identity, order, overlap, omissions and digests');
}
function verify(){
    const seal=JSON.parse(txt(path.join(dir,'Seal.json')));
    const host=JSON.parse(txt(path.join(dir,'Host.json')));
    assert.deepEqual(seal.build.revisions,{
        r97:'fb4f3cc089a2f5649204a9ba0d11eb055074f2b6',r100:'41636a6a8af2a4efa2e5f9d9028e9a0fa25b7d82',
        r105:'67ae7fcc883e28f4367bf40956a67c43b358826b',r106:'36b2598e14a5622590cedf85b1d711e6f53f90de'});
    assert(host.cores>0&&host.ramKiB>0&&host.cpu&&host.os&&/^[A-F0-9]{64}$/.test(host.powerPlanDigest));
    assert(seal.build.sdk&&seal.build.msvc);
    for(const name of ['Plain97.exe','Profile97.exe','Windows107.exe','Stages107.exe','Dense107.exe','Clock107.exe',
        'Poses107.exe','Legacy97.dll','Legacy100.dll','Prior105.dll','Final106.dll','Build.json']){
        assert(/^[A-F0-9]{64}$/.test(seal.binaries[name]));
    }
    const list=['Plain97','Profile97','Windows','Stages','Endpoints','Poses','Dense','Family','Stories','Long'];
    const count={Reference:2,Native:7,Clock:10}[phase];
    assert(count);
    const log=read('NativeJobs','app,attempt,polls,overlap,peakWS,maxPrivate,exitCode,accepted,sha256',['app','sha256']);
    jobs(log,list.slice(0,count),name=>digest(path.join(dir,name+'.csv')));
    baseline(dir);
    if(count>=7){
        const ends=read('Endpoints','seed,mode,speed,tick,min,max,rng,world,tide,memory,rules,body,lights',['mode']);
        endpoints(ends);
        windows(read('Windows'),read('Stages'),ends);
        poses(read('Poses'),true);
        dense(read('Dense'));
    }
    if(count===10){
        synthetic(read('Family'));
        stories(read('Stories'));
        clock(read('Long'));
    }
    console.log('PASS',phase,count,'accepted jobs,',log.length-count,'rejected jobs,',log.reduce((n,r)=>n+r.polls,0),'checks');
}
if(dir==='--self-test')selfTest();
else verify();
