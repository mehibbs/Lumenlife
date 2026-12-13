'use strict';
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict');
const archive=path.resolve(__dirname,'../../Notes/Data');
function read(file){
    const [line,...rows]=fs.readFileSync(file,'utf8').trimEnd().split(/\r?\n/);
    const fields=line.split(',');
    return rows.map(s=>{
        const x=s.split(','), row={};
        assert.equal(x.length,fields.length,file);
        for(let i=0;i<x.length;i++){
            assert(x[i].length,file);
            row[fields[i]]=Number.isFinite(+x[i])?+x[i]:x[i];
        }
        return row;
    });
}
function write(name,rows){
    assert(rows.length,name);
    const fields=Object.keys(rows[0]);
    fs.mkdirSync('Summary',{recursive:true});
    const data=rows.map(r=>fields.map(f=>{
        const v=r[f];
        if(typeof v==='string'){assert(v&&!/[,\n\r]/.test(v));return v;}
        assert(Number.isFinite(v),name+' '+f);
        return +v.toFixed(8);
    }).join(','));
    fs.writeFileSync('Summary/'+name+'.csv',[fields.join(','),...data,''].join('\n'));
}
const sum=(arr,f=x=>x)=>arr.reduce((n,x)=>n+Number(f(x)),0);
const unique=(arr,f=x=>x)=>[...new Set(arr.map(f))];
const count=(arr,f)=>unique(arr,f).length;
const span=a=>a.length?a.at(-1).tick-a[0].tick:0;
const distance=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y);
const natural=read(archive+'/9.0/Field/Field.csv');
const historical=table=>['Survey','Repeat'].flatMap(c=>read(archive+'/Homes/'+c+'/'+table+'.csv'));
const worlds=historical('Seas'),past=historical('Pairs'),guests=historical('PairVisits');
const finn=read(archive+'/Horizons/Finn.csv'), exchanges=read(archive+'/Horizons/NeighbourTotals.csv');
assert.equal(sum(exchanges,r=>r.n),22810);
assert.equal(sum(exchanges.filter(r=>r.group==='same'),r=>r.n),1214);
assert.equal(sum(exchanges.filter(r=>r.group==='same'),r=>r.lines),208);

const returned=v=>v.previous>0&&v.away>v.previous&&v.tick>v.away&&v.tick-v.previous>96;
function check(row,expected,fields){
    assert(expected);
    for(const f of fields.split(' '))assert.equal(row[f],expected[f],f+' '+JSON.stringify(expected));
}
function screen(v){
    for(let k=1;k<v.length;k++){
        const a=v.slice(0,k+1);
        if(span(a)>=480&&count(a,x=>x.user)>=2&&a.some(returned))return a[k].tick;
    }
    return 0;
}
function pairs(episodes,strict){
    const found=[];
    for(let i=0;i<episodes.length;i++)for(const b of episodes.slice(i+1)){
        const a=episodes[i],start=Math.max(a.begin,b.begin),end=Math.min(a.end,b.end);
        if(a.epoch!==b.epoch||distance(a,b)>144||end-start<960)continue;
        const during=e=>e.use.filter(v=>v.tick>=start&&v.tick<=end&&(!strict||v.valid));
        const av=during(a),bv=during(b);
        if(span(av)<480||span(bv)<480||count([...av,...bv],v=>v.line)<2)continue;
        const inside=[...av,...bv].sort((x,y)=>x.tick-y.tick);
        const qualifies=v=>v.find(x=>x.tick>=v[0].tick+480).tick;
        const enrol=Math.max(start+960,strict?a.strict:a.pass,strict?b.strict:b.pass,
            qualifies(av),qualifies(bv),inside.find(v=>v.line!==inside[0].line).tick);
        // The Homes screen allows a return outside the common interval.
        // Start comparisons only when the evidence is available, even if
        // one structure has already changed by that time.
        assert(enrol<=Math.max(a.end,b.end));
        const back=v=>sum(v,x=>returned(x)&&x.previous>=start);
        found.push({a:a.episode,b:b.episode,epoch:a.epoch,start,end,enrol,
            x:(a.x+b.x)/2,y:(a.y+b.y)/2,distance:distance(a,b),lines:count(inside,v=>v.line),
            users:count(inside,v=>v.user),makers:count(inside,v=>v.maker),
            both:unique(av,v=>v.user).filter(id=>bv.some(v=>v.user===id)).length,
            returnsA:back(av),returnsB:back(bv),spanA:span(av)/16,spanB:span(bv)/16});
    }
    return found;
}
function census(seed,social,arm){
    const tag=[seed,social,arm].join('-'),get=file=>read(file+'-'+tag+'.csv');
    const states=get('world'),w=states.at(-1),life=[null,...get('people')],visits=get('visits');
    const groups=get('groups'),members=get('members'),joins=get('joins'),clean=get('clean');
    const camera=get('camera'),credit=get('credit');
    assert.deepEqual(states.map(x=>x.tick),[1920,9600,11520,28800]);
    check(w,{seed,social,arm},'seed social arm');
    if(arm==='usual')for(const r of states){
        check(r,natural.find(v=>v.seed===seed&&v.social===social&&v.tick===r.tick),
            'hash tideHash socialHash epoch births deaths population firstSite uses shared returns');
    }
    assert.equal(life.length-1,w.births+30*w.epoch);
    assert.equal(w.deaths,sum(life.slice(1),u=>u.death>0));
    for(const [i,u] of life.entries())if(i){
        assert.equal(u.id,i);
        const p=life[u.parent];
        assert(!p?u.root===i&&u.gen===1:p.id<i&&p.root===u.root&&p.epoch===u.epoch&&u.gen===p.gen+1);
    }
    assert.equal(groups.length,w.episodes);assert.equal(visits.length,w.uses);
    assert.equal(joins.length,w.joins);assert.equal(sum(joins,r=>r.repair),w.repairs);
    assert.equal(clean.length,visits.length);assert.equal(sum(clean,r=>r.valid),w.cleanUses);
    const lookup=new Map(groups.map(g=>[g.episode,{...g,use:[],piecesAtStart:[]}]));
    for(const p of members)lookup.get(p.episode).piecesAtStart.push(p);
    for(const [i,v] of visits.entries()){
        const u=life[v.user],m=life[v.maker],c=clean[i];
        check(v,c,'tick user frond');
        assert.equal(v.guest,+(m.epoch===v.epoch&&v.user!==v.maker));
        assert(u.epoch===v.epoch&&u.entry<=v.tick&&(!u.death||u.death>=v.tick));
        assert(m.entry<=v.placed&&v.placed<v.tick&&(!m.death||m.death>=v.placed));
        v.line=u.root;v.valid=c.valid;v.gen=u.gen;v.start=c.start;
        if(v.episode){
            const g=lookup.get(v.episode);
            assert(v.guest&&g.epoch===v.epoch&&v.tick>g.begin&&v.tick<=g.end);
            const p=g.piecesAtStart.find(p=>p.frond===v.frond);
            check(v,p,'born revision maker placed');
            if(v.valid)assert(c.start>g.begin&&c.saved>=.056-1e-8);
            g.use.push(v);
        }
    }
    const shelters=[...lookup.values()];
    for(const g of shelters){
        assert.equal(g.visits,g.use.length);assert.equal(g.pieces,g.piecesAtStart.length);
        g.pass=screen(g.use);
        // Keep the previous threshold event for the six-second exclusion.
        // Both credits must be clean, including the departure's origin.
        const valid=g.use.filter(v=>v.valid);
        g.strict=screen(valid.map(v=>({...v,previous:valid.some(u=>u.user===v.user&&u.tick===v.previous)?v.previous:0})));
        if(g.strict)assert(g.pass);
    }
    const homes=shelters.filter(g=>g.pass),leads=pairs(homes,false);
    const firm=pairs(homes.filter(g=>g.strict),true);
    const edges=new Set(),localEdges=new Set();
    for(const r of joins){
        assert(r.distance>=10&&r.effort>0&&r.grab<=r.tick&&life[r.maker].epoch===r.epoch);
        const edge=[r.p+'/'+r.bp,r.q+'/'+r.bq].sort().join('-');
        r.rebind=+edges.has(edge);
        r.restored=+localEdges.has(r.epoch+'/'+edge);
        edges.add(edge);localEdges.add(r.epoch+'/'+edge);
    }
    const active=credit.filter(v=>v.maker&&v.foreignTick&&v.foreignTick>=v.joined&&v.paid>=.056);
    const mixed=active.filter(v=>v.makerEra!==v.epoch||life[v.user].epoch!==v.epoch);
    const where=camera.find(r=>r.raw);
    if(w.firstSite){
        assert.equal(w.firstSite,where.tick);
        assert.equal(count(active,v=>v.maker),where.rawMakers);
        assert.equal(count(active,v=>v.user),where.rawUsers);
    }else assert(!where);
    const stats={...w,crossEra:sum(visits,v=>v.maker!==v.user&&!v.guest),mixed:mixed.length,
        stableVisits:sum(shelters,g=>g.visits),cleanGuests:sum(shelters,g=>sum(g.use,v=>v.valid)),
        shelters:sum(shelters,g=>g.use.some(v=>v.valid)),returning:sum(shelters,g=>g.use.some(returned)),
        homes:homes.length,strictHomes:sum(homes,g=>g.strict>0),settlements:leads.length,strictPairs:firm.length,
        restored:sum(joins,r=>r.repair&&r.restored),priorEdge:sum(joins,r=>r.repair&&r.rebind&&!r.restored),
        multiMover:sum(homes,g=>count(g.use,v=>v.maker)>1)};
    if(!social){
        check(stats,worlds.find(x=>x.seed===seed&&x.arm===arm),
            'tick hash tideHash epoch births deaths population firstSite siteEra placements uses shared returns repairs episodes empty bodyTicks crossEra returning homes settlements');
        const old=past.filter(x=>x.seed===seed&&x.arm===arm);
        assert.equal(leads.length,old.length);
        for(const p of leads){
            const ref=old.find(x=>x.a===p.a&&x.b===p.b);
            check(p,ref,'a b epoch start end lines users makers returnsA returnsB spanA spanB');
            for(const ep of [p.a,p.b]){
                const rows=guests.filter(x=>x.pair===ref.pair&&x.episode===ep),seen=lookup.get(ep).use;
                assert.equal(seen.length,rows.length);
                seen.forEach((v,i)=>check(v,rows[i],'tick user maker frond born revision placed previous away'));
            }
        }
    }
    if(arm==='noGrip')assert(!w.placements&&!w.shared&&!w.firstSite&&!w.episodes);
    const sites=[];
    if(w.firstSite)sites.push({type:'camera',epoch:w.siteEra,start:w.firstSite,enrol:w.firstSite,x:w.x,y:w.y,a:credit[0].episode,b:0});
    const first=homes.filter(g=>g.strict).sort((a,b)=>a.strict-b.strict||a.episode-b.episode)[0];
    if(first)sites.push({type:'first',epoch:first.epoch,start:first.strict,enrol:first.strict,x:first.x,y:first.y,a:first.episode,b:0});
    for(const p of leads)sites.push({type:'pair',...p});
    for(const [i,p] of sites.entries()){
        p.site=i+1;
        const strictPair=firm.find(q=>q.a===p.a&&q.b===p.b);
        p.confirmed=p.b?+!!strictPair:+(p.type==='first');
        if(strictPair)p.enrol=strictPair.enrol;
        p.endEra=(life.find(u=>u&&u.epoch>p.epoch)?.entry??28801)-1;
    }
    const trials=[];
    // One single-link repair per ten-minute block, with 30 s of follow-up.
    const byTick=new Map();
    for(const r of joins)byTick.set(r.tick,(byTick.get(r.tick)||0)+1);
    for(let block=0;block<3;block++){
        const r=joins.find(r=>r.repair&&byTick.get(r.tick)===1&&r.grab>9600*block&&r.tick+480<=9600*(block+1));
        if(r)trials.push({...r,block});
    }
    const encounters=arm==='usual'?get('encounters'):[];
    if(seed===71003&&!social&&arm==='usual'){
        const events=encounters.filter(x=>x.tick>=9449&&x.tick<=12584&&[x.a,x.b].sort().join('/')==='105/112');
        assert.equal(events.length,4);
        events.forEach((v,i)=>check(v,finn[i],'tick epoch kind a b credit'));
    }
    if(seed===71009&&social&&arm==='usual'){
        check(where,{tick:7417,founding:6321,rawMakers:3,localMakers:2,rawAge:3383,age:1096},'tick founding rawMakers localMakers rawAge age');
        assert(mixed.some(v=>v.maker===42&&v.frond===122&&v.user===77&&v.foreignTick===7396));
    }
    return {stats,life,visits,lookup,shelters,joins,camera,credit,sites,trials,encounters};
}
function select(r){
    const {seed,social}=r.stats;
    const lines=[r.sites.length,...r.sites.map(p=>[p.site,p.epoch,p.start,p.enrol,p.x,p.y].join(' ')),
        r.trials.length,...r.trials.map(t=>[t.block,t.grab,t.tick,t.maker,t.p,t.q].join(' '))];
    fs.writeFileSync('enrol-'+seed+'-'+social+'.txt',lines.join('\n')+'\n');
}
module.exports={census,select,read,write,sum,unique,count,span,distance,returned,check};
