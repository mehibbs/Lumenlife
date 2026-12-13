'use strict';
const assert=require('node:assert/strict');
const {archive,rows,write,ticks}=require('./Tables.cjs');

// Independent unobserved replays and one-displacement checks for the pilot.
// World, tide, moves, holder gains and losses, blocked winners, unresolved.
const pilot=[
    [2998268834,2076615464,1452,6,62,66,0],
    [1222909394,2758861897,2252,4,130,115,0],
    [4145344785,3148608035,1837,8,162,101,0],
    [3489586046,2600697517,556,2,43,35,0]
];
const identity=['seed','rules','tick','hash','tideHash','socialHash','ruleHash','bodyHash','lightHash','rng'];
function check(data,last){
    assert([71004,71024,71048].includes(last));
    assert.equal(data.length,8*(last-71000));
    const old=archive('9.0/Field/Field.csv').filter(r=>!r.social);
    const costs=archive('9.4/Cognition/Capacity.csv',['arm']).filter(r=>!r.lean&&r.arm==='tenFree');
    const sites=archive('9.6/Continuity/Seas.csv',['arm']).filter(r=>!r.social&&r.arm==='usual');
    for(const [i,r] of data.entries()){
        const seed=71001+Math.floor(i/8),tick=ticks[i%4],working=i%8>=4;
        const at=[seed,tick,r.rules].join('/');
        assert(r.seed===seed&&r.tick===tick&&r.rules===(working?100:3),at);
        assert.equal(r.socialHash,0);
        assert(r.population===30*r.epoch+r.births-r.deaths&&r.population>=0&&r.population<=256,at);
        assert(r.lines<=30&&r.effective<=r.lines&&(!r.firstEmpty||!r.lines),at);
        assert(r.firstEmpty<=tick&&r.firstSite<=tick&&r.firstSplit<=tick&&r.firstDraw<=tick,at);
        assert(r.eligible60>=r.survived60&&r.food>=r.singleEnergy&&r.topHeld<=r.held,at);
        assert(r.cost>=r.signalCost+r.gripCost+r.loadCost&&r.energy10<=r.energy50&&r.energy50<=r.energy90,at);
        assert(!r.firstDraw||r.firstSplit&&r.firstDraw>r.firstSplit,at);
        assert.equal(r.moves,r.gain+r.loss+r.both+r.neither+r.expired+r.absent+r.newEra+r.censored,at);
        assert(r.lights<=r.moves&&r.footprints<=r.moves&&r.distance<=2*r.moves,at);
        if(working){
            const control=data[i-4];
            assert(r.ruleHash&&r.bodyHash&&r.lightHash,at);
            assert.equal(r.firstSplit,control.firstSplit);
            assert.equal(r.firstDraw,control.firstDraw);
            assert.equal(Boolean(r.moves),Boolean(r.firstSplit));
            if(!r.firstSplit){
                for(const k of ['hash','tideHash','rng','bodyTicks','decisions','food','cost'])assert.equal(r[k],control[k],at+' '+k);
            }
            if(seed<=71004&&tick===28800)
                assert.deepEqual([r.hash,r.tideHash,r.moves,r.gain,r.loss,r.blocked,r.unresolved],pilot[seed-71001],at);
        }else{
            assert(!r.ruleHash&&!r.bodyHash&&!r.lightHash&&!r.moves&&!r.blocked&&!r.unresolved,at);
            const v=old.find(p=>p.seed===seed&&p.tick===tick);
            for(const k of Object.keys(v))if(Object.hasOwn(r,k))assert.equal(r[k],v[k],at+' '+k);
            if(tick===28800){
                const c=costs.find(p=>p.seed===seed),u=sites.find(p=>p.seed===seed);
                // The additional unpriced capacity control covered block one only.
                if(seed<=71024)assert(c&&c.hash===r.hash&&c.tideHash===r.tideHash&&Math.abs(c.cost-r.cost)<1e-6,at);
                assert(u.hash===r.hash&&u.tideHash===r.tideHash&&u.placements===r.placements,at);
            }
        }
    }
}
function collect(last){
    const data=[];
    for(let seed=71001;seed<=last;seed++){
        const native=[...rows(seed+'-native.csv')];
        assert.equal(native.length,8);
        for(const rules of [3,100]){
            const observed=[...rows(seed+'-'+rules+'.csv')];
            assert.equal(observed.length,4);
            const plain=native.filter(v=>v.rules===rules);
            assert.equal(plain.length,4);
            for(const [j,r] of observed.entries()){
                for(const k of identity)assert.equal(r[k],plain[j][k],[seed,rules,r.tick,k].join('/'));
                data.push({...r,...plain[j]});
            }
        }
    }
    check(data,last);
    write('Field.csv',data);
    console.log('PASS through',last,data.length,'matched production and counter checkpoints, ordinary archive and pilot endpoints');
}
if(require.main===module)collect(Number(process.argv[2]));
module.exports={check};
