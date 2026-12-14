'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {json,plan,sha,validDigest,write}=require('./Common.cjs');
const {endpoints,capture,frames}=require('./Frames.cjs');
const {live}=require('./Live.cjs');
function report(command,out,id,attempt){
    if(command==='plan')return console.log(JSON.stringify(plan(),null,2));
    if(command==='endpoints')return endpoints(path.join(out,'Endpoints.csv'));
    const seal=json(path.join(out,'Seal.json'));
    assert.match(seal.head,/^[a-f0-9]{40}$/);
    validDigest(seal.shipping);
    validDigest(seal.cook);
    for(const name of ['Plan.json','Endpoints.csv'])assert.equal(sha(path.join(out,name)),seal.inputs[name],name);
    assert.deepEqual(json(path.join(out,'Plan.json')),plan(),'launch plan');
    if(command==='sample'){
        const job=plan().frames.find(r=>r.id===id);
        assert(job&&/^[123]$/.test(attempt),'unknown trial');
        return capture(job,path.join(out,'Frames',id+'-'+attempt),+attempt,seal.shipping,endpoints(path.join(out,'Endpoints.csv')));
    }
    assert(['frames','live','report'].includes(command));
    const output={head:seal.head,shipping:seal.shipping,cook:seal.cook,inputs:seal.inputs};
    const files=['Plan.json','Endpoints.csv'];
    if(command==='frames'||(command==='report'&&fs.existsSync(path.join(out,'Frames')))){
        output.fixed=frames(out,seal.shipping);
        files.push('Frames.csv','Frames-ms.csv','Pairs.csv','Summary.csv','Frames/Host.json');
    }
    if(command==='live'||(command==='report'&&fs.existsSync(path.join(out,'Live')))){
        const probe=json(path.join(out,'Probe.json'));
        validDigest(probe.shipping);
        assert(probe.shipping!==seal.shipping&&probe.original===seal.shipping&&probe.cook===seal.cook&&
            probe.head===seal.head,'diagnostic identity');
        output.probe=probe;
        output.live=live(out,probe.shipping);
        files.push('LiveSummary.csv','LiveStates.csv','Live/Host.json','Probe.json');
    }
    assert(output.fixed||output.live,'no measurements');
    const name=command==='report'?'Report':command==='frames'?'Frames':'Live';
    output.complete=!!(output.fixed&&output.live);
    output.needsReview=!!(output.fixed?.repeat.length||output.live?.misses.length);
    fs.writeFileSync(path.join(out,name+'.json'),JSON.stringify(output,null,2)+'\n');
    files.push(name+'.json');
    write(path.join(out,name+'Hashes.csv'),files.map(file=>({file,sha256:sha(path.join(out,file)),head:seal.head})));
    if(output.needsReview){
        console.error('Review the retained p95 comparisons or clock misses in '+name+'.json');
        return false;
    }
    return true;
}
if(require.main===module&&report(...process.argv.slice(2))===false)process.exitCode=2;
module.exports={report};
