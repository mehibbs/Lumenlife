// Offline audit of the sealed tests. The abbreviated, clock-free smoke
// cannot pass as a measurement even with renamed output files.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const [dir,phase,seedArg,lastArg]=process.argv.slice(2);
const seeds=[91932,91638],modes=['Ordinary','Social','Working','Load','Blueprint'];
const rules=[3,4,100,101,110];
const pairs=[[3,3],[4,4],[100,100],[101,101],[100,11001],[11001,11002],[11002,110],[100,110]];
const state='world,tide,memory,rules,body,lights,blueprint,history';
const frames='seed,mode,speed,tick,min,max,rng,'+state;
const liveHeader='tick,pop,lives,rng,decisions,sequence,held,hauls,effects,example,'+state;
const times='rawUs,historyUs,copyUs,replay159Us,p50Us,p95Us,p99Us,maxUs';
const work='min,max,bodies,holds,decisions,tick,rng';
const windowsHeader='seed,round,cell,order,arm,version,rule,count,batches,historyFirst,worldBytes,contextBytes,historyBytes,stampBytes,ringBytes,'+
    times+',min,max,bodies,holds,decisions,nonzero,tick,rng,'+state;
const poseHeader='seed,cell,tick,ruleA,ruleB,loaded,pop,held,heldA,heldB,rng,input,worldA,worldB,round,cycles,first,calls,hz,empty,a,b';
const text=file=>fs.readFileSync(file,'utf8').replace(/\r\n/g,'\n');
const digest=file=>crypto.createHash('sha256').update(text(file)).digest('hex').toUpperCase();
function csv(file,header){
    const [head,...lines]=text(file).trimEnd().split('\n');
    if(header)assert.equal(head,header,file);
    const keys=head.split(',');
    assert.equal(keys.length,new Set(keys).size);
    return lines.map(line=>{
        const cells=line.split(',');
        assert.equal(keys.length,cells.length,line);
        return Object.fromEntries(keys.map((key,i)=>{
            const value=cells[i];
            if(['mode','app','sha256'].includes(key))return [key,value];
            if(!value&&header===liveHeader&&state.split(',').includes(key))return [key,null];
            assert(/^\d+(\.\d+)?$/.test(value)&&Number.isFinite(+value),key+' '+line);
            return [key,+value];
        }));
    });
}
const read=(file,header)=>csv(path.join(dir,file+'.csv'),header);
const old=name=>csv(path.join(__dirname,'../../Notes/Data/10.7',name+'.csv'));
const fixed=csv(path.join(__dirname,'Blueprint.csv'),frames);
function equal(row,expected,fields=Object.keys(expected).join(',')){
    assert(row&&expected,'missing record');
    for(const key of fields.split(',')){
        assert(Object.hasOwn(expected,key)&&Object.hasOwn(row,key),key);
        assert.equal(row[key],expected[key],key+' in '+JSON.stringify(row));
    }
}
function identity(row,rule){
    for(const field of ('rng,'+state).split(',')){
        const v=row[field];
        assert(Number.isInteger(v)&&v>=0&&v<=4294967295,field);
    }
    let key=2166136261;
    for(let i=0;i<4;i++)key=Math.imul(key^((rule>>>(8*i))&255),16777619)>>>0;
    assert.equal(row.rules,rule<100?0:key);
    assert.equal(!!row.memory,rule===4);
    assert.equal(!!row.body,rule>=100);
    assert.equal(!!row.lights,rule>=100);
    assert.equal(!!row.blueprint,rule>=110);
}
function endpoints(rows){
    const archive=old('Frames/Endpoints');
    assert.equal(archive.length,32);
    assert.equal(fixed.length,8);
    assert.equal(rows.length,40);
    let i=0;
    for(const seed of seeds)for(const [j,mode] of modes.entries())for(const speed of [.25,1,3,10]){
        const r=rows[i++];
        equal(r,{seed,mode,speed,tick:9600+216*speed});
        identity(r,rules[j]);
        const ref=(j===4?fixed:archive).find(v=>v.seed===seed&&v.mode===mode&&v.speed===speed);
        equal(r,ref);
    }
    return rows;
}
function live(rows,seed,first,last){
    const readback=seed===709;
    const points=[9600,115199,115200,116080];
    assert.equal(rows.length,readback?points.length:last-first+1);
    for(const [i,r] of rows.entries()){
        assert.equal(r.tick,readback?points[i]:first+i);
        assert(r.pop<=256&&r.held<=r.pop&&r.lives>=r.pop&&r.hauls<=192&&r.effects<=320&&!r.example);
        for(const key of liveHeader.split(',').slice(0,10))
            assert(Number.isInteger(r[key])&&r[key]>=0&&r[key]<=4294967295,key);
        if(!i||readback)equal(r,{decisions:0,sequence:2166136261,hauls:0,effects:0});
        else{
            const prev=rows[i-1];
            assert(r.decisions>=prev.decisions&&r.decisions<=prev.decisions+256&&r.lives>=prev.lives);
            if(r.decisions===prev.decisions)assert.equal(r.sequence,prev.sequence);
        }
        if(!i||readback||r.tick===last)identity(r,110);
        else for(const k of state.split(','))assert.equal(r[k],null);
    }
    if(seed===91638){
        equal(rows[0],{pop:59,lives:126,rng:638492343,world:2710659410,tide:740743637,blueprint:3291770080,history:3492037597});
        if(last>=14400)equal(rows[14400-first],{pop:42,lives:206,rng:136327676,decisions:39703,sequence:4220497559});
        if(last===14400)equal(rows.at(-1),{world:1405796174,tide:121211417,blueprint:4159245044,history:1510970747});
    }
    if(seed===71038)equal(rows.at(-1),{tick:3900,decisions:95,sequence:1180961932,world:1527304010,blueprint:3205000700});
}
function median(values){
    const a=values.slice().sort((x,y)=>x-y);
    assert(a.length&&a.every(Number.isFinite));
    return (a[(a.length-1)>>1]+a[a.length>>1])/2;
}
function report(label,changes){
    const middle=median(changes);
    console.log(label,[Math.min(...changes),middle,Math.max(...changes)].map(x=>x.toFixed(3)).join('/'),
        middle>20?'investigate >20%':'within 20%');
}
function windows(rows,smoke,ends){
    const rounds=smoke?2:8;
    const past=old('Review/Windows'),stages=old('Review/Stages');
    assert.equal(rows.length,2*rounds*pairs.length*2);
    let i=0;
    for(const [scene,seed] of seeds.entries()){
        const byRule=new Map(),cells=pairs.map(()=>[]);
        for(let round=1;round<=rounds;round++)for(const [cell,arms] of pairs.entries()){
            const pair=[];
            for(const order of [1,2]){
                const arm=(round+order+scene)%2,rule=arms[arm],legacy=cell<4&&!arm;
                const contextBytes=legacy?2833280:2837384,stampBytes=contextBytes+53660;
                const r=rows[i++];
                equal(r,{seed,round,cell,order,arm,version:legacy?106:110,rule,count:smoke?256:2160,
                    batches:smoke?1:scene?2:8,historyFirst:(cell+round)%2,worldBytes:2607084,contextBytes,
                    historyBytes:53660,stampBytes,ringBytes:32*stampBytes,tick:smoke?416:11760});
                identity(r,rule);
                assert(r.min<=r.max&&r.max<=256&&r.bodies>0&&r.holds<=r.bodies&&r.decisions>0&&r.nonzero<=r.bodies);
                if(rule!==110&&rule!==11002)assert.equal(r.nonzero,0);
                for(const k of times.split(','))assert(smoke?r[k]===0:r[k]>0,k);
                assert(r.p50Us<=r.p95Us&&r.p95Us<=r.p99Us&&r.p99Us<=r.maxUs);
                if(!byRule.has(rule))byRule.set(rule,r);
                equal(r,byRule.get(rule),work+',nonzero,'+state);
                if(rule===11001||rule===11002)
                    equal(r,byRule.get(100),work+',world,tide,memory,body,lights,history');
                if(!smoke&&rules.includes(rule)){
                    const mode=modes[rules.indexOf(rule)];
                    equal(r,ends.find(e=>e.seed===seed&&e.mode===mode&&e.speed===10),'min,max,tick,rng,'+state);
                    if(rule!==110){
                        equal(r,past.find(v=>v.seed===seed&&v.rule===rule),'history,bodies,holds');
                        equal(r,stages.find(v=>v.seed===seed&&v.rule===rule),'decisions');
                    }
                }
                pair[arm]=r;
            }
            cells[cell].push(pair);
        }
        if(!smoke)for(const [cell,values] of cells.entries()){
            const label=seed+' cell '+cell+' '+pairs[cell].join('→');
            for(const k of ['rawUs','historyUs'])report(label+' '+k,values.map(([a,b])=>100*(b[k]/a[k]-1)));
            for(const arm of [0,1]){
                const r=values[0][arm];
                console.log(label,'arm',arm,'bodies/held/decisions/nonzero',r.bodies,r.holds,r.decisions,r.nonzero,
                    'medians',times.split(',').map(k=>k+'='+median(values.map(p=>p[arm][k])).toFixed(3)).join(' '));
            }
        }
    }
}
function poses(rows,smoke){
    const previous=old('Review/Poses'),cells=smoke?[6]:[0,1,2,3,4,6,7],rounds=smoke?1:8;
    let i=0;
    for(const cell of cells){
        const [ruleA,ruleB]=pairs[cell];
        let before=0;
        for(let n=0;n<(smoke?1:6);n++){
            const tick=rows[i].tick;
            assert(tick>before&&(smoke?tick===3857:tick>=9600&&tick<11760));
            before=tick;
            for(const loaded of [0,1]){
                const reference=rows[i];
                for(let round=1;round<=rounds;round++)for(const cycles of [2,4]){
                    const r=rows[i++];
                    equal(r,{seed:smoke?71038:91638,cell,tick,ruleA,ruleB,loaded,round,cycles,
                        first:(round+cycles/2-1+tick)%2,calls:2*cycles,hz:rows[0].hz});
                    equal(r,reference,'pop,held,heldA,heldB,rng,input,worldA,worldB');
                    assert(r.pop>0&&r.pop<=256&&(loaded?r.held>0:r.held===0)&&r.held<=r.pop);
                    assert(r.heldA<=r.pop&&r.heldB<=r.pop);
                    if(cell<5)assert(r.worldA===r.worldB&&r.heldA===r.heldB);
                    if(cell<4)equal(r,previous.find(v=>v.rule===ruleB&&v.tick===tick&&v.loaded===loaded),
                        'rng,pop,held,worldB,heldB');
                    if(smoke)assert(!r.hz&&!r.empty&&!r.a&&!r.b);
                    else assert(r.hz>0&&r.a>0&&r.b>0);
                }
            }
        }
    }
    assert.equal(i,rows.length);
    if(!smoke)for(const cell of cells)for(const loaded of [0,1])for(const cycles of [2,4]){
        const changes=[];
        for(let round=1;round<=rounds;round++){
            const group=rows.filter(r=>r.cell===cell&&r.loaded===loaded&&r.cycles===cycles&&r.round===round);
            const total=k=>group.reduce((n,r)=>n+r[k]-r.empty,0);
            assert(group.length===6&&total('a')>0&&total('b')>0);
            changes.push(100*(total('b')/total('a')-1));
        }
        report('paired step cell '+cell+' loaded '+loaded+' cycles '+cycles,changes);
    }
}
function jobs(names){
    const log=read('NativeJobs','app,attempt,polls,overlap,peakWS,maxPrivate,powerOK,exitCode,accepted,sha256');
    let i=0;
    for(const app of names)for(let attempt=1;attempt<=3;attempt++){
        const r=log[i++];
        equal(r,{app,attempt,exitCode:0,powerOK:1,accepted:+!r.overlap});
        assert(r.peakWS>0&&r.maxPrivate>0&&r.polls>=2&&r.overlap<=r.polls);
        assert.equal(r.sha256,digest(path.join(dir,(r.accepted?app:app+'-'+attempt)+'.csv')));
        if(r.accepted)break;
        assert(attempt<3);
    }
    assert.equal(log.length,i);
}
if(phase==='Smoke'){
    const w=read('SmokeWindows',windowsHeader),p=read('SmokePoses',poseHeader);
    const f=read('SmokeFrames',frames),trace=read('SmokeLive',liveHeader);
    windows(w,true);poses(p,true);live(trace,71038,3851,3900);
    assert.deepEqual(f.map(r=>r.tick),[3905,4067,4499,6011]);
    for(const r of f)identity(r,110);
    equal(f.at(-1),{world:664777457,blueprint:256291753,history:1472432403});
    for(const [row,key,check] of [[w[1],'history',()=>windows(w,true)],[w[17],'order',()=>windows(w,true)],
        [w[3],'rawUs',()=>windows(w,true)],[p[2],'calls',()=>poses(p,true)],
        [trace.at(-1),'sequence',()=>live(trace,71038,3851,3900)]]){
        row[key]++;assert.throws(check);row[key]--;
    }
    assert.throws(()=>windows(w,false,[]));
    console.log('PASS untimed pairs, matched grips, frame replay, live decisions and rejection cases');
}else if(phase==='Live'){
    live(read('Live-'+seedArg+'-110-'+lastArg,liveHeader),+seedArg,9600,+lastArg);
    console.log('PASS live reference',seedArg,9600,lastArg);
}else{
    assert(['Endpoints','Windows','Native'].includes(phase));
    const ends=endpoints(read('Endpoints',frames));
    console.log('PASS 32 historical and 8 blueprint launch endpoints');
    if(phase!=='Endpoints'){
        jobs(phase==='Native'?['Windows','Poses']:['Windows']);
        windows(read('Windows',windowsHeader),false,ends);
        if(phase==='Native')poses(read('Poses',poseHeader),false);
    }
}
