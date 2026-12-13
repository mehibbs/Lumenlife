// Paired development comparisons. Average opportunities within each seed
// before the bootstrap. Never pool ecologies or count a repeated control twice.
'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {dir,root,read,save,sum,mean,paired}=require('../Balance/Stats.cjs');
const smoke=Number(process.argv[4]);
assert([0,1].includes(smoke));
const range=n=>Array.from({length:n},(_,i)=>i);
const seeds=n=>range(smoke?1:n).map(i=>71001+i);
const file=(name,seed)=>name+'-'+seed+'.csv';
const archive=name=>read(path.relative(dir,path.join(root,'Notes/Data',name+'.csv')));
const field=archive('9.0/Field/Field'),balance=archive('Balance/Checks'),old=archive('Balance/Pairs');
const close=(a,b)=>assert(Math.abs(a-b)<1e-6,a+' != '+b);
function match(a,b,keys){
    assert(a&&b);
    for(const key of keys)assert.equal(a[key],b[key],key+' in '+a.seed);
}
function effect(label,groups,a,b){
    const rows=groups.map(g=>[a(g),b(g)]);
    return {...label,observed:mean(rows,r=>r[0]),reference:mean(rows,r=>r[1]),...paired(rows.map(r=>r[0]-r[1]))};
}
const controls=[],means=[],effects=[],patches=[],patchEffects=[],interactions=[];
const metrics=['food','energy','alive','buds','grandchildren'];
const by=(rows,key)=>Object.values(Object.groupBy(rows,key));
for(const seed of seeds(48)){
    const births=read(file('Birth',seed)),checks=read(file('Checks',seed)),garden=read(file('Garden',seed));
    assert.equal(checks.length,seed<=71024?3:2);
    for(const row of [...births,...garden,...checks]){
        assert.equal(row.seed,seed);
        assert(row.social===0||seed<=71024&&row.social===1);
    }
    for(const social of range(seed<=71024?2:1)){
        const rows=births.filter(r=>r.social===social),trials=garden.filter(r=>r.social===social);
        const visits=rows.filter(r=>r.mask===7&&r.seconds===30);
        assert(visits.length>0);
        const slot=r=>Math.floor((r.tick-1)/960/(social?5:1));
        assert.equal(new Set(visits.map(slot)).size,visits.length);
        const deep=new Set([0,6].map(k=>visits.find(r=>Math.floor((r.tick-1)/4800)===k)?.id));
        for(const group of by(rows,r=>r.id)){
            const first=group[0],ends=deep.has(first.id)?[30,120,240]:[30];
            assert(first.epoch>=1&&first.parent>0&&first.parent<first.id&&first.gen>1);
            assert(first.tick>0&&first.tick<=(social?28800:57600));
            assert.equal(group.length,8*ends.length);
            for(const mask of range(8)){
                const arm=group.filter(r=>r.mask===mask);
                assert.deepEqual(arm.map(r=>r.seconds),ends);
                for(const [i,r] of arm.entries()){
                    match(first,r,['tick','id','epoch','gen','parent']);
                    assert([0,1].includes(r.alive)&&r.alive===Number(r.energy>0));
                    assert(r.food>=0&&r.buds>=0&&r.grandchildren>=0);
                    if(i)assert(r.food>=arm[i-1].food&&r.alive<=arm[i-1].alive&&r.buds>=arm[i-1].buds);
                    if(r.seconds===240)assert(!r.alive);
                }
            }
        }
        for(const tick of social?[28800]:[28800,57600]){
            const r=checks.find(x=>x.tick===tick&&x.social===social);
            const ref=tick===28800?field.find(x=>x.seed===seed&&x.social===social&&x.tick===tick):
                balance.find(x=>x.seed===seed&&x.tick===tick);
            match(r,ref,['epoch','hash','tideHash','births','deaths']);
            assert.equal(r.socialHash,ref.socialHash??0);assert.equal(r.n,ref.population??ref.n);
            const count=rows.filter(x=>x.mask===7&&x.tick+16*x.seconds<=tick).length;
            assert.equal(count,r.twinsThroughTick);
            controls.push({...r,enrolled:sum(visits,v=>v.tick<=tick),garden:Number(!!trials.length)});
        }
        for(const seconds of [30,120,240])for(const mask of range(8)){
            const part=rows.filter(r=>r.mask===mask&&r.seconds===seconds);
            if(!part.length)continue;
            const record={seed,social,seconds,mask,n:part.length};
            for(const key of metrics)record[key]=mean(part,x=>x[key]);
            means.push(record);
            if(!social&&seconds===30&&mask===7){
                const alt=rows.filter(r=>r.mask===0&&r.seconds===30);
                for(const [key,outcome] of Object.entries({food:'food',energy:'energy',alive:'survival',buds:'offspring'})){
                    const p=old.find(r=>r.source==='bud'&&r.seed===seed&&r.outcome===outcome);
                    assert.equal(part.length,p.n);close(sum(part,r=>r[key]),p.observed);close(sum(alt,r=>r[key]),p.alternative);
                    assert.equal(sum(part,(r)=>r[key]>alt.find(x=>x.id===r.id)[key]),p.higher);
                    assert.equal(sum(part,(r)=>r[key]<alt.find(x=>x.id===r.id)[key]),p.lower);
                }
            }
        }
        const early=visits.find(r=>r.tick<=4800),late=visits.find(r=>r.tick>24000&&r.tick<=28800);
        const eligible=early&&late&&early.epoch===late.epoch;
        assert.equal(trials.length,eligible?96:0);
        for(const block of by(trials,r=>[r.body,r.policy,r.keep,r.frozen,r.side].join('/'))){
            assert.deepEqual(block.map(r=>r.patch),[0,1,2]);
            for(const r of block){
                assert.equal(early.id,r.earlyId);assert.equal(late.id,r.lateId);
                assert.equal(early.tick,r.earlyTick);assert.equal(late.tick,r.lateTick);
                assert.equal(r.epoch,early.epoch);assert.equal(r.practice,block[0].practice);
                assert(r.food>=0&&[-1,1].includes(r.side));
            }
        }
        patches.push(...trials);
    }
}
for(const social of [0,1]){
    for(const seconds of [30,120,240]){
        const groups=by(means.filter(r=>r.social===social&&r.seconds===seconds),r=>r.seed);
        for(const g of groups)assert.deepEqual(g.map(r=>r.mask),range(8));
        const n=sum(groups,g=>g[0].n);
        for(const metric of metrics){
            if(seconds===30&&metric==='grandchildren'||seconds===240&&['alive','energy'].includes(metric))continue;
            function contrast(name,left,right){
                const avg=(g,list)=>mean(list,i=>g[i][metric]);
                effects.push(effect({social,seconds,metric,name,n},groups,g=>avg(g,left),g=>avg(g,right)));
            }
            contrast('full-vs-none',[7],[0]);
            for(const [bit,key] of [[1,'motor'],[2,'recurrent'],[4,'hand']]){
                contrast(key,range(8).filter(i=>i&bit),range(8).filter(i=>!(i&bit)));
                contrast(key+'-given-others',[7],[7-bit]);
            }
        }
    }
    for(const patch of range(3)){
        const groups=by(patches.filter(r=>r.social===social&&r.patch===patch),r=>r.seed);
        if(!groups.length)continue;
        // Keep every row on one side paired to the other in the same sea.
        function contrast(name,filter,key,positive){
            const cell=(g,side)=>mean(g.filter(r=>filter(r)&&(r[key]===positive)===side),r=>r.food);
            patchEffects.push(effect({social,patch,name},groups,g=>cell(g,true),g=>cell(g,false)));
        }
        for(const [index,age] of ['early','late'].entries()){
            contrast('policy-'+age+'-body',r=>r.body===index&&r.keep&&!r.frozen,'policy',1);
            contrast('learning-'+age+'-policy',r=>r.policy===index&&r.keep,'frozen',0);
        }
        contrast('policy',r=>r.keep&&!r.frozen,'policy',1);
        contrast('body',r=>r.keep&&!r.frozen,'body',1);
        contrast('learning',r=>r.keep,'frozen',0);
        contrast('transfer',r=>!r.frozen,'keep',1);
        contrast('frozen-policy',r=>r.keep&&r.frozen,'policy',1);
        const learning=(g,policy)=>mean(g.filter(r=>r.policy===policy&&r.keep&&!r.frozen),r=>r.food)-
            mean(g.filter(r=>r.policy===policy&&r.keep&&r.frozen),r=>r.food);
        interactions.push(effect({study:'garden',social,patch,lean:null,name:'learning-late-vs-early',metric:'food'},
            groups,g=>learning(g,1),g=>learning(g,0)));
    }
}
if(!smoke){
    const previous=archive('Balance/Comparisons').find(r=>r.source==='bud'&&r.outcome==='food');
    const now=effects.find(r=>!r.social&&r.seconds===30&&r.metric==='food'&&r.name==='full-vs-none');
    for(const key of ['n','seeds','diff','lower','upper'])close(now[key],previous[key]);
}
save('Checks',controls);save('BirthMeans',means);save('Transfer',effects);save('Garden',patchEffects);
console.log('Matched',controls.length,'checkpoints and',sum(means.filter(r=>r.seconds===30&&!r.mask),r=>r.n),'eight-arm births');

const arms=['tenFree','nineFree','tenPaid','ninePaid','free','paid','equal','shuffled'];
const worlds=[],subjects=[],worldEffects=[],focalEffects=[],drift=[];
for(const seed of seeds(24)){
    const runs=read(file('Capacity',seed)),copies=read(file('Focal',seed));
    assert.equal(runs.length,16);
    for(const [i,r] of runs.entries()){
        assert.equal(r.seed,seed);assert.equal(r.arm,arms[i>>1]);assert.equal(r.lean,i%2);
        assert.equal(r.n,30*r.epoch+r.births-r.deaths);
        assert(r.survived<=r.eligible&&r.postBirths>=r.eligible&&r.parentMatches<=r.births);
        assert(r.postTicks>0&&r.bodyTicks>r.postTicks&&r.cost>0&&r.charge>=0);
        assert(r.shadows<=32*r.n&&r.alleles<=r.n);
        if(r.arm==='shuffled')assert.equal(r.shuffles+r.fallback,r.births);
        if(r.arm.startsWith('nine'))assert.equal(r.updates,9*r.decisions);
        else if(r.arm.startsWith('ten'))assert.equal(r.updates,10*r.decisions);
        else assert.equal(r.ten,r.alleles);
        if(['nineFree','tenFree','free'].includes(r.arm))assert.equal(r.charge,0);
        else assert(Math.abs(r.charge-.000375*r.updates)<.000001*r.charge);
        if(!i){
            const ref=field.find(x=>x.seed===seed&&x.tick===28800&&!x.social);
            match(r,ref,['hash','tideHash','epoch','births','deaths','bodyTicks','emptyTicks','firstEmpty',
                'lines','turnTicks','firstSite','shared','overlapTicks','decisions']);
            close(r.food,ref.food);
        }
        worlds.push(r);
    }
    const windows=new Set();
    for(const g of by(copies,r=>[r.lean,r.epoch,r.tick,r.id].join('/'))){
        assert.equal(g.length,4);
        const slot=g[0].lean*2+Number(g[0].tick>22*960);
        assert(!windows.has(slot));windows.add(slot);
        for(const [i,r] of g.entries()){
            assert.equal(r.seed,seed);assert.equal(r.cells,9+(i>>1));assert.equal(r.paid,i%2);
            assert(r.tick>16*960&&r.tick<=18*960||r.tick>22*960&&r.tick<=24*960);
            assert([0,1].includes(r.lean)&&[0,1].includes(r.alive120));
            assert(r.epoch>0&&r.id>0&&r.food120>=0&&r.lifetimeBuds>=0);
            assert.equal(r.updates%r.cells,0);close(r.charge,r.paid*.000375*r.updates);
            subjects.push(r);
        }
    }
}
save('Capacity',worlds);save('Focal',subjects);
const pct=(a,b)=>b?100*a/b:null;
const derived=worlds.map(r=>({...r,foodRate:r.food*1600/r.bodyTicks,postRate:r.postFood*1600/r.postTicks,
    survival:pct(r.survived,r.eligible),budsPer:r.eligible?r.buds120/r.eligible:null,
    turnPct:pct(r.turnTicks,r.bodyTicks),shelter12:100*Number(r.firstSite>0&&r.firstSite<=11520),
    shelter30:100*Number(r.firstSite>0),extinct:100*Number(!!r.firstEmpty),chargeRate:r.charge*1600/r.bodyTicks,
    allele:pct(r.alleles,r.n),neutral:pct(r.shadows,32*r.n)}));
for(const lean of [0,1]){
    const runs=derived.filter(r=>r.lean===lean);
    for(const arm of arms){
        const rows=runs.filter(r=>r.arm===arm&&r.n);
        if(!rows.length)continue;
        drift.push({...effect({lean,arm},rows,r=>r.allele,r=>r.neutral),
            neutralSD:mean(rows,r=>100*r.shadowSD/r.n),matchParent:pct(sum(rows,r=>r.parentMatches),sum(rows,r=>r.births)),
            matchThree:pct(sum(rows,r=>r.thirdMatches),sum(rows,r=>r.third)),eligibleThird:sum(rows,r=>r.third)});
    }
    const contrasts=[['paid','tenFree'],['paid','free'],['paid','equal'],['paid','shuffled'],['paid','tenPaid'],
        ['paid','ninePaid'],['tenPaid','ninePaid'],['tenFree','nineFree'],['tenPaid','tenFree'],['ninePaid','nineFree']];
    for(const [arm,control] of contrasts){
        const rows=by(runs.filter(r=>[arm,control].includes(r.arm)),r=>r.seed);
        for(const metric of ['postBirths','survival','budsPer','postRate','foodRate','births','deaths','lines','extinct',
            'turnPct','shelter12','shelter30','overlapTicks','chargeRate']){
            const groups=rows.filter(g=>g.every(r=>r[metric]!==null));
            if(groups.length)worldEffects.push(effect({lean,arm,control,metric},groups,
                g=>g.find(r=>r.arm===arm)[metric],g=>g.find(r=>r.arm===control)[metric]));
        }
    }
    for(const paid of [0,1]){
        const groups=by(subjects.filter(r=>r.lean===lean&&r.paid===paid),r=>r.seed);
        assert(groups.length);
        for(const metric of ['food120','alive120','lifetimeBuds','charge']){
            const cell=(g,cells)=>mean(g.filter(r=>r.cells===cells),r=>r[metric]);
            focalEffects.push(effect({lean,paid,metric,n:sum(groups,g=>g.length/2)},groups,g=>cell(g,10),g=>cell(g,9)));
        }
    }
    const groups=by(subjects.filter(r=>r.lean===lean),r=>r.seed);
    for(const metric of ['food120','alive120','lifetimeBuds']){
        const extra=(g,paid)=>mean(g.filter(r=>r.paid===paid&&r.cells===10),r=>r[metric])-
            mean(g.filter(r=>r.paid===paid&&r.cells===9),r=>r[metric]);
        interactions.push(effect({study:'focal',social:0,patch:null,lean,name:'ten-minus-nine-paid-vs-free',metric},
            groups,g=>extra(g,1),g=>extra(g,0)));
    }
}
for(const control of ['free','equal','shuffled','tenFree'])for(const metric of ['postBirths','survival','budsPer','postRate']){
    const groups=by(derived.filter(r=>r.arm==='paid'||r.arm===control),r=>r.seed).filter(g=>g.every(r=>r[metric]!==null));
    const gain=(g,lean)=>g.find(r=>r.lean===lean&&r.arm==='paid')[metric]-g.find(r=>r.lean===lean&&r.arm===control)[metric];
    if(groups.length)interactions.push(effect({study:'field',social:0,patch:null,lean:null,name:'paid-minus-'+control+'-lean-vs-standard',metric},
        groups,g=>gain(g,1),g=>gain(g,0)));
}
save('Interactions',interactions);
save('WorldEffects',worldEffects);save('FocalEffects',focalEffects);save('Markers',drift);
console.log('Matched ordinary reference fields for',seeds(24).length,'seas. Checked',worlds.length,'trajectories and',subjects.length/4,'same-body capacity comparisons');

// Reconcile every cursor against a later ledger with the future hidden.
// Blank fields for dead animals and missing decisions must stay blank.
const views=[],fixtures=[];
for(const seed of [709,70020]){
    const [header,...lines]=fs.readFileSync(path.join(dir,file('Family',seed)),'utf8').trim().split(/\r?\n/);
    const keys=header.split(',');
    const rows=lines.map(line=>{
        const parts=line.split(',');assert.equal(parts.length,keys.length);
        return Object.fromEntries(parts.map((v,i)=>[keys[i],v===''?null:+v]));
    });
    const snapshots=read(file('Views',seed));assert.equal(snapshots.length,seed===709?10:5);
    for(const v of snapshots){
        const run='v90-'+seed+'-'+(v.social?'social':'wild');
        const panel=rows.filter(r=>r.social===v.social&&r.tick===v.tick);
        const later=rows.filter(r=>r.social===v.social&&r.tick===snapshots.at(-1).tick);
        assert.equal(panel.length,v.lives);assert.equal(panel.length,sum(later,r=>r.entered<=v.tick));
        assert.equal(v.alive,sum(panel,r=>!r.death));assert.equal(new Set(panel.filter(r=>!r.death).map(r=>r.root)).size,v.lines);
        assert(v.changedAll<=v.decisions&&v.changedLast<=v.decisions);
        views.push({run,...v});
        for(const [i,r] of panel.entries()){
            assert.equal(r.id,i+1);assert.equal(r.seed,seed);
            match(r,later[i],['epoch','parent','root','birth','entered','learnGene','imitateGene']);
            assert.equal(r.death,later[i].death<=v.tick?later[i].death:0);
            assert.equal(r.children,sum(panel,t=>t.parent===r.id));
            assert.equal(r.lineLiving,sum(panel,t=>t.root===r.root&&!t.death));
            close(r.rate,.014+.054*r.learnGene);close(r.eligibleChance,.12+.64*r.imitateGene);
            for(const k of ['decisions','lessons','handL1','motorPreClip','recurrentPreClip'])assert.equal(r[k]===null,!!r.death);
            for(const k of ['turn','decision','withoutPrevious','withoutTenth'])assert.equal(r[k]===null,!r.decisions);
            if(r.decisions)assert(r.decision<=r.tick&&r.decision>=r.entered);
            const include=seed===70020?[53,54].includes(r.id):
                v.social?[1,2].includes(r.id):[1,8,41,57,62,83,100,104,115,119].includes(r.id);
            if(include)fixtures.push({run,...r});
        }
    }
}
save('Views',views);save('Family',fixtures);
console.log('Verified',views.length,'family cursors and',fixtures.length,'selected records');

// Selected after seeing the first block. Keep the repeat separate, even
// where the two cohorts have the same number of observations.
const repeats=[],repeatEffects=[];
for(const seed of seeds(24).map(x=>x+24)){
    const trial=name=>read('Repeat/'+file(name,seed));
    const checks=trial('Checks'),births=trial('Birth'),runs=trial('Capacity');
    assert.equal(checks.length,1);
    const c=checks[0],ref=field.find(r=>r.seed===seed&&r.social===1&&r.tick===28800);
    match(c,ref,['seed','social','tick','hash','tideHash','socialHash','births','deaths','epoch']);
    assert.equal(c.n,ref.population);
    const cohort=births.filter(r=>r.seconds===30&&r.mask===7);
    assert.equal(cohort.length,new Set(cohort.map(r=>Math.floor((r.tick-1)/4800))).size);
    assert(cohort[0].tick<=4800);
    assert.equal(c.twinsThroughTick,sum(births,x=>x.mask===7&&x.tick+16*x.seconds<=28800));
    const sample={seed,hash:c.hash,tideHash:c.tideHash,socialHash:c.socialHash,epoch:cohort[0].epoch,
        tick:cohort[0].tick,id:cohort[0].id,births:cohort.length};
    for(const mask of range(8)){
        for(const seconds of [30,120,240]){
            const arm=births.filter(r=>r.mask===mask&&r.seconds===seconds);
            assert.equal(arm.length,seconds===30?cohort.length:1);
            for(const [j,r] of arm.entries())match(r,cohort[j],['seed','social','tick','id','parent','epoch']);
            if(seconds===30)sample['food'+mask]=mean(arm,r=>r.food);
            if(seconds===120)sample['alive'+mask]=arm[0].alive;
            if(seconds===240){assert(!arm[0].alive);sample['buds'+mask]=arm[0].buds;}
        }
    }
    assert.deepEqual(runs.map(r=>r.arm),['tenPaid','ninePaid']);
    for(const [j,r] of runs.entries()){
        assert.equal(r.lean,0);assert.equal(r.seed,seed);assert.equal(r.updates,(10-j)*r.decisions);
        const label=j?'nine':'ten';
        for(const key of ['hash','tideHash','firstEmpty','lines','overlapTicks','postBirths'])sample[label+'_'+key]=r[key];
        sample[label+'_turnPct']=pct(r.turnTicks,r.bodyTicks);
        sample[label+'_extinct']=100*Number(r.firstEmpty>0);
    }
    repeats.push(sample);
}
for(const metric of ['food','alive','buds']){
    const cell=(r,on)=>mean(range(8).filter(mask=>Boolean(mask&2)===on),mask=>r[metric+mask]);
    repeatEffects.push(effect({name:'social-recurrent',metric},repeats,r=>cell(r,true),r=>cell(r,false)));
}
for(const metric of ['extinct','lines','turnPct','postBirths','overlapTicks'])
    repeatEffects.push(effect({name:'wild-tenPaid-minus-ninePaid',metric},repeats,r=>r['ten_'+metric],r=>r['nine_'+metric]));
save('Repeat',repeats);save('RepeatEffects',repeatEffects);
console.log('Checked two targeted repeats on',repeats.length,'other development seeds');
