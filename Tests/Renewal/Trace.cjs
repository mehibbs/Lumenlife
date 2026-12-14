'use strict';
// Read an existing Continuity9 smoke census. The summary alone cannot
// establish the family lines or the group standing before a rejoin.
const assert=require('node:assert/strict');
const path=require('node:path');
const {census,read,check,distance}=require('../Continuity9/Census.cjs');
const {edges,matches,contributors}=require('./Records.cjs');
const {lineage,structural,missing}=require('./Evidence.cjs');
const archive=path.resolve(__dirname,'../../Notes/Data/9.6/Continuity');
const sites=read(path.join(archive,'Locations.csv'));
const seas=read(path.join(archive,'Seas.csv'));
const copies=read(path.join(archive,'SamePlace.csv'));
const seeds=[71003,71009,71012,71013,71028];

function trace(seed,social){
    const r=census(seed,social,'usual');
    const {life,joins,lookup,stats}=r;
    const world=x=>x.seed===seed&&x.social===social;
    check(stats,seas.find(x=>world(x)&&x.arm==='usual'),'hash tideHash socialHash tick placements joins cleanUses');
    const run=[seed,social,stats.hash,stats.tideHash,stats.socialHash].join('/');
    const receipts=read('clean-'+seed+'-'+social+'-usual.csv');
    // Census checked every receipt against its visit, including the
    // beginning of exposure and the membership through the threshold.
    r.visits.forEach((v,i)=>{v.saved=receipts[i].saved;});
    assert.equal(r.sites.length,sites.filter(world).length);
    const leads=new Set();
    for(const p of r.sites){
        const site=sites.find(x=>world(x)&&x.site===p.site);
        check(site,p,'type a b epoch start enrol endEra');
        // The public summary serializes midpoints to eight decimals.
        for(const f of ['x','y'])assert.equal(site[f],+p[f].toFixed(8));
        if(!site.allDead)continue;
        const original=[p.a,p.b].filter(Boolean).map(id=>lookup.get(id));
        const old=original.flatMap(g=>edges(g).map(([a,b])=>({a,b,g})));
        for(const work of joins){
            if(work.epoch!==site.epoch||!work.repair||!work.restored||work.tick<=Math.max(site.enrol,site.allDead)||
               work.tick>site.endEra||distance(site,work)>96||distance(site,{x:work.qx,y:work.qy})>96)continue;
            const edge=old.find(({a,b})=>matches(work,a,b)||matches(work,b,a));
            if(!edge)continue;
            const use=r.visits.find(v=>v.epoch===p.epoch&&v.episode&&v.valid&&v.frond===work.p&&
                v.born===work.bp&&v.revision===work.rp&&v.placed===work.tick&&v.maker===work.maker);
            if(!use)continue;
            const later=lookup.get(use.episode);
            const early=edge.g.use.filter(v=>v.valid&&v.tick<=site.enrol&&v.frond===work.p&&v.born===work.bp);
            const prior=early.at(-1);
            const absent=r.shelters.find(g=>g.epoch===p.epoch&&g.end===work.tick-1&&
                g.piecesAtStart.some(x=>x.frond===work.q&&x.born===work.bq));
            const t={site,run,original,life,joins,prior,absent,work,later,use,cursor:use.tick};
            if(!structural(t))continue;
            const holes=missing(t);
            assert(holes.length,'a structural observation alone cannot establish restoration');
            // One payment can witness several connections or study disks.
            const placement=[p.epoch,work.p,work.bp,work.rp,work.tick].join('/');
            if(leads.has(placement))continue;
            leads.add(placement);
            const makers=contributors(site,original,joins);
            const line=lineage(life,work.maker,p.epoch),guest=lineage(life,use.user,p.epoch);
            const other=absent.piecesAtStart.filter(x=>x.placed===absent.begin).map(x=>x.maker);
            const previous=r.visits.findLast(v=>v.valid&&v.epoch===p.epoch&&v.episode&&v.tick<work.tick&&
                v.frond===work.p&&v.born===work.bp&&distance(v,site)<=96);
            const copy=copies.find(c=>world(c)&&c.site===p.site&&c.epoch===p.epoch&&c.mode===0);
            console.log('Sea',seed,social?'social':'ordinary','site',p.site,'original',edge.g.episode,
                'makers/deaths',makers.map(id=>id+'/'+life[id].death).join(', '),'first guest',early[0].user,'at',early[0].tick);
            console.log('Last local guest before rejoin',previous.user,'at',previous.tick,'revision',previous.revision,
                'same-place traffic copies end at',copy.end);
            console.log('Before release',absent.episode,'from',absent.begin,'through',absent.end,
                'pieces',absent.piecesAtStart.map(x=>x.frond).join(','),'latest movers',other.join(','),
                'children of worker',other.filter(id=>life[id].parent===work.maker).join(','));
            console.log('Worker',work.maker,'generation',line.length,'descends from',makers.filter(id=>line.includes(id)).join(',')||'no original maker',
                'rejoined',work.p,work.q,'at',work.tick,'episode',later.episode,'revision',work.rp);
            console.log('Guest',use.user,'at',use.start,'through',use.tick,'saved',use.saved,'nearest shared ancestor with worker',
                guest.find(id=>line.includes(id))??'none');
            console.log('Missing evidence',holes.join(', '));
        }
    }
    return {leads:leads.size,locations:r.sites.length};
}

assert.equal(process.argv.length,3,'Pass the directory of an existing Continuity9 smoke census.');
const here=process.cwd();
try{
    // census() reads its inputs relative to the current directory.
    process.chdir(process.argv[2]);
    const records=seeds.flatMap(seed=>[0,1].map(social=>trace(seed,social)));
    const leads=records.reduce((n,r)=>n+r.leads,0);
    assert.equal(leads,1);
    console.log('Checked',records.length,'archived histories and',records.reduce((n,r)=>n+r.locations,0),
        'locations. One exact rejoin lead. No confirmed restoration.');
}finally{
    process.chdir(here);
}
