// Raw rows are local to one native run. The archive keeps the three
// selected histories, eligibility counts and every matched charge.
'use strict';
const fs=require('node:fs'),path=require('node:path');
const assert=require('node:assert/strict');
const {rows,write,archive}=require('../WorkingShore/Tables.cjs');
const {classify,direction,vacancy,fixtures,threshold}=require('./Judgement.cjs');
const published=path.join(__dirname,'../../Notes/Data/10.5/Service');
const records=[
    {seed:71003,social:0,anchor:10132,old:27,work:12585,user:148,end:13894,p:118,q:115},
    {seed:71012,social:0,anchor:9853,old:130,work:12687,user:124,end:13216,p:130,q:45},
    {seed:71012,social:1,anchor:19553,old:95,work:0,user:234,end:21946,p:65,q:91}
];
const same=(r,c)=>r.seed===c.seed&&r.social===c.social&&r.epoch===1;
const scope=c=>({seed:c.seed,social:c.social,epoch:1});
const sum=(arr,k)=>arr.reduce((n,r)=>n+r[k],0);
const rounded=x=>+x.toFixed(10);
const count=(a,f)=>a.filter(f).length;
const edges=p=>[p.l1,p.l2,p.l3].filter(Boolean).sort((a,b)=>a-b);
function one(a,f){
    const found=a.filter(f);
    assert.equal(found.length,1,'Expected one record for '+String(f));
    return found[0];
}
function component(states,tick,slot){
    const latest=new Map();
    for(const r of states)if(r.tick<=tick)latest.set(r.piece,r);
    const members=new Set([slot]);
    for(const i of members){
        const piece=latest.get(i);
        assert(piece);
        for(const j of edges(piece)){
            assert(edges(latest.get(j)).includes(i));
            members.add(j);
        }
    }
    return [...members].sort((a,b)=>a-b).map(i=>latest.get(i));
}
function snapshot(c,group,tick){
    return group.map(r=>({...scope(c),tick,piece:r.piece,born:r.born,revision:r.revision,
        maker:r.maker,placed:r.placed,change:r.tick,owner:r.owner,grab:r.grab,
        x:r.x,y:r.y,angle:r.angle,l1:r.l1,l2:r.l2,l3:r.l3}));
}
function firstCross(data){
    const perActor=new Map();
    let maximum=0,who=0,at=0,starts=0;
    for(const r of data){
        let v=perActor.get(r.id);
        // Allow any intervening winner up to a gap of 16 ticks. This
        // gives the restored exposure an upper bound on each episode.
        if(!r.intact)continue;
        if(!v||r.tick-v.tick>16){v={amount:0};starts++;}
        v.tick=r.tick;v.amount+=r.intact;perActor.set(r.id,v);
        if(v.amount>maximum){maximum=v.amount;who=r.id;}
        if(!at&&v.amount>=threshold)at=r.tick;
    }
    return {starts,maximum:rounded(maximum),who,at};
}
function coverage(c,data,first,last,phase){
    const events=data.filter(r=>r.p===c.old&&r.tick>=first&&r.tick<=last);
    const people=Map.groupBy(events,r=>r.id);
    const all=firstCross(events),external=firstCross(events.filter(r=>r.id!==(c.seed===71003?105:98)));
    const summary={...scope(c),phase,first,last,ticks:last-first+1,people:people.size,
        inside:sum(events,'inside'),nearby:sum(events,'nearby'),exposed:count(events,r=>r.intact>0),
        paid:count(events,r=>r.credit>0),observed:rounded(sum(events,'credit')),...all,
        outsideMax:external.maximum,outsideWho:external.who};
    const details=[];
    for(const [id,group] of people){
        const credit=firstCross(group);
        const get=k=>rounded(sum(group,k));
        details.push({...scope(c),phase,id,first:group[0].tick,last:group.at(-1).tick,
            samples:group.length,inside:get('inside'),nearby:get('nearby'),raw:get('observed'),credit:get('credit'),
            potential:get('intact'),added:get('added'),starts:credit.starts,highest:credit.maximum,reached:credit.at});
    }
    return {summary,details};
}
function caseRecords(c,raw,output){
    const read=k=>raw[k].filter(r=>same(r,c));
    const states=read('Pieces'),contacts=read('Edges'),allMoves=read('Moves'),life=read('Life');
    const visits=read('Visits'),old=one(visits,r=>r.tick===c.anchor&&r.p===c.old);
    const receipt=one(visits,r=>r.tick===c.end&&r.id===c.user&&r.p===c.p);
    const selected=c.social?[c.anchor,19592,21713,21885,21886,21888,c.end]:
        c.seed===71003?[c.anchor,c.work-1,c.work,c.end]:
        [c.anchor,10462,10992,11773,11841,11994,11995,12248,12507,12508,12686,12687,c.end];
    const relevant=new Set([c.old,c.p,c.q]);
    for(const t of selected){
        const group=component(states,t,c.social?c.old:c.q);
        for(const b of group)relevant.add(b.piece);
        output.Groups.push(...snapshot(c,group,t));
    }
    const people=new Set([c.user,old.id]);
    for(const r of contacts)if(relevant.has(r.p)||relevant.has(r.q)){
        output.Connections.push(r);
        if(r.id)people.add(r.id);
    }
    for(const r of allMoves)if(relevant.has(r.p)&&r.placed){
        output.Work.push(r);people.add(r.id);
    }
    for(const r of visits)if(relevant.has(r.p)&&r.tick>=Math.min(old.first,c.anchor)){
        const group=component(states,r.tick,r.p);
        const stable=group.length>=3&&group.every(v=>!v.owner&&v.tick<r.first);
        output.Visits.push({...r,members:group.length,stable:+stable});
        people.add(r.id);people.add(r.maker);
    }
    for(const r of [old,receipt]){
        const g=component(states,r.tick,r.p);
        assert(g.length>=3&&g.every(p=>!p.owner&&p.tick<r.first)&&r.saved>=threshold&&r.id!==r.maker);
    }
    for(const r of read('Probes'))if(r.tick>=receipt.first)output.Steps.push(r);
    if(!c.social){
        const windows=c.seed===71003?[[10133,12584,1]]:
            [[9854,10463,1],[10464,11841,2],[11842,11995,3],[11996,12248,4],[12249,12508,5],[12509,12686,6]];
        for(const [from,through,phase] of windows){
            const {summary,details}=coverage(c,read('Opportunities'),from,through,phase);
            output.Coverage.push(summary);output.Visitors.push(...details);
            for(const r of details)people.add(r.id);
        }
        if(c.seed===71012)output.Gap.push(...read('Opportunities').filter(r=>r.p===130&&r.tick>=11996));
    }else{
        people.add(242);people.add(233);
        for(const circle of [1,2]){
            const part=read('Presence').filter(r=>r.circle===circle);
            output.Vacancies.push({...scope(c),circle,x:circle===1?132.35965:99.3896561,
                y:circle===1?612.482727:623.920288,...vacancy(part,circle===1?16599:17146,c.end)});
        }
    }
    for(const id of people)if(id)for(const ancestor of direction(life,id))people.add(ancestor);
    output.Families.push(...life.filter(r=>people.has(r.id)));
    const ticks=new Set([...selected,c.end-1,c.anchor-1,1920,9600,11520,9410,10638,11899,
        19591,19592,21713,21714,21852]);
    output.States.push(...read('Hashes').filter(r=>ticks.has(r.tick)));
}
const tables=['Families','Groups','Connections','Work','Visits','Steps','Coverage','Visitors','Vacancies','States','Rotation','Gap'];
function load(source){
    const output={};
    if(source){
        for(const name of tables)output[name]=[...rows(path.join(published,name+'.csv'))];
        return output;
    }
    const raw={};
    for(const name of ['Life','Pieces','Edges','Moves','Visits','Probes','Presence','Hashes','Opportunities'])
        raw[name]=[...rows(name+'.csv')];
    for(const name of tables)output[name]=[];
    for(const c of records)caseRecords(c,raw,output);
    output.Rotation=[...rows('Rotation.csv')];
    return output;
}
function save(data,compare){
    fs.mkdirSync('Compact',{recursive:true});
    for(const [key,values] of Object.entries(data)){
        const file=key+'.csv';
        write(path.join('Compact',file),values);
        if(compare){
            const text=dir=>fs.readFileSync(path.join(dir,file),'utf8').replaceAll('\r\n','\n');
            assert(text('Compact')===text(published),key+' changed');
        }
    }
}
function totalSteps(c,data,receipt){
    const all=data.Steps.filter(r=>same(r,c)),on=all.filter(r=>r.mode===0);
    const totals=[];
    assert.equal(on.length,c.end-receipt.first+1);
    const modes=c.social?[0,2]:[0,2,3,4];
    assert.equal(all.length,modes.length*on.length);
    for(const mode of modes){
        const selected=all.filter(r=>r.mode===mode);
        assert.equal(selected.length,on.length);
        for(const [i,r] of selected.entries()){
            assert(r.tick===receipt.first+i&&r.id===c.user&&r.p===c.p&&!r.changed);
            for(const k of ['x','y','base','effort'])assert.equal(r[k],on[i][k]);
            assert(r.raw>=0&&r.credit>=0&&r.credit<=r.raw+1e-7&&r.focal===(r.winner===c.p?r.credit:0));
            if(mode===2||mode===3)assert(!r.focal&&r.winner!==c.p);
        }
        const get=k=>rounded(sum(selected,k));
        totals.push({...scope(c),user:c.user,p:c.p,first:receipt.first,last:c.end,mode,steps:selected.length,
            raw:get('raw'),allCredit:get('credit'),focal:get('focal'),extraRaw:rounded(sum(on,'raw')-sum(selected,'raw')),
            winnerChange:count(selected,r=>r.winner!==c.p)});
    }
    assert(on.at(-1).visit&&on.every(r=>r.winner===c.p));
    assert(Math.abs(totals[0].focal-receipt.saved)<1e-7);
    if(c.seed===71003){
        const handoff=archive('9.6/Continuity/Handoff.csv');
        assert.equal(handoff.length,14);
        for(const h of handoff){
            const a=one(all,r=>!r.mode&&r.tick===h.tick),b=one(all,r=>r.mode===4&&r.tick===h.tick);
            assert(Math.abs(a.focal-h.credit)<1e-8&&Math.abs(b.focal-h.otherCredit)<1e-8);
            // The 9.6 reduction serialized the native decimals to eight
            // places. Keep the new table at the fuller printing precision.
            assert(a.energy===h.energy&&b.energy===h.otherEnergy);
            assert(+a.wear.toFixed(8)===h.wear&&+b.wear.toFixed(8)===h.noRenewal);
            assert.equal(b.winner,h.alternativeFrond);
        }
    }
    return totals;
}
function checkGraph(g){
    assert(g.length&&new Set(g.map(r=>r.piece)).size===g.length);
    for(const r of g)for(const other of edges(r)){
        assert(other!==r.piece&&edges(one(g,v=>v.piece===other)).includes(r.piece));
    }
    return g.map(r=>r.piece).sort((a,b)=>a-b);
}
function facts(c,data,totals){
    const part=k=>data[k].filter(r=>same(r,c));
    const group=t=>part('Groups').filter(r=>r.tick===t);
    const people=part('Families'),work=part('Work'),changes=part('Connections');
    const life=id=>one(people,r=>r.id===id);
    for(const groupAt of Map.groupBy(part('Groups'),r=>r.tick).values())checkGraph(groupAt);
    const prior=one(part('Visits'),r=>r.tick===c.anchor&&r.p===c.old);
    const used=one(part('Visits'),r=>r.tick===c.end&&r.p===c.p&&r.id===c.user);
    assert(prior.stable&&used.stable&&prior.id!==prior.maker&&used.id!==used.maker);
    assert(prior.saved>=threshold&&used.saved>=threshold&&used.first>used.placed);
    for(const v of [prior,used]){
        const g=group(v.tick),p=one(g,r=>r.piece===v.p);
        assert(g.length===v.members&&g.every(r=>!r.owner&&r.change<v.first));
        assert(p.born===v.born&&p.revision===v.revision&&p.placed===v.placed&&p.maker===v.maker);
    }
    const budget=totalSteps(c,data,used);
    totals.push(...budget);
    if(c.social){
        const signature=t=>group(t).map(r=>[r.piece,r.born,r.revision,r.x,r.y,r.angle,...edges(r)]);
        for(const t of [19592,21713,21885])assert.deepEqual(signature(t),signature(19553));
        assert.equal(one(group(21886),r=>r.piece===91).owner,233);
        assert.deepEqual(signature(21946).map(r=>r.slice(0,3)),signature(19553).map(r=>r.slice(0,3)));
        const links=t=>group(t).flatMap(r=>edges(r).filter(j=>j>r.piece).map(j=>[r.piece,j]));
        assert.equal(links(19553).length,9);
        assert.deepEqual(links(21946),links(19553));
        assert.equal(count(links(19553),([a,b])=>changes.findLast(e=>e.tick<=19553&&
            ((e.p===a&&e.q===b)||(e.p===b&&e.q===a))).tick<=10839),6);
        assert.equal(life(234).parent,214);
        assert(life(214).death===21482&&life(234).birth===20596&&used.placed===9540);
        const circles=part('Vacancies');
        assert.equal(circles.length,2);
        for(const [i,r] of circles.entries()){
            assert(r.start===[19592,19645][i]&&r.end===[21713,21711][i]&&r.length===r.end-r.start+1);
            assert(r.previous===214&&r.returner===242&&r.next===r.end+1);
        }
        return null;
    }
    const move=one(work,r=>r.tick===c.work&&r.p===c.p);
    const edge=one(changes,r=>r.tick===c.work&&r.p===c.p&&r.q===c.q);
    const earlier=one(work,r=>r.p===move.p&&r.born===move.born&&r.revision===move.revision-1);
    assert(earlier.id===move.previous&&earlier.x===move.liftX&&earlier.y===move.liftY&&earlier.angle===move.liftAngle);
    const minimum=Math.min(...part('Steps').filter(r=>!r.mode).map(r=>Math.hypot(r.x-earlier.x,r.y-earlier.y)));
    assert(minimum>72,'Earlier pose could shade the recorded guest');
    assert(move.distance>=10&&move.effort>0&&move.placed&&edge.seq>move.seq&&edge.kind===2);
    assert(move.id===used.maker&&move.id===edge.id&&move.revision===used.revision&&move.born===edge.bp);
    const original=group(c.anchor),makers=new Set(original.map(r=>r.maker).filter(Boolean));
    for(const p of original)for(const q of edges(p))if(q>p.piece){
        const record=changes.findLast(r=>r.tick<=c.anchor&&((r.p===q&&r.q===p.piece)||(r.q===q&&r.p===p.piece)));
        assert(record&&record.kind&&record.id);makers.add(record.id);
    }
    const contributors=[...makers].map(life),worker=life(move.id);
    const moverLine=direction(people,worker.id),guestLine=direction(people,used.id);
    const stable=group(c.work-1);
    assert(stable.length>=3&&stable.every(r=>!r.owner&&r.piece!==c.p));
    assert.deepEqual(checkGraph(group(c.work)),checkGraph(group(c.end)));
    assert.deepEqual(checkGraph(group(c.work)),[...checkGraph(stable),c.p].sort((a,b)=>a-b));
    const absent=changes.findLast(r=>r.tick<c.work&&((r.p===c.p&&r.q===c.q)||(r.p===c.q&&r.q===c.p)));
    const firstStable=Math.max(...stable.map(r=>r.change))+1;
    const gap=one(part('Coverage'),r=>r.last===c.work-1);
    const originallyJoined=original.some(r=>r.piece===c.p&&edges(r).includes(c.q));
    if(c.seed===71012){
        assert.deepEqual(checkGraph(original),[45,124,130]);
        assert.deepEqual(checkGraph(stable),[45,132,154]);
        assert(absent&&absent.kind===0&&absent.tick===11995&&originallyJoined);
        assert(firstStable===12509&&gap.first===firstStable&&gap.last===12686);
        assert(life(109).parent===98&&life(109).death===12613&&move.grab===12249);
        assert(changes.filter(r=>r.tick===12508&&r.id===109&&r.p===154).length===2);
        assert.equal(moverLine.find(id=>guestLine.includes(id)),68);
        assert.equal(move.grip,1);assert(!move.depleted&&!move.aged&&!move.strain);
        const before=one(part('Coverage'),r=>r.phase===4);
        assert(before.maximum>=threshold&&before.who===98&&!before.outsideMax);
        assert(gap.maximum<threshold&&gap.nearby===285&&!gap.paid);
        assert(budget[3].focal>=threshold);
    }else{
        assert.deepEqual(checkGraph(original),[25,27,79,115]);
        assert.deepEqual(checkGraph(stable),checkGraph(original));
        assert(move.aged&&!move.grip&&!move.strain&&!move.depleted&&move.grab===9410);
        assert(worker.death===c.work&&life(148).birth>worker.death&&!absent&&!originallyJoined);
        assert(budget[3].focal<threshold&&budget[3].extraRaw<threshold);
    }
    const proof={sameEra:1,complete:1,unchanged:1,stable:used.stable,guest:used.id!==worker.id,
        saved:used.saved,without:budget[1].allCredit,passive:budget[2].allCredit,
        disabledGain:budget[1].extraRaw,passiveGain:budget[2].extraRaw,oldGuest:prior.id!==prior.maker,
        oldStable:prior.stable,connectionAbsent:originallyJoined&&absent?.kind===0,observedOpportunity:gap.nearby>0,
        intact:gap.outsideMax,observed:gap.observed,oldUse:prior.tick,lossTick:gap.at,lift:move.grab,
        release:c.work,workerKnown:1,grabKnown:move.grab>=worker.birth,motor:move.grip,strain:move.strain,
        depleted:move.depleted,aged:move.aged,workerDeath:worker.death,lineage:moverLine.length===worker.gen,
        everyMakerKnown:contributors.every(r=>r.death&&direction(people,r.id).length===r.gen),
        lastDeath:Math.max(...contributors.map(r=>r.death)),workerGeneration:worker.gen,
        oldGeneration:Math.max(...contributors.map(r=>r.gen)),guestTick:c.end};
    const result=classify(proof);
    assert(!result.loss&&!result.restoration&&result.addition===+(c.seed===71012));
    return {...scope(c),origin:prior.tick,oldPiece:prior.p,originalMakers:makers.size,lastDeath:proof.lastDeath,
        firstBreak:absent?.tick||0,worker:worker.id,generation:worker.gen,lift:move.grab,release:c.work,
        priorPlacement:earlier.tick,minimumDistance:rounded(minimum),user:used.id,guestTick:c.end,
        commonAncestor:moverLine.find(id=>guestLine.includes(id))||0,descendsFromMaker:+contributors.some(r=>moverLine.includes(r.id)),
        ...result};
}
function validate(data){
    const controls=archive('9.0/Field/Field.csv');
    for(const c of records)for(const tick of [1920,9600,11520]){
        const row=one(data.States,r=>same(r,c)&&r.tick===tick);
        const old=one(controls,r=>same(r,c)&&r.tick===tick);
        assert(row.hash===old.hash&&row.tide===old.tideHash&&row.socialHash===old.socialHash);
        for(const k of ['population','uses','shared'])assert.equal(row[k],old[k]);
    }
    for(const g of data.Coverage){
        const people=data.Visitors.filter(r=>same(r,g)&&r.phase===g.phase);
        assert.equal(people.length,g.people);
        for(const k of ['inside','nearby','starts'])assert.equal(sum(people,k),g[k]);
        assert.equal(Math.max(0,...people.map(r=>r.highest)),g.maximum);
        assert.equal(g.ticks,g.last-g.first+1);
        if(g.seed===71012&&g.phase>=4){
            const calc=coverage(records[1],data.Gap,g.first,g.last,g.phase);
            assert.deepEqual(calc.summary,g);assert.deepEqual(calc.details,people);
        }
    }
    for(const e of data.Connections)if(e.kind===2){
        assert(Math.abs(e.wp*.79-e.afterP)<1e-7&&Math.abs(e.wq*.79-e.afterQ)<1e-7);
    }
    const credits=[],decisions=records.map(c=>facts(c,data,credits)).filter(Boolean);
    const prior=one(data.Gap,r=>r.tick===12686&&r.id===98);
    assert(prior.winner===45&&prior.observed>prior.reference&&prior.added===0);
    const all=archive('9.6/Continuity/Vacancy.csv',['type']);
    const old=one(all,r=>r.seed===71012&&r.social===1&&r.site===3&&r.from===19592);
    assert(old.to===data.Vacancies[0].end&&old.length===data.Vacancies[0].length);
    for(const row of decisions)console.log(row.seed,'worker',row.worker,'guest',row.user,'living',row.living,
        'addition',row.addition,'lost service',row.loss,'restoration',row.restoration);
    console.log('PASS historical hashes, 14 handoff copies, living rejoin, passive group, two vacancy clocks');
    return {Credits:credits,Decisions:decisions};
}
function rotation(data){
    assert.equal(data.length,4);
    for(const row of data){
        assert(row.eligible===1&&row.joins===1&&row.disabled===0);
        const reverse=one(data,r=>r.turn===-row.turn&&r.side===-row.side);
        for(const k of ['raw','prior','unbound','netPose','netJoin'])assert(Math.abs(row[k]-reverse[k])<1e-6);
        assert.equal(row.qualified,+(row.increment>=threshold));
        assert(row.netJoin>0&&row.netJoin<threshold&&row.netPose>row.netJoin);
    }
    assert.equal(sum(data,'qualified'),2);
    console.log('PASS matched incidental contacts and separate pose and joining effects');
}
if(require.main===module){
    const phase=process.argv[2];
    assert(['fixtures','check','report','verify'].includes(phase));
    fixtures();
    if(phase==='fixtures')rotation([...rows('Rotation.csv')]);
    else{
        const data=load(phase==='check');
        rotation(data.Rotation);
        const derived=validate(data);
        save(phase==='check'?derived:{...data,...derived},phase!=='report');
    }
}
