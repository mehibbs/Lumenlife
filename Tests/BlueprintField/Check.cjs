'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {archive,read,index,write,fixtures,horizons,arms,blocks,mean,round,root} = require('./Tables.cjs');
const {history,summary,boundaries} = require('./History.cjs');

function controls(audit) {
    const plain = read('Plain.csv');
    const differences = read('Differences.csv');
    const get = index(archive('10.1','Divergence'),['seed','control','candidate']);
    const pair = index(differences,['seed','control','candidate']);
    assert.equal(differences.length,10);
    for (let i=0;i<arms.length;i++) for (const b of arms.slice(i+1)) {
        const row = pair(71001,arms[i],b);
        const prior = get(71001,arms[i],b);
        assert.equal(row.end,fixtures.get(71001));
        for (const key of ['firstSplit','firstDraw'])
            assert.equal(row[key],prior[key]<=row.end?prior[key]:0);
    }
    const observed = index(audit,['seed','tick']);
    const legacy = index(archive('10.1','Field'),['seed','rules','tick']);
    const pins = index(plain,['seed','rules','tick']);
    for (const arm of arms) for (const t of [1920,4800]) pins(71001,arm,t);
    assert.equal(plain.length,audit.length+8);
    assert.equal(plain.filter(r=>r.rules===100).length,audit.length);
    for (const row of plain) {
        if (row.rules===100) {
            const ref = observed(row.seed,row.tick);
            for (const key of Object.keys(row)) assert.equal(row[key],ref[key],key);
        }
        if (horizons.includes(row.tick)) {
            const ref = legacy(row.seed,row.rules,row.tick);
            for (const key of Object.keys(row)) if (key!=='serial') assert.equal(row[key],ref[key],key);
        }
    }
    console.log('PASS plain and observed pins and all ten first divergence pairs');
}

// The early ticks were selected on these already studied seas. The 4403
// reach swap and the lost branch are descriptive examples.
const examples = [
    [71038,46,3854,76,3932], [71038,51,3992,81,4017], [71038,51,4403,176,4419],
    [71038,51,4665,87,4743], [71038,56,5303,68,5351], [71038,56,5505,55,5507],
    [71013,67,7864,136,7876]
];
function recording(families) {
    const sea = families.get(71038), prior = families.get(71013);
    for (const [id,parent,birth,mature,juvenile,adult] of [
        [46,7,2263,2782,0,3854],[51,46,3978,4495,3992,4665],[56,51,4978,5496,5303,5505]
    ]) {
        const a=sea[id];
        assert.deepEqual([a.parent,a.birth,a.mature,a.juvenile,a.adult,a.era,a.pairs],
            [parent,birth,mature,juvenile,adult,1,4]);
    }
    assert.equal(prior[67].era,2);
    assert.equal(prior[67].parent,0);
    assert.equal(prior[67].entry,7864);
    assert.equal(prior[67].birth,7745);
    assert.equal(prior[67].juvenile,7864);
    const previews=read('Preview.csv');
    assert.equal(previews.length,16);
    const view=index(previews,['tick','phase','source','d']);
    for (const tick of [5302,5504]) for (const phase of [0,1]) {
        const slot=tick===5302 ? 68 : 55;
        const actual=view(tick,phase,56,0);
        for (const source of [56,51]) for (const d of [0,.125]) {
            const trial=view(tick,phase,source,d);
            assert.deepEqual([trial.seed,trial.rules,trial.id,trial.birth,trial.slot,trial.born,trial.revision],
                [71038,100,56,4978,slot,3852,0]);
            for (const k of ['pressure','x','y','angle','reedX','reedY','reedAngle','half'])
                assert.equal(trial[k],actual[k],k);
            assert.equal(trial.reach,sea[source].reach);
            assert.equal(trial.pressed,Number(tick===5504));
            assert.equal(trial.pressed,Number(trial.pressure>.15));
            assert.equal(trial.centreOK,1);
            const miss=tick===5504 && phase===0 && source===56 && d===0;
            assert.equal(trial.winner,miss?0:slot);
            assert.equal(trial.clearance>0,!miss);
        }
    }
    assert(Math.abs(view(5504,0,56,0).clearance+.00261306763)<1e-6);
    assert(Math.abs(view(5504,0,51,0).clearance-.166284561)<1e-6);
    assert(Math.abs(view(5504,0,56,.125).clearance-.185711861)<1e-6);
    const dropped = sea[57].starts.find(g=>g.tick===8326);
    assert.deepEqual([dropped.slot,dropped.release,dropped.reason],[182,8326,4]);
    assert.equal(sea[57].death,8326);
    assert.notEqual(sea[57].adult,8326);
    const get=index(read('Poses.csv'),['seed','id','tick']);
    const rows=examples.map(([seed,id,tick,slot,release])=>{
        const r=get(seed,id,tick);
        const a=families.get(seed)[id], grip=a.starts.find(g=>g.tick===tick);
        for (const key of ['rules','era','birth','slot','born','revision','grabTick','pair','tip'])
            assert.equal(r[key],grip[key],key);
        for (const key of ['mature','pairs','reach','power','parent']) assert.equal(r[key],a[key],key);
        assert.deepEqual([r.slot,r.born,r.revision,r.priorTick],[slot,seed===71038?3852:3937,0,tick===a.entry?-1:tick-1]);
        assert.equal(grip.release,release,'Release tick for '+tick);
        assert.equal(grip.reason,2);
        assert(r.clearance>0 && r.gripCost>0 && r.loadCost>0 && r.pressure>.15);
        assert(Math.abs(r.stage-Math.min(1,(tick-a.birth)/(a.mature-a.birth)))<1e-6);
        assert.equal(r.swapReach,a.originReach);
        assert.equal(r.swapSlot,tick===4403 ? 0 : slot);
        assert.equal(r.swapClearance>0,tick!==4403);
        return {...r,release:grip.release,reason:grip.reason};
    });
    write('Cases',rows);
    const edge=read('Boundary.csv');
    assert.equal(edge.length,1);
    const r=edge[0];
    assert.deepEqual([r.seed,r.rules,r.era,r.id,r.tick,r.slot,r.d,r.winner],[71038,100,1,52,5254,178,3/32,0]);
    assert(r.projected2<r.radius2 && r.centre2>r.extent2);
    const lost=prior.slice(1).filter(a=>a.root===27).map(a=>{
        assert(a.era===1 && a.death>0 && a.death<=7816);
        return {seed:a.seed,era:a.era,id:a.id,root:a.root,parent:a.parent,birth:a.birth,
            entry:a.entry,death:a.death,juvenile:a.juvenile,adult:a.adult};
    });
    assert.equal(prior[53].root,27);
    assert.equal(prior[53].death,7816);
    write('Loss',lost);
    console.log('PASS direct family and replacement founder, immediate loss, centre veto and lost line');
}

function blocksOf(rows) {
    const summaryRows=[];
    for (const [first,n] of blocks) for (const tick of horizons) {
        const group=rows.filter(r=>r.tick===tick && r.seed>=first && r.seed<first+n);
        assert.equal(group.length,n);
        const sum=k=>group.reduce((total,r)=>total+r[k],0);
        const present=k=>group.filter(r=>r[k]>0).length;
        const average=k=>group.every(r=>r[k]!==null) ? round(mean(group.map(r=>r[k]))) : null;
        summaryRows.push({first,n,tick,births:sum('births'),eligible120:sum('eligible120'),
            survived120:sum('survived120'),children120:sum('children120'),lost:sum('lost'),
            noLines:n-present('lines'),oneOrFewer:group.filter(r=>r.lines<=1).length,
            attempts:sum('attempts'),attemptSeas:present('attempts'),unseen:sum('unseen'),
            misses:sum('misses'),blockedHands:sum('blockedHands'),grips:sum('grips'),
            retained:sum('retained'),retainedPct:average('retainedPct'),both:sum('both'),bothSeas:present('both'),
            bothPct:average('bothPct'),triples:sum('triples'),tripleSeas:present('triples'),triplePct:average('triplePct')});
    }
    write('Blocks',summaryRows);
    const last=summaryRows.at(-1);
    const times=rows.filter(r=>r.tick===28800).map(r=>r.first).sort((a,b)=>a-b);
    console.log('First complete triples',times[0],(times[23]+times[24])/2,times[47]);
    console.log('Pooled at 28800',last);
}

function check(full) {
    boundaries();
    const schedule=full ? new Map(Array.from({length:48},(_,i)=>[71001+i,28800])) : fixtures;
    const audit=read('Audit.csv'),lives=read('Lives.csv'),starts=read('Starts.csv');
    for (const batch of [audit,lives,starts]) assert(batch.every(r=>schedule.has(r.seed)));
    const get=index(audit,['seed','tick']);
    const field=index(archive('10.1','Field'),['seed','rules','tick']);
    const births=index(archive('10.1','Births'),['seed','rules','end']);
    const families=new Map(),rows=[];
    let count=0;
    for (const [seed,end] of schedule) {
        const actors=history(seed,end,lives.filter(r=>r.seed===seed),starts.filter(r=>r.seed===seed));
        families.set(seed,actors);
        const ticks=new Set([end,...horizons.filter(t=>t<=end)]);
        if (seed===71038) for (const t of [3854,3992,4665,5303,5505]) {ticks.add(t-1);ticks.add(t);}
        if (seed===71013) {ticks.add(7863);ticks.add(7864);}
        for (const tick of [...ticks].sort((x,y)=>x-y)) {
            count++;
            const row=get(seed,tick);
            assert.equal(row.rules,100);
            const result=summary(actors,row);
            if (horizons.includes(tick)) {
                const ref=field(seed,100,tick);
                for (const k of Object.keys(row)) if (Object.hasOwn(ref,k))
                    assert.equal(row[k],ref[k],[seed,tick,k].join('/'));
                for (const key of ['eligible60','survived60']) assert.equal(result[key],ref[key]);
                const b=births(seed,100,tick);
                for (const key of ['founders','lost','eligible120','survived120','children120'])
                    assert.equal(result[key],b[key],[seed,tick,key].join('/'));
                rows.push(result);
            } else if (tick===end) rows.push(result);
            if (seed===71038 && tick===5504) assert.equal(result.triples,0);
            if (seed===71038 && tick===5505) assert.deepEqual([result.first,result.youngest],[5505,56]);
        }
    }
    assert.equal(count,audit.length);
    recording(families);
    write('Opportunities',rows);
    if (full) {
        assert.equal(rows.length,192);
        blocksOf(rows);
    } else {
        controls(audit);
        const group=lives.filter(r=>r.seed===71038);
        const events=starts.filter(r=>r.seed===71038);
        const replay=(a,g)=>history(71038,fixtures.get(71038),a,g);
        assert.throws(()=>replay(group.map(r=>r.id===56?{...r,reach:r.reach+.001}:r),events),/reach/);
        assert.throws(()=>replay(group,[events[0],...events]),/Overlapping/);
        const child=group.find(r=>r.id===56);
        const bad={...events.find(r=>r.id===56),tick:child.entry,grabTick:child.entry};
        assert.throws(()=>replay(group,[bad]),/child admission/);
        for (const r of rows.filter(r=>r.tick===fixtures.get(r.seed)))
            console.log(r.seed,r.tick,r.retained+'/'+r.attempts,'starts per attempt,',r.both+'/'+r.births,'both,',r.triples,'triples');
    }
    console.log('PASS',audit.length,'pins including',audit.filter(r=>horizons.includes(r.tick)).length,
        'archive matches,',lives.length,'independent birth reconstructions and',starts.length,'grabs');
    const compare=full ? ['Audit','Opportunities','Blocks'] : ['Plain','Differences'];
    const normalized=file=>fs.readFileSync(file,'utf8').replaceAll('\r\n','\n');
    for (const name of [...compare,'Boundary','Cases','Preview','Loss']) {
        const file=name+'.csv';
        assert(normalized(file)===normalized(path.join(root,'11.0/Field',file)),'Changed '+file);
    }
    if (!full) {
        const pins=index(archive('11.0','Audit'),['seed','tick']);
        for (const r of audit) if (horizons.includes(r.tick) || ![4800,7900].includes(r.tick))
            assert.deepEqual(r,pins(r.seed,r.tick));
    }
    console.log('PASS matching archived controls and recording tables');
}
const phase=process.argv[2];
assert(['Fixtures','Replicate','Check'].includes(phase));
check(phase!=='Fixtures');
