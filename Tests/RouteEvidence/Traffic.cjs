'use strict';
const assert=require('node:assert/strict');
const {stays,connect,inside}=require('./Travel.cjs');
const {options,same}=require('./Selection.cjs');
const occupancy=rows=>rows.reduce((n,r)=>n+r.to-r.from+1,0);
function history(world,sites,choices){
    const out=[];
    for(const r of choices.filter(r=>!r.source)){
        const site=sites.find(s=>s.site===r.target);
        const prior=options.find(o=>same(o,r)&&o.site===r.target&&o.kind===r.kind);
        assert(prior&&prior.found===+!!r.slot&&prior.enrol===r.at);
        const through=Math.min(site.end,r.at+1920),window=through-r.at;
        assert.equal(window,prior.window);
        const visits=r.slot?stays(world,{...r,site:r.target},r.at+1,through):[];
        if(r.slot){
            // The earlier archive reduced native decimal values to eight places.
            for(const k of ['x','y','height','fertility','shade','n','traffic','food','pearls','worked'])
                assert(Math.abs(r[k]-prior[k])<=1e-7,r.seed+'/'+r.target+'/'+r.kind+' '+k);
            assert.equal(occupancy(visits),prior.ticks);
            assert.equal(new Set(visits.map(v=>v.id)).size,prior.users);
        }
        out.push({...r,window,changed:prior.changed,balanced:prior.balanced,
            ticks:r.slot?occupancy(visits):-1,users:r.slot?new Set(visits.map(v=>v.id)).size:-1});
    }
    return out;
}
function cutoff(world,r,through,local){
    // The native history already measured first work at these exact disks.
    const match=local.find(q=>q.kind&&q.slot&&q.at===r.at&&q.x===r.x&&q.y===r.y);
    if(match)return {method:'recorded',stop:match.changed?match.changed-1:through};
    // Else the track has grip centres but no full per-tick material graph.
    // A shaft can reach a neighbour no farther than 27+27+10+2 units
    // away. Stop even for a possible joint at the perimeter of the disk.
    let stop=through;
    for(const life of world.records){
        for(let t=Math.max(life.start,r.at);t<=Math.min(stop,life.last);t++){
            const p=world.point(life,t,true);
            if(p.load&&inside({x:p.cx,y:p.cy},r,96+66)){stop=Math.max(r.at,t-1);break;}
        }
    }
    return {method:'proximity',stop};
}
function activity(world,source,target,at,through){
    const sites=[source,target].map(r=>({...r,kept:1,enrol:at}));
    const from=stays(world,source,at+1,through),to=stays(world,target,at+1,through);
    const {legs}=connect(sites,from.concat(to),[],through);
    return {origin:occupancy(from),target:occupancy(to),out:legs.filter(l=>l.from===source.site).length,
        back:legs.filter(l=>l.to===source.site).length};
}
const blank={origin:-1,target:-1,out:-1,back:-1};
function calculate(world,sites,choices){
    const local=history(world,sites,choices),rows=[];
    for(const r of choices.filter(r=>r.source)){
        const original=choices.find(q=>q.at===r.at&&q.source===r.source&&q.target===r.target&&!q.kind);
        const source=sites.find(q=>q.site===r.source);
        assert(source&&source.kept&&source.enrol<=r.at&&original);
        const through=Math.min(source.end,r.at+1920),window=through-r.at;
        const disk={...r,site:r.target},actual={...original,site:r.target};
        const full=activity(world,source,actual,r.at,through);
        const compare=r.slot?activity(world,source,disk,r.at,through):blank;
        const {method,stop}=!r.slot?{method:'missing',stop:r.at}:!r.kind?{method:'actual',stop:through}:
            cutoff(world,r,through,local);
        const prior=stop>r.at?activity(world,source,actual,r.at,stop):blank;
        const clean=stop>r.at?activity(world,source,disk,r.at,stop):blank;
        const balanced=!!r.within&&window===1920&&r.n===original.n&&r.pearls===original.pearls&&
            Math.abs(r.food-original.food)<=1&&Math.abs(r.traffic-original.traffic)<=240&&
            Math.abs(r.range-original.range)<=96;
        rows.push({...r,method,window,balanced:+balanced,cleanWindow:stop-r.at,
            sourceTicks:full.origin,targetTicks:full.target,out:full.out,back:full.back,
            controlTicks:compare.target,controlOut:compare.out,controlBack:compare.back,
            cleanTicks:prior.target,cleanOut:prior.out,cleanBack:prior.back,
            cleanControlTicks:clean.target,cleanControlOut:clean.out,cleanControlBack:clean.back});
    }
    return {local,rows};
}
module.exports={calculate};
