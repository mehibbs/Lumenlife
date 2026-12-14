// Independent reader for the short native traces. Run from the scratch
// directory printed by Run.ps1. No native helper is linked here.
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const archive = path.resolve(__dirname, '../../Notes/Data/11.2/Meals');
const seeds = [71001,71038,71013];
const menus = ['single','hidden','mixed','patch','reverse','third'];
const f = Math.fround;
const sum = (rows, fn) => rows.reduce((n,r) => n+fn(r),0);
const id = r => [r.slot,r.born,r.generation].join('/');
const text = file => fs.readFileSync(file,'utf8').replaceAll('\r\n','\n');
const manifest = [];
function read(name) {
    const source = text(name+'.csv');
    const [head,...lines] = source.trimEnd().split('\n');
    const keys = head.split(',');
    assert.equal(new Set(keys).size,keys.length);
    manifest.push({name,rows:lines.length,bytes:Buffer.byteLength(source),
        sha256:crypto.createHash('sha256').update(source).digest('hex')});
    return lines.map(line => {
        const fields = line.split(',');
        assert.equal(fields.length,keys.length);
        const row = {};
        keys.forEach((key,i) => {
            row[key] = key==='end' ? fields[i] : Number(fields[i]);
            assert(fields[i] && (key==='end' || Number.isFinite(row[key])));
        });
        assert(seeds.includes(row.seed));
        return row;
    });
}
function write(name,rows) {
    const keys = Object.keys(rows[0]);
    const lines = rows.map(row => {
        assert.deepEqual(Object.keys(row),keys);
        return keys.map(key => {
            const n = row[key];
            assert(typeof n==='string' || Number.isFinite(n));
            return typeof n==='number' && !Number.isInteger(n) ? n.toFixed(9) : n;
        }).join(',');
    });
    fs.writeFileSync(name+'.csv',[keys.join(','),...lines,''].join('\n'));
}

function mix(n) {
    n = Math.imul(n^(n>>>16),0x7feb352d);
    n = Math.imul(n^(n>>>15),0x846ca68b);
    return (n^(n>>>16))>>>0;
}
function birth(d,life) {
    assert.equal(d.actor,life.size+1);
    const p = life.get(d.parent);
    if(d.parent)assert(p && p.era===d.era && d.birth===d.entry && p.entry<d.entry);
    const key = [d.era,d.parent,d.actor,0].reduce((k,x) => mix(k^x),mix(d.seed^0x44494701));
    assert.equal(d.draw,key);
    const step = d.parent ? ([-1,1][key%16] ?? 0) : 0;
    assert.equal(d.step,step);
    assert.equal(d.inherited,p?.units ?? 0);
    const founder = Math.floor((key>>>1)*9/2**31)*(key%2 ? 1 : -1);
    for(const [field,initial,flag] of [['units',0,'reflected'],['standing',founder,'standingReflected']]){
        const raw = (p ? p[field] : initial)+step;
        assert.equal(d[field],raw>8 ? 16-raw : raw< -8 ? -16-raw : raw || 0);
        assert.equal(d[flag],Number(Math.abs(raw)>8));
    }
    d.chain = p && d.units && p.units===d.units ? p.chain+1 : 0;
    d.paid = new Set();
    life.set(d.actor,d);
}

// Recompute after placement from the creation key and original XY only.
// The draw space has one million points. Table entries below are in ID order.
function profile(item) {
    const seed = item.seed^110001;
    const map = mix(seed^0x4d415031);
    const u = map&1 ? f(f(item.originY)/1170) : f(f(item.originX)/1800);
    const start = 125+(map>>>2)%251;
    let high = Math.min(1000,Math.max(0,2*(Math.trunc(f(u*1000))-start)));
    if(map&2)high = 1000-high;
    const key = [item.created,item.slot,item.born,item.generation]
        .reduce((k,x) => mix(k^x),mix(seed^0x464f4f44));
    const r = Math.floor(mix(key^0x53524331)*1e6/2**32);
    const choice = Math.floor(mix(key^0x50524631)*1000/2**32);
    const pair = weight => r<weight ? [17,37] : [439,811];
    const expected = {
        single:[17,2909],hidden:pair(500000),mixed:pair(500000),
        patch:pair(750000-500*high),reverse:pair(250000+500*high),
        third:r<625000-500*high ? [17,choice<800 ? 37 : 2909] : r<875000-250*high ? [439,811] : [49157,2909]
    };
    for(const name of menus){
        const [source,kind] = expected[name];
        assert.equal(item[name+'Source'],source);
        assert.equal(item[name+'Profile'],kind);
        item[name] = name==='hidden' || kind===2909 ? 500 : kind===37 ? 900 : 100;
    }
}

// Match float rounding at each operation, then check the real-number
// identity separately. Never recover gain from rounded balances.
function energy(meal,part,units,strength,start) {
    const {ordinary,ceiling} = meal;
    const room = f(Math.min(ordinary,ceiling-ordinary));
    const delta = f(f(f(strength*room)*(units/8))*f((part-500)/500));
    const offered = f(ordinary+delta);
    const absorbed = Math.max(0,Math.min(offered,f(122-start)));
    assert(offered>=0 && offered<=ceiling && absorbed<=offered);
    assert(Math.abs(ordinary+strength*room*(units/8)*(2*part/1000-1)-offered)<1e-5);
    return {offered,absorbed,saturation:f(offered-absorbed),unconverted:f(ceiling-offered)};
}
function verify(m,d,item) {
    assert(item && !item.meal && item.end==='eaten' && item.tick===m.tick && item.created<=m.era);
    item.meal = m;
    assert(d && d.era===m.era && d.birth===m.birth && d.entry<=m.tick);
    assert([10,13,15].includes(m.gross) && m.debit>=0 && m.debit<.120001 && m.signal>=0 && m.movement>=0);
    for(const key of ['base','ceiling','ordinary','before','fang','rot'])m[key]=f(m[key]);
    assert.equal(m.ceiling,f(m.base*f(1.21)));
    assert.equal(m.ordinary,f(m.base*f(f(f(1.21)-f(f(.31)*m.fang))-f(f(.083)*m.rot))));
    const p = item.mixed, g = d.units;
    const trials = {
        single:[item.single,8],hidden:[item.hidden,d.standing],balanced:[p,0],marker:[p,g,0],
        mixed:[p,g],strong:[p,g,1],standing:[p,d.standing],patch:[item.patch,g],
        reverse:[item.reverse,g],third:[item.third,g],exchange:[1000-p,g],opposite:[p,-g],
        fullA:[900,8],fullB:[100,8]
    };
    m.results = {};
    for(const [arm,[part,units,strength=.5]] of Object.entries(trials)){
        const result = energy(m,part,units,strength,m.before);
        assert.equal(f(m[arm+'Offer']),result.offered,arm+' offer');
        assert.equal(f(m[arm]),result.absorbed,arm+' credit');
        m.results[arm] = result;
    }
    assert.deepEqual(m.results.exchange,m.results.opposite);
    assert(Math.abs(m.mixedOffer+m.exchangeOffer-2*m.ordinary)<1e-5);
    assert(m.fullA>=m.marker && m.fullB<=m.marker);
    if(m.marker>0)d.paid.add(p);
}

const stops=read('Stops'),supply=read('Supply'),caps=read('Caps'),swept=read('Swept');
const births=read('Births'),items=read('Items'),meals=read('Meals');
const budget=[],kinds=[],cases=[],coverage=[];
function totals(rows,arm) {
    const total = key => sum(rows,m => m.results[arm][key]);
    const offered=total('offered'),absorbed=total('absorbed');
    const saturation=total('saturation'),unconverted=total('unconverted');
    const ceiling=sum(rows,m => m.ceiling);
    assert(Math.abs(ceiling-offered-unconverted)<=1e-5*rows.length);
    assert(Math.abs(offered-absorbed-saturation)<=1e-5*rows.length);
    const positive=rows.filter(m => m[arm]>m.marker).length;
    const negative=rows.filter(m => m[arm]<m.marker).length;
    return {contacts:rows.length,positive,negative,equal:rows.length-positive-negative,
        zero:rows.filter(m => !m[arm]).length,capped:rows.filter(m => m[arm]<m[arm+'Offer']).length,
        gross:sum(rows,m => m.gross),base:sum(rows,m => m.base),ceiling,ordinary:sum(rows,m => m.ordinary),
        offered,absorbed,saturation,unconverted,debit:sum(rows,m => f(m.debit))};
}

for(const seed of seeds){
    const local = rows => rows.filter(r => r.seed===seed);
    const [s]=local(supply), [early,last]=local(stops), lives=local(births), stock=local(items), contacts=local(meals);
    assert.equal(local(supply).length,1);
    assert.deepEqual(local(stops).map(r => r.tick),[1920,9600]);
    assert(s.attempts===s.arrived+s.rejected && s.pairAttempts===s.pearls+s.pairRejected);
    assert.equal(s.pearls,s.pairEaten+s.pairExpired+s.pairStock);
    assert.equal(stock.length,s.arrived);
    assert.equal(contacts.length,s.eaten);
    assert.equal(lives.length,last.serial);
    assert.equal(lives.filter(d => d.parent).length,last.births);
    const life=new Map(),lights=new Map();
    for(const d of lives)birth(d,life);
    for(const item of stock){
        assert(!lights.has(id(item)) && item.slot>=1 && item.slot<=320 && item.generation>0);
        assert.equal(item.expires,(Math.floor(item.born/16)+87)*16);
        assert(item.tick>=item.born && item.tick<=9600);
        assert(item.end==='expired' ? item.tick===item.expires : item.tick<item.expires);
        if(item.end==='stock')assert.equal(item.tick,9600);
        if(!item.pushes)assert(item.x===item.originX && item.y===item.originY);
        profile(item);
        lights.set(id(item),item);
    }
    for(const end of ['eaten','expired','stock'])assert.equal(stock.filter(r => r.end===end).length,s[end]);
    assert.equal(sum(stock,r => r.pushes),s.pushes);
    const moved=stock.filter(r => r.pushes);
    assert.equal(moved.length,s.moved);
    assert.deepEqual(local(swept).map(id),moved.map(id));
    for(const row of local(swept)){
        const item=lights.get(id(row));
        for(const key of ['created','originX','originY','pushes','x','y','expires','end','tick'])
            assert.equal(row[key],item[key]);
        assert.equal(row.profile,item.mixedProfile);
        assert.equal(row.source,item.mixedSource);
        assert(row.firstPush>=row.born && row.lastPush>=row.firstPush+row.pushes-1);
        assert(row.end==='stock' ? row.lastPush<=row.tick : row.lastPush<row.tick);
        assert(row.reedBorn<=row.firstPush && row.reed>0 && life.get(row.holder).entry<=row.firstPush);
    }
    let previous;
    for(const m of contacts){
        assert(!previous || m.tick>=previous.tick);
        assert.equal(m.ordinal,previous?.tick===m.tick ? previous.ordinal+1 : 1);
        verify(m,life.get(m.actor),lights.get(id(m)));
        previous=m;
    }
    for(const stop of [early,last]){
        const rows=contacts.filter(m => m.tick<=stop.tick);
        assert.equal(rows.length,stop.singles);
        assert.equal(rows.filter(m => !m.marker).length,stop.zeroMeals);
        assert(Math.abs(sum(rows,m => f(m.marker))-stop.singleEnergy)<1e-8);
        assert(Math.abs(stop.cost-stop.signalCost-stop.movement)<2e-9);
        assert(stop.allGrip+stop.allLoad<=stop.movement);
    }
    assert(Math.abs(s.pairEnergy+s.remains+last.singleEnergy-last.food)<2e-8);
    assert.equal(contacts.filter(m => lights.get(id(m)).created!==m.era).length,s.earlierEra);
    const first=contacts[0];
    assert.deepEqual(local(caps).map(c => [c.before,c.partA]),[[120,100],[120,900],[122,100],[122,900]]);
    for(const c of local(caps)){
        assert(c.tick===first.tick && c.actor===first.actor && id(c)===id(first) && c.after===122);
        assert(c.units===8 && f(c.ordinary)===first.ordinary && c.debit===first.debit);
        const e=energy(first,c.partA,8,.5,c.before);
        for(const [key,value] of Object.entries(e))assert.equal(f(c[key]),value);
    }
    for(const arm of Object.keys(first.results))budget.push({seed,arm,...totals(contacts,arm)});
    for(const arm of menus){
        const groups=new Map();
        for(const item of stock){
            const key=item[arm+'Source']*65536+item[arm+'Profile'];
            if(!groups.has(key))groups.set(key,[]);
            groups.get(key).push(item);
        }
        for(const key of [...groups.keys()].sort((a,b) => a-b)){
            const group=groups.get(key), partA=group[0][arm];
            const consumed=group.filter(r => r.meal).map(r => r.meal);
            kinds.push({seed,arm,source:Math.floor(key/65536),profile:key%65536,partA,
                arrived:group.length,incomingA:group.length*partA/1000,incomingB:group.length*(1000-partA)/1000,
                expired:group.filter(r => r.end==='expired').length,stock:group.filter(r => r.end==='stock').length,
                ...totals(consumed,arm)});
        }
    }
    const capTie=m => life.get(m.actor).units!==0 && m.mixed===m.marker && m.mixed<m.mixedOffer;
    const minRoom=Math.min(...contacts.map(m => m.ceiling-m.ordinary));
    const predicates = {
        positive:m => m.mixed>m.marker,negative:m => m.mixed<m.marker,equal:m => m.mixed===m.marker,
        zeroCredit:m => m.marker===0,capTie,leastRoom:m => m.ceiling-m.ordinary===minRoom,
        moved:m => lights.get(id(m)).pushes,older:m => lights.get(id(m)).created!==m.era
    };
    for(const [reason,test] of Object.entries(predicates)){
        const m=contacts.find(test);
        if(!m)continue;
        const item=lights.get(id(m)),d=life.get(m.actor);
        cases.push({seed,reason,tick:m.tick,ordinal:m.ordinal,era:m.era,actor:m.actor,birth:m.birth,parent:d.parent,
            created:item.created,slot:item.slot,born:item.born,generation:item.generation,expires:item.expires,
            originX:item.originX,originY:item.originY,x:item.x,y:item.y,pushes:item.pushes,
            source:item.mixedSource,profile:item.mixedProfile,partA:item.mixed,units:d.units,standingUnits:d.standing,
            before:m.before,fang:m.fang,rot:m.rot,movement:m.movement,signal:m.signal,gross:m.gross,base:m.base,
            ceiling:m.ceiling,ordinary:m.ordinary,neutral:f(m.marker),...m.results.mixed,
            exchange:f(m.exchange),opposite:f(m.opposite),standing:f(m.standing),strong:f(m.strong),debit:m.debit});
    }
    coverage.push({seed,admitted:lives.length,founders:lives.filter(d => !d.parent).length,
        variedFounders:lives.filter(d => !d.parent && d.standing).length,changes:lives.filter(d => d.step).length,
        nonzero:lives.filter(d => d.units).length,twoLinks:lives.filter(d => d.chain>=2).length,
        noPaid:lives.filter(d => !d.paid.size).length,bothPaid:lives.filter(d => d.paid.size===2).length,
        sweptEaten:moved.filter(i => i.meal).length,sweptExpired:moved.filter(i => i.end==='expired').length,
        sweptStock:moved.filter(i => i.end==='stock').length,
        nonzeroUnitsAtMeal:contacts.filter(m => life.get(m.actor).units).length,
        capTies:contacts.filter(capTie).length,minRoom});
}
write('Budget',budget);
write('Kinds',kinds);
write('Coverage',coverage);
write('Cases',cases);
write('Traces',manifest);
console.log('PASS independent draws, birth histories and native accounting for',items.length,'lights,',
    meals.length,'meals and',budget.length,'arm totals');
// Generating a candidate archive only writes the summaries in scratch.
if(process.argv[2]==='--generate')process.exit(0);
for(const name of ['Stops','Supply','Caps','Swept','Budget','Kinds','Coverage','Cases','Traces']){
    const file=name+'.csv';
    assert(text(file)===text(path.join(archive,file)),'Archive mismatch in '+file);
}
console.log('PASS archived meal tables and LF-normalised raw trace hashes');
