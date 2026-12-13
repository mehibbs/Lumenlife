// Analyse saved observations without advancing a world. All distances use
// simulation units, all times are completed ticks or fractions of one tick.
'use strict';
const assert=require('node:assert/strict');
const {rows,archive,write,ticks}=require('./Tables.cjs');
const {sweep,fixtures}=require('./Geometry.cjs');
const scales=[0,2,4,7],last=ticks.at(-1);
const lightKey=p=>[p.seed,p.light,p.birth].join('/');
const gripKey=p=>[p.epoch,p.actor,p.reed,p.born,p.revision,p.grab].join('/');
const xyKey=p=>[p.seed,p.x,p.y].join('/');
const expiry=birth=>16*(Math.floor(birth/16)+87);
const sum=a=>a.reduce((n,x)=>n+x,0);
const median=a=>a.length?a.sort((x,y)=>x-y)[Math.floor((a.length-1)/2)]:null;

// No motion is applied to a light by the ordinary rules. A later meal here
// is a negative control for attributing a meal to a geometric intersection.
function follow(p,feed,ambiguous,end){
    const stop=Math.min(end,p.tick+96,expiry(p.birth));
    if(ambiguous?.some(t=>t>p.tick&&t<=stop))return 'unknown';
    if(feed&&feed.tick<=stop){
        assert(feed.tick>p.tick&&feed.tick<expiry(p.birth));
        assert.equal(xyKey(p),xyKey(feed));
        if(feed.epoch!==p.epoch)return 'unknown';
        return feed.actor===p.actor?'owner':'other';
    }
    if(stop===expiry(p.birth))return 'expired';
    return stop===p.tick+96?'uneaten':'censored';
}
function tests(){
    fixtures();
    const p={seed:1,epoch:1,tick:1400,actor:2,light:1,birth:200,x:4,y:5};
    const meal={...p,tick:1496};
    assert.equal(follow(p,meal,null,1496),'owner');
    assert.equal(follow(p,meal,null,1495),'censored');
    assert.equal(follow(p,{...meal,actor:3},null,last),'other');
    assert.equal(follow(p,{...meal,epoch:2},null,last),'unknown');
    assert.equal(follow(p,null,[1420],last),'unknown');
    assert.equal(follow(p,null,null,last),'uneaten');
    assert.equal(follow({...p,birth:50},null,null,last),'expired');
    assert.notEqual(lightKey(p),lightKey({...p,birth:1410}));
    const zero=summary({seed:1,tick:1920,held:0,still:0,comparisons:0},[],7,new Map(),new Map());
    assert.equal(zero.touches,0);
    assert.equal(zero.distinctLights,0);
    console.log('PASS empty sea, holder, other eater, later era, expiry, ambiguous feed and censoring');
}

function verify(checks,feeds){
    const old=archive('9.0/Field/Field.csv').filter(r=>!r.social&&r.seed>=71001&&r.seed<=71004);
    const end=archive('9.6/Continuity/Seas.csv',['arm']).filter(r=>!r.social&&r.arm==='usual');
    const costs=archive('9.4/Cognition/Capacity.csv',['arm']).filter(r=>r.arm==='tenFree'&&!r.lean);
    const ecology=[];
    assert.equal(checks.length,4*ticks.length);
    assert.equal(checks.length,old.length);
    for(const [i,r] of checks.entries()){
        assert(r.seed===71001+Math.floor(i/4)&&r.tick===ticks[i%4]);
        const keys=['seed','tick','hash','tideHash','socialHash','epoch','population','births','deaths','bodyTicks','emptyTicks'];
        for(const k of keys)assert.equal(r[k],old[i][k],r.seed+' '+r.tick+' '+k);
        let totalCost=null;
        if(r.tick===last){
            const other=end.find(v=>v.seed===r.seed);
            for(const k of ['hash','tideHash','socialHash','placements'])assert.equal(r[k],other[k]);
            // Continuity9 samples at tick end. Social samples at tick start.
            assert.equal(other.bodyTicks,r.bodyTicks+r.population-30);
            const base=costs.find(v=>v.seed===r.seed);
            for(const k of ['hash','tideHash','bodyTicks','births','deaths','decisions','shared','turnTicks'])
                assert.equal(base[k],old[i][k]);
            assert(!base.charge&&Math.abs(base.food-old[i].food)<1e-6&&base.cost>=r.carry+r.pressure);
            totalCost=base.cost;
        }
        assert(r.grips===r.onHand+r.releases&&r.held>=r.withCandidate&&r.comparisons>=r.broad);
        assert(r.ready>=0&&r.ready<=r.freeTicks&&r.passedPairs<=r.readyPairs);
        const food=feeds.filter(f=>f.seed===r.seed&&f.tick<=r.tick);
        assert.equal(food.length,r.meals);
        assert.equal(food.filter(f=>!f.light).length,r.unknownMeals);
        assert.equal(food.filter(f=>f.value===0).length,r.zeroValue);
        assert(Math.abs(sum(food.map(f=>Math.fround(f.value)))-r.absorbed)<1e-6);
        const v=old[i],mean=r.population?r.energy/r.population:null;
        ecology.push({seed:r.seed,tick:r.tick,hash:r.hash,tideHash:r.tideHash,socialHash:r.socialHash,
            population:r.population,births:r.births,deaths:r.deaths,bodyTicks:r.bodyTicks,
            emptyTicks:r.emptyTicks,firstEmpty:v.firstEmpty,lines:v.lines,effective:v.effective,
            firstSite:v.firstSite,shared:v.shared,turnTicks:v.turnTicks,overlapTicks:v.overlapTicks,
            longestQuietTicks:v.longestQuietTicks,gifts:v.gifts,giftEnergy:v.giftEnergy,
            eligible60:v.eligible60,survived60:v.survived60,food:v.food,singleEnergy:r.absorbed,
            totalCost,retainedEffort:r.pressure+r.carry,energy:r.energy,meanEnergy:mean,
            energySD:mean===null?null:Math.sqrt(Math.max(0,r.squares/r.population-mean*mean)),
            topCarrierShare:r.held?r.peakTicks/r.held:null});
    }
    console.log('PASS 16 ordinary checkpoints, four continuity and cost endpoints and all native single feeds');
    return ecology;
}

function describe(p){
    // The native writer round-trips float32 with nine significant digits.
    for(const k of Object.keys(p))p[k]=Math.fround(p[k]);
    assert(p.grab<=p.tick&&p.born<=p.grab&&p.birth<=p.tick&&expiry(p.birth)>p.tick);
    assert(p.reed>=1&&p.reed<=192&&p.light>=1&&p.light<=320);
    assert(p.width>=6&&p.width<=10&&p.half>=14&&p.half<=27);
    assert.equal(p.observed,+(p.tick<last));
    assert.equal(p.present,+(p.observed&&expiry(p.birth)>p.tick+1));
    assert(!p.holder||p.present);
    assert(!p.inReach||p.holder);
    const g=sweep(p);
    if(g.clearance>14)return null;
    const times=scales.map(r=>g.first(r));
    for(let j=0;j<times.length;j++){
        if(times[j]===null)assert(g.clearance>=scales[j]-1e-6);
        else assert(g.clearance<=scales[j]+1e-6&&(j===0||times[j-1]===null||times[j]<=times[j-1]));
    }
    return {p,times,clearance:g.clearance,closest:g.time,moving:g.moving,
        motion:times.map(t=>t===null?null:g.motion(t))};
}

// First touch of a light in a sea, including a carry that starts overlapped.
// Order ties only by identity. This selects one index for follow-up, without
// assigning any of these hypothetical interactions a physical effect.
function earlier(a,b,j){
    return a.p.tick-b.p.tick||a.times[j]-b.times[j]||a.p.reed-b.p.reed||
        a.p.born-b.p.born||a.p.actor-b.p.actor;
}
function summary(check,list,scale,food,ambiguous,examples){
    const {seed,tick,held,still,comparisons}=check;
    const n={seed,tick,scale,hauls:held,moving:held-still,comparisons,nearSweeps:0,nearPairs:0,
        misses:0,stationaryOverlaps:0,touches:0,entries:0,overlaps:0,returning:0,consecutive:0,
        distinctGripLights:0,tips:0,approaching:0,toward:0,away:0,lateralOrUnknown:0,
        entryFraction:null,entrySpeed:null,entryAngle:null,entryDelay:null,
        distinctLights:0,nextCensored:0,nextExpired:0,holderLost:0,nextKnown:0,nextInReach:0,
        nextOther:0,nextLosses:0,owner:0,other:0,expired:0,uneaten:0,censored:0,unknown:0,
        ownerEnergy:0,otherEnergy:0,zeroValue:0};
    const j=scales.indexOf(scale),seen=new Map(),first=new Map(),sweeps=new Set();
    const fractions=[],speeds=[],angles=[],delays=[];
    for(const d of list){
        const {p}=d,m=d.motion[j];
        if(p.tick>tick)break;
        if(!d.moving){n.stationaryOverlaps+=m!==null;continue}
        const grip=gripKey(p),light=lightKey(p),key=grip+'/'+light;
        sweeps.add(grip+'/'+p.tick);
        n.nearPairs++;
        if(!m){n.misses++;continue}
        n.touches++;
        const prev=seen.get(key);
        if(prev){
            if(prev===p.tick-1)n.consecutive++;
            else n.returning++;
        }
        seen.set(key,p.tick);
        if(m.t>0){
            n.entries++;
            fractions.push(m.t);speeds.push(m.rate);delays.push(p.tick-p.grab+m.t);
            if(m.angle!==null)angles.push(m.angle);
        }else n.overlaps++;
        n.tips+=m.tip;
        n.approaching+=m.closing!==null&&m.closing>0;
        if(m.angle===null||m.angle===Math.PI/2)n.lateralOrUnknown++;
        else if(m.angle<Math.PI/2)n.toward++;
        else n.away++;
        if(!first.has(light)||earlier(d,first.get(light),j)<0)first.set(light,d);
    }
    n.entryFraction=median(fractions);
    n.entrySpeed=median(speeds);
    n.entryAngle=median(angles);
    n.entryDelay=median(delays);
    n.nearSweeps=sweeps.size;
    n.distinctGripLights=seen.size;
    n.distinctLights=first.size;
    for(const [key,d] of first){
        const p=d.p,f=food.get(key);
        if(p.tick===tick)n.nextCensored++;
        else if(!p.present)n.nextExpired++;
        else {
            n.nextOther+=p.others>0;n.nextLosses+=p.losses>0;
            if(!p.holder)n.holderLost++;
            else {n.nextKnown++;n.nextInReach+=p.inReach}
        }
        const outcome=follow(p,f,ambiguous.get(xyKey(p)),tick);
        n[outcome]++;
        const ate=outcome==='owner'||outcome==='other';
        if(ate){
            n[outcome+'Energy']+=f.value;
            n.zeroValue+=!f.value;
        }
        if(examples)examples.push({...p,scale,clearance:d.clearance,...d.motion[j],outcome,
            eater:ate?f.actor:0,feedTick:ate?f.tick:0,value:ate?f.value:null});
    }
    assert.equal(n.misses+n.touches,n.nearPairs);
    assert.equal(n.overlaps+n.entries,n.touches);
    assert.equal(n.touches,n.distinctGripLights+n.returning+n.consecutive);
    assert.equal(n.touches,n.toward+n.away+n.lateralOrUnknown);
    assert.equal(n.distinctLights,n.owner+n.other+n.expired+n.uneaten+n.censored+n.unknown);
    assert.equal(n.distinctLights,n.nextCensored+n.nextExpired+n.holderLost+n.nextKnown);
    return n;
}
function report(){
    const checks=[...rows('Checks.csv')],feeds=[...rows('Feeds.csv')];
    const ecology=verify(checks,feeds);
    const food=new Map(),ambiguous=new Map();
    for(const f of feeds){
        for(const k of ['x','y','value'])f[k]=Math.fround(f[k]);
        if(!f.light){
            const k=xyKey(f);
            if(!ambiguous.has(k))ambiguous.set(k,[]);
            ambiguous.get(k).push(f.tick);
        }else{
            assert(!food.has(lightKey(f)));
            food.set(lightKey(f),f);
        }
    }
    const bySea=new Map(checks.map(r=>[r.seed,[]])),broad=new Map();
    let previous;
    for(const p of rows('Pairs.csv')){
        const order=p.seed*1e10+p.tick*1e5+p.reed*400+p.light;
        assert(!previous||previous<order,'Duplicate or unordered pair');
        previous=order;
        for(const tick of ticks)if(p.tick<=tick){
            const key=p.seed+'/'+tick;
            broad.set(key,(broad.get(key)||0)+1);
        }
        assert(bySea.has(p.seed));
        const d=describe(p);
        if(d)bySea.get(p.seed).push(d);
    }
    const counts=[],examples=[],misses=[];
    for(const r of checks){
        assert.equal(broad.get(r.seed+'/'+r.tick)||0,r.broad);
        const list=bySea.get(r.seed);
        for(const scale of scales){
            const n=summary(r,list,scale,food,ambiguous,r.tick===last?examples:null);
            counts.push(n);
            if(r.tick===last)console.log(r.seed,scale,'near',n.nearPairs,'touch',n.touches,'entry',n.entries,
                'lights',n.distinctLights,'holder',n.owner,'other',n.other);
        }
        if(r.tick!==last)continue;
        // Closest approach for each grip/light pair that never touched.
        const closest=new Map();
        for(const d of list)if(d.moving){
            const key=gripKey(d.p)+'/'+lightKey(d.p);
            if(!closest.has(key)||d.clearance<closest.get(key).clearance)closest.set(key,d);
        }
        for(const scale of scales)for(const d of closest.values())if(d.clearance>scale)
            misses.push({...d.p,scale,clearance:d.clearance,closest:d.closest,missBy:d.clearance-scale});
    }
    const pairFields=['seed','epoch','tick','actor','actorBirth','reed','born','revision','grab','light','birth',
        'x0','y0','a0','x1','y1','a1','half','width','offset','x','y','hx','hy','reach','observed','present',
        'holder','gap','others','losses','inReach','nextX','nextY','nextReach'];
    write('Ecology.csv',ecology);
    write('Census.csv',counts);
    write('First.csv',examples,[...pairFields,'scale','clearance','t','z','tip','vx','vy','rate',
        'closing','angle','outcome','eater','feedTick','value']);
    write('Misses.csv',misses,[...pairFields,'scale','clearance','closest','missBy']);
}
tests();
if(process.argv[2]!=='Fixtures')report();
