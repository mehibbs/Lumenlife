'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {root,read,save}=require('./Files.cjs');
const field=read(path.join(root,'Notes/Data/9.0/Field/Field.csv'));
const deck=Array.from(fs.readFileSync(path.join(root,'Source/Lumenlife/LumeNames.h'),'utf8')
    .split('case 306:')[1].split('return Deck')[0].matchAll(/TEXT\("([^"]+)"\)/g),m=>m[1]);
assert.equal(deck.length,389);
function display(seed,id){
    const z=Math.imul(seed,2654435761)>>>0;
    return deck[((id-1)%389*(1+z%388)+(z>>>12)%389)%389];
}
const survey=[],trips=[],geometry=[],visits=[],samples=[];
const range=(p,q)=>Math.hypot(q.x-p.x,q.y-p.y);
const nearest=(points,p)=>Math.min(...points.map(q=>range(p,q)));
const stamp=(seed,social)=>({seed,social,epoch:1});
const stride=28;

// Only index contiguous, observed lifetimes. Zero offset is a valid first sample.
function positions(file){
    const data=fs.readFileSync(file),actors=new Map();
    assert.equal(data.length%stride,0);
    for(let i=0;i<data.length;i+=stride){
        const tick=data.readInt32LE(i),id=data.readInt32LE(i+4);
        if(!actors.has(id))actors.set(id,{id,start:tick,offsets:[]});
        const a=actors.get(id);
        assert.equal(a.start+a.offsets.length,tick);
        a.offsets.push(i);
    }
    for(const a of actors.values()){
        a.end=a.start+a.offsets.length-1;
        a.at=t=>{
            const i=a.offsets[t-a.start];
            assert(i!==undefined,'Missing '+a.id+' at '+t);
            return {x:data.readFloatLE(i+12),y:data.readFloatLE(i+16)};
        };
        a.walk=t=>data.readInt32LE(a.offsets[t-a.start]+8);
        a.food=t=>data.readFloatLE(a.offsets[t-a.start]+24);
    }
    return actors;
}

// Path from completed positions, including contact pushes. Extended departure
// must precede a return. A clip ends at the cursor even if a later use exists.
function route(a,points,start,end,clear){
    let p=a.at(start),distance=0,peak=0,peakTick=0,away=0,out=0;
    for(let tick=start+1;tick<=end;tick++){
        const q=a.at(tick),d=nearest(points,q);
        distance+=range(p,q);
        if(d>peak){peak=d;peakTick=tick;}
        if(!away&&d>72)away=tick;
        if(!out&&d>clear)out=tick;
        p=q;
    }
    return {start,end,away,out,peakTick,peak,distance};
}

function longestEmpty(actors,points,start,end){
    // Inclusive runs with no living body centre within 72 of any member.
    const occupied=new Uint8Array(end-start+1);
    for(const a of actors.values()){
        for(let t=Math.max(start,a.start);t<=Math.min(end,a.end);t++){
            if(occupied[t-start])continue;
            const p=a.at(t);
            if(points.some(q=>range(p,q)<=72))occupied[t-start]=1;
        }
    }
    let current=0,length=0,last=0;
    for(let i=0;i<occupied.length;i++){
        current=occupied[i]?0:current+1;
        if(current>length){length=current;last=start+i;}
    }
    return {from:length?last-length+1:0,to:last,length};
}

function study(seed,social){
    const token=stamp(seed,social),suffix='-'+seed+'-'+(social?'social':'wild');
    const load=name=>read(name+suffix+'.csv');
    const checks=load('checks');
    assert.deepEqual(checks.map(r=>r.tick),[1920,9600,11520,28800]);
    for(const row of checks){
        const reference=field.find(r=>r.seed===seed&&r.social===social&&r.tick===row.tick);
        for(const k of Object.keys(row))assert.equal(row[k],reference[k],suffix+' '+k);
        assert.equal(row.epoch,1); // These four traces do not cross a reseed.
    }
    const final=checks.at(-1),actors=positions('paths'+suffix+'.bin');
    assert.equal(actors.size,30+final.births);
    const groups=new Map(load('episodes').map(g=>[g.episode,{...g,pieces:[],users:[]}]));
    for(const p of load('geometry'))groups.get(p.episode).pieces.push(p);
    const events=load('visits');
    assert.equal(events.length,final.uses);
    for(const v of events)if(v.episode){
        const g=groups.get(v.episode);
        assert(v.guest&&v.epoch===g.epoch&&g.begin<v.tick&&v.tick<=g.end);
        const piece=g.pieces.find(p=>p.frond===v.frond);
        assert(piece&&piece.born===v.born&&piece.revision===v.revision&&piece.maker===v.maker);
        g.users.push(v);
    }
    for(const g of groups.values()){
        assert.equal(g.count,g.pieces.length);
        assert.equal(g.guestUses,g.users.length);
    }
    const returns=[];
    for(const v of events.filter(v=>v.episode&&v.away>v.previous&&v.tick-v.previous>96)){
        const g=groups.get(v.episode),a=actors.get(v.id);
        assert(a.start<=v.previous&&a.end>=v.tick);
        const leg=route(a,g.pieces,v.previous,v.tick,150);
        assert.equal(leg.away,v.away);
        assert(leg.away<v.tick);
        returns.push({g,a,leg});
    }
    const strict=returns.filter(r=>r.leg.out&&r.leg.out<r.leg.end);
    const record={...token,hash:final.hash,tideHash:final.tideHash,socialHash:final.socialHash,
        episodes:groups.size,uses:events.filter(v=>v.episode).length,
        returns72:returns.length,returns150:strict.length,subjects150:new Set(strict.map(r=>r.a.id)).size};
    survey.push(record);
    if(!social)assert.equal(groups.size,seed===71003?556:621);

    function add(kind,a,points,leg,g=null){
        const {start,end,away,out,peakTick}=leg;
        const episode=g?g.episode:0;
        const key={...token,kind,episode,id:a.id,start};
        const picked=points[0];
        const v=g?.users.find(v=>v.tick===start&&v.id===a.id);
        const x=v?.x??picked.x,y=v?.y??picked.y;
        trips.push({...key,name:display(seed,a.id),x,y,frond:v?.frond??0,...leg});
        if(g&&!geometry.some(r=>r.seed===seed&&r.social===social&&r.episode===episode)){
            for(const p of g.pieces)geometry.push({...token,begin:g.begin,end:g.end,censored:g.censored,...p});
            for(const u of g.users)visits.push({...token,episode,tick:u.tick,id:u.id,name:display(seed,u.id),
                maker:u.maker,frond:u.frond,previous:u.previous,away:u.away,returned:+(u.away>u.previous&&u.tick-u.previous>96)});
        }
        let length=0,p=a.at(start);
        for(let t=start;t<=end;t++){
            const q=a.at(t);
            length+=range(p,q);p=q;
            const full=seed===71028&&social&&a.id===89&&kind==='shelter';
            if(!full&&t%16&&![start,end,away,out,peakTick].includes(t))continue;
            samples.push({...key,tick:t,...q,length,nearest:nearest(points,q)});
        }
        assert.equal(length,leg.distance);
    }
    function historical(id,episode,start,away,end){
        const r=returns.find(v=>v.g.episode===episode&&v.a.id===id&&v.leg.start===start);
        assert(r&&r.leg.away===away&&r.leg.end===end);
        add('shelter',r.a,r.g.pieces,r.leg,r.g);
    }
    if(!social&&seed===71003){
        historical(105,67,10132,10238,10638);
        historical(105,44,10375,10538,11899);
    }
    if(!social&&seed===71028){
        historical(232,312,18681,18723,19433);
        historical(232,312,19433,19451,20083);
    }
    if(!social)return;
    const current=strict.find(r=>r.leg.end-r.leg.start<4800);
    assert(current);
    add('shelter',current.a,current.g.pieces,current.leg,current.g);
    // A departure followed by an observed empty interval, with no subsequent
    // guest use through the shown tick. Do not extrapolate to permanent loss.
    for(const g of [...groups.values()].sort((a,b)=>a.begin-b.begin)){
        const v=g.users.at(-1);
        if(!v||g.end-v.tick<=960)continue;
        const a=actors.get(v.id);
        const q=longestEmpty(actors,g.pieces,v.tick+1,g.end);
        if(q.length<=960||a.end<q.from||q.to-v.tick>=4800)continue;
        const leg=route(a,g.pieces,v.tick,Math.min(a.end,q.to),150);
        if(!leg.out)continue;
        assert.equal(longestEmpty(actors,g.pieces,q.from,q.to).length,q.length);
        add('quiet',a,g.pieces,leg,g);
        Object.assign(record,{quietEpisode:g.episode,quietFirst:q.from,quietLast:q.to,quietTicks:q.length});
        break;
    }
    if(seed!==71003)return;

    // Location examples, independent of structure identity. Centre the pin on
    // the body at the recorded event. Both visits must be of the same kind.
    for(const kind of ['food','crossing']){
        const matches=[];
        for(const a of actors.values()){
            const ticks=[];
            for(let t=a.start+1;t<=a.end;t++){
                if(kind==='food'?a.food(t)>a.food(t-1):a.walk(t)&&!a.walk(t-1))ticks.push(t);
            }
            for(let i=0;i<ticks.length;i++){
                const start=ticks[i],p=a.at(start);
                const end=ticks.slice(i+1).find(t=>range(p,a.at(t))<=48);
                if(!end||end-start<=96)continue;
                const leg=route(a,[p],start,end,300);
                if(leg.out)matches.push({a,p,leg});
            }
        }
        matches.sort((a,b)=>a.leg.end-b.leg.end||a.a.id-b.a.id);
        const r=matches[0];
        assert(r,kind);
        add(kind,r.a,[r.p],r.leg);
    }
}

for(const seed of [71003,71028])for(const social of [0,1])study(seed,social);
const replay=read('Readback.csv'),intervals=read('Intervals.csv');
const selected=trips.find(r=>r.seed===71028&&r.social&&r.kind==='shelter');
const seat=survey.find(r=>r.seed===71028&&r.social);
assert.equal(selected.id,89);assert.equal(selected.episode,seat.quietEpisode);
for(const r of replay){
    if(r.back)assert(r.back===selected.end&&Math.abs(r.distance-selected.distance)<.001&&Math.abs(r.peak-selected.peak)<.001);
    if(r.tick===9600)assert.equal(r.quietTicks,9600-seat.quietFirst+1);
}
assert(intervals.some(r=>!r.occupied&&r.first===seat.quietFirst&&r.last===seat.quietLast));
save('Cursors',replay);save('Intervals',intervals);save('Heights',read('Heights.csv'));
for(const r of survey)for(const k of ['quietEpisode','quietFirst','quietLast','quietTicks'])r[k]??=0;
console.table(survey);console.table(trips);
save('Survey',survey);save('Trips',trips);save('Pieces',geometry);save('Guests',visits);save('Paths',samples);
