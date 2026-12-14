'use strict';
// Synthetic receipts only. The positive case checks that the evidence
// conditions are satisfiable. It represents no simulated sea.
const assert=require('node:assert/strict');
const {missing,lineage}=require('./Evidence.cjs');

function fixture(){
    const epoch=1,run='fixture',site={epoch,site:1,a:1,b:0,x:20,y:20,start:32,enrol:32,endEra:100,
        makers:2,members:3,allDead:49};
    const person=(id,parent,root,gen,entry,death)=>({id,epoch,parent,root,gen,entry,death});
    const life=[null,person(1,0,1,1,0,42),person(2,0,2,1,0,49),person(3,0,3,1,0,0),
        person(4,3,3,2,25,0),person(5,4,3,3,50,0),person(6,0,6,1,0,0)];
    const piece=(frond,links,maker=0,revision=0,placed=0)=>({
        frond,born:10,revision,maker,placed,x:10*frond,y:20,l1:links[0],l2:links[1]??0,l3:links[2]??0});
    const group=(episode,begin,end,...parts)=>({epoch,episode,begin,end,pieces:parts.length,
        piecesAtStart:parts.map(p=>({...p,episode}))});
    const original=[group(1,18,40,piece(1,[2,3],1,2,18),piece(2,[1]),piece(3,[1]))];
    const absent=group(2,55,69,piece(2,[3]),piece(3,[2,4],4,1,55),piece(4,[3]));
    const later=group(3,70,90,piece(1,[2],5,3,70),piece(2,[1,3]),piece(3,[2,4],4,1,55),piece(4,[3]));
    const work={epoch,tick:70,grab:58,maker:5,p:1,bp:10,rp:3,q:2,bq:10,rq:0,x:10,y:20,qx:20,qy:20,
        repair:1,restored:1,distance:14,effort:.1};
    // Maker #2 has a surviving link and no remaining placement.
    const joins=[{epoch,tick:15,maker:2,p:1,bp:10,q:2,bq:10},
        {epoch,tick:18,maker:1,p:1,bp:10,q:3,bq:10},work];
    const prior={epoch,episode:1,user:3,maker:1,frond:1,born:10,revision:2,placed:18,x:10,y:20,
        start:24,tick:32,saved:.056,valid:1};
    const use={...prior,episode:3,user:6,maker:5,revision:3,placed:70,start:74,tick:80,saved:.06};
    const t={site,run,original,joins,life,prior,absent,work,later,use,cursor:80};
    const scope={run,epoch,site:site.site};
    const control={...scope,episode:3,user:6,start:74,tick:80,frond:1,born:10,revision:3,placed:70,matched:true,saved:0};
    const proof={
        coverage:{...scope,complete:true,ranges:[[15,54],[55,80]]},
        release:{...scope,tick:70,actor:5,frond:1,born:10,revision:3,causes:['grip']},
        loss:{...scope,episode:2,original:1,frond:1,born:10,revision:2,user:3,start:55,tick:57,
            opportunities:1,matched:true,intact:.06,observed:0},
        passive:{...control,kind:'no work'},disabled:{...control,kind:'effect off'}
    };
    return {t,proof};
}

const {t,proof}=fixture();
assert.deepEqual(missing(t,proof),[]);
assert.deepEqual(lineage(t.life,5,1),[5,4,3]);
assert.equal(missing(t).length,5);
let negatives=0;
function reject(name,change){
    const {t,proof}=fixture();
    change(t,proof);
    assert(missing(t,proof).length>0,name);
    negatives++;
}
for(const key of ['original','prior','life','joins','absent','work','later','use','cursor'])
    reject(key,t=>delete t[key]);
for(const key of Object.keys(proof))reject(key,(_,p)=>delete p[key]);
reject('unqualified original use',t=>t.prior.saved=.05599);
reject('no death for original mover',t=>t.life[1].death=0);
reject('link attributed after death',t=>{t.life[2].death=14;t.site.allDead=42;});
reject('link maker still alive',t=>{t.life[2].death=70;t.site.allDead=70;});
reject('original maker died during pull',t=>{t.life[2].death=61;t.site.allDead=61;});
reject('guess at generation',t=>delete t.life[4]);
reject('different era',t=>t.life[4].epoch++);
reject('inflated generation',t=>t.life[5].gen++);
reject('no later generation',t=>Object.assign(t.life[5],{parent:0,root:5,gen:1,entry:0}));
reject('release on death',t=>t.life[5].death=70);
reject('no release record',t=>t.joins.pop());
reject('subthreshold movement',t=>t.work.distance=9.99);
reject('link made again before use',t=>t.joins.push({...t.work,tick:76}));
reject('no actual break',t=>t.work.restored=0);
reject('incomplete outage',t=>t.absent.end--);
reject('old episode',t=>t.later.begin++);
reject('reused slot',t=>t.later.piecesAtStart[0].born++);
reject('revised partner',t=>Object.assign(t.later.piecesAtStart[1],{revision:1,placed:70,maker:4}));
reject('shifted placement',t=>t.later.piecesAtStart[0].x++);
reject('self use',t=>t.use.user=5);
reject('guest from another era',t=>t.use.epoch++);
reject('credit carried across episodes',t=>t.use.start=70);
reject('stale guest',t=>t.later.end=79);
reject('before threshold',t=>t.cursor--);
reject('subthreshold',t=>t.use.saved=.05599);
reject('missing time',(_,p)=>p.coverage.ranges[1][0]++);
reject('clipped start',(_,p)=>p.coverage.ranges[0][0]=25);
reject('clipped end',(_,p)=>p.coverage.ranges[1][1]--);
reject('history overflow',(_,p)=>p.coverage.complete=false);
reject('unknown release',(_,p)=>p.release.causes=[]);
reject('simultaneous age limit',(_,p)=>p.release.causes.push('age'));
reject('no opportunity',(_,p)=>p.loss.opportunities=0);
reject('missing witness',(_,p)=>delete p.loss.user);
reject('worker created the gap',(_,p)=>p.loss.user=5);
reject('gap during final pull',(_,p)=>p.loss.tick=58);
reject('another original placement',(_,p)=>p.loss.revision++);
reject('no earlier function',(_,p)=>p.loss.intact=0);
reject('surviving service',(_,p)=>p.loss.observed=.06);
reject('loss after work',(_,p)=>p.loss.tick=71);
reject('other site',(_,p)=>p.loss.site++);
reject('diverged control',(_,p)=>p.passive.run='other');
reject('passive use',(t,p)=>{t.use.saved=.12;p.passive.saved=.056;});
reject('unmatched inputs',(_,p)=>p.disabled.matched=false);
reject('other guest',(_,p)=>p.disabled.user++);
reject('other placement',(_,p)=>p.disabled.revision--);
reject('insufficient incremental saving',(_,p)=>p.disabled.saved=.005);
// Malformed graphs are archive errors. Refuse to calculate a result.
const broken=fixture(),incomplete=fixture();
broken.t.later.piecesAtStart[1].l1=0;
incomplete.t.joins.shift();
assert.throws(()=>missing(broken.t,broken.proof),/missing reciprocal link/);
assert.throws(()=>missing(incomplete.t,incomplete.proof),/missing original join/);
console.log('PASS synthetic shade receipts,',negatives,'negative cases and two malformed histories.');
