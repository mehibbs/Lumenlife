'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),crypto=require('node:crypto');
const {rows,archive,write,ticks}=require('../WorkingShore/Tables.cjs');
const {parse}=require('../ReedOutcomes/Outcomes.cjs');
const {light,grip,groups,pass,expires,result,fixtures}=require('./Passes.cjs');
const seeds=[709,71001,71002,71003,71004];
const field=archive('10.0/Field/Field.csv').filter(r=>r.rules===100);
const reference=archive('10.0/Reeds/Seas.csv',['sha256']);
const checks=[],passes=[],earlier=[],summary=[],changes=[];
const read=(seed,table)=>[...rows(seed+'-'+table+'.csv')];
function verify(seed,states,moves,meals){
    assert.equal(states.length,4);
    for(const [i,r] of states.entries()){
        assert(r.seed===seed&&r.tick===ticks[i]&&!r.socialHash&&!r.unresolved);
        if(seed!==709){
            const old=field.find(h=>h.seed===seed&&h.tick===r.tick);
            for(const k of Object.keys(r))if(k!=='chances')assert.equal(r[k],old[k],seed+' '+r.tick+' '+k);
        }else if(r.tick===9600)assert(r.hash===2052352365&&r.tideHash===1098438677);
        assert.equal(r.moves,moves.filter(m=>m.tick<=r.tick).length);
        assert.equal(r.singles,meals.filter(m=>m.tick<=r.tick).length);
        checks.push(r);
    }
    const text=fs.readFileSync('Compare-'+seed+'.csv','utf8').trimEnd().replaceAll('\r\n','\n')+'\n';
    const digest=crypto.createHash('sha256').update(text).digest('hex');
    const expected=seed===709?'e58292446e8c5ee1db79a034a1b03e9d9d3462ca9704fc37d223a2eea4fb8f35':
        reference.find(r=>r.seed===seed).sha256;
    assert.equal(digest,expected,'Control replay changed in '+seed);
    const comparisons=parse(text,seed);
    assert.equal(comparisons.length,moves.length);
    for(const [i,m] of moves.entries()){
        const p=comparisons[i];
        for(const k of ['tick','holder','reed','born','light','birth','generation','contenders','x0','y0','x1','y1'])
            assert.equal(Math.fround(m[k]),p[k],seed+' '+m.tick+' '+k);
        m.paired=p;
        if(m.valid)assert(Math.abs(Math.hypot(m.x0-m.hx,m.y0-m.hy)-m.radius-m.gap)<.0001);
        if(p.clean&&p.food>0&&p.offFood>0&&p.eater!==p.offEater)
            changes.push({seed,rules:100,epoch:m.epoch,tick:m.tick,holder:m.holder,reed:m.reed,born:m.born,
                grab:m.grab,light:m.light,birth:m.birth,generation:m.generation,eater:p.eater,meal:p.meal,
                food:p.food,offEater:p.offEater,offMeal:p.offMeal,offFood:p.offFood});
    }
}
function classify(r,h,m,meal){
    if(!r.reed)return 'empty';
    if(!h||h.reed!==r.reed||h.born!==r.born)return 'noPickup';
    if(h.release!==1)return 'release';
    if((meal&&meal.tick===r.start+1)||expires(r.birth)===r.start+1)return 'gone';
    return m&&m.holder===r.holder&&m.reed===r.reed&&m.born===r.born?'moved':'noMove';
}
function processSea(seed){
    const states=read(seed,'States'),moves=read(seed,'Moves'),meals=read(seed,'Meals');
    verify(seed,states,moves,meals);
    const food=new Map(meals.map(m=>[light(m),m]));
    assert.equal(meals.length,food.size,'A light can be consumed only once');
    const history=Map.groupBy(moves,light);
    const deaths=new Map(read(seed,'Deaths').map(d=>[d.actor,d.tick]));
    const at=new Map(),byGrip=new Map();
    const code=(actor,tick)=>actor*30000+tick;
    let held=0;
    for(const h of rows(seed+'-Hauls.csv')){
        const k=grip(h),id=code(h.holder,h.tick);
        assert(!at.has(id)&&h.born<=h.grab&&h.grab<=h.tick);
        at.set(id,h);
        if(!byGrip.has(k))byGrip.set(k,[]);
        byGrip.get(k).push(h);
        held+=h.release===1;
    }
    assert.equal(held,states.at(-1).held);
    const n={seed,rules:100,chances:0,empty:0,noPickup:0,release:0,gone:0,noMove:0,moved:0,
        pushes:moves.length,missingStart:0,interruptedPush:0,cleanMiss:0,changedRecipient:0,passCount:0,
        lights:history.size,repeated:0,interrupted:0,censored:0,holder:0,other:0,uneaten:0,zero:0,expiry:0};
    for(const m of moves){
        const f=food.get(light(m)),p=m.paired;
        const h=at.get(code(m.holder,m.tick));
        assert(h&&h.release===1&&grip(h)===grip(m));
        if(p.meal&&p.meal<=28800){
            assert(f&&f.tick===p.meal&&f.eater===p.eater&&Math.fround(f.absorbed)===p.food);
        }
        n.missingStart+=!m.valid;n.interruptedPush+=!p.clean;
        n.cleanMiss+=p.clean&&p.missed;
        n.changedRecipient+=p.clean&&p.food>0&&p.offFood>0&&p.eater!==p.offEater;
    }
    const credited=new Set();
    for(const group of groups(moves)){
        const a=group[0],k=light(a);
        const r=pass(seed,group,history.get(k),food.get(k),byGrip.get(grip(a)),deaths.get(a.holder));
        passes.push(r);n.passCount++;n.repeated+=r.pushes>1;
        if(!r.usable&&r.outcome!=='censored')n.interrupted++;
        else n[r.outcome]++;
        if(r.usable&&r.meal){
            assert(!credited.has(k),'Meal counted twice');
            credited.add(k);
        }
    }
    for(const r of rows(seed+'-Chances.csv')){
        const t=r.start+1,k=light(r),meal=food.get(k);
        const h=at.get(code(r.holder,t)),m=history.get(k)?.find(x=>x.tick===t);
        const action=classify(r,h,m,meal);
        n.chances++;n[action]++;
        if(seed!==709||r.epoch!==1||r.holder!==104||r.start>10063)continue;
        const through=t+96;
        const ate=meal&&meal.tick>r.start&&meal.tick<=through;
        const first=history.get(k)?.find(x=>x.tick>=t&&x.tick<=through);
        const charge=at.get(code(r.holder,r.start));
        const priorGrip=charge?charge.grip:Math.fround(Math.fround(Math.fround(.011)*
            Math.fround(Math.max(0,Math.fround(r.pressure))**2))/16);
        earlier.push({seed,rules:100,...r,gripAtStart:priorGrip,carryAtStart:charge?.carry??0,action,
            firstPush:first?.tick??0,by:first?.holder??0,through,outcome:result(r,ate?meal:null,through,false),
            eater:ate?meal.eater:0,meal:ate?meal.tick:0,absorbed:ate?meal.absorbed:0});
    }
    assert.equal(n.chances,states.at(-1).chances);
    assert.equal(n.chances,n.empty+n.noPickup+n.release+n.gone+n.noMove+n.moved);
    assert.equal(n.passCount,n.interrupted+n.censored+n.holder+n.other+n.zero+n.uneaten+n.expiry);
    summary.push(n);
    console.log(seed,n.chances,'candidate ticks,',n.pushes,'pushes,',n.passCount,'passes,',n.interrupted,
        'interrupted,',n.changedRecipient,'single-push recipient changes');
}
function cases(){
    const who=passes.filter(r=>r.seed===709&&r.holder===104);
    const [a,b]=who;
    assert(a.first===9621&&a.last===9621&&a.release===9622&&a.outcome==='uneaten');
    assert(b.first===10064&&b.last===10089&&b.release===10090&&b.pushes===26);
    assert(a.band===5&&a.band===b.band&&a.walking&&b.walking&&Math.abs(a.gap-b.gap)<2);
    assert(a.complete&&b.complete&&a.usable&&b.usable&&!a.prior&&!b.prior);
    assert(b.firstInterrupted&&b.holderPaid&&b.meal===10095&&Math.abs(b.absorbed-13.563921)<1e-5);
    const empty=earlier.find(r=>r.start===9404&&r.light===169);
    assert(empty.action==='empty'&&empty.outcome==='uneaten'&&!empty.firstPush);
    assert(earlier.some(r=>r.light===199&&r.action==='noMove'&&r.start<b.grab));
    write('Example.csv',[a,b]);
}
fixtures();
if(process.argv[2]!=='Fixtures'){
    for(const seed of seeds)processSea(seed);
    cases();
    write('Summary.csv',summary);
    write('States.csv',checks);
    write('Passes.csv',passes);
    write('Opportunities.csv',earlier);
    write('Recipient.csv',changes,['seed','rules','epoch','tick','holder','reed','born','grab','light','birth','generation',
        'eater','meal','food','offEater','offMeal','offFood']);
}
