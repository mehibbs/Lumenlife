'use strict';
const assert=require('node:assert/strict');
const path=require('node:path'),fs=require('node:fs');
const {read,sum,check}=require('../Continuity9/Census.cjs');
const {observe}=require('../Districts/Routes.cjs');
const {connections}=require('../Districts/Evidence.cjs');
const {data,pairs,minimum,windowTicks,prior,copies}=require('./Select.cjs');
const {locations,route,fixtures,rawDrop}=require('./Criteria.cjs');
const [phase,verify]=process.argv.slice(2);
assert(['smoke','cases','check'].includes(phase));
const archive=path.resolve(__dirname,'../../Notes/Data/10.6/Settlement');
const dir=phase==='check'?archive:process.cwd();
const table=n=>read(path.join(dir,n+'.csv'));
const same=(p,r)=>p.seed===r.seed&&p.social===r.social&&p.epoch===r.epoch;
const rows=table('Arms'),worlds=table('Worlds');
const selected=pairs.filter(p=>phase!=='smoke'||p.seed===71014);
const natural=prior('Opportunity');
const cells=rows=>[Object.keys(rows[0]),...rows.map(Object.values)].map(row=>row.join(',')).join('\n')+'\n';
function report(name,records){
    if(phase!=='check')fs.writeFileSync(path.join(dir,name+'.csv'),cells(records));
    if(phase==='check'||verify==='verify'){
        const known=read(path.join(archive,name+'.csv'));
        assert.deepEqual(records,phase==='smoke'?known.filter(r=>r.seed===71014):known,name);
    }
}
assert.equal(rows.length,selected.length*6);
assert.equal(worlds.length,new Set(selected.map(p=>p.seed)).size);
for(const r of worlds){
    const known=data.worlds.find(w=>same(w,r));
    check(r,known,'tick epoch hash tideHash socialHash');
}
assert.deepEqual(worlds.map(r=>r.seed),[...new Set(selected.map(p=>p.seed))]);
fixtures();
const sites=locations(),outcomes=[];
for(const p of selected){
    const w=data.groups.find(r=>same(p,r));
    const history=observe(w),pair=connections(history).find(r=>r.a===p.target&&r.b===p.source);
    assert(pair&&pair.enrolled===p.start);
    const arms=rows.filter(r=>same(r,p)&&p.source===r.source&&p.target===r.target);
    assert.deepEqual(arms.map(r=>r.arm),[0,1,2,3,4,5]);
    const [live,sham,open,intact,placebo,off]=arms;
    for(const r of arms){
        check(r,p,'start end');
        check(r,live,'initial initialTide initialSocial');
        assert(r.targetTicks>=r.occupied&&r.occupied<=p.end-p.start);
        assert(r.samples>=r.worked&&r.worked>=r.effective);
        assert(!!r.effective===!!r.firstEffect&&!!r.effective===(r.removed>0));
        if(r.firstEffect)assert(r.firstEffect>p.start&&r.firstEffect<=r.end);
        if(r!==open)check(r,live,'inputs incoming local targetLocal firstMismatch');
        if(r!==off&&r!==open)check(r,live,'hash tideHash socialHash rng sourceTicks targetTicks occupied meals gain');
    }
    check(placebo,sham,'samples worked');
    assert(!sham.removed&&!placebo.removed);
    for(const r of [open,off]){
        assert(r.firstState===r.firstEffect);
        for(const key of ['firstMotion','firstDraw','sourceFood','targetFood','sourceCover','targetCover','firstCount'])
            assert(!r[key]||r[key]>=r.firstState&&r[key]<=r.end,key);
    }
    const archiveRows=copies.filter(r=>same(p,r)&&r.site===p.source);
    for(const [r,ref] of [[intact,archiveRows[0]],[off,archiveRows[1]]]){
        assert(ref.matched&&!r.firstMismatch&&r.start===ref.enrol&&r.sourceTicks===ref.ticks);
        check(r,ref,'end hash tideHash socialHash inputs local');
    }
    const expected=sum(w.stays.filter(v=>v.site===p.target),v=>
        Math.max(0,Math.min(p.end,v.to)-Math.max(p.start,v.from-1)));
    assert.equal(live.targetTicks,expected);
    const controls=natural.filter(r=>same(p,r)&&r.site===p.source&&r.kind>0);
    assert.equal(controls.length,2);
    assert(controls.every(r=>r.enrol===p.start));
    const complete=p.end-p.start===windowTicks;
    const difference=intact.targetTicks-off.targetTicks;
    const activity=rawDrop(p.end-p.start,off.effective,difference);
    const known=(a,b)=>a||b?'changed':'matched';
    const availability=known(off.sourceFood,off.targetFood);
    const cover=known(off.sourceCover,off.targetCover);
    const arm=(r,disabled)=>({site:p.target,from:p.start+1,to:p.end,complete,disabled,
        bodyTicks:r.targetTicks,startState:[r.initial,r.initialTide,r.initialSocial].join('/'),
        incoming:r.firstMismatch?null:r.incoming,availability:r.sourceFood||r.targetFood?null:'matched',
        otherServices:r.sourceCover||r.targetCover?null:'matched'});
    const comparison={...history.scope,source:p.source,target:p.target,tick:p.start,minLoss:minimum,service:'shade',
        foodMatch:!!controls[1].balanced,unworkedMatch:!!controls[0].balanced,
        intact:arm(intact,0),sham:arm(placebo,0),broken:arm(off,p.source)};
    const loss=connections(history,[comparison]).find(q=>q.a===p.target&&q.b===p.source).tests.downstreamLoss;
    outcomes.push({...p,ticks:p.end-p.start,sourceIntact:intact.sourceTicks,sourceOff:off.sourceTicks,
        targetIntact:intact.targetTicks,targetOff:off.targetTicks,drop:difference,openDrop:live.targetTicks-open.targetTicks,
        effective:off.effective,availability,cover,shadeAvailable:controls[0].matched,foodAvailable:controls[1].matched,
        shadeMatch:controls[0].balanced,foodMatch:controls[1].balanced,
        rawThreshold:activity,downstream:loss==null||!off.effective?'unknown':+loss});
}
if(verify==='verify')for(const [name,records] of [['Arms',rows],['Worlds',worlds]]){
    const known=read(path.join(archive,name+'.csv'));
    assert.deepEqual(records,phase==='smoke'?known.filter(r=>r.seed===71014):known,name);
}
report('Outcomes',outcomes);
const routes=selected.map((p,i)=>route(p,outcomes[i],sites));
report('Routes',routes);
if(phase!=='smoke'){
    report('Sites',sites);
    assert.deepEqual(['trips','returns','bothCredits','entire','settlement60','distinct','connected60'].map(k=>
        sum(routes,p=>p[k])),[45,11,5,2,0,0,0]);
    assert.deepEqual([30,60,120].map(sec=>sum(routes,p=>p['vacancy'+sec])),[4,6,6]);
    assert.equal(sum(outcomes,o=>o.rawThreshold==='unknown'),2);
    assert(outcomes.every(o=>o.downstream==='unknown'));
    assert.deepEqual(outcomes.map(o=>o.drop),[204,132,0,0,-36,37]);
    assert(outcomes.every(o=>o.ticks<windowTicks||o.rawThreshold===0));
    const early=rows.filter(r=>r.seed===71009&&r.source===5);
    for(const row of early.filter(r=>r.target===4))check(row,early.find(r=>r.arm===row.arm&&r.target===3),
        'initial hash tideHash socialHash inputs incoming sourceTicks removed effective');
}
console.table(outcomes.map(({seed,source,target,ticks,targetIntact,targetOff,drop,openDrop,effective,availability,cover,downstream})=>
    ({seed,source,target,ticks,targetIntact,targetOff,drop,openDrop,effective,availability,cover,downstream})));
console.log('PASS',worlds.length,'world endpoints,',selected.length,'pairs,',rows.length,'arms checked against the 9.6 records.');
