// Join the independently checked LightMeals tables to the exact contact
// order. Write the candidate clip and evidence only in the run directory.
const fs = require('node:fs');
const assert = require('node:assert/strict');
const f = Math.fround;
const key = r => [r.seed,r.slot,r.born,r.generation].join('/');
const life = (r,id=r.actor) => [r.seed,r.era,id].join('/');
const sum = (events,field) => events.reduce((total,row) => total+f(row[field]),0);
const squared = v => f(f(v)*f(v));
const distance = (a,b) => f(squared(f(a.x)-f(b.x))+squared(f(a.y)-f(b.y)));
function read(name) {
    const [header,...lines]=fs.readFileSync(name+'.csv','utf8').trimEnd().split(/\r?\n/);
    const fields=header.split(',');
    return lines.map(line => {
        const values=line.split(',');
        assert.equal(values.length,fields.length);
        return Object.fromEntries(fields.map((field,i) => {
            assert(values[i]);
            if(field==='end'||field==='kind')return [field,values[i]];
            const value=Number(values[i]);
            assert(Number.isFinite(value));
            return [field,value];
        }));
    });
}
function write(name,rows) {
    const fields=Object.keys(rows[0]);
    const output=rows.map(row => {
        assert.deepEqual(Object.keys(row),fields);
        return fields.map(k => {
            assert(typeof row[k]==='string'||Number.isFinite(row[k]));
            return row[k];
        }).join(',');
    });
    fs.writeFileSync(name+'.csv',[fields.join(','),...output,''].join('\n'));
}
function index(rows,identify) {
    const result=new Map(rows.map(r => [identify(r),r]));
    assert.equal(result.size,rows.length);
    return result;
}
const births=index(read('Births'),r => life(r));
const lights=index(read('Items'),key);
const meals=index(read('Meals'),key);
const ledger=read('Ledger'),decisions=read('Decisions'),mouths=read('Mouths');
const nearby=read('Nearby'),tracks=read('Tracks'),pins=read('Pins'),pushes=read('Pushes'),stops=read('Stops');
const bites=read('Bites').sort((a,b) => a.index-b.index);
const expected=[
    [71038,32,1002,1,162,872,2],[71038,32,1193,1,69,0,1],
    [71038,29,979,1,150,122,1],[71038,50,4894,1,295,4014,4],
    [71001,62,6412,2,46,5313,2],[71013,59,7864,1,93,6577,5]
];
assert.deepEqual(bites.map(b => [b.seed,b.actor,b.tick,b.ordinal,b.slot,b.born,b.generation]),expected);
assert.equal(bites.length,6);
assert.equal(pins.length,18);
assert.equal(pushes.length,30);

// Credit the other side of a pearl or transfer to the right recipient.
// The native feed beat alone would miss the partner's pearl credit.
const solo=index(ledger.filter(r => r.kind==='solo'),key);
assert.equal(solo.size,meals.size);
let previous;
for(const r of ledger){
    assert(!previous||previous.seed!==r.seed||r.tick>=previous.tick);
    assert.equal(r.order,previous?.seed===r.seed&&previous.tick===r.tick ? previous.order+1 : 1);
    previous=r;
    assert(births.get(life(r)).entry<=r.tick);
    assert(['solo','gift','pair','remains','drain'].includes(r.kind));
    if(r.kind==='solo'){
        const m=meals.get(key(r));
        assert(m.tick===r.tick&&life(m)===life(r)&&m.marker===r.credit);
    }else if(r.kind!=='remains'){
        assert(births.get(life(r,r.peer)).entry<=r.tick&&r.actor!==r.peer);
    }
    if(r.kind==='gift')assert(r.removed===r.other&&!r.credit);
    if(r.kind==='drain')assert(r.removed>=r.credit&&!r.other);
}
for(const supply of read('Supply')){
    const group=kind => ledger.filter(e => e.seed===supply.seed&&e.kind===kind);
    const pair=group('pair'),drain=group('drain');
    assert.equal(pair.length,supply.pairEaten);
    assert(Math.abs(sum(pair,'credit')+sum(pair,'other')-supply.pairEnergy)<1e-8);
    assert(Math.abs(sum(group('remains'),'credit')-supply.remains)<1e-8);
    assert(Math.abs(sum(drain,'removed')-supply.taken)<1e-8);
    assert(Math.abs(sum(drain,'credit')-supply.drain)<1e-8);
    const stop=stops.find(s => s.seed===supply.seed&&s.tick===9600);
    assert(Math.abs(sum(group('gift'),'removed')-stop.giftEnergy)<1e-8);
}

// Reconstruct every active item at the chosen instant. A push follows
// feeding, so the position at contact excludes moves on that same tick.
for(const item of lights.values())item.path=[];
for(const move of read('Moves')){
    const item=lights.get(key(move)),last=item.path.at(-1);
    assert(move.tick>=item.born&&move.tick<=item.tick&&(!last||last.tick<move.tick));
    assert(item.end==='stock'||move.tick<item.tick);
    assert.equal(move.fromX,last?.toX??item.originX);
    assert.equal(move.fromY,last?.toY??item.originY);
    item.path.push(move);
}
for(const item of lights.values()){
    assert.equal(item.path.length,item.pushes);
    assert.equal(item.x,item.path.at(-1)?.toX??item.originX);
    assert.equal(item.y,item.path.at(-1)?.toY??item.originY);
}
function available(item,b) {
    if(item.seed!==b.seed||item.born>b.tick||item.expires<=b.tick||item.tick<b.tick)return false;
    return item.end!=='eaten'||item.tick>b.tick||solo.get(key(item)).order>=b.order;
}
function local(b) {
    const present=nearby.filter(r => r.index===b.index);
    const live=[...lights.values()].filter(item => available(item,b));
    assert.equal(live.length,present.length);
    const all=index(present,r => key({...r,seed:b.seed}));
    for(const item of live){
        const r=all.get(key(item)),last=item.path.findLast(move => move.tick<b.tick);
        assert(r&&r.created===item.created&&r.profile===item.mixedProfile&&r.source===item.mixedSource);
        assert.equal(r.x,last?.toX??item.originX);
        assert.equal(r.y,last?.toY??item.originY);
        assert.equal(distance(b,r),f(r.distance2));
        assert.equal(r.within,Number(f(r.distance2)<squared(b.reach)));
    }
    assert.equal(all.get(key(b)).within,1);
    return present.filter(r => f(r.distance2)<squared(b.vision));
}

function route(b,item) {
    const selected=rows => rows.filter(r => r.index===b.index);
    const moves=selected(pushes),frames=selected(tracks);
    assert.equal(moves.length,item.pushes);
    assert.equal(frames.length,b.tick-b.born+1);
    let x=item.originX,y=item.originY,j=0;
    for(const [offset,frame] of frames.entries()){
        assert.equal(frame.tick,b.born+offset);
        assert.equal(frame.present,Number(frame.tick>=b.entered));
        if(moves[j]?.tick===frame.tick){
            const p=moves[j],m=item.path[j++];
            assert(p.era===b.era&&p.tick===m.tick&&p.holder>0&&p.reed>0&&p.reedBorn<=p.tick);
            assert(p.fromX===x&&p.fromY===y&&p.toX===m.toX&&p.toY===m.toY);
            assert(Math.abs((p.ax+p.bx)*.5-p.afterX)<.0002&&Math.abs((p.ay+p.by)*.5-p.afterY)<.0002);
            x=p.toX;
            y=p.toY;
        }
        assert(frame.x===x&&frame.y===y);
    }
    assert.equal(j,moves.length);
    const contact=frames.at(-1);
    assert(contact.actorX===b.x&&contact.actorY===b.y&&contact.angle===b.angle);
    assert.equal(f(f(contact.radius)+7),f(b.reach));
    assert(distance(b,item)<squared(b.reach));
    const points=selected(pins);
    assert.deepEqual(points.map(p => p.tick),[b.born,b.tick-1,b.tick]);
    assert(points.every(p => p.seed===b.seed&&p.rules===110&&p.world&&p.tide&&p.growth&&p.lights));
    assert(points[0].era===item.created&&points[2].era===b.era);
    return moves;
}

const through = (r,b) => r.seed===b.seed&&r.era===b.era&&
    (r.tick<b.tick||(r.tick===b.tick&&r.order<=b.order));
const dietEvents=new Set(),opportunities=[],summary=[],exposure=[];
function diet(b,present) {
    const groups=[37,811].map(profile => ({profile,contacts:0,absorbed:0,
        nearby:present.filter(r => r.profile===profile).length}));
    const other={pearls:0,remains:0,stolen:0,lost:0,received:0,given:0};
    let gathered=0,recycled=0,stolen=0;
    const events=ledger.filter(r => through(r,b)&&(r.actor===b.actor||r.peer===b.actor&&r.kind!=='remains'));
    assert.equal(key(events.at(-1)),key(b));
    for(const r of events){
        assert(r.tick>=b.entered);
        dietEvents.add(r);
        const first=r.actor===b.actor,credit=f(first?r.credit:r.other);
        if(r.kind==='solo'){
            const intake=groups.find(x => x.profile===lights.get(key(r)).mixedProfile);
            intake.contacts++;
            intake.absorbed+=credit;
            gathered=f(gathered+credit);
        }else if(r.kind==='pair'){
            other.pearls+=credit;
            gathered=f(gathered+credit);
        }else if(r.kind==='remains'){
            other.remains+=credit;
            recycled=f(recycled+credit);
        }else if(r.kind==='drain'){
            if(first){
                other.stolen+=credit;
                stolen=f(stolen+credit);
            }else other.lost+=f(r.removed);
        }else if(first)other.given+=f(r.removed);
        else other.received+=credit;
    }
    assert(gathered===f(b.gathered)&&recycled===f(b.recycled)&&stolen===f(b.stolen));
    return {groups,other};
}

// Count encounters only across actual decision samples. If the light
// disappears and later returns or is replaced, this is a fresh encounter.
function opportunity(b,present) {
    const samples=rows => rows.filter(r => life(r)===life(b)&&r.tick<=b.tick);
    const inReach=samples(mouths).at(-1);
    assert(inReach.tick===b.tick&&inReach.x===b.x&&inReach.y===b.y&&inReach.reach===b.reach);
    const groups=new Map();
    for(const d of samples(decisions)){
        if(!groups.has(d.tick))groups.set(d.tick,[]);
        groups.get(d.tick).push(d);
    }
    let previous=new Set(),flecks=0,grains=0,both=0,occluded=0;
    for(const rows of groups.values()){
        const seen=new Set(),profiles=new Set();
        for(const r of rows)if(r.slot){
            const item=lights.get(key(r));
            assert(item.mixedProfile===r.profile&&item.born<=r.tick&&r.tick<=item.tick);
            assert(!seen.has(key(r)));
            seen.add(key(r));
            profiles.add(r.profile);
            if(!previous.has(key(r))){
                if(r.profile===37)flecks++;
                else grains++;
            }
        }
        assert.equal(rows.filter(r => r.nearest).length,Number(seen.size>0));
        occluded+=rows[0].occluded;
        both+=Number(profiles.size===2);
        previous=seen;
    }
    exposure.push({index:b.index,seed:b.seed,era:b.era,actor:b.actor,entered:b.entered,tick:b.tick,
        decisions:groups.size,fleckEncounters:flecks,grainEncounters:grains,both,occluded,
        mouthEntryLocal:inReach.localFlecks+inReach.localGrains,mouthEntryWithin:inReach.flecks+inReach.grains,
        preBiteLocal:present.length,preBiteWithin:present.filter(r => r.within).length});
}

function record(b,k) {
    assert.equal(b.index,k);
    const item=lights.get(key(b)),m=meals.get(key(b)),actor=births.get(life(b));
    assert(item&&m&&actor);
    const parent=b.parent?births.get(life(b,b.parent)):null;
    assert(!b.parent||parent&&parent.entry<actor.entry);
    assert(actor.birth===b.birth&&actor.entry===b.entered&&actor.parent===b.parent);
    assert(b.ordinal===m.ordinal&&b.tick===m.tick&&life(m)===life(b)&&b.order===solo.get(key(b)).order);
    assert.equal(f(b.after),f(f(m.before)+f(m.marker)));
    assert(m.exchangeOffer===m.oppositeOffer&&m.exchange===m.opposite&&m.balanced===m.marker);
    const present=local(b),moves=route(b,item),intake=diet(b,present);
    opportunities.push(...present);
    opportunity(b,present);
    const [fleck,grain]=intake.groups;
    summary.push({index:k,seed:b.seed,actor:b.actor,tick:b.tick,ordinal:b.ordinal,
        parent:b.parent,units:actor.units,parentUnits:parent?.units??0,slot:b.slot,born:b.born,generation:b.generation,
        created:item.created,era:b.era,source:item.mixedSource,profile:item.mixedProfile,pushes:item.pushes,
        originX:item.originX,originY:item.originY,atX:item.x,atY:item.y,
        before:m.before,base:m.base,gross:m.gross,debit:m.debit,ordinary:m.ordinary,credit:m.marker,
        projectedOffer:m.mixedOffer,projected:m.mixed,swappedOffer:m.exchangeOffer,swapped:m.exchange,
        reversedOffer:m.oppositeOffer,reversed:m.opposite,range:b.vision,flecks:fleck.nearby,grains:grain.nearby,
        fleckMeals:fleck.contacts,grainMeals:grain.contacts,fleckEnergy:fleck.absorbed,grainEnergy:grain.absorbed,
        ...intake.other});
    return {b,item,m,actor,parent,moves,intake};
}
const records=bites.map(record);
assert.equal(records[0].parent,records[2].actor);
assert(summary[0].projected>summary[0].credit&&summary[1].projected<summary[1].credit);
assert(summary[3].projectedOffer>summary[3].ordinary&&summary[3].projected===summary[3].credit);
assert(summary[4].before===122&&summary[4].credit===0);
assert(exposure[4].mouthEntryLocal===14&&exposure[4].mouthEntryWithin===2);
assert(exposure[4].preBiteLocal===13&&exposure[4].preBiteWithin===1);
assert(summary[5].created===1&&summary[5].era===2&&records[5].actor.entry===summary[5].tick);
assert(summary[5].grainMeals===1&&summary[5].fleckMeals===0&&exposure[5].preBiteWithin===2);
write('Summary',summary);
write('Exposure',exposure);
write('Local',opportunities);
write('Payments',ledger.filter(r => dietEvents.has(r)).map(r => {
    const item=r.kind==='solo'?lights.get(key(r)):null;
    return {...r,created:item?.created??0,source:item?.mixedSource??0,profile:item?.mixedProfile??0};
}));
console.log('PASS six precise cutoffs, transfers, all moves, native intake and local availability');

module.exports=records;
