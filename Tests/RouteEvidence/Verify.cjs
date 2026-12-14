// Check native observations first. Only then compare them with the
// historical analysis. No archive leg supplies a missing native position.
'use strict';
const assert=require('node:assert/strict');
const {archive}=require('../WorkingShore/Tables.cjs');
const {same,study,select,options}=require('./Selection.cjs');
const {connect,life,measure,inside,scope}=require('./Travel.cjs');
const {archive:districts}=require('../Districts/Study.cjs');
const {observe}=require('../Districts/Routes.cjs');
const {connections}=require('../Districts/Evidence.cjs');
const count=(data,q)=>data.filter(q).length;
const distinct=(data,q)=>new Set(data.map(q)).size;
function equal(a,b,columns){
    const keys=columns.split(' ');
    const project=v=>keys.map(k=>{assert(k in v,k);return v[k]}).join('/');
    assert.deepEqual(a.map(project).sort(),b.map(project).sort());
}
function stats(legs,source){
    const recurrent=(a,b)=>a.root===b.root&&b.gen===a.gen+1&&b.depart>a.arrive&&life(a)!==life(b);
    return {trips:legs.length,travellers:distinct(legs,life),lines:distinct(legs,l=>l.root),
        forward:count(legs,l=>l.from===source),reverse:count(legs,l=>l.to===source),
        returns:count(legs,l=>l.back),successive:+legs.some(a=>legs.some(b=>recurrent(a,b))),
        parentChild:+legs.some(a=>legs.some(b=>recurrent(a,b)&&a.id===b.parent))};
}
function longest(stays,enrol,through){
    let previous=null,gap=0;
    for(const row of [...stays].sort((a,b)=>a.from-b.from)){
        if(previous!==null)gap=Math.max(gap,row.from-1-Math.max(previous,enrol));
        previous=Math.max(previous??0,row.to);
    }
    return previous===null?0:Math.max(gap,through-Math.max(enrol,previous));
}
function verifyWorld(sites,data,historical,groups){
    const w=sites[0],local=name=>data[name].filter(r=>same(w,r));
    const stays=local('Stays'),credits=local('Credits'),legs=local('Legs'),failed=local('Interruptions');
    equal(stays,historical.presence.filter(r=>same(w,r)),'site id entry gen root parent death from to');
    equal(credits.map(r=>({...r,user:r.id})),historical.use.filter(r=>same(w,r)),
        'site user tick start episode frond born revision maker inside');
    for(const v of credits){
        assert(v.id!==v.maker&&v.saved>=.056-1e-8&&v.episode>0&&v.start<=v.tick);
        const actual=stays.some(r=>r.id===v.id&&r.birth===v.birth&&r.site===v.site&&r.from<=v.tick&&r.to>=v.tick);
        assert.equal(v.inside,+actual);
    }
    const replay=connect(sites,stays,credits,w.end);
    equal(replay.legs,legs,'seed social epoch id entry birth parent root gen from to lastInside depart arrive back full both sourceUse targetUse');
    assert.deepEqual(replay.interruptions,failed);
    const old=observe(groups.find(g=>same(w,g)));
    equal(legs,old.legs.map(l=>({...l,back:+l.back,full:+l.fullExposures,sourceUse:l.origin?.tick||0,
        targetUse:l.destination?.tick||0,sourcePiece:l.origin?.frond||0,targetPiece:l.destination?.frond||0})),
        'id entry parent root gen from to lastInside depart arrive back full sourceUse targetUse sourcePiece targetPiece');
    equal(failed.filter(r=>r.depart),old.interrupted.map(r=>({...r,reason:({'same site':'same','before enrolment':'early'})[r.reason]||r.reason})),
        'id entry site depart stop reason');
    const out=[],active=sites.filter(s=>s.kept),reference=connections(old);
    for(let i=0;i<active.length;i++)for(let j=i+1;j<active.length;j++){
        const a=active[i],b=active[j],after=Math.max(a.enrol,b.enrol);
        const selected=legs.filter(r=>(r.from===a.site&&r.to===b.site)||(r.from===b.site&&r.to===a.site));
        const history=reference.find(p=>p.a===a.site&&p.b===b.site);
        const gap=Math.max(...[a,b].map(s=>longest(stays.filter(r=>r.site===s.site),after,w.end)));
        assert.equal(gap,history.longestVacancy);
        const row={...scope(w),a:a.site,b:b.site,enrol:after,window:w.end-after,longestEmpty:gap};
        for(const [name,subset] of [['all',selected],['guests',selected.filter(r=>r.both)],['entire',selected.filter(r=>r.full)]]){
            const metrics=stats(subset,a.site);
            for(const [k,value] of Object.entries(metrics)){
                assert.equal(value,+history[name][k],w.seed+'/'+name+'/'+k);
                row[name+k[0].toUpperCase()+k.slice(1)]=value;
            }
        }
        out.push({...row,anyLoad:count(selected,r=>r.held),wholeCarry:count(selected,r=>r.carried),
            noUse:count(selected,r=>!r.sourceUse&&!r.targetUse),oneEnd:count(selected,r=>!!r.sourceUse!==!!r.targetUse)});
    }
    return out;
}
function verify(data){
    const expected=study(),district=districts();
    const historical={presence:archive('9.6/Continuity/Presence.csv',['type']),use:archive('9.6/Continuity/Use.csv',['type'])};
    const field=archive('9.0/Field/Field.csv'),results=[];
    assert.equal(data.States.length,45);
    for(const w of district.worlds.filter(w=>expected.some(group=>group[0].seed===w.seed&&group[0].social===w.social))){
        const frames=data.States.filter(s=>s.seed===w.seed&&s.social===w.social);
        for(const old of field.filter(r=>r.seed===w.seed&&r.social===w.social)){
            const actual=frames.find(r=>r.tick===old.tick);
            for(const k of ['epoch','hash','tideHash','socialHash','population','births','deaths'])assert.equal(actual[k],old[k]);
        }
        for(const r of frames)assert(r.tick>r.restore&&r.tick-r.restore<=160&&r.restore%160===0);
        for(const k of ['episodes','cleanUses','hash','tideHash','socialHash'])assert.equal(frames.at(-1)[k],w[k]);
    }
    const points=Map.groupBy(data.Paths,p=>p.leg);
    assert.equal(points.size,data.Legs.length);
    for(const r of data.Legs){
        const rows=points.get(r.leg);
        assert(rows[0].tick===r.lastInside&&rows.at(-1).tick===r.arrive&&r.depart===r.lastInside+1);
        const metrics=measure(rows);
        for(const k in metrics)assert.equal(metrics[k],r[k]);
        const sites=expected.flat().filter(s=>same(s,r)&&s.kept);
        for(const p of rows){
            const match=sites.find(s=>inside(p,s)&&s.enrol<p.tick);
            if(p.tick===r.lastInside)assert.equal(match?.site,r.from);
            else if(p.tick===r.arrive)assert.equal(match?.site,r.to);
            else assert(!match,'Intermediate enrolled stop');
        }
    }
    for(const sites of expected)results.push(...verifyWorld(sites,data,historical,district.groups));
    assert.equal(results.length,6);
    for(const r of data.Projector){
        const state=data.States.find(v=>same(r,v)&&v.tick===r.tick);
        assert(state&&state.hash===r.hash&&state.tideHash===r.tideHash);
        const id=data.Legs.find(v=>same(r,v)&&v.id===r.id);
        assert(id&&id.birth===r.birth&&id.entry===r.entry&&id.parent===r.parent&&id.root===r.root);
    }
    const sites=expected.find(rows=>rows[0].seed===71014);
    const archiveSites=sites.filter(r=>r.kept);
    const stays=data.Stays.filter(r=>same(sites[0],r)),receipts=data.Credits.filter(r=>same(sites[0],r)&&r.inside);
    const at=t=>connect(archiveSites,stays,receipts,t).legs;
    const leg=(id,t)=>at(t).find(r=>r.id===id);
    assert(!leg(312,22197)&&!leg(312,22198).targetUse&&!leg(312,22269).both&&leg(312,22270).full);
    assert(!leg(324,23121)&&!leg(324,23122).targetUse&&!leg(324,23186).both&&leg(324,23187).full);
    assert.equal(at(23203).length,8);
    assert.equal(count(receipts,r=>r.tick<=23203&&archiveSites.some(a=>a.site===r.site&&r.tick>=a.enrol)),28);
    const main=data.Legs.filter(r=>r.seed===71014);
    assert.deepEqual(main.filter(r=>r.carried).map(r=>[r.id,r.carried,r.born,r.grab]),
        [[280,91,3887,21981],[325,180,3887,23807]]);
    const short=main.find(r=>r.id===312),long=main.find(r=>r.id===324);
    assert(short.birth===21331&&!short.held&&long.birth===22165&&long.held===6&&!long.carried);
    assert.deepEqual(points.get(long.leg).filter(r=>r.load).map(r=>[r.tick,r.load,r.grab]),
        Array.from({length:6},(_,j)=>[22960+j,172,22960]));
    const controls=data.Controls;
    assert.equal(controls.length,36);
    assert.equal(data.Local.length,45);
    for(const v of data.Local){
        const old=options.find(s=>same(s,v)&&s.site===v.target&&s.kind===v.kind);
        assert.equal(+!!v.slot,old.found);
        assert.equal(v.ticks,old.found?old.ticks:-1);
        assert.equal(v.changed,old.changed);assert.equal(v.balanced,old.balanced);
    }
    for(const r of controls){
        const rows=controls.filter(v=>same(v,r)&&v.source===r.source&&v.target===r.target);
        assert.equal(rows.length,3);
        const base=rows.find(v=>!v.kind);
        assert(base&&r.out===base.out&&r.back===base.back&&r.targetTicks===base.targetTicks);
        if(!r.slot){assert(r.method==='missing'&&r.controlTicks===-1&&!r.balanced);continue;}
        assert(r.cleanWindow<=r.window&&r.controlOut>=0&&r.controlBack>=0&&r.controlTicks>=0);
        const balanced=!!r.within&&r.window===1920&&r.n===base.n&&r.pearls===base.pearls&&
            Math.abs(r.food-base.food)<=1&&Math.abs(r.traffic-base.traffic)<=240&&Math.abs(r.range-base.range)<=96;
        assert.equal(+balanced,r.balanced);
    }
    return results;
}
function fixtures(){
    const site=(site,x,enrol=3)=>({site,x,y:0,enrol,kept:1});
    const locations=select([site(3,193,4),site(2,192),site(1,0)]);
    assert.deepEqual(locations.map(v=>v.kept),[1,0,1]);
    const stay=(site,from,to)=>({seed:71014,social:0,epoch:2,site,id:3,entry:1,birth:1,root:3,
        parent:0,gen:1,death:0,from,to});
    const a=stay(1,5,6),b=stay(3,10,12),track=[a,b,stay(1,15,16)];
    const run=(r,gaps=[])=>connect(locations,r,[],20,gaps);
    assert(run(track).legs.length===2&&run(track).legs[1].back);
    for(const change of [{birth:2},{id:4},{epoch:3},{social:1},{site:1}]){
        assert(!run([a,{...b,...change}]).legs.length);
    }
    assert(!run([a,b],[[7,8]]).legs.length);
    assert(!run([stay(1,2,4),b]).legs.length);
    assert.throws(()=>run([a,stay(3,6,8)]),/overlap/);
    const p={load:3,born:1,grab:2,x:1,y:1,cx:3,cy:2};
    const path=[3,4,5].map(tick=>({...p,tick}));
    assert.equal(measure(path).carried,3);
    for(const change of [{grab:4},{born:2},{load:1},{load:0,born:0,grab:0}])
        assert.equal(measure([path[0],{...path[1],...change},path[2]]).carried,0);
    assert.throws(()=>measure([path[0],path[2]]),/gap/);
    console.log('PASS tangent exclusion, identity, era, re-entry, missing ticks and interrupted grip fixtures');
}
module.exports={verify,fixtures};
