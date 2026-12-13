'use strict';
// One input row is the winning displacement of one light in one tick.
// No sampling, further simulation or roll-forward from a previous comparison.
const assert=require('node:assert/strict');
const {createHash}=require('node:crypto');
const columns='seed,tick,holder,reed,born,light,birth,generation,contenders,x0,y0,x1,y1,seen,old2,new2,radius2,gained,lost,eater,meal,food,expiry,again,offEater,offMeal,offFood,offExpiry,offAgain';
const fields=columns.split(',');
const floats=new Set('x0 y0 x1 y1 old2 new2 radius2 food offFood'.split(' '));
const sum=(rows,f)=>rows.reduce((n,r)=>n+f(r),0);
const lightKey=r=>[r.light,r.birth,r.generation].join('/');
const paid=(r,arm)=>r[arm].eater===r.holder&&r[arm].food>0;

function proof(log,seed){
    const records=log.split(/\r?\n/).filter(line=>line.startsWith('PASS '+seed+' moves '));
    assert.equal(records.length,1,'Expected one complete native run for '+seed);
    const match=records[0].match(/^PASS (\d+) moves (\d+) gains (\d+) losses (\d+) blocked (\d+) unresolved (\d+) world (\d+) tide (\d+)$/);
    assert(match,'Incomplete native result for '+seed);
    const [,moves,gains,losses,blocked,unresolved,world,tide]=match.slice(1).map(Number);
    return {moves,gains,losses,blocked,unresolved,world,tide};
}

function outcome(tick,expires,eater,meal,food,expiry,again){
    for(const t of [meal,expiry,again])assert(!t||(t>tick&&t<=tick+96),'Outcome outside the 96-tick window');
    assert.equal(!!eater,!!meal,'Missing eater or meal tick');
    assert(!food||eater,'Intake without an eater');
    assert(!meal||(!expiry&&meal<expires),'Meal after expiry');
    assert(!expiry||expiry===expires,'Incorrect expiry');
    assert(!again||!meal||again<meal,'Interruption after eating');
    assert(meal||expiry||again||tick+96<expires,'Missing scheduled expiry');
    return {eater,meal,food,expiry,again};
}

function parse(text,seed){
    const [header,...lines]=text.trimEnd().split(/\r?\n/);
    assert.equal(header,columns,'Unexpected comparison columns');
    const slots=new Map(),rows=[];
    let last;
    for(const line of lines){
        const values=line.split(',');
        assert.equal(values.length,fields.length,'Incomplete comparison row');
        const r={};
        for(let i=0;i<fields.length;i++){
            const name=fields[i],v=values[i];
            assert(/^\d+(?:\.\d+)?(?:e[+-]?\d+)?$/i.test(v),'Invalid '+name);
            // Compare.c writes nine significant digits, enough to recover binary32.
            r[name]=floats.has(name)?Math.fround(Number(v)):Number(v);
            assert(floats.has(name)?Number.isFinite(r[name]):Number.isSafeInteger(r[name]),name);
        }
        assert.equal(r.seed,seed,'Wrong sea');
        assert(r.tick>=1&&r.tick<=28800&&r.birth<=r.tick&&r.born<=r.tick);
        assert(r.holder&&r.generation&&r.light>=1&&r.light<=320&&r.reed>=1&&r.reed<=192);
        assert(r.contenders>=1&&r.contenders<=192);
        assert(!last||r.tick>last.tick||(r.tick===last.tick&&r.light>last.light),'Duplicate or unordered move');
        assert(r.x0<=1800&&r.x1<=1800&&r.y0<=1170&&r.y1<=1170);
        const distance=Math.hypot(r.x1-r.x0,r.y1-r.y0);
        assert(distance>0&&distance<=2,'Invalid displacement');
        const expires=(Math.floor(r.birth/16)+87)*16;
        assert(r.tick<expires);
        assert(r.seen===0||r.seen===1);
        assert(r.seen?r.radius2>0&&r.tick+1<expires:!r.radius2&&!r.old2&&!r.new2,'Invalid holder observation');
        const before=r.old2<r.radius2,after=r.new2<r.radius2;
        assert.equal(r.gained,+(!before&&after),'Incorrect reach gain');
        assert.equal(r.lost,+(before&&!after),'Incorrect reach loss');
        r.on=outcome(r.tick,expires,r.eater,r.meal,r.food,r.expiry,r.again);
        r.off=outcome(r.tick,expires,r.offEater,r.offMeal,r.offFood,r.offExpiry,r.offAgain);
        r.clean=!r.again&&!r.offAgain;
        r.missed=!!r.seen&&!before&&!after;
        const prior=slots.get(r.light);
        if(prior&&prior.generation===r.generation){
            assert.equal(r.birth,prior.birth,'Light birth changed');
            assert(prior.x1===r.x0&&prior.y1===r.y0,'Broken light path');
            assert(!prior.meal||prior.meal>r.tick,'Moved after being eaten');
            if(r.tick<=prior.tick+96)assert(prior.again,'Unmarked repeat move');
        }else if(prior)assert(r.generation>prior.generation&&r.birth>=prior.birth,'Reused generation');
        slots.set(r.light,r);
        rows.push(r);
        last=r;
    }
    return rows;
}

// Independent arm counts stop at that arm's first interruption. Pairwise
// comparisons always remove the whole pair if either arm was interrupted.
function meals(rows,arm){
    const stats={eligible:0,holderPaid:0,holderZero:0,otherPaid:0,otherZero:0,
        expired:0,noMeal:0,holderEnergy:0,otherEnergy:0};
    for(const r of rows){
        const o=r[arm];
        if(o.again)continue;
        stats.eligible++;
        if(!o.eater)stats[o.expiry?'expired':'noMeal']++;
        else{
            const who=o.eater===r.holder?'holder':'other';
            stats[who+(o.food>0?'Paid':'Zero')]++;
            stats[who+'Energy']+=o.food;
        }
    }
    return stats;
}

function compare(rows){
    const clean=rows.filter(r=>r.clean);
    const bothPaid=clean.filter(r=>paid(r,'on')&&paid(r,'off'));
    const gains=clean.filter(r=>r.gained),losses=clean.filter(r=>r.lost);
    return {
        n:rows.length,seen:sum(rows,r=>r.seen),gains:sum(rows,r=>r.gained),losses:sum(rows,r=>r.lost),
        bothIn:sum(rows,r=>r.old2<r.radius2&&r.new2<r.radius2),misses:sum(rows,r=>r.missed),
        closerMisses:sum(rows,r=>r.missed&&r.new2<r.old2),
        onInterrupted:sum(rows,r=>!!r.again),offInterrupted:sum(rows,r=>!!r.offAgain),
        ambiguous:rows.length-clean.length,paired:clean.length,
        cleanGains:gains.length,cleanLosses:losses.length,
        gainPaidNext:sum(gains,r=>paid(r,'on')&&r.meal===r.tick+1),
        lossPaidNextOff:sum(losses,r=>paid(r,'off')&&r.offMeal===r.tick+1),
        gainPaidOn:sum(gains,r=>paid(r,'on')),gainPaidOff:sum(gains,r=>paid(r,'off')),
        lossPaidOn:sum(losses,r=>paid(r,'on')),lossPaidOff:sum(losses,r=>paid(r,'off')),
        gainOnOnly:sum(gains,r=>paid(r,'on')&&!paid(r,'off')),
        lossOffOnly:sum(losses,r=>!paid(r,'on')&&paid(r,'off')),
        gainOtherOff:sum(gains,r=>paid(r,'on')&&r.offEater!==r.holder&&r.offFood>0),
        lossOtherOn:sum(losses,r=>paid(r,'off')&&r.eater!==r.holder&&r.food>0),
        holderOnOnly:sum(clean,r=>paid(r,'on')&&!paid(r,'off')),
        holderOffOnly:sum(clean,r=>!paid(r,'on')&&paid(r,'off')),
        earlier:sum(bothPaid,r=>r.meal<r.offMeal),sameTick:sum(bothPaid,r=>r.meal===r.offMeal),
        later:sum(bothPaid,r=>r.meal>r.offMeal)
    };
}

function summarise(text,seed,expected){
    const rows=parse(text,seed);
    const lights=Array.from(Map.groupBy(rows,lightKey).values());
    const first=lights.map(group=>group[0]);
    const gain=group=>group.some(r=>r.gained),loss=group=>group.some(r=>r.lost);
    const {moves,gains,losses,...native}=expected;
    const sea={seed,moves:rows.length,lights:lights.length,extraMoves:rows.length-lights.length,
        repeatedLights:sum(lights,g=>g.length>1),contested:sum(rows,r=>r.contenders>1),
        contestedLights:sum(lights,g=>g.some(r=>r.contenders>1)),gainLights:sum(lights,gain),
        lossLights:sum(lights,loss),bothLights:sum(lights,g=>gain(g)&&loss(g)),...native,
        sha256:createHash('sha256').update(text.trimEnd().replaceAll('\r\n','\n')+'\n').digest('hex')};
    const trials=[],outcomes=[];
    for(const [unit,set] of [['move',rows],['first',first]]){
        trials.push({seed,unit,...compare(set)});
        const clean=set.filter(r=>r.clean);
        for(const arm of ['on','off']){
            outcomes.push({seed,unit,arm,basis:'arm',...meals(set,arm)});
            outcomes.push({seed,unit,arm,basis:'pair',...meals(clean,arm)});
        }
    }
    assert.deepEqual([trials[0].n,trials[0].gains,trials[0].losses],[moves,gains,losses],'Native totals for '+seed);
    return {sea,trials,outcomes,lights};
}

module.exports={columns,proof,parse,compare,meals,summarise,paid,sum};
