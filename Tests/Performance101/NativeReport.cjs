// Analyse the same six input ticks at both repetition counts. Only the
// step call (and its bracket) is timed. Never choose the faster plateau.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const keys='seed,rule,tick,loaded,pop,held,heldA,heldB,rng,worldA,worldB,round,cycles,first,calls,hz,empty,a,b';
const median=xs=>{
    const sorted=xs.slice().sort((a,b)=>a-b);
    return (sorted[1]+sorted[2])/2;
};
const total=(rows,k)=>rows.reduce((sum,r)=>sum+r[k],0);
function verify(rows,load){
    const rules=load?[3,4,100,101]:[3,4,100];
    assert.equal(rows.length,rules.length*6*2*4*2);
    const results=[];
    let i=0;
    for(const rule of rules){
        let previous=9599;
        const group=rows.slice(i,i+96);
        for(let phase=0;phase<6;phase++){
            const base=rows[i];
            assert(base.tick>previous&&base.tick<11760);
            previous=base.tick;
            for(const loaded of [0,1]){
                const first=rows[i];
                assert.equal(first.held>0,!!loaded);
                assert(first.pop>0&&first.pop<=256&&first.held<=first.pop);
                if(rule!==101)assert(first.worldA===first.worldB&&first.heldA===first.heldB);
                for(let round=1;round<=4;round++)for(const cycles of [2,4]){
                    const r=rows[i++];
                    assert(Object.values(r).every(n=>Number.isSafeInteger(n)&&n>=0));
                    for(const k of ['tick','rng','pop'])assert.equal(r[k],base[k],k);
                    for(const k of ['held','heldA','heldB','worldA','worldB'])assert.equal(r[k],first[k],k);
                    assert(r.seed===91638&&r.rule===rule&&r.loaded===loaded&&r.round===round);
                    assert(r.cycles===cycles&&r.calls===cycles*2);
                    assert.equal(r.first,(round+Number(cycles===4)+r.tick)%2);
                    assert(r.hz===rows[0].hz&&r.hz>0);
                }
            }
        }
        for(const loaded of [0,1]){
            const costs=[];
            for(const cycles of [2,4]){
                const block=group.filter(r=>r.loaded===loaded&&r.cycles===cycles);
                const a=[],b=[],delta=[];
                for(let round=1;round<=4;round++){
                    const runs=block.filter(r=>r.round===round);
                    const unit=1e6/(total(runs,'calls')*runs[0].hz);
                    const left=(total(runs,'a')-total(runs,'empty'))*unit;
                    const right=(total(runs,'b')-total(runs,'empty'))*unit;
                    assert(left>0&&right>0,'Clock cannot resolve a positive paired interval');
                    a.push(left);b.push(right);delta.push(100*(right/left-1));
                }
                const oneRound=block.filter(r=>r.round===1);
                costs.push({rule,loaded,cycles,held:total(oneRound,'held'),afterA:total(oneRound,'heldA'),
                    afterB:total(oneRound,'heldB'),baseUs:median(a),trialUs:median(b),changePct:median(delta),
                    minPct:Math.min(...delta),maxPct:Math.max(...delta)});
            }
            const flags=costs.map(c=>c.changePct>20);
            const status=flags[0]!==flags[1]?'order_or_repetition_sensitive':flags[0]?'over20':'within20';
            for(const cost of costs)results.push({...cost,status});
        }
    }
    return results;
}
function fixture(){
    const rows=[];
    for(const rule of [3,4,100,101])for(let tick=9600;tick<9606;tick++)for(const loaded of [0,1]){
        for(let round=1;round<=4;round++)for(const cycles of [2,4]){
            const calls=cycles*2;
            rows.push({seed:91638,rule,tick,loaded,pop:50,held:loaded,heldA:1,heldB:1,rng:22,
                worldA:2,worldB:rule===101?3:2,round,cycles,first:(round+Number(cycles===4)+tick)%2,
                calls,hz:1e6,empty:calls,a:11*calls,b:13*calls});
        }
    }
    assert(verify(rows,true).every(r=>r.status==='within20'&&r.baseUs===10&&r.trialUs===12));
    assert.equal(verify(rows.slice(0,288),false).length,12);
    for(const field of ['first','worldA','held','cycles','rng','hz']){
        const wrong=rows.map(r=>({...r}));wrong[1][field]++;
        assert.throws(()=>verify(wrong,true));
    }
    assert.throws(()=>verify(rows.slice(1),true));
    assert.throws(()=>verify(rows,false));
    assert.throws(()=>verify(rows.map(r=>({...r,a:r.empty})),true));
    assert(verify(rows.map(r=>({...r,b:r.b+(r.cycles===4?1:0)})),true)
        .every(r=>r.status==='order_or_repetition_sensitive'));
    console.log('PASS synthetic paired orders, repetition sensitivity, exact controls, timer floor and missing rows');
}
if(process.argv[2]==='--self-test')fixture();
else{
    const folder=process.argv[2],choice=process.argv[3];
    assert(['original','load'].includes(choice));
    const [header,...data]=fs.readFileSync(path.join(folder,'Native.csv'),'utf8').trimEnd().split(/\r?\n/);
    assert.equal(header,keys);
    const fields=keys.split(',');
    const rows=data.map(line=>{
        const parts=line.split(',');
        assert(parts.length===fields.length&&parts.every(x=>/^\d+$/.test(x)));
        return Object.fromEntries(fields.map((k,i)=>[k,Number(parts[i])]));
    });
    const results=verify(rows,choice==='load');
    fs.writeFileSync(path.join(folder,'Hot.csv'),[Object.keys(results[0]).join(','),
        ...results.map(r=>Object.values(r).join(','))].join('\n')+'\n');
    console.table(results);
}
