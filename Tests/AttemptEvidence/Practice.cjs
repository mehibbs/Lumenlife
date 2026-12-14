// Independent audit of the locked constructed pilot. No dependency on the
// practice implementation, inferred actions or natural opportunity counts.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {createHash}=require('node:crypto');
const [pilot,teaching]=process.argv.slice(2);
assert(pilot&&teaching,'Supply the pilot and teaching output folders');
function read(folder,file,digest){
    const bytes=fs.readFileSync(path.join(folder,file));
    assert.equal(createHash('sha256').update(bytes).digest('hex'),digest,file);
    if(file.endsWith('.log'))return;
    const [header,...lines]=bytes.toString('utf8').trimEnd().split(/\r?\n/);
    const keys=header.split(',');
    return lines.map(line=>{
        const values=line.split(',');
        assert.equal(values.length,keys.length);
        return Object.fromEntries(keys.map((k,i)=>[k,values[i]===''?null:Number.isFinite(+values[i])?+values[i]:values[i]]));
    });
}
const attempts=read(pilot,'Attempts.csv','516299d37adc9b295cb91adc993f0e0553e1a893f785cf14a060eecc37e3d078');
const feedback=read(pilot,'Feedback.csv','724310cc9769e3a20f859246c55f686a4cac7f6c94d5c290ffa9fd8a368157c7');
const lessons=read(teaching,'Lessons.csv','8a0b4e78a2de0a3f196f631b6d91af433b96b9b4983408f7166fb7c0d98a8b65');
const transfer=read(teaching,'Transfer.csv','6428876b42347f2097e94df595f271cd7588d72febd92e13cd3e269fe09b32ad');
read(pilot,'Checks.log','6c6f9407da00c5e4ad4aa8f2843aaa8322d400c6032cb2379aef939cab650f5f');
read(teaching,'Checks.log','3c83d49e9471ae71be6d6aa5798d234ace09004258e4ac6af76e05c545ce5ba5');
assert.deepEqual([attempts.length,feedback.length,lessons.length,transfer.length],[656,32,8,48]);
const paid=r=>r.absorbed>0;
const trials=attempts.filter(r=>!['practice','distract'].includes(r.phase));
assert.equal(trials.length,576);
const sets=Map.groupBy(trials,r=>[r.id,r.phase,r.route,r.side,r.rotated].join('/'));
assert.equal(sets.size,144);
for(const group of sets.values()){
    assert.deepEqual(group.map(r=>r.arm).sort(),['frozen','practiced','reset','shuffled']);
    for(const k of ['block','lightDistance','handGap','rng'])assert(group.every(r=>r[k]===group[0][k]),k);
    for(const r of group)assert(Math.abs(r.absorbed-r.movementCost-r.signalCost-r.net)<.001);
}
for(const arm of ['practiced','frozen','reset','shuffled']){
    const choose=(route,phase='delay')=>trials.filter(r=>r.arm===arm&&r.phase===phase&&r.route===route&&r.rotated);
    const first=choose('inward');
    assert.deepEqual([...Map.groupBy(first,r=>r.id).values()].map(g=>g.length),[2,2,2,2]);
    assert.equal(first.filter(paid).length,5);
    assert.equal(choose('direct').filter(paid).length,8);
    for(const stage of ['delay','reversedDelay'])assert.equal(choose('outward',stage).filter(r=>r.pushes).length,4);
    console.log(arm,'delayed rotated inward 5/8, mean net',first.reduce((s,r)=>s+r.net,0)/8,
        'outward with pushes 4/8 before and after reversal');
}
for(const f of feedback){
    const a=attempts.filter(r=>r.arm==='practiced'&&r.phase==='practice'&&r.id===f.id&&r.block===f.block);
    assert.equal(a.length,1);assert.equal(a[0].mealTick,f.mealTick);
    if(f.decisionTick)assert(f.decisionTick>f.mealTick&&f.decisionTick<=f.mealTick+6&&f.gripTraceL1>0);
    else assert(!f.mealTick&&f.gripTraceL1===null);
}
for(const pupil of [2,3]){
    const classes=lessons.filter(r=>r.pupil===pupil);
    assert.equal(classes.length,4);
    const accepted=classes.filter(r=>r.acceptedTick).length;
    const sample=transfer.filter(r=>r.pupil===pupil);
    for(const group of Map.groupBy(sample,r=>r.arm).values()){
        assert.equal(group.length,6);
        assert.equal(group.filter(paid).length,pupil===2?6:3);
        assert(group.every(r=>r.accepted===accepted));
    }
    for(const group of Map.groupBy(sample,r=>[r.phase,r.side].join('/')).values())
        assert(group.every(r=>r.rng===group[0].rng&&paid(r)===paid(group[0])));
    console.log('Pupil',pupil,'accepted',accepted,'of four. Identical paid outcomes across histories.');
}
console.log('PASS four CSVs and both logs byte-identical, feedback with active trace',feedback.filter(r=>r.decisionTick).length);
