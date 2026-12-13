'use strict';
const assert=require('node:assert/strict'),path=require('node:path'),fs=require('node:fs');
const [root,dir,count,begin,swap]=process.argv.slice(2);
const read=file=>{
    const [header,...lines]=fs.readFileSync(file,'utf8').trim().split(/\r?\n/);
    const columns=header.split(',');
    return lines.map(line=>{
        const values=line.split(',').map(Number);
        assert.equal(values.length,columns.length);
        assert(values.every(Number.isFinite));
        return Object.fromEntries(columns.map((k,i)=>[k,values[i]]));
    });
};
const reference=read(path.join(root,'Notes/Data/7.1/Survey/Field.csv'));
const checks=[],trials=[];
for(let seed=Number(begin);seed<Number(begin)+Number(count);seed++){
    const [audit]=read(path.join(dir,'check-'+seed+'.csv'));
    const ref=reference.find(r=>r.seed===seed&&r.tick===28800&&!r.frozen);
    for(const k of ['seed','tick','epoch','population','births','deaths','drains','hash','tideHash'])assert.equal(audit[k],ref[k]);
    const rows=read(path.join(dir,'scenes-'+seed+'.csv'));
    assert.equal(rows.length,audit.scenes);
    assert.equal(new Set(rows.map(r=>r.a+'/'+r.b)).size,rows.length);
    assert(audit.orderedPairs>=audit.reunions&&audit.reunions>=rows.length);
    assert.equal(audit.shams,new Set(rows.map(r=>Math.sign(r.affinity))).size);
    for(const r of rows){
        if(swap==='1')assert(r.replacement*r.affinity<0&&r.donor!==r.b&&r.donor>0);
        else assert(!('donor' in r));
        assert(r.seed===seed&&r.tick-r.priorTick>=160&&r.awayTick>r.priorTick&&r.tick>r.awayTick&&r.a!==r.b);
        assert(r.affinity&&r.distance>=39.99999&&r.distance<=100.00001);
        assert(r.gift===(r.giftEnergy>=1?1:0)&&r.maskGift===(r.maskGiftEnergy>=1?1:0));
    }
    checks.push(audit);
    trials.push(...rows);
}
console.log('Matched '+checks.length+' historical and twin checks, '+trials.length+' opportunities.');
const out=path.join(dir,'Summary');
fs.mkdirSync(out,{recursive:true});
const save=(name,rows)=>{
    const keys=Object.keys(rows[0]);
    const data=rows.map(r=>keys.map(k=>{
        const x=r[k];
        if(x===null)return '';
        if(typeof x==='string')return x;
        assert(Number.isFinite(x));
        return Number(x.toFixed(9));
    }).join(','));
    let table=[keys.join(','),...data,''].join('\n');
    if(swap==='1')table=table.replaceAll('masked','swapped').replaceAll('mask','swap');
    fs.writeFileSync(path.join(out,name+'.csv'),table);
};
const sum=(xs,f=x=>x)=>xs.reduce((a,b)=>a+Number(f(b)),0);
const average=(xs,f)=>xs.length?sum(xs,f)/xs.length:null;
function interval(ds){
    if(!ds.length)return [null,null];
    let key=94151;
    const estimates=[];
    for(let j=0;j<10000;j++){
        let x=0;
        for(let i=0;i<ds.length;i++){
            key=(Math.imul(key,1664525)+1013904223)>>>0;
            x+=ds[Math.floor(key*ds.length/4294967296)];
        }
        estimates.push(x/ds.length);
    }
    estimates.sort((a,b)=>a-b);
    return [estimates[249],estimates[9749]];
}
const seas=[],contrasts=[],examples=[];
const outcomes=['gift','giftEnergy','otherGift','shared','take','loss','energy','alive','peerEnergy','peerAlive','command','action'];
const pct=new Set(['gift','otherGift','shared','take','loss','alive','peerAlive','command']);
const groups={
    all:()=>true,
    positive:r=>r.affinity>0,
    negative:r=>r.affinity<0,
    crossPositive:r=>r.affinity>0&&r.rootA!==r.rootB,
    crossNegative:r=>r.affinity<0&&r.rootA!==r.rootB,
    received:r=>(r.priorKinds & 2)!==0
};
// Reconstruct the historical gift threshold after accounting for the float literal in meet().
for(const r of trials){
    r.command=Number(Math.fround(r.action)<Math.fround(-.28));
    r.maskCommand=Number(Math.fround(r.maskAction)<Math.fround(-.28));
}
for(const c of checks){
    const list=trials.filter(r=>r.seed===c.seed);
    for(const [group,filter] of Object.entries(groups)){
        const set=list.filter(filter),n=set.length;
        const row={seed:c.seed,group,n};
        for(const k of outcomes){
            const v='mask'+k[0].toUpperCase()+k.slice(1);
            row[k]=sum(set,r=>r[k]);row[v]=sum(set,r=>r[v]);
        }
        row.giftOnly=sum(set,r=>r.gift&&!r.maskGift);
        row.maskOnly=sum(set,r=>!r.gift&&r.maskGift);
        row.sharedOnly=sum(set,r=>r.shared&&!r.maskShared);
        row.maskSharedOnly=sum(set,r=>!r.shared&&r.maskShared);
        row.commandCross=sum(set,r=>r.command!==r.maskCommand);
        row.actionChange=sum(set,r=>Math.abs(r.action-r.maskAction));
        seas.push(row);
    }
    // Give the first example per sign/direction, plus a comparison with no gift on either path.
    for(const tie of [1,-1])for(const kind of ['giftOnly','maskOnly','both','neither']){
        const e=list.find(r=>Math.sign(r.affinity)===tie&&
            (r.gift?(r.maskGift?'both':'giftOnly'):(r.maskGift?'maskOnly':'neither'))===kind);
        if(e)examples.push({kind,...e});
    }
}
const groupsWithDifferences={};
for(const group of Object.keys(groups))groupsWithDifferences[group]=[group];
groupsWithDifferences.positiveMinusNegative=['positive','negative'];
groupsWithDifferences.crossPositiveMinusNegative=['crossPositive','crossNegative'];
for(const [group,[first,second]] of Object.entries(groupsWithDifferences)){
    const rows=checks.map(c=>[first,second].map(key=>seas.find(s=>s.seed===c.seed&&s.group===key)))
        .filter(([a,b])=>a.n&&(!second||b.n));
    for(const outcome of outcomes){
        const alt='mask'+outcome[0].toUpperCase()+outcome.slice(1);
        const scale=pct.has(outcome)?100:1;
        const measure=([a,b],k)=>scale*(a[k]/a.n-(b?b[k]/b.n:0));
        const diffs=rows.map(row=>measure(row,outcome)-measure(row,alt));
        const [lower,upper]=interval(diffs);
        const normal=average(rows,r=>measure(r,outcome)),masked=average(rows,r=>measure(r,alt));
        contrasts.push({group,outcome,unit:scale===100?'points':outcome==='action'?'motor':'energy',
            n:sum(rows,([a,b])=>a.n+(b?.n||0)),seeds:rows.length,normal,masked,diff:average(diffs),lower,upper,
            higher:sum(diffs,x=>x>0),lowerCount:sum(diffs,x=>x<0)});
    }
}
save('Checks',checks);save('Seas',seas);save('Contrasts',contrasts);save('Examples',examples);
// Compare partners within the same focal animal before averaging actors within a sea.
const within=[],matched=[];
for(const c of checks){
    const byActor=Object.groupBy(trials.filter(r=>r.seed===c.seed),r=>r.a);
    for(const mode of ['sameActor','closest30s']){
        const actors=[];
        for(const episodes of Object.values(byActor)){
            let pos=episodes.filter(r=>r.affinity>0),neg=episodes.filter(r=>r.affinity<0);
            if(!pos.length||!neg.length)continue;
            if(mode==='closest30s'){
                let gap=481,pick;
                for(const p of pos)for(const n of neg){
                    const d=Math.abs(p.tick-n.tick);
                    if(d<gap){gap=d;pick=[p,n];}
                }
                if(!pick)continue;
                pos=[pick[0]];neg=[pick[1]];
            }
            assert(pos[0].epoch===neg[0].epoch&&pos[0].b!==neg[0].b);
            actors.push({nPos:pos.length,nNeg:neg.length,
                positive:100*average(pos,r=>r.gift),negative:100*average(neg,r=>r.gift),
                maskPositive:100*average(pos,r=>r.maskGift),maskNegative:100*average(neg,r=>r.maskGift)});
        }
        const row={seed:c.seed,mode,actors:actors.length,nPos:sum(actors,r=>r.nPos),nNeg:sum(actors,r=>r.nNeg)};
        for(const key of ['positive','negative','maskPositive','maskNegative'])row[key]=average(actors,r=>r[key]);
        within.push(row);
    }
}
for(const mode of ['sameActor','closest30s']){
    const set=within.filter(r=>r.mode===mode&&r.actors);
    const delta=set.map(x=>x.positive-x.negative-x.maskPositive+x.maskNegative);
    const [lower,upper]=interval(delta);
    matched.push({mode,seeds:set.length,actors:sum(set,r=>r.actors),
        nPos:sum(set,r=>r.nPos),nNeg:sum(set,r=>r.nNeg),positive:average(set,r=>r.positive),
        negative:average(set,r=>r.negative),maskPositive:average(set,r=>r.maskPositive),
        maskNegative:average(set,r=>r.maskNegative),diff:average(delta),lower,upper});
}
save('Within',matched);save('WithinSeas',within);
console.table(contrasts.filter(r=>r.outcome==='gift'||(r.group==='all'&&['energy','command','shared'].includes(r.outcome)))
    .map(r=>[r.group,r.outcome,r.n,r.seeds,...[r.normal,r.masked,r.diff,r.lower,r.upper].map(x=>x?.toFixed(3))]));
