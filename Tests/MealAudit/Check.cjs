// Reconstruct DIG/1 and both catalogue draws from native receipts alone.
// No allocation, composition, parent instruction or conversion from the
// meal experiment enters this reader.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const {isDeepStrictEqual} = require('node:util');
const folder = process.argv[2];
const end = 9600;
const seeds = [71001, 71038, 71013];
const dates = [[71038,29,979],[71038,32,1002],[71038,32,1193],[71038,50,4894],
    [71001,62,6412],[71013,59,7864]];
const [single, pearl, drain, remains, gift] = [1,2,3,4,5];
const [fleck, grain, blend] = [37,811,2909];
const f = Math.fround;
const floatColumns = new Set(('x y x0 y0 x1 y1 before gross base ordinary absorbed raw debit fang rot '+
    'movement signal mouthX mouthY radius vision').split(' '));
const sha = contents => crypto.createHash('sha256').update(contents).digest('hex');
const text = file => fs.readFileSync(file,'utf8').replaceAll('\r\n','\n');
const digests = [];

function read(name) {
    const contents = text(path.join(folder,name+'.csv'));
    const [header,...lines] = contents.trimEnd().split('\n');
    const keys = header.split(',');
    assert.equal(new Set(keys).size,keys.length);
    digests.push({name,rows:lines.length,sha256:sha(contents)});
    return lines.map(line => {
        const values = line.split(',');
        assert.equal(values.length,keys.length);
        const row = {};
        keys.forEach((key,i) => {
            assert(values[i] && Number.isFinite(+values[i]));
            row[key] = floatColumns.has(key) && name!=='Stops' ? f(+values[i]) : +values[i];
        });
        assert(seeds.includes(row.seed));
        return row;
    });
}

function csv(name,rows) {
    const keys = Object.keys(rows[0]);
    const contents = [keys.join(','),...rows.map(row => {
        assert.deepEqual(Object.keys(row),keys);
        return keys.map(key => {
            const value = row[key];
            if(typeof value==='string') return value;
            assert(Number.isFinite(value),key);
            return Number.isInteger(value) ? value : value.toFixed(9);
        }).join(',');
    })].join('\n')+'\n';
    fs.writeFileSync(path.join(folder,name+'.csv'),contents);
    return contents;
}

// All probability cuts use the high bits of an exact integer product.
function mix(x) {
    x = Math.imul(x ^ (x >>> 16),0x7feb352d);
    x = Math.imul(x ^ (x >>> 15),0x846ca68b);
    return (x ^ (x >>> 16)) >>> 0;
}
const key = (...words) => words.reduce((h,word) => mix(h^word),0);
const scaled = (draw,limit) => Math.floor(draw*limit/2**32);
function assign(item) {
    const {seed,created,slot,born,generation,x,y} = item;
    const h = key(seed^110001^0x464f4f44,created,slot,born,generation);
    const source = scaled(mix(h^0x53524331),1000000);
    const profile = scaled(mix(h^0x50524631),1000);
    const west = source<500000;
    const region = mix(seed^110001^0x4d415031);
    const axis = region&1 ? f(y/1170) : f(x/1800);
    const start = 125+(region>>>2)%251;
    const ramp = Math.min(1000,Math.max(0,2*(Math.trunc(f(axis*1000))-start)));
    const high = region&2 ? 1000-ramp : ramp;
    const first = 625000-500*high;
    const second = first+250000+250*high;
    const thirdSource = source<first ? 17 : source<second ? 439 : 49157;
    const thirdProfile = thirdSource===439 ? grain : thirdSource===17 && profile<800 ? fleck : blend;
    return {source:west?17:439,profile:west?fleck:grain,thirdSource,thirdProfile};
}

function develop(rows,through) {
    const lives = new Map();
    for(const row of rows) {
        if(row.admitted>through) continue;
        const {seed,era,parent,actor,birth,admitted,death} = row;
        assert.equal(actor,lives.size+1);
        assert(birth<=admitted && (!death || death>admitted));
        const draw = key(seed^0x44494701,era,parent,actor,0);
        const step = draw%16===0 ? -1 : draw%16===1 ? 1 : 0;
        const mutate = units => Math.abs(units+step)>8 ? units-step : units+step;
        const p = lives.get(parent);
        if(parent) assert(p && p.era===era && (!p.death || p.death>admitted) && birth===admitted);
        const magnitude = Math.floor((draw>>>1)*9/2**31);
        const units = parent ? mutate(p.units) : 0;
        const standing = parent ? mutate(p.standing) : draw&1 ? magnitude : -magnitude;
        lives.set(actor,{...row,death:death<=through?death:0,draw,units,standing});
    }
    return lives;
}

// The contact phase precedes same-tick deaths. A completed frame does not.
function atContact(lives,id,tick) {
    const life = lives.get(id);
    assert(life && life.admitted<=tick && (!life.death || tick<=life.death));
    return life;
}

const credit = (before,amount) => Math.min(amount,Math.max(0,f(122-before)));
const mul = (x,y) => f(f(x)*f(y));
function calculate(r,life,item) {
    const ceiling = mul(r.base,1.21);
    const multiplier = f(f(f(1.21)-mul(.31,r.fang))-mul(.083,r.rot));
    assert.equal(r.ordinary,mul(r.base,multiplier));
    const headroom = Math.min(r.ordinary,f(ceiling-r.ordinary));
    assert(headroom>=0);
    function offer(units,profile,strength=.5) {
        const contrast = profile===fleck ? .8 : profile===grain ? -.8 : 0;
        return f(r.ordinary+mul(mul(mul(strength,headroom),units/8),contrast));
    }
    const {units,standing} = life;
    const {profile,thirdProfile} = item;
    const offered = offer(units,profile);
    const projected = credit(r.before,offered);
    const exchanged = offer(units,profile===fleck?grain:fleck);
    assert.equal(exchanged,offer(-units,profile));
    assert(Math.abs(exchanged+offered-2*r.ordinary)<1e-5);
    // Hidden source labels keep their identities but both have p=0.5.
    for(const neutral of [offer(units,blend),offer(0,profile),offer(units,profile,0)]) {
        assert.equal(neutral,r.ordinary);
        assert.equal(credit(r.before,neutral),r.absorbed);
    }
    const third = credit(r.before,offer(units,thirdProfile));
    if(thirdProfile===blend) assert.equal(third,r.absorbed);
    return {ceiling,offered,projected,exchanged:credit(r.before,exchanged),
        saturation:f(offered-projected),unconverted:f(ceiling-offered),
        standingCredit:credit(r.before,offer(standing,profile)),third};
}

const sq = x => mul(x,x);
const grid = p => 15*Math.trunc(f(p.y/120))+Math.trunc(f(p.x/120));
function candidates(active,r) {
    const local = {nearFleck:0,nearGrain:0,mouthFleck:0,mouthGrain:0};
    const edible = [];
    for(const p of active.values()) {
        if(p.type!==single) continue;
        const d = f(sq(f(p.x-r.mouthX))+sq(f(p.y-r.mouthY)));
        const name = p.profile===fleck?'Fleck':'Grain';
        if(d<sq(r.vision)) local['near'+name]++;
        if(d<sq(r.radius)) {
            local['mouth'+name]++;
            edible.push(p);
        }
    }
    edible.sort((a,b)=>grid(a)-grid(b)||b.slot-a.slot);
    return {local,edible};
}

function balances() {
    return {flecks:0,grains:0,zero:0,fleckEnergy:0,grainEnergy:0,pearlEnergy:0,remainsEnergy:0,
        received:0,given:0,taken:0,drained:0};
}
function entry(book,id) {
    if(!book.has(id)) book.set(id,balances());
    return book.get(id);
}
const identity = p => [p.seed,p.slot,p.born,p.generation];
function stream(rows,field) {
    let i = 0;
    return tick => {
        const start = i;
        while(i<rows.length && rows[i][field]===tick) i++;
        assert(i===rows.length || rows[i][field]>tick);
        return rows.slice(start,i);
    };
}

// Replay the actual sequence. Same-mouth siblings of a contact all see
// the original pre-loop pool. Later actors see prior removals on this tick.
function replay(data,through) {
    assert(Number.isInteger(through) && through>=0 && through<=end);
    const {seed} = data;
    const lives = develop(data.Lives,through);
    const founding = new Map([...lives.values()].filter(person=>!person.parent)
        .map(person=>[person.admitted,person.era]));
    const active = new Map(), book = new Map(), generations = new Map();
    const items = [], meals = [], diets = [];
    const arrivals = stream(data.Arrivals,'born');
    const receipts = stream(data.Receipts,'tick');
    const pushes = stream(data.Pushes,'tick');
    const totals = balances();
    let shared = 0,earlierEra = 0,era = 0;
    for(let tick=0;tick<=through;tick++) {
        if(founding.has(tick)) assert.equal(founding.get(tick),++era);
        for(const a of arrivals(tick)) {
            assert(!active.has(a.slot) && a.slot>=1 && a.slot<=320);
            assert.equal(a.generation,(generations.get(a.slot)??0)+1);
            assert.equal(a.expires,(Math.floor(tick/16)+(a.type===single?87:113))*16);
            assert.equal(a.created,era);
            generations.set(a.slot,a.generation);
            const item = {...a,originX:a.x,originY:a.y,pushes:0,firstPush:0,lastPush:0,
                holder:0,reed:0,reedBorn:0,revision:0,...(a.type===single?assign(a):{})};
            active.set(a.slot,item);
            items.push(item);
        }
        if(tick%16===0) for(const [slot,item] of active) {
            if(tick===item.expires) {
                item.exit='expired';
                active.delete(slot);
            }
        }
        const mouths = new Map();
        const rows = receipts(tick);
        let ordinal = 0;
        for(let index=0;index<rows.length;index++) {
            const r = rows[index];
            assert.equal(r.order,index+1);
            const life = atContact(lives,r.actor,tick);
            assert.equal(r.era,life.era);
            assert.equal(r.absorbed,credit(r.before,r.ordinary));
            const diet = entry(book,r.actor);
            if(r.kind===gift || r.kind===drain) {
                assert.equal(atContact(lives,r.peer,tick).era,r.era);
                const payer = entry(book,r.peer);
                const [incoming,outgoing] = r.kind===gift ? ['received','given'] : ['taken','drained'];
                diet[incoming]+=r.absorbed;
                payer[outgoing]+=r.raw;
                totals[incoming]+=r.absorbed;
                totals[outgoing]+=r.raw;
                assert.equal(r.ordinary,r.kind===gift?r.raw:mul(r.raw,f(.5+mul(.47,r.fang))));
                continue;
            }
            if(r.kind===remains) {
                assert(lives.get(r.peer)?.death>0 && lives.get(r.peer).death<tick);
                assert.equal(r.ordinary,mul(r.gross,f(f(.22)+mul(.73,r.rot))));
                diet.remainsEnergy+=r.absorbed;
                totals.remainsEnergy+=r.absorbed;
                continue;
            }
            const item = active.get(r.slot);
            assert(item && item.type===r.kind && item.expires>tick);
            assert.deepEqual(identity(r),identity(item));
            if(r.kind===pearl) {
                const other = rows[++index];
                assert(other && other.kind===pearl && other.era===r.era && !other.debit);
                assert(other.order===index+1 && other.peer===r.actor && other.actor===r.peer);
                assert.deepEqual(identity(r),identity(other));
                assert.equal(atContact(lives,other.actor,tick).era,r.era);
                assert.equal(other.absorbed,credit(other.before,other.ordinary));
                diet.pearlEnergy+=r.absorbed;
                entry(book,other.actor).pearlEnergy+=other.absorbed;
                totals.pearlEnergy+=r.absorbed+other.absorbed;
                shared++;
            } else {
                assert.equal(r.ordinal,++ordinal);
                const current = candidates(active,r);
                if(!mouths.has(r.actor)) {
                    assert.equal(current.local.nearFleck+current.local.nearGrain,r.nearby);
                    assert.equal(current.edible.length,r.reachable);
                    mouths.set(r.actor,{local:current.local,edible:current.edible.slice()});
                }
                const {edible,local} = mouths.get(r.actor);
                assert(edible.shift()===item && current.edible[0]===item);
                assert.equal(r.beforeNearby,current.local.nearFleck+current.local.nearGrain);
                assert.equal(r.beforeReachable,current.edible.length);
                const atBite = {beforeNearFleck:current.local.nearFleck,
                    beforeNearGrain:current.local.nearGrain,beforeMouthFleck:current.local.mouthFleck,
                    beforeMouthGrain:current.local.mouthGrain};
                earlierEra+=item.created<r.era;
                const count = item.profile===fleck?'flecks':'grains';
                const category = item.profile===fleck?'fleckEnergy':'grainEnergy';
                for(const balance of [totals,diet]) {
                    balance[count]++;
                    balance.zero+=r.absorbed===0;
                    balance[category]+=r.absorbed;
                }
                const returns = calculate(r,life,item);
                const {parent,birth,admitted,units,standing} = life;
                const {created,expires,originX,originY,x,y,pushes,firstPush,lastPush,holder,
                    reed,reedBorn,revision,source,profile,thirdSource,thirdProfile} = item;
                meals.push({...r,parent,birth,admitted,units,standing,created,expires,originX,originY,x,y,
                    pushes,firstPush,lastPush,holder,reed,reedBorn,revision,source,profile,thirdSource,
                    thirdProfile,...local,...atBite,...returns});
                item.meal=meals.at(-1);
            }
            item.exit='eaten';
            active.delete(item.slot);
        }
        for(const mouth of mouths.values()) assert.equal(mouth.edible.length,0);
        for(const move of pushes(tick)) {
            const item = active.get(move.slot);
            assert(item && item.type===single && item.lastPush<tick);
            assert.deepEqual(identity(item),identity(move));
            const holder = lives.get(move.holder);
            assert(holder && holder.admitted<=tick && (!holder.death || tick<=holder.death));
            assert(item.x===move.x0 && item.y===move.y0 && move.reedBorn<=tick && move.contenders>0);
            if(!item.pushes) {
                item.firstPush=tick;
                for(const field of ['holder','reed','reedBorn','revision']) item[field]=move[field];
            }
            item.x=move.x1;
            item.y=move.y1;
            item.lastPush=tick;
            item.pushes++;
        }
        for(const [sea,actor,date] of dates) if(seed===sea && tick===date) {
            const life = atContact(lives,actor,tick);
            diets.push({seed,tick,actor,birth:life.birth,admitted:life.admitted,...entry(book,actor)});
        }
    }
    for(const item of active.values()) item.exit='stock';
    if(through===end) {
        assert.equal(active.size,data.Stock.length);
        for(const stock of data.Stock) {
            const item = active.get(stock.slot);
            assert(item && item.x===stock.x && item.y===stock.y);
            assert.deepEqual(identity(item),identity(stock));
        }
        for(const sum of Object.keys(totals)) {
            const counted = [...book.values()].reduce((n,b)=>n+b[sum],0);
            assert(Math.abs(counted-totals[sum])<1e-5);
        }
    }
    return {seed,through,lives,items,meals,diets,totals,shared,earlierEra};
}

function summary(result) {
    const {seed,items,meals,totals,shared,earlierEra} = result;
    const singles = items.filter(x=>x.type===single);
    const pearls = items.filter(x=>x.type===pearl);
    const count = (rows,exit) => rows.filter(p=>p.exit===exit).length;
    const more = meals.filter(m=>m.projected>m.absorbed).length;
    const less = meals.filter(m=>m.projected<m.absorbed).length;
    assert.equal(shared,count(pearls,'eaten'));
    assert.equal(meals.length,count(singles,'eaten'));
    assert.equal(totals.given,totals.received);
    return {seed,admitted:result.lives.size,arrivals:singles.length,expired:count(singles,'expired'),
        stock:count(singles,'stock'),eaten:meals.length,earlierEra,pearls:pearls.length,shared,
        pearlExpired:count(pearls,'expired'),pearlStock:count(pearls,'stock'),
        moved:items.filter(p=>p.pushes).length,pushes:items.reduce((n,p)=>n+p.pushes,0),
        more,less,equal:meals.length-more-less,...totals};
}

function profiles({seed,items}) {
    const groups = new Map();
    for(const item of items) if(item.type===single) {
        const m = item.meal;
        for(const arm of ['mixed','hidden','third']) {
            const source = arm==='third'?item.thirdSource:item.source;
            const profile = arm==='third'?item.thirdProfile:item.profile;
            const partA = arm==='hidden'||profile===blend ? 500 : profile===fleck?900:100;
            const id = [arm,source,profile].join('/');
            if(!groups.has(id)) groups.set(id,{seed,arm,source,profile,partA,arrived:0,
                expired:0,stock:0,eaten:0,zero:0,ordinaryCredit:0,projectedCredit:0});
            const row = groups.get(id);
            row.arrived++;
            row[item.exit]++;
            if(m) {
                const amount = arm==='third'?m.third:arm==='hidden'?m.absorbed:m.projected;
                row.ordinaryCredit+=m.absorbed;
                row.projectedCredit+=amount;
                row.zero+=amount===0;
            }
        }
    }
    assert.equal(groups.size,8);
    return [...groups.values()].sort((a,b)=>a.arm<b.arm?-1:a.arm>b.arm?1:a.source-b.source||a.profile-b.profile);
}

const inputs = {};
for(const name of ['Arrivals','Lives','Pushes','Receipts','Stock','Stops']) inputs[name]=read(name);
const seas = seeds.map(seed=>({seed,...Object.fromEntries(Object.entries(inputs)
    .map(([name,rows])=>[name,rows.filter(r=>r.seed===seed)]))}));
const results = seas.map(data=>replay(data,end));
const contacts = results.flatMap(r=>r.meals.filter(m=>dates.some(([sea,actor,tick])=>
    m.seed===sea && m.actor===actor && m.tick===tick)));

// Resolve a screen only from its own dated rows. No final balances, later
// push counts, deaths or future uses may appear in a clipped record.
function screen(ledger,run,actor,tick) {
    if(!run || tick>ledger.through) return null;
    const diet = ledger.diets.find(row=>row.actor===actor && row.tick===tick);
    const meals = ledger.meals.filter(row=>row.actor===actor && row.tick===tick);
    if(!diet || !meals.length) return null;
    const stop = inputs.Stops.find(row=>row.seed===ledger.seed && row.tick===tick);
    assert(stop && stop.rules===110);
    return {run,catalogue:110001,version:112001,stop,diet,meals};
}

function verify(record,ledger,run,cursor) {
    if(!record || record.run!==run || record.stop.tick>cursor || cursor>ledger.through) return false;
    const actual = screen(ledger,run,record.diet.actor,record.stop.tick);
    return actual!==null && isDeepStrictEqual(actual,record);
}

function testDates() {
    for(const [seed,actor,tick] of dates) {
        const data = seas.find(row=>row.seed===seed);
        const full = results.find(row=>row.seed===seed);
        const earlier = replay(data,tick-1);
        const dated = replay(data,tick);
        const record = screen(dated,1,actor,tick);
        assert(record && verify(record,full,1,tick));
        assert.equal(screen(earlier,1,actor,tick),null);
        assert(!verify(record,full,1,tick-1) && !verify(record,full,2,tick));
        assert(!dated.lives.get(actor).death);
        assert.deepEqual(earlier.meals,full.meals.filter(row=>row.tick<tick));
        assert.deepEqual(dated.diets,full.diets.filter(row=>row.tick<=tick));
        assert.deepEqual(dated.meals,full.meals.filter(row=>row.tick<=tick));
        for(const [target,field] of [['stop','hash'],['stop','historyHash'],['stop','seed'],
            ['stop','lightHash'],['stop','rng'],['stop','blueprintHash'],['diet','flecks'],
            ['diet','received'],['diet','admitted']]) {
            const forged=structuredClone(record);
            forged[target][field]++;
            assert(!verify(forged,full,1,tick));
        }
        for(const field of ['slot','generation','born','created','originX','actor','birth','units','parent',
            'source','profile','firstPush','revision','order','before','absorbed','debit','nearby',
            'beforeReachable','projected','third']) {
            const forged=structuredClone(record);
            forged.meals[0][field]++;
            assert(!verify(forged,full,1,tick));
        }
        const missing=structuredClone(record);
        missing.meals.pop();
        assert(!verify(missing,full,1,tick));
        if(record.meals.length>1) {
            const swapped=structuredClone(record);
            swapped.meals.reverse();
            assert(!verify(swapped,full,1,tick));
        }
    }
    const [first,second] = contacts.filter(m=>m.seed===71001);
    assert.deepEqual([first.actor,first.slot,first.generation,first.profile,second.slot,
        second.generation,second.profile],[62,231,3,grain,46,2,fleck]);
    assert.equal(f(first.before+first.absorbed),second.before);
    assert(second.before===122 && second.absorbed===0 && second.debit>0);
    assert.deepEqual([first.nearby,first.reachable,second.nearby,second.reachable,
        second.beforeNearby,second.beforeReachable],[14,2,14,2,13,1]);
    assert.deepEqual([second.nearFleck,second.nearGrain,second.mouthFleck,second.mouthGrain,
        second.beforeNearFleck,second.beforeNearGrain,second.beforeMouthFleck,second.beforeMouthGrain],
        [6,8,1,1,6,7,1,0]);
    const [parent,a,b,cap] = contacts.filter(m=>m.seed===71038);
    assert(parent.actor===29 && parent.units===0 && a.parent===parent.actor && b.parent===parent.actor);
    assert(a.units===-1 && b.units===-1 && a.profile===grain && b.profile===fleck);
    assert(a.projected>a.absorbed && b.projected<b.absorbed && b.absorbed===a.absorbed);
    assert(a.exchanged===b.projected && b.exchanged===a.projected);
    assert(cap.offered>cap.ordinary && cap.projected===cap.absorbed);
    assert.deepEqual([cap.holder,cap.reed,cap.pushes,cap.firstPush,cap.lastPush],[50,8,30,4861,4890]);
    const passed = results.find(r=>r.seed===71038).meals.filter(m=>m.actor===32 && m.tick<=1193);
    assert.deepEqual(passed.map(m=>[m.tick,m.profile]),[[1002,grain],[1187,grain],[1193,fleck]]);
    const reset = contacts.filter(m=>m.seed===71013);
    assert.deepEqual(reset.map(m=>[m.slot,m.generation,m.created,m.era,m.admitted]),
        [[93,5,1,2,7864],[19,4,1,2,7864]]);
    const oldSea = seas.find(row=>row.seed===71013);
    assert(!replay(oldSea,7863).lives.has(59));
    const example = tick=>replay(oldSea,tick).items.find(item=>item.slot===189 && item.generation===3);
    const live = example(9503), expired = example(9504);
    assert(live.pushes===131 && live.lastPush===9503 && live.exit==='stock');
    assert(expired.expires===9504 && expired.exit==='expired' && expired.source===live.source);
    const moving = seas.find(row=>row.seed===71038);
    for(const [tick,n] of [[4860,0],[4861,1],[4890,30],[4893,30],[4894,30]]) {
        const item = replay(moving,tick).items.find(p=>p.slot===295 && p.generation===4);
        assert(item.pushes===n && item.profile===grain && item.source===cap.source);
        assert.equal(item.exit,tick===4894?'eaten':'stock');
    }
    const death = replay(seas[0],1567);
    assert.equal(death.lives.get(16).death,1567);
    assert.deepEqual(seas[0].Receipts.filter(r=>r.tick===1567).map(r=>[r.kind,r.actor,r.peer]),
        [[gift,3,16],[drain,3,16]]);
    console.log('PASS six dated screens, eight contacts, entry and pre-bite counts, sweeps, expiry and cursor masking');
}

function damage() {
    // Change the raw input, before any projection or comparison to the
    // archived data. Each failure must arise during reconstruction.
    const corrupt = (name,select,change) => {
        const data = seas[0];
        const rows = data[name].slice();
        const i = rows.findIndex(select);
        assert(i>=0);
        rows[i]=change({...rows[i]});
        assert.throws(()=>replay({...data,[name]:rows},end),assert.AssertionError);
    };
    corrupt('Arrivals',r=>r.slot===46 && r.born===5313,r=>({...r,generation:1}));
    corrupt('Arrivals',r=>r.slot===231 && r.born===5984,r=>({...r,expires:r.expires+1}));
    corrupt('Lives',r=>r.actor===62,r=>({...r,parent:62}));
    corrupt('Receipts',r=>r.tick===6412 && r.ordinal===2,r=>({...r,beforeNearby:14}));
    corrupt('Receipts',r=>r.tick===6412 && r.ordinal===2,r=>({...r,absorbed:1}));
    corrupt('Receipts',r=>r.kind===pearl,r=>({...r,peer:0}));
    corrupt('Receipts',r=>r.kind===gift,r=>({...r,raw:r.raw+1}));
    corrupt('Pushes',()=>true,r=>({...r,x0:r.x0+1}));
    const altered=seas[0].Receipts.slice();
    const i=altered.findIndex(r=>r.tick===6412);
    [altered[i],altered[i+1]]=[{...altered[i+1],order:1,ordinal:1},{...altered[i],order:2,ordinal:2}];
    assert.throws(()=>replay({...seas[0],Receipts:altered},end),assert.AssertionError);
    console.log('PASS altered receipts, history, run, ordering, key, availability, era, expiry and transfer rejection');
}

testDates();
damage();
const allMeals = results.flatMap(r=>r.meals);
assert.equal(allMeals.filter(m=>m.nearby!==m.beforeNearby).length,10);
assert.equal(allMeals.filter(m=>m.reachable!==m.beforeReachable).length,10);
const instructions = results.flatMap(result=>[...result.lives.values()]);
const assignments = results.flatMap(result=>result.items.filter(i=>i.type===single).map(item=>{
    const {seed,created,slot,born,generation,source,profile,thirdSource,thirdProfile,exit} = item;
    return {seed,created,slot,born,generation,source,profile,thirdSource,thirdProfile,exit};
}));
for(const [name,rows] of Object.entries({Instructions:instructions,Assignments:assignments,AllContacts:allMeals})){
    digests.push({name,rows:rows.length,sha256:sha(csv(name,rows))});
}
for(const [name,rows] of Object.entries({Contacts:contacts,Diet:results.flatMap(r=>r.diets),
    Totals:results.map(summary),Profiles:results.flatMap(profiles),Digests:digests})) csv(name,rows);
console.log('PASS',assignments.length,'allocations,',instructions.length,'lives,',allMeals.length,'solitary contacts');
