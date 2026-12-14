'use strict';
// The 9.6 census identifies a physical piece by number and birth tick.
// A connection can outlive a placement revision on either end.
const assert=require('node:assert/strict');
const material=p=>p.frond+'/'+p.born;
const end=(a,n,born)=>a.frond===n&&a.born===born;
const bonded=(a,b)=>[a.l1,a.l2,a.l3].includes(b.frond);
const matches=(j,a,b)=>end(a,j.p,j.bp)&&end(b,j.q,j.bq);

function edges(group){
    const parts=group.piecesAtStart;
    assert(group.pieces>=3&&parts.length===group.pieces);
    const byNumber=new Map(parts.map(p=>[p.frond,p]));
    assert.equal(byNumber.size,parts.length);
    const pairs=[];
    for(const p of parts){
        assert(p.episode===group.episode&&p.frond>0&&p.born>0&&p.born<=group.begin);
        assert(p.revision===0?p.maker===0&&p.placed===0:
            p.revision>0&&p.maker>0&&p.placed>=p.born&&p.placed<=group.begin);
        const links=[p.l1,p.l2,p.l3].filter(n=>n!==0);
        assert(links.length&&new Set(links).size===links.length);
        for(const n of links){
            const q=byNumber.get(n);
            assert(q&&q!==p&&bonded(q,p),'missing reciprocal link');
            if(n>p.frond)pairs.push([p,q]);
        }
    }
    const seen=new Set([parts[0]]);
    for(const p of seen)for(const n of [p.l1,p.l2,p.l3])if(n)seen.add(byNumber.get(n));
    assert.equal(seen.size,parts.length,'disconnected group');
    return pairs;
}

// Include every original placement and the last join of each standing
// edge. The first builder on a piece need not have made that join.
function contributors(site,groups,joins){
    assert.deepEqual(groups.map(g=>g.episode),[site.a,site.b].filter(Boolean));
    const makers=new Set();
    for(const g of groups){
        assert(g.epoch===site.epoch&&g.begin<=site.start&&site.start<=g.end);
        for(const p of g.piecesAtStart)if(p.maker)makers.add(p.maker);
        for(const [a,b] of edges(g)){
            const latest=joins.findLast(j=>j.tick<=site.start&&(matches(j,a,b)||matches(j,b,a)));
            assert(latest&&latest.epoch===site.epoch&&latest.maker>0&&latest.tick>=Math.max(a.born,b.born)&&
                latest.tick<=g.begin,'missing original join');
            makers.add(latest.maker);
        }
    }
    assert.equal(makers.size,site.makers);
    assert.equal(new Set(groups.flatMap(g=>g.piecesAtStart.map(material))).size,site.members);
    return [...makers];
}

function guest(g,v){
    return v.epoch===g.epoch&&v.episode===g.episode&&g.begin<v.start&&v.start<=v.tick&&v.tick<=g.end&&
        v.user>0&&v.user!==v.maker&&v.maker>0&&g.piecesAtStart.some(p=>end(p,v.frond,v.born)&&
            p.revision===v.revision&&p.placed===v.placed&&p.maker===v.maker);
}

// The later guest must use the episode opened by this release. A later
// group at the same coordinates can have the same piece and revision.
function fresh(g,j,v){
    if(!guest(g,v)||g.begin!==j.tick||j.tick!==v.placed||j.epoch!==v.epoch||
       j.maker!==v.maker||j.p!==v.frond||j.bp!==v.born||j.rp!==v.revision)return false;
    const p=g.piecesAtStart.find(t=>t.frond===j.p);
    const q=g.piecesAtStart.find(t=>end(t,j.q,j.bq)&&t.revision===j.rq);
    return !!q&&bonded(p,q)&&bonded(q,p)&&p.x===j.x&&p.y===j.y&&q.x===j.qx&&q.y===j.qy;
}

module.exports={material,edges,matches,contributors,guest,fresh};
