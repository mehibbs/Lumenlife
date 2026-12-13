// Look up a recorded research estimate as of a replay tick. No simulation.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const key=r=>[r.run,r.seed,r.social,r.epoch,r.id,r.issue,r.ticks].join('/');
function index(starts,ends){
    const predictions=new Map(starts.map(r=>[key(r),r]));
    const results=new Map(ends.map(r=>[key(r),r]));
    assert.equal(predictions.size,starts.length);
    assert.equal(results.size,ends.length);
    return function view(subject,tick){
        const p=predictions.get(key(subject));
        if(!p||!Number.isInteger(tick)||p.issue>tick)return null;
        const actual=results.get(key(subject));
        return !actual||actual.revealed>tick?{prediction:p}:{prediction:p,actual};
    };
}
module.exports={key,index};
if(require.main===module){
    function read(file){
        const dir=path.join(__dirname,'../../Notes/Data/9.3/Forecasts/Score');
        const [header,...data]=fs.readFileSync(path.join(dir,file),'utf8').trim().split(/\r?\n/);
        const keys=header.split(',');
        return data.map(line=>Object.fromEntries(line.split(',').map((v,i)=>[keys[i],isNaN(+v)?v:+v])));
    }
    const [rules,...args]=process.argv.slice(2);
    const social=['wild','social'].indexOf(rules);
    const [id,issue,ticks,cursor]=args.map(Number);
    assert(social>=0&&args.length===4&&[id,issue,ticks,cursor].every(Number.isInteger)&&[6,24].includes(ticks),
        'Use node Tests/Forecasts/View.cjs wild|social id issue 6|24 cursor');
    const view=index(read('Issued.csv'),read('Revealed.csv'));
    const row=view({run:'score-709-'+social,seed:709,social,epoch:1,id,issue,ticks},cursor);
    if(!row)console.log('No research estimate for that animal and decision at this tick.');
    else{
        const {prediction:p,actual:a}=row;
        console.log('Research estimate in Sea 709',social?'Second Nature':'ordinary wild','#'+id,'at tick',issue);
        console.log('Contact in',p.binTouches,'of',p.binN,'similar earlier windows and',p.priorTouches,'of',p.priorN,'overall.');
        console.log('Contact score',p.contact.toFixed(3),'for the next',ticks,'ticks. Proximity comparison',p.simple.toFixed(3));
        if(!a)console.log('Awaiting the outcome.');
        else console.log(a.actualContact?'Contact':'No contact',a.died?'by death at tick':'in the window ending before the decision at tick',a.revealed);
    }
}
