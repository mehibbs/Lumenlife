'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [root,dir,smoke,repeat]=process.argv.slice(2);
function read(file){
    const [header,...lines]=fs.readFileSync(path.resolve(dir,file),'utf8').trim().split(/\r?\n/);
    const names=header.split(',');
    return lines.map(line=>{
        const parts=line.split(',');
        assert.equal(parts.length,names.length);
        return Object.fromEntries(parts.map((value,i)=>{
            if(names[i]==='arm')return [names[i],value];
            assert(value&&Number.isFinite(+value),line);
            return [names[i],+value];
        }));
    });
}
const archive=read(path.join(root,'Notes/Data/7.1/Survey/Field.csv'));
const seeds=+smoke?[71014]:Array.from({length:24},(_,i)=>(+repeat?71025:71001)+i);
for(const seed of seeds){
    const [actual]=read('world-'+seed+'-usual.csv');
    const expected=archive.find(r=>r.seed===seed&&r.tick===28800&&!r.frozen);
    for(const field of ['hash','tideHash','epoch','population','births','deaths'])assert.equal(actual[field],expected[field]);
}
console.log('Verified '+seeds.length+' historical outputs.');

const out=path.join(dir,'Summary');
fs.mkdirSync(out,{recursive:true});
const write=(file,rows)=>{
    assert(rows.length);
    const keys=Object.keys(rows[0]);
    const data=rows.map(row=>keys.map(k=>{
        const x=row[k];
        if(typeof x==='string'){assert(!/[,\r\n]/.test(x));return x;}
        assert(Number.isFinite(x),file+' '+k);
        return +x.toFixed(8);
    }).join(','));
    fs.writeFileSync(path.join(out,file+'.csv'),[keys.join(','),...data,''].join('\n'));
};
const names=Array.from(fs.readFileSync(path.join(root,'Source/Lumenlife/LumeNames.h'),'utf8').split('case 306:')[1].split('return Deck')[0].matchAll(/TEXT\("([^"]+)"\)/g),m=>m[1]);
assert.equal(names.length,389);
function name(seed,id){
    const z=Math.imul(seed,2654435761)>>>0;
    return names[seed===306?(id-1)%389:((id-1)%389*(1+z%388)+(z>>>12)%389)%389];
}
const sum=(a,f=x=>x)=>a.reduce((n,x)=>n+Number(f(x)),0);
const count=(a,f)=>new Set(a.map(f)).size;
const mean=(a,f)=>sum(a,f)/a.length;
const span=a=>a.length?(a.at(-1).tick-a[0].tick)/16:0;
const isReturn=v=>v.away>v.previous&&v.tick-v.previous>96;
const returnsHere=v=>v.placeAway>v.placePrevious&&v.tick-v.placePrevious>96;
const seats=[],examples=[],notable=[],locations=[],candidates=[],evidence=[];
function matchPairs(confirmed,seed,arm,life){
    let nearPairs=0,overlaps=0,settlements=0;
    for(let i=0;i<confirmed.length;i++)for(const b of confirmed.slice(i+1)){
        const a=confirmed[i];
        if(a.epoch!==b.epoch||Math.hypot(a.x-b.x,a.y-b.y)>144)continue;
        nearPairs++;
        const start=Math.max(a.begin,b.begin),end=Math.min(a.end,b.end);
        if(end-start<60*16)continue;
        overlaps++;
        const during=v=>v.tick>=start&&v.tick<=end;
        const first=a.guests.filter(during),second=b.guests.filter(during);
        if(span(first)<30||span(second)<30||count(first.concat(second),v=>v.line)<2)continue;
        settlements++;
        const pair=[seed,arm,a.episode,b.episode].join('/');
        candidates.push({pair,seed,arm,epoch:a.epoch,start,end,seconds:(end-start)/16,shorter:Math.min(span(first),span(second)),
            distance:Math.hypot(a.x-b.x,a.y-b.y),a:a.episode,b:b.episode,lines:count(first.concat(second),v=>v.line),
            users:count(first.concat(second),v=>v.user),makers:count(first.concat(second),v=>v.maker),
            spanA:span(first),spanB:span(second),usersA:count(first,v=>v.user),usersB:count(second,v=>v.user),
            returnsA:sum(first,v=>isReturn(v)&&v.previous>=start),returnsB:sum(second,v=>isReturn(v)&&v.previous>=start),
            xA:a.x,yA:a.y,xB:b.x,yB:b.y});
        for(const structure of [a,b])for(const v of structure.guests){
            evidence.push({pair,seed,arm,epoch:a.epoch,episode:v.episode,inside:+during(v),tick:v.tick,
                frond:v.frond,born:v.born,revision:v.revision,placed:v.placed,x:v.x,y:v.y,
                maker:v.maker,makerName:name(seed,v.maker),makerLine:v.makerLine,makerDeath:life[v.maker].death,
                user:v.user,userName:name(seed,v.user),userLine:v.line,userGen:life[v.user].gen,kin:v.kin,
                returns:+isReturn(v),previous:v.previous,away:v.away});
        }
    }
    return {nearPairs,overlaps,settlements};
}
function analyse(seed,arm){
    const get=what=>read(what+'-'+seed+'-'+arm+'.csv');
    const [w]=get('world'),lives=get('people'),visits=get('visits'),episodes=get('groups');
    const life=[null,...lives];
    assert(w.seed===seed&&w.arm===arm);
    assert.equal(lives.length,w.births+30*w.epoch);
    assert.equal(w.deaths,sum(lives,l=>l.death>0));
    assert.equal(w.population,lives.length-w.deaths);
    assert.equal(w.episodes,episodes.length);
    assert.equal(visits.length,w.uses);
    assert.equal(w.shared,sum(visits,v=>v.maker!==v.user));
    for(const [i,l] of lives.entries()){
        assert.equal(l.id,i+1);
        const p=life[l.parent];
        assert(!l.parent?(l.root===l.id&&l.gen===1):p.epoch===l.epoch&&p.gen+1===l.gen&&p.root===l.root&&p.id<l.id);
    }
    const lookup=new Map(episodes.map(a=>[a.episode,a]));
    assert.equal(episodes.length,lookup.size);
    for(const a of episodes)a.guests=[];
    for(const v of visits){
        const u=life[v.user],m=life[v.maker];
        assert(u.epoch===v.epoch&&u.entry<=v.tick&&(!u.death||u.death>=v.tick));
        assert(m.entry<=v.placed&&v.placed<v.tick&&(!m.death||m.death>=v.placed));
        assert.equal(+!!v.guest,+(u.id!==m.id&&m.epoch===v.epoch));
        v.line=u.root;v.makerLine=m.root;
        v.kin=0;
        if(!v.guest)continue;
        if(m.death&&m.death<v.tick){
            let n=u;
            while(n.parent&&n.id>m.id)n=life[n.parent];
            if(n.id===m.id)v.kin=u.gen-m.gen;
        }
        if(v.episode){
            const a=lookup.get(v.episode);
            assert(a.begin<v.tick&&a.end>=v.tick&&v.epoch===a.epoch);
            a.guests.push(v);
        }
        if(v.nearby)assert(w.firstSite&&v.tick>=w.firstSite&&v.epoch===w.siteEra);
        if(v.away)assert(v.previous&&v.tick>v.away&&v.away>v.previous);
        if(v.placeAway)assert(v.placePrevious&&v.tick>v.placeAway&&v.placeAway>v.placePrevious);
    }
    const guests=visits.filter(v=>v.guest),after=guests.filter(v=>life[v.maker].death&&life[v.maker].death<v.tick);
    const children=after.filter(v=>v.kin===1),later=after.filter(v=>v.kin>1);
    const makeExample=(kind,v)=>{
        if(!v||arm!=='usual')return;
        const u=life[v.user],m=life[v.maker];
        examples.push({kind,seed,epoch:v.epoch,tick:v.tick,maker:v.maker,makerName:name(seed,v.maker),user:v.user,
            userName:name(seed,v.user),frond:v.frond,x:v.x,y:v.y,makerDeath:m.death,placed:v.placed,revision:v.revision,
            makerGen:m.gen,userGen:u.gen,makerRoot:m.root,userRoot:u.root,kin:v.kin,episode:v.episode,
            previous:v.previous,away:v.away,placePrevious:v.placePrevious,placeAway:v.placeAway});
    };
    if(seed===306){
        const a=children.find(v=>v.tick===8941&&v.maker===65&&v.user===73&&v.frond===41);
        assert(a&&a.episode&&life[65].death===8929&&name(306,65)==='Vika'&&name(306,73)==='Alea');
        makeExample('classic',a);
    }else{
        makeExample('child',children[0]);
        makeExample('later',later[0]);
        makeExample('return',guests.find(isReturn));
        makeExample('place',guests.find(returnsHere));
    }
    const homes=[];
    let credited=0,multiple=0,returning=0,sharedReturns=0,any30=0,overlap=0,multiLine=0,postMakers=0;
    let longest=0,maxUseSpan=0,longestHome=0;
    for(const a of episodes){
        const g=a.guests;
        assert.equal(g.length,a.visits);
        assert(a.pieces>=3&&a.end>=a.begin&&a.end<=w.tick&&(!a.censored||a.end===w.tick));
        const duration=(a.end-a.begin)/16;
        longest=Math.max(longest,duration);
        if(!g.length)continue;
        credited++;
        const users=count(g,v=>v.user),makers=count(g,v=>v.maker),lines=count(g,v=>v.line);
        const repeats=g.filter(isReturn);
        const distinct=users>=2,returns=repeats.length>0,across=span(g);
        const simultaneous=g.some((v,i)=>i&&v.tick===g[i-1].tick&&v.user!==g[i-1].user);
        if(distinct)multiple++;
        if(returns)returning++;
        if(distinct&&returns)sharedReturns++;
        if(distinct&&across>=30)any30++;
        if(simultaneous)overlap++;
        if(lines>=2)multiLine++;
        maxUseSpan=Math.max(maxUseSpan,across);
        const retired=makers>=2&&g.every(v=>life[v.maker].death&&life[v.maker].death<g.at(-1).tick);
        if(retired)postMakers++;
        if(!(distinct&&returns&&across>=30))continue;
        homes.push(a);longestHome=Math.max(longestHome,across);
        const first=repeats[0];
        notable.push({seed,arm,epoch:a.epoch,episode:a.episode,begin:a.begin,end:a.end,censored:a.censored,pieces:a.pieces,
            x:a.x,y:a.y,visits:g.length,makers,users,lines,first:g[0].tick,last:g.at(-1).tick,seconds:across,
            returns:repeats.length,user:first.user,previous:first.previous,away:first.away,back:first.tick,retired:+retired});
    }
    if(homes.length){
        const best=homes.reduce((a,b)=>span(a.guests)>=span(b.guests)?a:b);
        makeExample('home',best.guests.find(isReturn));
    }
    const local=visits.filter(v=>v.nearby);
    const lines=count(local,v=>v.line),makers=count(local,v=>v.maker);
    const rebounds=local.filter(returnsHere);
    const changed=count(local.filter(v=>v.placed>w.firstSite),v=>[v.frond,v.born,v.revision].join('/'));
    const places=+(span(local)>=120&&lines>=2&&makers>=2&&rebounds.length>0);
    let lastGap=0,quiet=0,follow=0,unseen=0;
    if(w.firstSite){
        const next=lives.find(l=>l.epoch>w.siteEra)?.entry??w.tick+1;
        const end=next-1;
        let prev=w.firstSite;
        for(const t of [...local.map(v=>v.tick),end]){
            const gap=t-prev;
            assert(gap>=0);
            if(gap>960)quiet++;
            lastGap=Math.max(lastGap,gap);
            prev=t;
        }
        unseen=(end-(local.at(-1)?.tick??w.firstSite))/16;
        follow=(end-w.firstSite)/16;
    }
    locations.push({seed,arm,site:w.firstSite,epoch:w.siteEra,x:w.x,y:w.y,follow,uses:local.length,
        users:count(local,v=>v.user),lines,makers,changes:changed,returns:rebounds.length,span:span(local),
        largestGap:lastGap/16,terminalGap:unseen,quiet,places});
    const row={...w,guestVisits:guests.length,crossEra:w.shared-guests.length,afterDeath:after.length,childVisits:children.length,
        childPairs:count(children,v=>v.user),laterVisits:later.length,laterPairs:count(later,v=>v.user+'/'+v.maker),
        censored:sum(episodes,a=>a.censored),credited,multiple,returning,sharedReturns,any30,overlap,multiLine,postMakers,
        homes:homes.length,longest,maxUseSpan,longestHome,places,...matchPairs(homes,seed,arm,life),
        visitsPer1000:guests.length*16000/w.bodyTicks,homesPer1000:homes.length*16000/w.bodyTicks};
    if(arm==='noGrip')assert(!row.guestVisits&&!row.firstSite&&!row.episodes&&!row.places&&!row.settlements);
    return row;
}
const classic=analyse(306,'usual');
for(const seed of seeds)for(const arm of ['usual','frozen','noGrip'])seats.push(analyse(seed,arm));
function contrast(measure,fn){
    const group=arm=>seats.filter(r=>r.arm===arm).map(fn);
    const u=group('usual'),f=group('frozen');
    const diff=u.map((v,i)=>v-f[i]),n=diff.length,draws=[];
    let key=95333;
    for(let j=0;j<10000;j++){
        let x=0;
        for(let i=0;i<n;i++){
            key=(Math.imul(1664525,key)+1013904223)>>>0;
            x+=diff[Math.floor(key*n/4294967296)];
        }
        draws.push(x/n);
    }
    draws.sort((a,b)=>a-b);
    return {measure,seas:n,usual:mean(u),frozen:mean(f),diff:mean(diff),lower:draws[249],upper:draws[9749],
        higher:sum(diff,x=>x>0),lowerCount:sum(diff,x=>x<0)};
}
const changes=['births','deaths','population','empty','bodyTicks','placements','guestVisits','repairs','childVisits',
    'laterVisits','credited','multiple','returning','sharedReturns','any30','homes','places','settlements',
    'visitsPer1000','homesPer1000'].map(k=>contrast(k,r=>r[k]));
for(const k of ['firstSite','childVisits','laterVisits','homes','settlements'])changes.push(contrast('has_'+k,r=>+(r[k]>0)));
write('Seas',seats);write('Classic',[classic]);write('Locations',locations);write('Examples',examples);
if(notable.length)write('Shelters',notable);
if(candidates.length){
    candidates.sort((a,b)=>b.shorter-a.shorter||b.seconds-a.seconds||a.seed-b.seed||a.a-b.a||a.b-b.b);
    write('Pairs',candidates);
    write('PairVisits',evidence);
}
write('Comparisons',changes);
console.log('All placement, identity, era, occupancy and negative-control checks passed.');

if(!+smoke){
    const pair=candidates.find(p=>p.arm==='usual');
    const pieces=read('Pieces.csv'),walk=read('Walk.csv'),[check]=read('WalkCheck.csv');
    const base=archive.find(r=>r.seed===pair.seed&&!r.frozen&&r.tick===28800);
    assert(pair.seed===check.seed&&check.hash===base.hash&&check.tideHash===base.tideHash);
    const ledger=read('people-'+pair.seed+'-usual.csv');
    const observed=new Map();
    for(const row of walk){
        const actor=ledger[row.id-1];
        assert(row.seed===pair.seed&&row.tick>=pair.start&&row.tick<=pair.end);
        assert(row.id===actor.id&&actor.entry<=row.tick&&(!actor.death||actor.death>row.tick));
        const k=row.tick+'/'+row.id;
        assert(!observed.has(k));observed.set(k,row);
    }
    for(const e of evidence.filter(v=>v.pair===pair.pair&&v.inside)){
        const point=observed.get(e.tick+'/'+e.user);
        const piece=pieces.find(p=>p.episode===e.episode&&p.frond===e.frond);
        assert(point&&point.frond===e.frond&&piece&&piece.maker===e.maker&&piece.revision===e.revision);
        assert(Math.abs(piece.x-e.x)<.00001&&Math.abs(piece.y-e.y)<.00001);
        if(e.returns&&e.away>=pair.start){
            const away=observed.get(e.away+'/'+e.user);
            assert(away&&pieces.filter(p=>p.episode===e.episode).every(p=>Math.hypot(p.x-away.x,p.y-away.y)>72));
        }
    }
    write('Walk',walk);
    write('Pieces',pieces);
    console.log('Validated the selected paired shelter geometry and '+walk.length+' live observations.');
}
