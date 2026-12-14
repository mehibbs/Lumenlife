'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const {archive,ticks}=require('../WorkingShore/Tables.cjs');
const {fixtures,light}=require('./Passes.cjs');
const root=path.join(__dirname,'../../Notes/Data/10.2/Attempts');
function read(name){
    const [head,...lines]=fs.readFileSync(path.join(root,name+'.csv'),'utf8').trimEnd().split(/\r?\n/);
    const keys=head.split(',');
    assert.equal(new Set(keys).size,keys.length);
    return lines.map(line=>{
        const values=line.split(',');
        assert.equal(values.length,keys.length);
        return Object.fromEntries(keys.map((k,i)=>{
            const x=values[i];
            if(k==='action'||k==='outcome')return [k,x];
            if(!x&&['gripThrough','carryThrough'].includes(k))return [k,null];
            assert(x.trim()&&Number.isFinite(+x),name+' '+k);
            return [k,+x];
        }));
    });
}
fixtures();
const states=read('States'),passes=read('Passes'),summary=read('Summary'),changed=read('Recipient');
const old=archive('10.0/Field/Field.csv').filter(r=>r.rules===100);
const seeds=[709,71001,71002,71003,71004];
assert.equal(states.length,20);
assert.deepEqual(summary.map(r=>r.seed),seeds);
for(const n of summary){
    const {seed}=n;
    const group=passes.filter(r=>r.seed===seed);
    const credited=new Set();
    const checkpoints=states.filter(r=>r.seed===seed);
    assert.deepEqual(checkpoints.map(r=>r.tick),ticks);
    for(const r of checkpoints){
        if(seed===709){
            if(r.tick===9600)assert(r.hash===2052352365&&r.tideHash===1098438677);
        }else{
            const reference=old.find(v=>v.seed===seed&&v.tick===r.tick);
            for(const k of Object.keys(r))if(k!=='chances')assert.equal(r[k],reference[k],k);
        }
    }
    assert.equal(n.chances,n.empty+n.noPickup+n.release+n.gone+n.noMove+n.moved);
    assert.equal(n.chances,checkpoints[3].chances);
    assert.equal(n.pushes,checkpoints[3].moves);
    assert.equal(group.length,n.passCount);
    assert.equal(group.reduce((v,r)=>v+r.pushes,n.missingStart),n.pushes);
    assert.equal(group.filter(r=>r.pushes>1).length,n.repeated);
    assert.equal(group.filter(r=>!r.usable&&r.outcome!=='censored').length,n.interrupted);
    for(const k of ['holder','other','zero','uneaten','expiry','censored'])
        assert.equal(n[k],group.filter(r=>r.outcome===k&&(r.usable||k==='censored')).length);
    for(const r of group){
        assert(r.rules===100&&r.epoch>0&&r.actorBirth<=r.start&&r.born<=r.grab&&r.grab<=r.first);
        assert(r.birth<=r.start&&r.generation>0&&r.start===r.first-1&&r.through===Math.min(28800,r.first+96));
        assert(r.first<=r.last&&r.last<=r.through&&r.pushes>=1&&r.pushes<=1+r.last-r.first);
        assert(!r.release||r.release>r.last&&r.release<=r.through);
        assert(Math.abs(Math.hypot(r.hx-r.x,r.hy-r.y)-r.radius-r.gap)<.0001);
        assert(r.grip>=0&&r.carry>0&&r.effortThrough===(r.release||r.through));
        if(r.effortKnown)assert(r.gripThrough>=r.grip&&r.carryThrough>=r.carry);
        else assert(r.gripThrough===null&&r.carryThrough===null);
        if(r.foreign||r.changedGrip||r.missing)assert(!r.usable&&!r.holderPaid);
        assert.equal(r.holderPaid,+(r.usable&&r.holder===r.eater&&r.absorbed>0));
        assert.equal(!!r.eater,!!r.meal);
        if(r.meal)assert(r.meal>r.last&&r.meal<=r.through);
        if(r.usable&&r.meal){
            assert(!credited.has(light(r)));
            credited.add(light(r));
        }
    }
    const swaps=changed.filter(r=>r.seed===seed);
    assert.equal(swaps.length,n.changedRecipient);
    for(const r of swaps){
        assert(r.eater!==r.offEater&&r.food>0&&r.offFood>0);
        assert(group.some(v=>v.holder===r.holder&&v.reed===r.reed&&v.born===r.born&&v.grab===r.grab&&
            light(v)===light(r)&&v.last===r.tick&&v.meal===r.meal&&v.eater===r.eater));
    }
}
const example=read('Example'),starts=read('Opportunities'),anchors=read('Anchors');
assert.deepEqual(passes.filter(r=>r.seed===709&&r.holder===104).slice(0,2),example);
assert.equal(starts.length,188);
assert(starts.every(r=>r.seed===709&&r.epoch===1&&r.holder===104&&r.actorBirth===8735&&r.start<=10063));
for(const r of example){
    const prior=starts.find(v=>v.start===r.start&&v.grab===r.grab&&v.reed===r.reed&&light(v)===light(r));
    assert(prior.action==='moved'&&prior.gap===r.gap&&prior.band===5&&prior.walking);
    const stamp=anchors.find(v=>v.tick===r.start);
    assert(stamp.held===r.reed&&stamp.gap===r.gap&&stamp.height>32&&light(stamp)===light(r));
}
const empty=starts.find(r=>r.start===9404&&r.light===169);
assert(empty.action==='empty'&&empty.outcome==='uneaten'&&!empty.firstPush);
assert(anchors.some(r=>r.tick===9404&&r.nearest===176&&r.born===3890&&r.reachDistance>r.pickup&&!r.available));
for(const [t,hash,tide] of [[9404,2406786339,2605097947],[9405,909101686,3255064248],
    [9621,89274771,1696693231],[10064,3729036376,3234209776]])
    assert(anchors.some(r=>r.tick===t&&r.world===hash&&r.tide===tide));
assert(changed.some(r=>r.seed===71002&&r.tick===6243&&r.light===159&&r.holder===61&&
    r.eater===56&&r.offEater===61&&r.meal===6244&&r.offMeal===6244));
console.log('PASS 20 checkpoints,',passes.length,'passes,',starts.length,'earlier opportunities, both recipients and all replay anchors');
