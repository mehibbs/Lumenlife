'use strict';
// A narrow test for one physical case: a worked edge is absent, the
// original two pieces rejoin and a guest uses the new placement.
const {edges,matches,contributors,guest,fresh}=require('./Records.cjs');
const threshold=.056;
const near=(p,q)=>Math.hypot(p.x-q.x,p.y-q.y)<=96;

// Generation is checked back to a founder. Sharing a root does not
// establish descent from a particular maker.
function lineage(life,id,epoch){
    const ids=[];
    while(id>0){
        const u=life[id];
        if(!u||u.id!==id||u.epoch!==epoch||!Number.isInteger(u.entry)||u.entry<0||
           !Number.isInteger(u.death)||u.death!==0&&u.death<=u.entry)return null;
        ids.push(id);
        if(!u.parent)return u.parent===0&&u.gen===1&&u.root===id?ids:null;
        const parent=life[u.parent];
        if(!parent||u.parent>=id||parent.entry>=u.entry||parent.death&&parent.death<=u.entry||
           parent.gen+1!==u.gen||parent.root!==u.root)return null;
        id=u.parent;
    }
    return null;
}
function paid(g,v,life){
    const u=life[v.user];
    return guest(g,v)&&v.valid===1&&Number.isFinite(v.saved)&&v.saved>=threshold&&
        u?.epoch===g.epoch&&u.id===v.user&&u.entry<=v.start&&(u.death===0||u.death>v.tick);
}

// All rows in a trace are from one census. Recheck the episode and
// contributor identities even if the historical location qualified.
function structural(t){
    const {site,original,joins,life,prior,absent,work,later,use,cursor}=t;
    if(!site||!original?.length||!joins?.length||!life||!prior||!absent||!work||!later||!use)return false;
    const g=original.find(o=>o.episode===prior.episode);
    if(!g||!paid(g,prior,life)||prior.tick>site.enrol||!near(site,prior)||prior.frond!==work.p||prior.born!==work.bp||
       !edges(g).some(([a,b])=>matches(work,a,b)||matches(work,b,a)))return false;
    const ids=contributors(site,original,joins);
    const worker=life[work.maker];
    if(!ids.length||!lineage(life,work.maker,site.epoch)||ids.some(id=>!lineage(life,id,site.epoch)||
       !life[id].death||life[id].death>=work.tick||life[id].gen>=worker.gen))return false;
    if(original.some(o=>o.piecesAtStart.some(p=>p.maker&&(p.placed<life[p.maker].entry||p.placed>life[p.maker].death))))return false;
    if(joins.some(j=>j.epoch===site.epoch&&j.tick<=site.start&&ids.includes(j.maker)&&
        (j.tick<life[j.maker].entry||j.tick>life[j.maker].death)))return false;
    if(Math.max(...ids.map(id=>life[id].death))!==site.allDead||site.allDead>=work.grab||worker.entry>work.grab||
       worker.death&&worker.death<=work.tick)return false;
    if(!(site.start<=site.enrol&&site.enrol<work.tick&&work.grab>0&&work.grab<=work.tick&&work.distance>=10&&work.effort>0&&
         work.repair===1&&work.restored===1&&near(site,work)&&near(site,{x:work.qx,y:work.qy})))return false;
    const sameEdge=joins.filter(j=>j.epoch===work.epoch&&j.tick>=work.tick&&j.tick<=use.tick&&
        (j.p===work.p&&j.q===work.q||j.p===work.q&&j.q===work.p));
    if(sameEdge.length!==1||!['tick','maker','p','bp','rp','q','bq','rq'].every(k=>sameEdge[0][k]===work[k]))return false;

    // A surviving partner with no such edge immediately before the
    // release is a physical witness only. It can itself still cast shade.
    edges(absent);
    const q=absent.piecesAtStart.find(x=>x.frond===work.q&&x.born===work.bq&&x.revision===work.rq);
    if(!q||[q.l1,q.l2,q.l3].includes(work.p)||absent.epoch!==site.epoch||
       !(g.end<absent.begin&&absent.begin<=absent.end&&absent.end===work.tick-1))return false;
    edges(later);
    return later.epoch===site.epoch&&new Set([g.episode,absent.episode,later.episode]).size===3&&
        fresh(later,work,use)&&paid(later,use,life)&&use.tick<=cursor&&cursor<=site.endEra;
}

// Optional evidence is deliberately separate from the historical tables.
// Neither an empty interval nor the end of a component measures lost shade.
// The two controls refer to the same guest steps, never whole-site traffic.
function missing(t,proof={}){
    if(!structural(t))return ['incomplete physical history'];
    const {site,prior,work,use,absent}=t;
    const {coverage,release,loss,passive,disabled}=proof;
    const holes=[];
    const scoped=r=>r&&t.run&&r.run===t.run&&r.site===site.site&&r.epoch===site.epoch;
    const ranges=coverage?.ranges;
    if(!scoped(coverage)||coverage.complete!==true||!Array.isArray(ranges)||!ranges.length||
       !ranges.every(([from,to],i)=>Number.isInteger(from)&&Number.isInteger(to)&&from<=to&&
           (i?from===ranges[i-1][1]+1:from<=Math.min(...t.original.map(g=>g.begin))))||
       !(ranges.at(-1)[1]>=use.tick&&ranges.at(-1)[1]<=t.cursor))holes.push('continuous service record');
    if(!scoped(release)||release.tick!==work.tick||release.actor!==work.maker||release.frond!==work.p||
       release.born!==work.bp||release.revision!==work.rp||!Array.isArray(release.causes)||!release.causes.length||
       !release.causes.every(x=>x==='grip'||x==='strain'))holes.push('living release cause');
    // A worker lifting the piece can create the very gap under test.
    // Require an earlier opportunity for somebody else.
    const witness=t.life[loss?.user];
    if(!scoped(loss)||loss.episode!==absent.episode||loss.original!==prior.episode||loss.matched!==true||
       witness?.epoch!==site.epoch||witness.id!==loss.user||loss.user===work.maker||
       !(witness.entry<=loss.start&&(witness.death===0||witness.death>loss.tick))||
       loss.frond!==prior.frond||loss.born!==prior.born||loss.revision!==prior.revision||
       !(loss.start>=absent.begin&&loss.start<=loss.tick&&loss.tick<work.grab&&loss.opportunities>0&&
         Number.isFinite(loss.intact)&&loss.intact>=threshold&&loss.observed===0))holes.push('observed loss');
    function control(r,kind){
        return scoped(r)&&r.kind===kind&&r.matched===true&&r.episode===use.episode&&r.user===use.user&&
            r.start===use.start&&r.tick===use.tick&&r.placed===work.tick&&r.frond===work.p&&
            r.born===work.bp&&r.revision===work.rp&&Number.isFinite(r.saved)&&r.saved>=0&&r.saved<threshold&&
            use.saved-r.saved>=threshold;
    }
    if(!control(passive,'no work'))holes.push('passive survival control');
    if(!control(disabled,'effect off'))holes.push('incremental guest benefit');
    return holes;
}
module.exports={lineage,structural,missing};
