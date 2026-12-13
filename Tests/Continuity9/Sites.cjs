'use strict';
const assert=require('node:assert/strict');
const {sum,unique,count,distance,returned,check}=require('./Census.cjs');
const material=p=>p.frond+'/'+p.born;
const within=(a,b)=>distance(a,b)<=96;
const occupied=(v,start,end)=>Math.max(0,Math.min(end,v.to)-Math.max(start,v.from)+1);
function vacancy(stays,end){
    const gaps=[];
    let last=0;
    for(const r of stays){
        if(last&&r.from>last+1)gaps.push({from:last+1,to:r.from-1,length:r.from-last-1,next:r.from});
        last=Math.max(last,r.to);
    }
    if(last&&last<end)gaps.push({from:last+1,to:end,length:end-last,next:0});
    return gaps;
}
function activity(stays,start,end){
    const times=new Map();
    let returns=0;
    for(const r of stays){
        const ticks=occupied(r,start,end);
        if(!ticks)continue;
        const p=times.get(r.id)??{ticks:0};
        if(p.away&&r.from-p.to>96)returns++;
        times.set(r.id,{ticks:p.ticks+ticks,to:r.to,away:r.away});
    }
    return {ticks:sum([...times.values()],v=>v.ticks),users:times.size,returns,
        sustained:sum([...times.values()],v=>v.ticks>=480)};
}
function laterLink(life,id,ancestor){
    for(let p=life[id];p&&p.id>ancestor;p=life[p.parent])if(p.parent===ancestor)return true;
    return false;
}
function original(r,p,add,base){
    const start=[p.a,p.b].filter(Boolean).map(id=>r.lookup.get(id));
    const pieces=start.flatMap(g=>g.piecesAtStart);
    const identities=new Set(pieces.map(material)),makers=new Set(),edges=new Set();
    for(const g of start){
        assert(g.epoch===p.epoch&&g.begin<=p.start&&g.end>=p.start);
        for(const v of g.piecesAtStart){
            if(v.maker&&r.life[v.maker].epoch===p.epoch)makers.add(v.maker);
            for(const i of [v.l1,v.l2,v.l3])if(i>v.frond){
                const u=g.piecesAtStart.find(q=>q.frond===i);
                assert(u&&[u.l1,u.l2,u.l3].includes(v.frond));
                const link=r.joins.findLast(t=>t.tick<=p.start&&(
                    (t.p===i&&t.bp===u.born&&t.q===v.frond&&t.bq===v.born)||
                    (t.q===i&&t.bq===u.born&&t.p===v.frond&&t.bp===v.born)));
                assert(link);
                if(link.epoch===p.epoch)makers.add(link.maker);
                edges.add([material(u),material(v)].sort().join('-'));
                if(p.b)add('Links',{...base,episode:g.episode,...link,death:r.life[link.maker].death});
            }
        }
    }
    // Use all original credited placements and surviving link makers in this
    // era, even if their work had no guest yet. Never infer a mover by proximity.
    const ids=[...makers],deaths=ids.map(id=>r.life[id].death);
    return {ids,edges,identities,start,dead:deaths.length&&deaths.every(Boolean)?Math.max(...deaths):0};
}
const edgeKey=t=>[t.p+'/'+t.bp,t.q+'/'+t.bq].sort().join('-');
function retained(g,o,links,start){
    // Same piece numbers or the same outline can hide a broken connection.
    let continuous=0;
    for(const v of g.piecesAtStart)for(const i of [v.l1,v.l2,v.l3])if(i>v.frond){
        const u=g.piecesAtStart.find(x=>x.frond===i);
        const key=[material(v),material(u)].sort().join('-');
        if(o.edges.has(key)&&!links.some(t=>t.tick>start&&t.tick<=g.begin&&edgeKey(t)===key))continuous++;
    }
    return continuous;
}
function replaced(g,v,o,shelters){
    // Different material in a small footprint after a full second without
    // a standing component there. This is spatial succession only.
    return o.start.some(a=>a.end<v.placed-16&&distance(a,g)<=24&&
        !shelters.some(b=>b.epoch===g.epoch&&b.begin<v.placed&&b.end>=v.placed-16&&distance(a,b)<=24));
}
function classify(r,p,o){
    const visits=r.visits.filter(v=>v.epoch===p.epoch&&v.tick>=p.start&&v.tick<=p.endEra&&
        v.episode&&v.valid&&within(v,p));
    const joins=r.joins.filter(t=>t.epoch===p.epoch&&t.tick>p.enrol&&t.tick<=p.endEra&&within(t,p)&&within({x:t.qx,y:t.qy},p));
    const later=t=>o.dead&&t>Math.max(o.dead,p.enrol);
    const repairs=joins.filter(r=>r.repair);
    const originalJoins=r.joins.filter(t=>t.epoch===p.epoch&&t.tick>p.start&&o.edges.has(edgeKey(t)));
    for(const v of visits){
        const g=r.lookup.get(v.episode),members=g.piecesAtStart;
        const moved=members.find(x=>x.frond===v.frond);
        const overlap=sum(members,x=>o.identities.has(material(x)));
        const renewal=repairs.find(t=>t.tick===v.placed&&t.p===v.frond&&t.bp===v.born&&t.rp===v.revision&&
            [moved.l1,moved.l2,moved.l3].includes(t.q)&&members.some(x=>x.frond===t.q&&x.born===t.bq)&&
            // A link broken and joined again is a new event.
            !r.joins.some(n=>n.tick>t.tick&&n.tick<=v.tick&&((n.p===t.p&&n.q===t.q)||(n.q===t.p&&n.p===t.q))));
        const sameEdge=renewal&&o.edges.has([renewal.p+'/'+renewal.bp,renewal.q+'/'+renewal.bq].sort().join('-'));
        const continuous=retained(g,o,originalJoins,p.start);
        const newSite=!!later(v.placed)&&!overlap&&members.every(x=>!x.maker||r.life[x.maker].epoch===p.epoch);
        v.change={overlap,continuous,original:+o.identities.has(material(v)),wasMover:+o.ids.includes(v.user),
            priorMover:moved.previousWorker,successive:+(moved.previousWorker>0&&moved.previousWorker!==v.maker&&
                r.life[moved.previousWorker].epoch===v.epoch),
            newMove:+(v.placed>p.enrol),after:+!!later(v.placed),
            repair:+!!renewal,originalLink:+!!sameEdge,rebound:+!!renewal?.restored,
            different:+newSite,replacement:+(newSite&&replaced(g,v,o,r.shelters))};
    }
    return {visits,joins,repairs,later};
}
function residency(life,visits,stays){
    const previous=new Map(),residents=new Map(),events=[];
    for(const v of visits){
        const id=v.user;
        const use=stays.find(x=>x.id===id&&x.from<=v.tick&&x.to>=v.tick);
        if(!use)continue; // the piece can be in the disk while its guest is outside
        const prev=previous.get(id);
        const ticks=sum(stays.filter(x=>x.id===id),x=>occupied(x,1,v.tick));
        const away=prev&&prev.use.away&&prev.use.away<v.tick?prev.use.away:0;
        const back=!!away&&v.tick-prev.tick>96;
        if(back&&ticks>=480&&!residents.has(id))residents.set(id,v.tick);
        previous.set(id,{use,tick:v.tick});
        events.push({v,prev:prev?.tick??0,away,back:+back,ticks});
    }
    const ids=[...residents.keys()];
    const parent=ids.find(id=>ids.includes(life[id].parent));
    const other=ids.find(id=>life[id].gen!==life[ids[0]].gen);
    const descendant=ids.find(id=>ids.some(other=>laterLink(life,id,other)));
    return {events,residents:ids.length,generations:count(ids,id=>life[id].gen),parent:+!!parent,
        descendant:+!!descendant,second:other?residents.get(other):0};
}
function evidence(r,base,g,add){
    for(const v of g.piecesAtStart)add('Pieces',{...base,begin:g.begin,end:g.end,censored:g.censored,
        xCentre:g.x,yCentre:g.y,...v,eraOfMover:r.life[v.maker]?.epoch??0,death:r.life[v.maker]?.death??0});
}
function follow(r,get,add){
    const {seed,social}=r.stats,matches=get('matches'),history=get('stays');
    assert.equal(matches.length,r.sites.length*3);
    for(const p of r.sites){
        const {site,epoch,type,start,enrol,endEra}=p,base={seed,social,site,epoch,type};
        const disks=matches.filter(m=>m.site===site);
        const rows=history.filter(m=>m.site===site).sort((a,b)=>a.from-b.from||a.id-b.id);
        const stays=rows.filter(x=>x.kind===0);
        for(const x of rows){
            const u=r.life[x.id];
            assert(u.epoch===epoch&&x.from>=(x.kind?enrol:start)&&x.from<=x.to&&x.to<=endEra);
            assert(!u.death||x.to<u.death);
            if(x.away)assert(x.away>x.to&&x.away<=endEra);
        }
        assert.deepEqual(disks.map(d=>d.kind),[0,1,2]);
        const focal=disks[0];
        const actual=p.supply[0];
        if(actual.matched){
            assert.equal(actual.ticks,activity(stays,enrol+1,actual.end).ticks);
            assert.equal(actual.local,focal.solo+focal.paired);
            assert.equal(actual.pearls,focal.paired);
        }
        const equalInput=+(actual.end-enrol===1920&&p.supply.every(v=>v.matched)&&
            p.supply.slice(1).every(v=>v.ticks<actual.ticks));
        let better=0,tight=0;
        for(const d of disks){
            check(d,{enrol,through:endEra},'enrol through');
            const end=Math.min(endEra,enrol+1920),comparison=rows.filter(x=>x.kind===d.kind);
            const all=activity(comparison,enrol+1,end);
            const ref=activity(stays,enrol+1,end);
            const until=Math.min(end,d.changed?d.changed-1:end);
            const clean=activity(comparison,enrol+1,until),baseline=activity(stays,enrol+1,until);
            const matched=+(d.found&&end-enrol===1920);
            const balanced=+(matched&&Math.abs(d.traffic-focal.traffic)<=240&&d.n===focal.n&&
                Math.abs(d.food-focal.food)<=1&&d.pearls===focal.pearls);
            if(d.kind&&d.found){
                assert(!d.worked&&distance(d,focal)>191.999&&Math.abs(d.food-focal.food)<=2);
                if(d.kind===2)assert(d.food>=2);
                better+=+(matched&&ref.ticks>all.ticks);
                tight+=balanced;
            }else if(!d.found)assert(!comparison.length);
            add('Opportunity',{...base,...d,matched,balanced,window:end-enrol,...all,
                until:until-enrol,cleanTicks:clean.ticks,focalTicks:baseline.ticks});
        }
        const gaps=vacancy(stays,endEra),empty=gaps.filter(g=>g.length>960);
        for(const v of empty){
            const last=stays.find(x=>x.to===v.from-1),next=stays.find(x=>x.from===v.next);
            add('Vacancy',{...base,...v,lastId:last.id,lastDeath:r.life[last.id].death,nextId:next?.id??0,
                seenBefore:+!!next&&+stays.some(x=>x.id===next.id&&x.from<v.from),censored:+(!v.next&&endEra===28800)});
        }
        const o=original(r,p,add,base);
        const {visits,joins,repairs,later}=classify(r,p,o);
        const loc=residency(r.life,visits,stays);
        const retired=repairs.filter(t=>later(t.tick));
        const born=r.life.filter(x=>x&&x.epoch===epoch&&x.parent&&stays.some(v=>v.id===x.id&&v.from===x.entry&&x.entry>start));
        const used=visits.filter(v=>v.change.after&&v.change.repair);
        const replaced=visits.filter(v=>v.change.replacement);
        const renewed=visits.find(v=>v.change.after&&((v.change.repair&&(v.change.continuous||v.change.originalLink))||
            v.change.replacement));
        const ready=renewed&&loc.second?Math.max(renewed.tick,loc.second):0;
        const gapFree=limit=>+(ready>0&&!gaps.some(g=>Math.min(g.to,ready)-g.from+1>limit));
        const interval=visits.filter(v=>v.tick>=enrol).map(v=>v.tick);
        const ticks=[enrol,...interval,endEra];
        const quiet=ticks.slice(1).filter((t,i)=>t-ticks[i]>960);
        const cohort=unique(visits,v=>v.user);
        const originalGuests=unique(visits.filter(v=>v.tick<=p.enrol),v=>v.user);
        const firstAfter=visits.find(v=>v.tick>p.enrol&&v.change.newMove);
        const common=r.encounters.filter(e=>e.epoch===epoch&&e.tick>start&&e.tick<=endEra&&
            [e.a,e.b].every(id=>visits.some(v=>v.user===id&&v.tick<e.tick))&&within(e,p));
        const continuity=visits.filter(v=>v.episode!==p.a&&v.episode!==p.b);
        add('Locations',{...base,start,enrol,endEra,x:p.x,y:p.y,a:p.a,b:p.b,
            members:o.identities.size,makers:o.ids.length,allDead:o.dead,
            guests:cohort.length,visits:visits.length,guestsInside:loc.events.length,moverVisits:sum(visits,v=>v.change.wasMover),
            newGuests:sum(cohort,id=>!originalGuests.includes(id)),births:born.length,
            moves:count(visits.filter(v=>v.change.newMove),v=>material(v)+'/'+v.revision),
            otherEpisodes:count(continuity,v=>v.episode),
            sharedMaterial:count(continuity.filter(v=>v.change.overlap),v=>v.episode),
            linked:count(continuity.filter(v=>v.change.continuous),v=>v.episode),
            noMaterial:count(continuity.filter(v=>!v.change.overlap),v=>v.episode),
            nextPlacementUse:firstAfter?.tick??0,joins:joins.length,repairs:repairs.length,
            afterDeath:retired.length,usedRepair:used.length,originalLink:sum(used,v=>v.change.originalLink),
            otherStock:sum(visits,v=>v.change.different),replaced:replaced.length,firstRenewed:renewed?.tick??0,
            returns:sum(loc.events,e=>e.back),residents:loc.residents,generations:loc.generations,
            direct:loc.parent,descent:loc.descendant,quiet:quiet.length,empty:empty.length,
            reoccupied:sum(empty,g=>g.next>0),longest:Math.max(0,...gaps.map(g=>g.length)),
            terminal:empty.at(-1)?.next===0?empty.at(-1).length:0,
            better,tight,equalInput,cleanScreen:p.confirmed,ready,gap30:gapFree(480),gap60:gapFree(960),gap120:gapFree(1920),
            candidate:+(type==='pair'&&p.confirmed&&gapFree(960)&&better===2&&tight===2&&equalInput),events:common.length});
        if(p.b||replaced.length||seed===71009&&social===1&&type==='camera'){
            const ids=new Set([p.a,p.b].filter(Boolean));
            for(const v of visits){
                if(v.change.replacement||(p.b&&v.change.after&&v.change.repair)||
                   (p.b&&seed===71012&&[256,348].includes(v.episode)))ids.add(v.episode);
            }
            for(const id of ids)evidence(r,base,r.lookup.get(id),add);
            for(const v of replaced)add('Replacements',{...base,original:p.a,episode:v.episode,tick:v.tick,
                frond:v.frond,born:v.born,revision:v.revision,placed:v.placed,maker:v.maker,user:v.user,
                distance:distance(r.lookup.get(p.a),r.lookup.get(v.episode))});
            for(const t of repairs)if(visits.some(v=>v.placed===t.tick&&v.frond===t.p&&v.change.repair))
                add('Repairs',{...base,...t,death:r.life[t.maker].death,wasGuest:+visits.some(v=>v.user===t.maker&&v.tick<t.tick)});
        }
        if(p.b){
            const {a,b,end,lines,users,makers,both,returnsA,returnsB,spanA,spanB,confirmed}=p;
            add('Pairs',{...base,a,b,start,end,enrol,lines,users,makers,both,returnsA,returnsB,spanA,spanB,
                distance:p.distance,cleanScreen:confirmed,allDead:o.dead,credited:visits.length,interactions:common.length});
            for(const e of common){
                const earlier=id=>visits.filter(v=>v.user===id&&v.tick<e.tick).map(v=>v.episode);
                const both=earlier(e.a).filter(id=>earlier(e.b).includes(id));
                add('Meetings',{...base,...e,commonEpisode:both.at(-1)??0,
                    sameLine:+(r.life[e.a].root===r.life[e.b].root)});
            }
            for(const v of stays)add('Presence',{...base,id:v.id,gen:r.life[v.id].gen,root:r.life[v.id].root,
                parent:r.life[v.id].parent,entry:r.life[v.id].entry,death:r.life[v.id].death,from:v.from,to:v.to,away:v.away});
            for(const v of visits){
                const event=loc.events.find(z=>z.v===v);
                add('Use',{...base,tick:v.tick,start:v.start,episode:v.episode,frond:v.frond,born:v.born,
                    revision:v.revision,placed:v.placed,maker:v.maker,death:r.life[v.maker].death,user:v.user,
                    gen:v.gen,line:v.line,parent:r.life[v.user].parent,moverGen:r.life[v.maker].gen,
                    descendant:+laterLink(r.life,v.user,v.maker),previous:v.previous,away:v.away,
                    returned:+returned(v),inside:+!!event,priorLocal:event?.prev??0,far:event?.away??0,
                    localReturn:event?.back??0,present:event?.ticks??0,...v.change});
            }
        }
    }
}
module.exports={follow,vacancy,activity,residency};
