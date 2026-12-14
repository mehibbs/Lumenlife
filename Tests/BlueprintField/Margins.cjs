'use strict';
// Start with raw historical rows. No imports from the older surveys.
const assert = require('node:assert/strict');
const {archive,index,arms,horizons,blocks,mean,round} = require('./Tables.cjs');

const values = {
    food:r=>r.food, lumeSeconds:r=>r.bodyTicks/16, births:r=>r.births, effective:r=>r.effective,
    extinctPct:r=>100*Number(r.firstEmpty>0), sustainedPct:r=>100*r.turnTicks/r.bodyTicks,
    shared:r=>r.shared, sitePct:r=>100*Number(r.firstSite>0)
};

// Generate the prescribed sequence of whole-sea draws once per block size.
const indices = new Map();
function resample(changes) {
    const n = changes.length;
    if (!indices.has(n)) {
        let state = 90317;
        indices.set(n,Uint8Array.from({length:n*10000},()=>{
            state = (1664525*state+1013904223) % 2**32;
            return Math.floor(state*n/2**32);
        }));
    }
    const draws = indices.get(n), means = new Float64Array(10000);
    let cursor = 0;
    for (let i=0; i<means.length; ++i) {
        let sum = 0;
        for (let k=0; k<n; ++k) sum += changes[draws[cursor++]];
        means[i] = sum/n;
    }
    means.sort();
    return [means[249],means[9749]];
}

// Invert both tails directly. Binomial coefficients through 48 fit in
// integer precision and the small sample needs no asymptotic approximation.
function binomial(n,k) {
    assert(0<=k && k<=n && n<=48);
    function bound(first,last,rising) {
        let l=0, h=1;
        for (let step=0; step<56; ++step) {
            const p = (l+h)/2;
            let mass = 0, choose = 1;
            for (let j=0; j<=last; ++j) {
                if (j>=first) mass += choose * p**j * (1-p)**(n-j);
                choose = choose*(n-j)/(j+1);
            }
            if ((mass<.0125)===rising) l=p;
            else h=p;
        }
        return (l+h)/2;
    }
    return [k===0 ? 0 : bound(k,n,true), k===n ? 1 : bound(0,k,false)];
}

function estimate(metric,control,candidate) {
    assert(control.length && control.length===candidate.length);
    assert(control.concat(candidate).every(x=>Number.isFinite(x)&&x>=0));
    const ratio = !metric.endsWith('Pct'), site = metric==='sitePct', empty = metric==='extinctPct';
    const d = candidate.map((x,i)=>x-(ratio ? .9 : 1)*control[i]);
    let lo,hi;
    if (site||empty) {
        const up = binomial(d.length,d.filter(x=>x>0).length);
        const down = binomial(d.length,d.filter(x=>x<0).length);
        lo=100*(up[0]-down[1]);
        hi=100*(up[1]-down[0]);
    } else [lo,hi] = resample(d);
    const limit = ratio ? 0 : site||empty ? 5 : .10;
    const sign = ratio||site ? 1 : -1;
    const gap = limit+sign*mean(d);
    const bottom = limit+Math.min(sign*lo,sign*hi);
    const top = limit+Math.max(sign*lo,sign*hi);
    const zeroControl = Number(mean(control)===0);
    const clear = Number(bottom>0 && !(ratio && zeroControl));
    return {test:ratio?'above90pct':site?'lossUnder5pp':empty?'under5pp':'under0.10pp',
        gap:round(gap),bottom:round(bottom),top:round(top),clear,adverse:Number(gap<0),
        status:clear?'clear':top<0?'harm':'unresolved',zeroControl};
}

function validate(rows) {
    const get = index(rows,['seed','rules','tick']);
    for (let seed=71001; seed<=71048; ++seed) for (const tick of horizons) {
        for (const rule of arms) {
            const r = get(seed,rule,tick);
            assert.equal(r.population,30*r.epoch+r.births-r.deaths);
            assert(r.bodyTicks>0 && r.turnTicks<=r.bodyTicks && r.lines<=30 && r.effective<=r.lines);
            assert(!r.firstEmpty || (r.firstEmpty<=tick && !r.effective && !r.lines));
            assert(r.firstSite<=tick && r.topHeld<=r.held && r.zeroMeals<=r.singles);
            assert(r.food>=r.singleEnergy && r.cost>=r.signalCost+r.gripCost+r.loadCost);
            assert.equal(r.moves,r.gain+r.loss+r.both+r.neither+r.expired+r.absent+r.newEra+r.censored);
            if (rule===10102) {
                const fixed = get(seed,10101,tick);
                for (const k of Object.keys(r)) if (!['rules','bodyHash','ruleHash'].includes(k))
                    assert.equal(r[k],fixed[k],'Marker leak '+[seed,tick,k].join('/'));
            }
        }
    }
    assert.equal(rows.length,48*arms.length*horizons.length);
    return get;
}

function reproduce(rows) {
    const get = validate(rows);
    const older = archive('10.0','Field');
    assert.equal(older.length,384);
    const divergence = index(archive('10.1','Divergence'),['seed','control','candidate']);
    const old = index(older,['seed','rules','tick']);
    for (let seed=71001; seed<=71048; ++seed) {
        const d = divergence(seed,3,100);
        for (const tick of horizons) for (const rule of [3,100]) {
            const r = get(seed,rule,tick);
            for (const [k,v] of Object.entries(old(seed,rule,tick)))
                assert.equal(v,Object.hasOwn(r,k) ? r[k] : (d[k]<=tick ? d[k] : 0),[seed,tick,rule,k].join('/'));
        }
    }
    const keys = ['first','n','minutes','metric'];
    const expected = index(archive('10.1','Margins'),['control','candidate',...keys]);
    const initial = index(archive('10.0','Margins'),keys);
    const comparisons = [[3,100],[3,10101],[100,10101],[3,10102],[100,10102],
        [3,101],[100,101],[10101,101],[10102,101]];
    const results = [];
    for (const [first,n] of blocks) for (const [control,candidate] of comparisons) {
        for (const minutes of [10,12,30]) for (const [metric,extract] of Object.entries(values)) {
            if ((minutes===12)!==(metric==='sitePct')) continue;
            const samples = [control,candidate].map(rule=>
                Array.from({length:n},(_,i)=>extract(get(first+i,rule,minutes*960))));
            const facts = estimate(metric,...samples);
            const row = {control,candidate,first,n,minutes,metric,...facts};
            const ref = [first,n,minutes,metric];
            const targets = [expected(control,candidate,...ref)];
            if (control===3 && candidate===100) targets.push(initial(...ref));
            for (const target of targets) for (const [key,value] of Object.entries(target))
                assert.equal(row[key],value,[control,candidate,...ref,key].join('/'));
            results.push(row);
        }
    }
    assert.equal(results.length,405);
    return results;
}

if (require.main===module) {
    const rows = archive('10.1','Field');
    const results = reproduce(rows);
    const empty = Array(24).fill(0);
    const noDiscordance = estimate('extinctPct',empty,empty);
    assert(noDiscordance.bottom<0 && noDiscordance.top>0 && !noDiscordance.clear);
    assert(!estimate('shared',empty,empty.map(()=>1)).clear);
    assert.equal(estimate('food',empty.map(()=>10),empty).status,'harm');
    assert.throws(()=>validate(rows.slice(1)),/Missing/);
    assert.throws(()=>validate([...rows,rows[0]]),/Duplicate/);
    const marker = rows.find(r=>r.rules===10102);
    assert.throws(()=>validate(rows.map(r=>r===marker?{...r,rng:r.rng+1}:r)),/Marker leak/);
    for (const control of [3,100]) for (const candidate of [100,10101,101]) {
        const cells = results.filter(r=>r.control===control && r.candidate===candidate && r.n===48);
        if (cells.length) console.log(control+' to '+candidate, ...['clear','harm','unresolved','adverse','zeroControl']
            .map(k=>k+'='+cells.filter(r=>r.status===k || r[k]===1).length));
    }
    console.log('PASS 960 historical checkpoints, 45 original and 405 allocation margins, rare and invalid cases');
}
module.exports = {reproduce,estimate,values,resample};
