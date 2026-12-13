'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {parseArgs}=require('node:util');
const {summarise,proof,paid,sum}=require('./Outcomes.cjs');
const archive=path.resolve(__dirname,'../../Notes/Data/10.0/Reeds');
const read=file=>fs.readFileSync(file,'utf8');
const round=x=>Number(x.toFixed(8));

// Each ratio is formed within a sea. Preserve empty seas in the counts,
// but never replace an undefined conditional fraction with a zero.
function rate(rows,numerator,denominator){
    const entries=rows.filter(r=>denominator(r)>0);
    return {
        numerator:round(sum(rows,numerator)),denominator:sum(rows,denominator),
        eligibleSeas:entries.length,zeroSeas:sum(entries,r=>numerator(r)===0),
        mean:entries.length?round(sum(entries,r=>numerator(r)/denominator(r))/entries.length):''
    };
}
function rates(seas,trials,outcomes){
    const rows=[];
    for(const cohort of ['development','repeat','all']){
        const sample=seas.filter(r=>cohort==='all'||(r.seed<=71024)===(cohort==='development'));
        const add=(unit,metric,set,n,d)=>rows.push({cohort,unit,metric,...rate(set,n,d)});
        for(const field of ['moves','lights','blocked','unresolved'])
            add('sea',field,sample,r=>r[field],()=>1);
        for(const field of ['repeatedLights','contestedLights','gainLights','lossLights','bothLights'])
            add('light',field,sample,r=>r[field],r=>r.lights);
        for(const field of ['extraMoves','contested'])add('move',field,sample,r=>r[field],r=>r.moves);
        for(const unit of ['move','first']){
            const set=sample.map(({seed})=>{
                const row=trials.find(r=>r.seed===seed&&r.unit===unit);
                const pair=arm=>outcomes.find(r=>r.seed===seed&&r.unit===unit&&r.arm===arm&&r.basis==='pair');
                return {...row,on:pair('on'),off:pair('off')};
            });
            for(const [denominator,fields] of Object.entries({
                n:['seen','ambiguous','cleanGains','gainPaidNext','cleanLosses','lossPaidNextOff'],
                seen:['gains','losses','bothIn','misses','closerMisses'],
                paired:['holderOnOnly','holderOffOnly','earlier','sameTick','later'],
                cleanGains:['gainOnOnly'],cleanLosses:['lossOffOnly']
            })){
                for(const field of fields)add(unit,field,set,r=>r[field],r=>r[denominator]);
            }
            for(const who of ['holder','other']){
                for(const arm of ['on','off'])
                    add(unit,arm+'_'+who+'Paid',set,r=>r[arm][who+'Paid'],r=>r.paired);
                const key=who+'Energy';
                add(unit,key+'Delta',set,r=>r.on[key]-r.off[key],r=>r.paired);
            }
        }
    }
    return rows;
}

function example(cohort,kind,r,priorMoves=0){
    if(!r)return {cohort,kind,found:0};
    return {
        cohort,kind,found:1,seed:r.seed,tick:r.tick,holder:r.holder,reed:r.reed,reedBorn:r.born,
        light:r.light,birth:r.birth,generation:r.generation,priorMoves,
        before:round(Math.sqrt(r.old2)),after:round(Math.sqrt(r.new2)),radius:round(Math.sqrt(r.radius2)),
        onEater:r.eater,onDelay:r.meal?r.meal-r.tick:0,onIntake:round(r.food),
        offEater:r.offEater,offDelay:r.offMeal?r.offMeal-r.tick:0,offIntake:round(r.offFood)
    };
}
function select(cohort,lights){
    // The first three examples require just one move of this instance in the
    // observed sea. For a change of recipient also consider the last of a
    // series, recording earlier moves. Choose by seed, tick and light slot.
    const eligible=r=>r.clean&&r.contenders===1;
    const rows=lights.filter(g=>g.length===1).map(g=>g[0]).filter(eligible);
    const first=(kind,f)=>example(cohort,kind,rows.find(f));
    const switched=lights.filter(g=>{
        const r=g.at(-1);
        return eligible(r)&&r.gained&&paid(r,'on')&&r.meal===r.tick+1&&r.offEater!==r.holder&&r.offFood>0;
    }).sort((a,b)=>a.at(-1).tick-b.at(-1).tick||a.at(-1).light-b.at(-1).light)[0];
    return [
        first('gain',r=>r.gained&&paid(r,'on')&&r.meal===r.tick+1),
        first('loss',r=>r.lost&&paid(r,'off')&&r.offMeal===r.tick+1),
        first('miss',r=>r.missed&&r.new2<r.old2&&Math.sqrt(r.new2)-Math.sqrt(r.radius2)<=1),
        example(cohort,'recipient',switched?.at(-1),switched?switched.length-1:0)
    ];
}

function tables(input,log,exampleFile){
    // Run.ps1 writes Compare-<seed>.csv and emits its native checks on stderr.
    // A serial batch may instead provide <seed>.log and <seed>.csv pairs.
    const combined=log?read(log):null;
    function load(seed){
        const expected=proof(combined??read(path.join(input,seed+'.log')),seed);
        const file=path.join(input,(combined===null?'':'Compare-')+seed+'.csv');
        return summarise(read(file),seed,expected);
    }
    const Seas=[],Trials=[],Meals=[],Examples=[];
    const demo=exampleFile?summarise(read(exampleFile),709,{moves:744,gains:1,losses:29}):load(709);
    const [story]=select('example',demo.lights);
    assert(story.found&&story.holder===107&&story.tick===10869&&story.reed===27&&story.light===270);
    assert(story.birth===10568&&story.generation===4&&story.offEater===107&&story.offDelay===3);
    assert(story.onIntake>0&&story.onIntake===story.offIntake);
    Examples.push(story);
    for(const [cohort,start] of [['development',71001],['repeat',71025]]){
        const picks=new Map();
        for(let seed=start;seed<start+24;seed++){
            const result=load(seed);
            // Cross-check the two selected scenes independently of the
            // cohort examples. A sweep without a displacement has no row.
            if(seed===71002)assert(!result.lights.some(g=>g.some(r=>r.tick===13315&&r.holder===122&&r.reed===63)));
            if(seed===71028){
                const track=result.lights.find(g=>g[0].light===172&&g[0].birth===23526&&g[0].generation===18);
                const r=track.at(-1);
                assert(track.length===4&&r.tick===23838&&r.holder===302&&r.reed===51);
                assert(r.gained&&r.clean&&r.contenders===1&&paid(r,'on')&&r.meal===23839&&!r.offMeal&&!r.offExpiry);
                Examples.push(example(cohort,'replay',r,track.length-1));
            }
            Seas.push(result.sea);
            Trials.push(...result.trials);
            for(const row of result.outcomes)Meals.push({...row,
                holderEnergy:round(row.holderEnergy),otherEnergy:round(row.otherEnergy)});
            for(const row of select(cohort,result.lights))if(!picks.get(row.kind)?.found)picks.set(row.kind,row);
        }
        Examples.push(...picks.values());
    }
    return {Seas,Trials,Meals,Rates:rates(Seas,Trials,Meals),Examples};
}

function csv(rows){
    const fields=Object.keys(rows[0]);
    const lines=rows.map(row=>fields.map(k=>typeof row[k]==='number'?round(row[k]):row[k]??'').join(','));
    return [fields.join(','),...lines,''].join('\n');
}

if(require.main===module){
    const flag={type:'string'};
    const {values:{input,log,example:demo,out}}=parseArgs({options:{input:flag,log:flag,example:flag,out:flag}});
    assert(input,'Supply --input <directory> with native logs and comparison rows');
    const data=tables(input,log,demo);
    if(out)fs.mkdirSync(out,{recursive:true});
    for(const [name,rows] of Object.entries(data)){
        const file=path.join(out??archive,name+'.csv'),text=csv(rows);
        if(out)fs.writeFileSync(file,text);
        else assert(read(file).replaceAll('\r\n','\n')===text,'Archive mismatch in '+name);
    }
    console.log('PASS 709 illustration and 48 complete seas,',sum(data.Seas,r=>r.moves),'moves of',
        sum(data.Seas,r=>r.lights),'lights,',out?'wrote five tables':'five archived tables match');
}
module.exports={rate,rates,select,csv,archive};
