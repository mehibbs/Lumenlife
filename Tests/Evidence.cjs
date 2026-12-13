// Verify checked-in results without running Unreal. Regenerate intervals first.
const fs=require('node:fs'),p=require('node:path'),assert=require('node:assert/strict');
const dir=p.join(__dirname,'../Notes/Data/6.0');
const rows=name=>{
    const [header,...lines]=fs.readFileSync(p.join(dir,name+'.csv'),'utf8').trim().split(/\r?\n/);
    const cols=header.split(',');
    return lines.map(line=>{
        const parts=line.split(',');
        assert.equal(parts.length,cols.length,name+': '+line);
        return Object.fromEntries(cols.map((key,j)=>[key,parts[j]]));
    });
};
const outcomes=rows('Outcomes'),decision=rows('Decision');
const at=(arm,tick)=>outcomes.find(r=>r.arm===arm&&+r.tick===tick);
assert.equal(+at('noop',6070).hash,320586941);
assert.equal(+at('one',7030).firstRngSplit,6396);
for(const arm of ['noop','one','movement','grip','all','swap']){
    const d=decision.filter(r=>r.arm===arm);
    assert.equal(d.length,5);
    for(const row of d){
        assert.equal(row.noise,decision[+row.axis].noise);
        assert.equal(+row.gainTick,6067);assert.equal(+row.partner,61);
    }
    assert.equal(+at(arm,6070).rng,+at('noop',6070).rng);
}
for(const arm of ['noop','one']){
    const path=rows('Paths').filter(r=>r.arm===arm);
    assert.equal(path.length,993);
    path.forEach((r,j)=>assert.equal(+r.tick,j+6038));
    for(const tick of [6070,6118,6178,6262,7030]){
        const a=at(arm,tick),m=path[tick-6038];
        assert.equal(+a.food,+m.food);
        assert(Math.abs(a.energy-m.energy)<1e-5);
    }
}
const worlds=new Map();
for(const [name,start,count,arms,ticks] of [
    ['Baseline',60001,64,3,2],['Pilot',61001,32,4,3],['Signals',61001,32,8,2],['Variants',61001,32,8,2]
]){
    const sample=rows(name),ids=new Set();
    assert.equal(sample.length,count*arms*ticks);
    for(const r of sample){
        assert(+r.seed>=start&&+r.seed<start+count&&+r.valid===1);
        const key=[r.seed,r.arm,r.tick].join('/');
        assert(!ids.has(key));ids.add(key);
        if(worlds.has(key))assert.equal(worlds.get(key),r.hash);
        worlds.set(key,r.hash);
    }
}
assert.equal(rows('Switch').length,576);
assert.equal(rows('Social').length,1536);
assert.equal(rows('Probe').length,32768);
for(const n of [1,2]){
    const a=rows('BaseCost'+n),b=rows('NewCost'+n);
    assert.equal(a.length,320);assert.equal(b.length,a.length);
    b.forEach((r,i)=>assert.equal(r.hash,a[i].hash));
}
for(const speed of [1,3,10])for(const v of ['Five','Six'])assert.equal(rows(v+speed).length,720);
const times=fs.readFileSync(p.join(dir,'Packaged.txt'),'utf8').trim().split(/\r?\n/);
for(const speed of [1,3,10]){
    const match=times.filter(line=>line.includes('live '+speed+'x'));
    assert.equal(match.length,2);
    assert.equal(match[0].split('tick ')[1],match[1].split('tick ')[1]);
}
console.log('PASS identities, decision noise, outcomes, paths, paired field hashes, trial counts and benchmark states.');
