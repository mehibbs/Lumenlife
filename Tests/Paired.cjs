// No dependencies. The unit is a whole world with all of its linked runs.
const fs=require('node:fs'), assert=require('node:assert/strict');
const root=process.argv[2]||'Notes/Data/6.0';
const data=name=>{
    const [head,...rows]=fs.readFileSync(root+'/'+name+'.csv','utf8').trim().split(/\r?\n/);
    const fields=head.split(',');
    return rows.map(line=>{
        const items=line.split(',');
        assert.equal(items.length,fields.length,name+' malformed row');
        return Object.fromEntries(fields.map((k,j)=>[k,['task','arm'].includes(k)?items[j]:Number(items[j])]));
    });
};
const mean=xs=>xs.reduce((x,y)=>x+y,0)/xs.length;
function paired(x,y){
    const d=x.map((v,i)=>v-y[i]);
    assert(d.every(Number.isFinite));
    let rand=61811;
    const resamples=new Float64Array(10000);
    for(let i=0;i<resamples.length;i++){
        let sum=0;
        for(let j=0;j<d.length;j++){
            rand=(Math.imul(1664525,rand)+1013904223)>>>0;
            sum+=d[Math.floor(rand/4294967296*d.length)];
        }
        resamples[i]=sum/d.length;
    }
    resamples.sort();
    return [d.length,mean(x),mean(y),mean(d),resamples[249],resamples[9749],
        d.filter(v=>v>0).length,d.filter(v=>v<0).length,d.filter(v=>v===0).length].map(v=>+v.toFixed(7));
}
const out=['study,tick,metric,arm,reference,n,average,refAverage,difference,lower95,upper95,wins,losses,ties'];
for(const name of ['Baseline','Pilot','Switch','Signals','Variants']){
    if(!fs.existsSync(root+'/'+name+'.csv'))continue;
    const all=data(name),patch=name==='Switch';
    assert(all.every(r=>r.valid===1));
    for(const r of all)r.extinct=r.firstExtinction?1:0;
    for(const tick of new Set(all.map(r=>r.tick||768))){
        const rows=all.filter(r=>(r.tick||768)===tick);
        const seeds=[...new Set(rows.map(r=>r.seed))].sort((a,b)=>a-b);
        const arms=[...new Set(rows.map(r=>r.arm))];
        const table=new Map();
        for(const seed of seeds){
            const bySeed=rows.filter(r=>r.seed===seed);
            for(const arm of arms){
                const block=bySeed.filter(r=>r.arm===arm);
                assert.equal(block.length,patch?2:1);
                if(patch)for(const side of [1,-1]){
                    const matched=bySeed.filter(r=>r.mirror===side);
                    assert.equal(matched.length,arms.length);
                    assert.equal(new Set(matched.map(r=>r.checkpoint)).size,1);
                    assert.equal(block.filter(r=>r.mirror===side).length,1);
                }
                table.set(seed+arm,block);
            }
        }
        const metrics=patch?['foodPerLume','survivors','travel','cost']:
            ['foodRate','births','alive','founders','extinct','emptyTicks','effective','topShare','circling'];
        for(const arm of arms){
            if(arm==='active')continue;
            let contrasts=[[arm,'active']];
            if(arm==='frozen')contrasts=[['active','frozen']];
            if(patch&&arm==='long')contrasts.push(['long','longFrozen']);
            for(const [a,b] of contrasts)for(const metric of metrics){
                const sample=group=>seeds.map(seed=>mean(table.get(seed+group).map(r=>r[metric])));
                const line=[name,tick,metric,a,b,...paired(sample(a),sample(b))].join(',');
                out.push(line);
                if((tick===9600||patch)&&['foodRate','foodPerLume'].includes(metric))console.log(line);
            }
        }
    }
}
if(fs.existsSync(root+'/Social.csv')){
    const rows=data('Social');
    assert.equal(rows.filter(r=>r.arm==='missing').length,0,'Inspect missing demonstrations before interpreting the pilot');
    for(const link of [1,2])for(const arm of new Set(rows.map(r=>r.arm))){
        const sample=rows.filter(r=>r.link===link&&r.arm===arm);
        const select=(variant,metric)=>sample.filter(r=>r.variant===variant).sort((a,b)=>a.seed-b.seed).map((r,i)=>{
            assert.equal(r.seed,66001+i);return r[metric];
        });
        assert.equal(sample.length,128);
        for(const m of ['choice','meal']){
            const result=['Social',link,m,arm+'-1',arm+'-0',...paired(select(1,m),select(0,m))];
            out.push(result.join(','));
        }
    }
}
if(fs.existsSync(root+'/Probe.csv')){
    const rows=data('Probe');
    const byTask=new Map();
    for(const r of rows){
        if(r.through!==(r.task==='reversal'?192:256))continue;
        const k=r.task+'-'+r.gap;
        if(!byTask.has(k))byTask.set(k,new Map());
        const arms=byTask.get(k);
        if(!arms.has(r.arm))arms.set(r.arm,[]);
        arms.get(r.arm).push(r);
    }
    for(const [task,arms] of byTask){
        function scores(arm,field){
            const pairs=arms.get(arm);
            assert.equal(pairs.length,128);
            return Array.from({length:64},(_,i)=>{
                const [a,b]=pairs.slice(i*2,i*2+2);
                assert(a.seed===65001+i&&a.seed===b.seed&&a.mapping===-b.mapping);
                return (a[field]+b[field])/(a.attempts+b.attempts);
            });
        }
        for(const arm of arms.keys()){
            const acc=scores(arm,'correct');
            out.push([task,0,'accuracy',arm,'active',...paired(acc,scores('active','correct'))].join(','));
            if(task.startsWith('remember'))out.push([task,0,'memory',arm,'wiped',...paired(acc,scores(arm,'wipedCorrect'))].join(','));
        }
    }
}
fs.writeFileSync(root+'/Intervals.csv',out.join('\n')+'\n');
