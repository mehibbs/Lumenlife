'use strict';
// Check the retained pairs alone, or reconstruct them from both native runs.
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const {createHash}=require('node:crypto');
const {parseArgs}=require('node:util');
const archive=path.resolve(__dirname,'../../Notes/Data/10.2/Practice');
const arms=['practiced','frozen','reset','shuffled'],ids=[1,2,3,4],sides=[-1,1];
const routes=['inward','outward','direct'],contexts=['immediate','delay','rotated'];
const read=(dir,name)=>fs.readFileSync(path.join(dir,name),'utf8').replaceAll('\r\n','\n');
const digest=text=>createHash('sha256').update(text).digest('hex');
const tick=x=>Number.isInteger(x)&&x>=0&&x<=96;
const round=x=>Number(x.toFixed(6));

function parse(text){
    const [header,...lines]=text.trimEnd().split('\n'),names=header.split(',');
    assert.equal(new Set(names).size,names.length);
    return lines.map(line=>{
        const fields=line.split(',');
        assert.equal(fields.length,names.length);
        return Object.fromEntries(names.map((key,i)=>{
            const v=fields[i];
            return [key,v!==''&&Number.isFinite(+v)?+v:v];
        }));
    });
}
function csv(rows){
    const keys=Object.keys(rows[0]);
    return [keys.join(','),...rows.map(r=>keys.map(k=>r[k]).join(',')),''].join('\n');
}
function one(rows,keys){
    const found=rows.filter(row=>Object.entries(keys).every(([k,v])=>row[k]===v));
    assert.equal(found.length,1,'Expected one row for '+JSON.stringify(keys));
    return found[0];
}
function visit(row,arm){
    const held=row[arm+'Held'],moves=row[arm+'Moves'],meal=row[arm+'Meal'];
    assert(tick(held)&&tick(meal)&&tick(moves)&&Number.isFinite(row[arm+'Net']));
    if(moves)assert(held&&held+moves<=(meal||97));
    assert(Number.isFinite(row[arm+'Effort'])&&row[arm+'Effort']>=0);
}

// Keep a meal tick only if the single was actually absorbed. Each light in
// these fixtures is fresh and there is room for the entire meal.
function addArm(row,a){
    assert.equal(a.mealTick>0,a.absorbed>0);
    assert.equal(a.eater,a.mealTick?a.id:0);
    assert(tick(a.firstPush)&&!!a.firstPush===!!a.pushes&&a.pushes<=a.loadedTicks);
    if(a.pushes)assert(a.firstPush>=a.firstHeld&&a.firstPush+a.pushes<=(a.mealTick||97));
    assert(a.effort>=0&&a.movementCost>=a.effort&&a.signalCost>=0);
    // The native fixture checks exact energy after each float subtraction.
    assert(Math.abs(a.absorbed-a.movementCost-a.signalCost-a.net)<.001);
    row[a.arm+'Held']=a.firstHeld;
    row[a.arm+'Moves']=a.pushes;
    row[a.arm+'Meal']=a.mealTick;
    row[a.arm+'Effort']=a.effort;
    row[a.arm+'Net']=a.net;
}
function exposure(block){
    const i=block%5,edge=i===4;
    return {route:edge?'edge':block<5?'inward':'outward',side:edge||i%2?1:-1};
}
function compact(attempts,feedback){
    assert.equal(attempts.length,656);
    assert.equal(feedback.length,32);
    const Training=[],Pairs=[];
    const draws=new Map();
    function pair(keys,block,conditions){
        const row={};
        let start;
        for(const arm of conditions){
            const a=one(attempts,{...keys,block,arm});
            const physical=[a.lightDistance,a.handGap,a.rng];
            if(start)assert.deepEqual(physical,start);
            start=physical;
            assert(Number.isInteger(a.rng)&&a.handGap>0);
            if(keys.route!=='edge'){
                assert(a.lightDistance>18&&a.handGap<10.5);
                row.gap=round(a.lightDistance-18);
            }else row.gap='';
            if(draws.has(block))assert.equal(draws.get(block),a.rng);
            draws.set(block,a.rng);
            addArm(row,a);
        }
        return row;
    }
    for(const id of ids){
        for(let block=0;block<10;block++){
            const {route,side}=exposure(block),edge=route==='edge';
            const r=pair({id,phase:edge?'distract':'practice',route,side,rotated:0},block,arms.slice(0,2));
            const f=edge?null:one(feedback,{id,block});
            if(f)assert.equal(f.mealTick,r.practicedMeal);
            Training.push({block,id,route,side,...r,decisionTick:f?.decisionTick??0,reward:f?.reward??'',
                error:f?.error??'',gripTraceL1:f?.gripTraceL1??''});
        }
        for(const reverse of [0,1])for(const context of contexts){
            const phase=context==='immediate'?(reverse?'reversed':'immediate'):(reverse?'reversedDelay':'delay');
            for(const [i,route] of routes.entries())for(const side of sides){
                const data=pair({id,phase,route,side,rotated:+(context==='rotated')},10+i,arms);
                Pairs.push({reverse,context,id,route,side,...data});
            }
        }
    }
    assert.equal(new Set(draws.values()).size,13);
    return {Training,Pairs};
}

function checkTraining(training){
    assert.equal(training.length,40);
    for(const id of ids)for(let block=0;block<10;block++){
        const r=one(training,{id,block,...exposure(block)}),edge=r.route==='edge';
        assert(edge?r.gap==='':r.gap>0);
        for(const arm of arms.slice(0,2)){
            visit(r,arm);
            if(edge)assert(!r[arm+'Held']&&!r[arm+'Meal']);
        }
        const next=r.practicedMeal?1+6*Math.ceil(r.practicedMeal/6):0;
        assert.equal(r.decisionTick,next<=96?next:0);
        const values=[r.reward,r.error,r.gripTraceL1];
        if(r.decisionTick)assert(values.every(Number.isFinite)&&Math.abs(r.error)<=1.5&&r.gripTraceL1>=0);
        else assert(values.every(v=>v===''));
    }
}
function summary(pairs){
    assert.equal(pairs.length,144);
    const rows=[];
    for(const reverse of [0,1])for(const context of contexts)for(const route of routes){
        const set=ids.flatMap(id=>sides.map(side=>one(pairs,{reverse,context,route,id,side})));
        assert(set.every(r=>r.gap>0&&r.gap===set[0].gap));
        const count=f=>set.filter(f).length;
        const mean=f=>round(set.reduce((sum,r)=>sum+f(r),0)/set.length);
        for(const arm of arms){
            for(const r of set)visit(r,arm);
            const paid=r=>r[arm+'Meal']>0,pushed=r=>r[arm+'Moves']>0;
            rows.push({reverse,context,route,arm,starts:set.length,
                noHold:count(r=>!r[arm+'Held']),pushed:count(pushed),paid:count(paid),
                paidAfterPush:count(r=>paid(r)&&pushed(r)),
                practicedOnly:count(r=>r.practicedMeal&&!paid(r)),armOnly:count(r=>!r.practicedMeal&&paid(r)),
                meanEffort:mean(r=>r[arm+'Effort']),meanNet:mean(r=>r[arm+'Net']),
                practicedMinusArm:mean(r=>r.practicedNet-r[arm+'Net'])});
        }
    }
    return rows;
}

function checkTeaching(lessons,transfer){
    assert.equal(lessons.length,8);
    let expected=0,previousDonor=false;
    for(const pupil of [2,3]){
        let accepted=0,donor=true;
        for(const [i,route] of ['edge','inward','direct','direct'].entries()){
            const r=one(lessons,{pupil,teacher:pupil-1,ordinal:i+1,route,donor:pupil+2});
            assert(tick(r.meal)&&tick(r.decision)&&r.decision<=r.meal);
            if(!r.meal)assert(!r.gain&&!r.offers&&!r.acceptedTick);
            else{
                assert(r.gain>0&&r.decision>0);
                if(!r.donorMeal)donor=false;
            }
            if(r.acceptedTick){
                assert(r.offers>0&&r.acceptedTick<=31&&r.acceptedTick%6===1);
                accepted++;
            }
        }
        const copies=['kept','omitted'];
        if(donor)copies.push('donor');
        if(pupil===3)copies.push('viaOmit',...(previousDonor?['viaDonor']:[]));
        for(const phase of contexts)for(const side of sides){
            const original=one(transfer,{pupil,phase,side,accepted,arm:'kept'});
            for(const arm of copies){
                const r=one(transfer,{pupil,phase,side,arm,accepted,rng:original.rng});
                assert(tick(r.mealTick)&&tick(r.firstHeld)&&tick(r.pushes));
                assert.equal(r.mealTick>0,r.absorbed>0);
                expected++;
            }
        }
        previousDonor=donor;
    }
    assert.equal(transfer.length,expected);
}

function reconstruct(pilot,teaching){
    const Inputs=[];
    function load(dir,file){
        const text=read(dir,file+'.csv');
        const rows=parse(text);
        Inputs.push({file,rows:rows.length,sha256:digest(text)});
        return rows;
    }
    assert.match(read(pilot,'Checks.log'),/PASS rule 100, 67584 ticks, 656 starts, 80 exposures, 576 frozen tests/);
    assert.match(read(teaching,'Checks.log'),/PASS separate two-link fixture/);
    const data=compact(load(pilot,'Attempts'),load(pilot,'Feedback'));
    return {...data,Lessons:load(teaching,'Lessons'),Transfer:load(teaching,'Transfer'),Inputs};
}

function main(){
    const flag={type:'string'};
    const {values:{pilot,teaching,out}}=parseArgs({options:{pilot:flag,teaching:flag,out:flag}});
    assert((pilot&&teaching)||(!pilot&&!teaching&&!out),'Supply both native result directories');
    const names=['Pairs','Training','Lessons','Transfer','Inputs'];
    const data=pilot?reconstruct(pilot,teaching):Object.fromEntries(names.map(k=>[k,parse(read(archive,k+'.csv'))]));
    checkTraining(data.Training);
    checkTeaching(data.Lessons,data.Transfer);
    data.Summary=summary(data.Pairs);
    assert.deepEqual(data.Inputs.map(r=>r.file),['Attempts','Feedback','Lessons','Transfer']);
    assert.deepEqual(data.Inputs.map(r=>r.rows),[656,32,8,data.Transfer.length]);
    for(const r of data.Inputs){
        assert.match(r.sha256,/^[0-9a-f]{64}$/);
        if(data[r.file]){
            assert.equal(r.rows,data[r.file].length);
            assert.equal(r.sha256,digest(csv(data[r.file])));
        }
    }
    if(out)fs.mkdirSync(out,{recursive:true});
    for(const [name,rows] of Object.entries(data)){
        const file=name+'.csv';
        if(out)fs.writeFileSync(path.join(out,file),csv(rows));
        else assert.equal(csv(rows),read(archive,file),file+' mismatch');
    }
    const primary=data.Summary.filter(r=>!r.reverse&&r.context==='rotated'&&r.route==='inward');
    console.log('Paid inward after distraction and rotation',primary.map(r=>r.arm+' '+r.paid+'/'+r.starts).join(', '));
    console.log('PASS 40 exposure pairs, 144 matched four-way tests and two teaching links',
        out?'written':pilot?'matched from native files':'checked from archive');
}
if(require.main===module)main();
module.exports={parse,compact,summary,checkTraining,checkTeaching};
