'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs');
const f=Math.fround;
const life=r=>[r.seed,r.social,r.epoch,r.id,r.entry,r.birth].join('/');
const stable=r=>[r.load,r.born,r.grab].join('/');
const scope=w=>({seed:w.seed,social:w.social,epoch:w.epoch});
const tickDistance=(a,b)=>Math.hypot(f(a.x)-f(b.x),f(a.y)-f(b.y));
const inside=(a,b,r=96)=>{
    const x=f(a.x-f(b.x)),y=f(a.y-f(b.y));
    return f(f(x*x)+f(y*y))<=r*r;
};
// Only the reader needs frame offsets. Keep one index for each real life.
function readWorld(w,people){
    const data=fs.readFileSync(w.seed+'-Track.bin');
    const byId=new Map(people.map(a=>[a.id,{who:a,at:[]}]));
    assert.equal(byId.size,people.length);
    let offset=0;
    for(let t=7000;t<=28800;t++){
        const at=data.readInt32LE(offset),epoch=data.readInt32LE(offset+4),count=data.readInt32LE(offset+8);
        assert(at===t&&count>=0&&count<=256);
        offset+=12;
        for(let i=0;i<count;i++,offset+=36){
            const id=data.readInt32LE(offset),birth=data.readInt32LE(offset+4);
            const row=byId.get(id);
            assert(row&&row.who.epoch===epoch&&row.who.birth===birth);
            assert.equal(row.at.length,t-Math.max(7000,row.who.entry),'Discontinuous life '+id);
            row.at.push(offset);
        }
    }
    assert.equal(offset,data.length);
    const records=[];
    for(const {who,at} of byId.values()){
        const start=Math.max(7000,who.entry),last=(who.death||28801)-1;
        assert.equal(at.length,Math.max(0,last-start+1),'Missing frame '+who.id);
        if(who.epoch!==w.epoch)continue;
        records.push({who,start,last,at});
    }
    function point(row,t,detail=false){
        const o=row.at[t-row.start];
        assert(o!==undefined,'Unobserved position');
        const p={x:data.readFloatLE(o+8),y:data.readFloatLE(o+12)};
        assert(Number.isFinite(p.x)&&Number.isFinite(p.y));
        if(detail)Object.assign(p,{load:data.readInt32LE(o+16),born:data.readInt32LE(o+20),
            grab:data.readInt32LE(o+24),cx:data.readFloatLE(o+28),cy:data.readFloatLE(o+32)});
        return p;
    }
    function track(id){return records.find(r=>r.who.id===id);}
    return {records,point,track};
}
function stays(world,disk,first,last){
    const out=[];
    for(const row of world.records){
        const end=Math.min(row.last,last);
        let active=null;
        for(let t=Math.max(row.start,first);t<=end;t++){
            if(!inside(world.point(row,t),disk)){active=null;continue;}
            if(!active){
                active={...row.who,site:disk.site,from:t,to:t};
                out.push(active);
            }
            active.to=t;
        }
    }
    return out;
}
function useAt(world,disk,credits){
    const out=[];
    for(const r of credits){
        if(r.epoch!==disk.epoch||r.tick<disk.start||r.tick>disk.end||tickDistance(r,disk)>96)continue;
        const person=world.track(r.id);
        assert(person&&person.who.birth===r.birth&&r.id!==r.maker&&r.saved>=.056-1e-8);
        const present=r.tick<=person.last&&inside(world.point(person,r.tick),disk);
        out.push({...r,site:disk.site,inside:+present});
    }
    return out;
}
// Consume the next stay once, then make it the origin of the following
// transition. Exits on death and unfinished stays have separate status.
function connect(sites,visits,payments,through=28800,missing=[]){
    const active=new Map(sites.filter(s=>s.kept&&s.enrol<=through).map(s=>[s.site,s.enrol]));
    const histories=new Map(),legs=[],interruptions=[];
    for(const r of visits){
        if(!active.has(r.site)||r.from>through)continue;
        const end=Math.min(r.to,through);
        if(end<=active.get(r.site))continue;
        if(!histories.has(life(r)))histories.set(life(r),[]);
        const track=histories.get(life(r));
        const credits=payments.filter(p=>p.inside&&p.id===r.id&&p.birth===r.birth&&p.site===r.site&&
            p.tick>=r.from&&p.tick<=end&&p.seed===r.seed&&p.social===r.social&&p.epoch===r.epoch);
        track.push({...r,to:end,credits:credits.sort((a,b)=>a.tick-b.tick)});
    }
    for(const records of histories.values()){
        records.sort((a,b)=>a.from-b.from);
        let prior;
        for(const [i,a] of records.entries()){
            const b=records[i+1],enrol=active.get(a.site),depart=a.to+1;
            assert(!b||b.from>a.to,'Disks overlap or reused stay');
            const stop=b?Math.max(b.from,active.get(b.site)+1):(a.death&&a.death<=through?a.death:through);
            const gap=missing.find(([x,y])=>x<=stop&&y>=depart);
            const reason=depart>through?'insideCutoff':a.death&&depart>=a.death?'insideDeath':
                gap?'missing':!b?a.death&&a.death<=through?'death':'cutoff':
                b.site===a.site?'same':a.to<=active.get(b.site)?'early':'';
            const who={...scope(a),id:a.id,birth:a.birth,entry:a.entry,gen:a.gen,root:a.root,parent:a.parent};
            if(reason){
                interruptions.push({...who,site:a.site,lastInside:a.to,depart:reason.startsWith('inside')?0:depart,
                    stop:gap?gap[0]:stop,reason});
                if(gap)prior=null;
                continue;
            }
            const since=Math.max(enrol,active.get(b.site));
            const left=a.credits.filter(r=>r.tick>since),right=b.credits;
            const origin=left.at(-1),dest=right[0];
            const full=left.some(r=>r.start>since&&r.start>=a.from)&&right.some(r=>r.start>=b.from);
            const leg={...who,from:a.site,to:b.site,since,lastInside:a.to,depart,arrive:b.from,
                ticks:b.from-a.to,back:+!!(prior&&prior.from===b.site&&prior.to===a.site),
                sourceStart:origin?.start||0,sourceUse:origin?.tick||0,sourcePiece:origin?.frond||0,
                targetStart:dest?.start||0,targetUse:dest?.tick||0,targetPiece:dest?.frond||0,
                both:+!!(origin&&dest),full:+full};
            legs.push(leg);prior=leg;
        }
    }
    legs.sort((a,b)=>a.arrive-b.arrive||a.id-b.id);
    interruptions.sort((a,b)=>a.stop-b.stop||a.id-b.id);
    return {legs,interruptions};
}
function measure(points){
    assert(points.length>=2);
    let length=0,shaft=0,held=0,grips=0;
    for(const [i,p] of points.entries()){
        const before=points[i-1];
        if(before){
            assert.equal(p.tick,before.tick+1,'Track gap');
            length+=tickDistance(p,before);
        }
        if(!p.load){assert(!p.born&&!p.grab);continue;}
        assert(p.born<=p.grab&&p.grab<=p.tick);
        held++;
        if(!before||stable(p)!==stable(before))grips++;
        else shaft+=Math.hypot(f(p.cx)-f(before.cx),f(p.cy)-f(before.cy));
    }
    const whole=grips===1&&held===points.length;
    const rounded=n=>+n.toFixed(8);
    return {samples:points.length,held,grips,carried:whole?points[0].load:0,born:whole?points[0].born:0,
        grab:whole?points[0].grab:0,length:rounded(length),chord:rounded(tickDistance(points[0],points.at(-1))),
        shaft:rounded(shaft)};
}
function follow(world,leg,n){
    const actor=world.track(leg.id);
    assert.equal(life(actor.who),life(leg));
    const points=[];
    for(let tick=leg.lastInside;tick<=leg.arrive;tick++){
        const r=world.point(actor,tick,true);
        for(const k of ['x','y','cx','cy'])r[k]=+r[k].toPrecision(9);
        points.push({leg:n,tick,...r});
    }
    return {leg:{leg:n,...leg,...measure(points)},points};
}
module.exports={life,scope,inside,readWorld,stays,useAt,connect,measure,follow};
