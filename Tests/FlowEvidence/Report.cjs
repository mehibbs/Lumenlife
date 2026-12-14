// The same reductions operate on fresh native observations and on the
// compact archive. Always pair seas, including zero-event seas, by seed.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const {rows,write}=require('../WorkingShore/Tables.cjs');
const {arms,check,compare,comparisons}=require('./Budget.cjs');
const {id,obstacle}=require('./Score.cjs');
const {select,validate}=require('./Follow.cjs');
const published=path.join(__dirname,'../../Notes/Data/10.3/Flow');
const seeds=last=>[709,...Array.from({length:last-71000},(_,i)=>71001+i)];
const flag=f=>+!!f;
const count=(a,f)=>a.filter(f).length;
const sum=(a,f)=>a.reduce((x,r)=>x+f(r),0);
const rounded=x=>+x.toFixed(8);
const unique=a=>new Set(a).size;
const contact=r=>[r.rules,id(r),r.tick].join('/');
const changed=r=>['handled','placed'].includes(r.kind)&&r.holder>0&&r.changedPose;

function validateCases(states,hits,cases,supplies,sample){
    const starts=new Map(),pending=new Set();
    for(const r of hits){
        assert([103,10302].includes(r.rules)&&sample.includes(r.seed));
        assert(r.tick<=28800&&r.tick>=r.birth&&r.tick>=r.born&&r.light>0&&r.generation>0&&r.piece>0);
        assert(['untouched','linked','handled','placed'].includes(r.kind));
        assert(r.rules===103||r.kind==='untouched');
        assert(r.first||r.streak===16);
        if(r.holder)assert(r.grab>0&&r.grab<=r.release&&r.release<r.tick&&[2,3,4].includes(r.reason));
        assert.equal(r.eligible,flag(r.rules===103&&r.first&&r.birth<r.tick));
        if(!r.first)continue;
        const name=[r.rules,id(r)].join('/');
        assert(!starts.has(name),'Duplicate light');
        starts.set(name,r);
        if(r.eligible){
            pending.add(contact(r)+'/continuous');
            if(changed(r))pending.add(contact(r)+'/once');
        }
    }
    for(const r of cases){
        assert(pending.delete(contact(r)+'/'+r.mode),'Unexpected replay');
        const h=starts.get([r.rules,id(r)].join('/'));
        assert(h.kind===r.kind&&h.holder===r.holder&&h.release===r.release&&obstacle(h)===obstacle(r));
        assert.equal(r.releaseAge,h.release?h.tick-h.release:0);
        assert(r.masks>=1&&r.masks<=96&&r.tick+r.masks<=28801);
        if(r.mode==='once')assert.equal(r.masks,1);
        const end=Math.min(r.tick+95,28800),expiry=(Math.floor(r.birth/16)+87)*16;
        const resolved=[];
        for(const k of ['on','off']){
            const meal=r[k+'Meal'],expired=r[k+'Expired'],last=r[k+'Last'],cross=r[k+'Cross'];
            assert(!!meal===!!r[k+'Eater']&&(!r[k+'Energy']||meal)&&r[k+'Energy']>=0);
            assert(!expired||(!meal&&expired===expiry&&expired<=end));
            assert(last>=r.tick&&last<=end&&(!meal||meal===last)&&(!cross||(cross>=r.tick&&cross<=last)));
            assert(!!r[k+'Stop']===!!r[k+'Flags']);
            resolved.push(meal||expired||(last===r.tick+95?last:0));
        }
        assert.equal(r.through,Math.max(...resolved));
        assert.equal(r.complete,flag(resolved.every(Boolean)));
        assert.equal(r.equalSupply,flag(!r.unequal||r.unequal>r.through));
        const sole=h.contenders===1&&!h.limit&&!r.onStop&&!r.offStop;
        assert.equal(r.clean,flag(sole&&r.complete&&r.equalSupply));
        assert.equal(r.changed,flag(h.actualX!==h.freeX||h.actualY!==h.freeY));
        const held=r.offCross&&(!r.onCross||r.onCross>r.offCross)&&r.onLast>=r.offCross;
        assert.equal(r.heldBack,held?r.offCross:0);
        assert.equal(r.worked,flag(changed(h)&&[2,3].includes(h.reason)));
        assert.equal(r.retained,flag(held&&r.changed&&sole));
        const same=r.onEnergy&&r.offEnergy&&r.onCommon&&r.offCommon&&r.onEater===r.offEater;
        assert.equal(r.earlier,flag(same&&r.onMeal<r.offMeal));
        assert.equal(r.guestPaid,flag(r.worked&&r.onCommon&&r.onEnergy&&r.holder!==r.onEater));
        assert.equal(r.benefit,flag(r.clean&&r.retained&&!r.onCross&&r.guestPaid&&!same));
        assert.equal(r.lostDownstream,flag(r.clean&&r.offCross&&r.offMeal>=r.offCross&&r.offCommon&&r.offEnergy&&!same));
        assert.equal(r.displaced,r.lostDownstream?r.offEnergy:0);
        assert.equal(r.netLight,r.onEnergy-r.offEnergy);
    }
    assert.equal(pending.size,0,'Missing replay');
    for(const r of states){
        const part=hits.filter(h=>h.seed===r.seed&&h.rules===r.rules&&h.tick<=r.tick);
        assert.equal(r.primary,count(part,h=>h.first));
        assert.equal(r.traps,count(part,h=>h.streak===16));
        assert(r.unresolved===0&&r.primary<=r.contacts&&r.traps*16<=r.stalls);
        assert.equal(r.longestStall>=16,r.traps>0);
    }
    const wanted=new Set(sample.flatMap(seed=>comparisons.map(pair=>[seed,...pair].join('/'))));
    for(const r of supplies){
        assert(wanted.delete([r.seed,r.control,r.candidate].join('/')));
        assert(r.firstMismatch>=0&&r.firstMismatch<=28800);
        let net=0;
        for(const [arm,n] of [[r.control,r.controlRows],[r.candidate,r.candidateRows]]){
            const v=states.find(s=>s.seed===r.seed&&s.rules===arm&&s.tick===28800);
            const accepted=v.initial+v.initialPearls+v.arrivals+v.pearlsIn;
            assert(n>=accepted&&n<=accepted+v.rejected);
            assert(r.matchedPrefix<=n&&(r.firstMismatch||r.matchedPrefix===n));
            net+=(arm===r.candidate?1:-1)*(v.food-v.cost);
        }
        assert.equal(r.netChange,rounded(net));
    }
    assert(!wanted.size);
}
function movement(states,hits,first,n,rules){
    const within=r=>r.rules===rules&&r.seed>=first&&r.seed<first+n;
    const part=states.filter(r=>within(r)&&r.tick===28800);
    const traps=hits.filter(r=>within(r)&&r.streak===16);
    const columns=['lightTicks','shallow','proposals','vetoed','contacts','untouched','linked','handled','placed',
        'stalls','jams','primary','traps','footprints','moves','blocked','unresolved',
        'initial','arrivals','singles','zeroMeals','expired','remaining','initialPearls','pearlsIn','pearls',
        'expiredPearls','remainingPearls','rejected','depletedCells','clipped','depletion','pearlDebit'];
    const totals=Object.fromEntries(columns.map(k=>[k,rounded(sum(part,r=>r[k]))]));
    return {first,n,rules,zeroSeas:count(part,r=>!r.contacts),emptySeas:count(part,r=>r.firstEmpty),...totals,
        free:totals.proposals-totals.contacts,sliding:totals.contacts-totals.stalls,
        trappedLights:unique(traps.map(id)),longestStall:Math.max(...part.map(r=>r.longestStall))};
}
function outcomes(hits,cases,first,n){
    const within=r=>r.seed>=first&&r.seed<first+n;
    const all=hits.filter(r=>r.rules===103&&r.first&&within(r));
    const replay=cases.filter(r=>r.mode==='continuous'&&within(r));
    const worked=replay.filter(r=>r.worked),clean=replay.filter(r=>r.clean);
    const held=worked.filter(r=>r.clean&&r.retained);
    const guest=held.filter(r=>r.guestPaid);
    const once=cases.filter(r=>r.mode==='once'&&within(r));
    return {first,n,firstContacts:all.length,sameTick:count(all,r=>r.birth===r.tick),
        untouched:count(all,r=>r.kind==='untouched'),linked:count(all,r=>r.kind==='linked'),
        handled:count(all,r=>r.kind==='handled'),placed:count(all,r=>r.kind==='placed'),
        unknown:count(all,r=>['placed','handled'].includes(r.kind)&&!r.holder),death:count(all,r=>r.reason===4),
        replays:replay.length,changed:count(replay,r=>r.changed),incomplete:count(replay,r=>!r.complete),
        unequal:count(replay,r=>!r.equalSupply),interrupted:count(replay,r=>r.onStop||r.offStop),
        pushed:count(replay,r=>(r.onFlags|r.offFlags)&8),clean:clean.length,retained:count(clean,r=>r.retained),
        worked:worked.length,cleanWorked:count(worked,r=>r.clean),retainedWorked:held.length,
        retainedSeas:unique(held.map(r=>r.seed)),guestPaid:guest.length,
        beforeLine:count(guest,r=>!r.onCross),earlier:count(guest,r=>r.earlier),
        benefit:count(guest,r=>r.benefit),benefitSeas:unique(guest.filter(r=>r.benefit).map(r=>r.seed)),
        downstreamLoss:count(clean,r=>r.lostDownstream),workedLoss:count(worked,r=>r.lostDownstream),
        displaced:rounded(sum(clean,r=>r.displaced)),once:once.length,
        onceRetainedWorked:count(once,r=>r.clean&&r.retained&&r.worked),onceBenefit:count(once,r=>r.benefit)};
}
function report(states,hits,cases,supplies,last){
    const sample=seeds(last);
    check(states,sample);
    validateCases(states,hits,cases,supplies,sample);
    const tests=[],means=[],safety=[],totals=[],summary=sample.map(seed=>outcomes(hits,cases,seed,1));
    const blocks=last===71048?[[71001,24],[71025,24],[71001,48]]:[[71001,last-71000]];
    for(const [first,n] of blocks){
        const row=outcomes(hits,cases,first,n);
        summary.push(row);
        for(const rules of arms)totals.push(movement(states,hits,first,n,rules));
        console.log(first,n,'seas,',row.firstContacts,'contacts,',row.replays,'paired,',row.retainedWorked,
            'clean worked retentions,',row.benefit,'guest benefits,',row.downstreamLoss,'downstream losses');
        if(n<24)continue;
        const result=compare(states,first,n);
        tests.push(...result.tests);means.push(...result.means);
        for(const [control,candidate] of comparisons){
            const pair=r=>r.control===control&&r.candidate===candidate;
            const margins=result.tests.filter(pair);
            const net=result.means.find(r=>pair(r)&&r.minutes===30&&r.metric==='net');
            const matched=supplies.filter(r=>pair(r)&&r.seed>=first&&r.seed<first+n&&!r.firstMismatch);
            assert.equal(margins.length,15);
            safety.push({first,n,control,candidate,clear:count(margins,r=>r.clear),adverse:count(margins,r=>r.adverse),
                unresolved:count(margins,r=>r.status==='unresolved'),harm:count(margins,r=>r.status==='harm'),
                matched:matched.length,net:net.difference,low:net.low,high:net.high});
        }
    }
    const tables={Outcomes:summary,Movement:totals};
    if(tests.length){
        tables.Margins=tests;tables.Comparisons=safety;
        tables.Allocation=means.filter(r=>r.minutes===30);
        write('Effects.csv',means);
    }
    for(const [name,data] of Object.entries(tables))write(name+'.csv',data);
    return Object.keys(tables);
}
function verify(fromArchive){
    const read=(file,strings=[])=>[...rows(path.join(fromArchive?published:'.',file+'.csv'),strings)];
    const states=read('Field'),hits=read('Contacts',['kind']),cases=read('Cases',['kind','mode']),supply=read('Supply');
    const derived=report(states,hits,cases,supply,71048);
    validate(select(hits,cases),read('Follow'),cases);
    if(!fromArchive)derived.push('Field','Contacts','Cases','Supply','Follow');
    const text=file=>fs.readFileSync(file+'.csv','utf8').replaceAll('\r\n','\n');
    for(const name of derived)assert(text(name)===text(path.join(published,name)),name+' differs from archive');
    console.log('PASS',states.length,'checkpoints,',cases.length,'replays,',derived.length,'tables match');
}
if(require.main===module){
    assert(['check','verify'].includes(process.argv[2]));
    verify(process.argv[2]==='check');
}
module.exports={report,verify};
