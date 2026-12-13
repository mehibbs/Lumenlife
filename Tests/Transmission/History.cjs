// The viewer has no simulation hooks. Compare the archived paths to the
// intact native replay and join the two treatments to the study on actual IDs.
'use strict';
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict');
function read(name) {
    const [header,...lines]=fs.readFileSync(name,'utf8').trim().split(/\r?\n/);
    const keys=header.split(',');
    return lines.map(line=>{
        const values=line.split(',');
        assert.equal(keys.length,values.length);
        return Object.fromEntries(keys.map((key,i)=>{
            assert(values[i]&&Number.isFinite(+values[i]));
            return [key,+values[i]];
        }));
    });
}
const study=read('Light-71001-0.csv'),rows=read('LightHistory.csv');
assert.equal(rows.length,6);
const literal=x=>Number(x).toFixed(6)+'f';
const data=['// Ordinary 71001, era 1, receiver #5. Verified by Tests/Transmission/History.cjs.',
            '// Offsets from the receiver at sensing, in world units. One point per native tick.'];
for(const i of [0,1,2]){
    const a=rows[2*i],b=rows[2*i+1];
    assert(a.tick===17+i*240&&a.sender===(i===2?14:13)&&a.arm===0&&b.arm===1);
    for(const key of ['tick','sender','originX','originY','senderX','senderY','pulse'])assert.equal(a[key],b[key]);
    const pair=study.filter(r=>r.epoch===1&&r.tick===a.tick&&r.receiver===5&&r.sender===a.sender&&r.arm<=1);
    assert.equal(pair.length,2);
    for(const row of [a,b]){
        const trial=pair[row.arm];
        assert.equal(row.arm,trial.arm);
        assert(row.pulse===trial.pulse&&row.pos===trial.positive&&row.neg===trial.negative&&row.side===trial.signed);
        assert(row.turn===trial.turn&&trial.alive&&trial.senderAlive&&!trial.teacher);
        assert(Math.abs(Math.hypot(row.senderX-row.originX,row.senderY-row.originY)-trial.distance)<.0001);
    }
    assert(a.pos>b.pos&&!a.neg&&!b.neg&&!b.side);
    assert.equal((a.turn>0)!==(b.turn>0),i!==0);
    assert.equal(b.pos>0,i===2);
    function point(x,y) {
        return '{'+(x-a.originX).toFixed(3)+'f,'+(y-a.originY).toFixed(3)+'f}';
    }
    data.push('{'+a.tick+', '+a.sender+', '+point(a.senderX,a.senderY)+', '+
              [a.pulse,a.pos,b.pos,a.turn,b.turn].map(literal).join(', ')+',');
    for(const row of [a,b]){
        data.push('    {');
        const points=Array.from({length:96},(_,j)=>point(row['x'+j],row['y'+j]));
        for(let j=0;j<96;j+=4)data.push('        '+points.slice(j,j+4).join(', ')+',');
        data.push('    },');
    }
    data.push('},');
}
const generated=data.join('\n')+'\n';
fs.writeFileSync('LightPaths.inl',generated);
if(Number(process.argv[2])){
    const source=path.join(__dirname,'../../Source/Lumenlife/LightPaths.inl');
    assert.equal(fs.readFileSync(source,'utf8').replaceAll('\r\n','\n'),generated);
}
console.log('Verified three direct receptions, three masked comparisons and 576 native path samples.');
