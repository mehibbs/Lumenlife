'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [repo,output,phase]=process.argv.slice(2);
const {read,save,sum,mean,paired}=require(path.resolve(repo,'Tests/Balance/Stats.cjs'));
const archived=read(path.relative(output,path.resolve(repo,'Notes/Data/7.1/Survey/Field.csv')));
const batches=[],worlds=[],effects=[],examples=[],forecasts=[];
function fields(start,end){
    for(let seed=start;seed<=end;seed++){
        const rows=read('runs-'+seed+'.csv'),reference=archived.find(r=>r.seed===seed&&r.frozen===0&&r.tick===28800);
        assert.equal(rows.length,6);
        for(const [i,r] of rows.entries()){
            assert.equal(r.seed,seed);
            assert.equal(r.tick,i%2?28800:9600);
            assert.equal(r.arm,(seed<=71024?[0,1,2]:[0,3,4])[i>>1]);
            assert.equal(r.n,30*r.epoch+r.births-r.deaths);
            if(!r.arm&&r.tick===28800){
                for(const k of ['hash','tideHash','generation','bodyTicks','births','deaths','epoch','firstEmpty'])assert.equal(r[k],reference[k]);
            }
            const subject={...r,foodRate:r.food*1600/r.bodyTicks,seconds:r.bodyTicks/16,empty:r.emptyTicks/16,
                extinct:Number(!!r.firstEmpty),turnPct:100*r.turnTicks/r.bodyTicks};
            worlds.push(subject);
        }
    }
}
fields(71001,71024);
for(let seed=71001;seed<=71024;seed++){
    const rows=read('choices-'+seed+'.csv');
    assert(rows.length>0&&rows.length<=290);
    for(const [i,r] of rows.entries()){
        assert(r.mealTick<r.tick&&r.tick>=961&&r.tick<=28705&&r.tick%96===1&&(!i||r.tick>rows[i-1].tick));
        r.seed=seed;r.x=Array.from({length:25},(_,j)=>r['x'+j]);
        assert(r.x.every(Number.isFinite));
        for(let arm=0;arm<3;arm++)assert(r['food'+arm]>=r['early'+arm]&&r['early'+arm]>=0);
    }
    batches.push(rows);
}
const train=batches.slice(0,12).flat(),test=batches.slice(12);
function dot(x,w){return w.reduce((n,t,j)=>n+t*x[j],0);}
// Solve (X'X + 10 I) w = X' (food after adjustment - food as observed).
function fit(size,arm){
    const a=Array.from({length:size},(_,i)=>Array.from({length:size+1},(_,j)=>i===j?10:0));
    for(const r of train)for(let i=0;i<size;i++){
        for(let j=0;j<size;j++)a[i][j]+=r.x[i]*r.x[j];
        a[i][size]+=r.x[i]*(r['early'+arm]-r.early0);
    }
    for(let i=0;i<size;i++){
        const pivot=a[i][i];assert(pivot>0);
        for(let j=i;j<=size;j++)a[i][j]/=pivot;
        for(let k=0;k<size;k++)if(k!==i){
            const v=a[k][i];
            for(let j=i;j<=size;j++)a[k][j]-=v*a[i][j];
        }
    }
    return a.map(row=>row[size]);
}
const local=[fit(19,1),fit(19,2)],place=[fit(25,1),fit(25,2)];
function pick(model,x){
    const minus=dot(x,model[0]),plus=dot(x,model[1]);
    return Math.max(minus,plus)<=0?0:minus>=plus?1:2;
}
function sample(rows,group){
    if(!rows.length)return;
    for(const r of rows){
        const mirror=r.x.slice();
        mirror[21]*=-1;mirror[24]*=-1;
        const side=r.x[2]>0?r.x[4]:r.x[7];
        r.usual=0;
        r.cue=side===0?0:side<0?1:2;
        r.local=pick(local,r.x);
        r.place=pick(place,r.x);
        r.mirror=pick(place,mirror);
    }
    for(const method of ['usual','cue','local','place','mirror']){
        const out={seed:rows[0].seed,group,method,n:rows.length,changes:sum(rows,r=>r[method]!==0)};
        for(const metric of ['early','food','energy','alive','buds'])out[metric]=mean(rows,r=>r[metric+r[method]]);
        out.better=sum(rows,r=>r['early'+r[method]]>r.early0);
        out.worse=sum(rows,r=>r['early'+r[method]]<r.early0);
        forecasts.push(out);
    }
}
for(const rows of test){
    sample(rows,'all');
    sample(rows.filter(r=>r.mealTick&&r.tick-r.mealTick>=96&&r.range>=72),'away');
    for(const match of ['positive','negative']){
        const r=rows.find(v=>match==='positive'?v['early'+v.local]>v.early0:v['early'+v.local]<v.early0);
        if(!r)continue;
        examples.push({seed:r.seed,tick:r.tick,epoch:r.epoch,id:r.id,match,chosen:r.local===1?-.42:.42,
            expected:dot(r.x,local[r.local-1]),usual:r.early0,selected:r['early'+r.local],usual6:r.food0,selected6:r['food'+r.local],
            energy:r.energy0,selectedEnergy:r['energy'+r.local],alive:r.alive0,selectedAlive:r['alive'+r.local]});
    }
}
function compare(scope,arm,reference,rows,base,keys){
    assert.equal(rows.length,base.length);
    assert(rows.length&&rows.every((r,i)=>r.seed===base[i].seed));
    for(const metric of keys)effects.push({scope,arm,reference,metric,observed:mean(rows,r=>r[metric]),control:mean(base,r=>r[metric]),
        ...paired(rows.map((r,i)=>r[metric]-base[i][metric]))});
}
for(const group of ['all','away']){
    const arms=Object.groupBy(forecasts.filter(r=>r.group===group),r=>r.method);
    for(const [a,b] of [['local','usual'],['local','cue'],['cue','usual'],['place','local'],['place','mirror']]){
        compare(group,a,b,arms[a],arms[b],['early','food','energy','alive','buds']);
    }
}
const primary=effects[0];
console.log('Training',train.length,'evaluation',test.flat().length,'paired 1.5s difference',primary.diff,primary.lower,primary.upper);
const model=local.flat().map(n=>n.toPrecision(17)).join('\n')+'\n';
if(phase==='Gate'&&primary.lower<=0)throw Error('No positive lower bound');
if(phase==='Transfer'||phase==='Report'&&primary.lower>0){
    assert(primary.lower>0);
    assert.equal(fs.readFileSync(path.join(output,'model.txt'),'utf8'),model);
    fields(71025,71048);
}else fs.writeFileSync(path.join(output,'model.txt'),model);
const worldNames=['usual','omit','variable','forecast','cue'];
for(const time of [9600,28800]){
    for(const [arm,base] of [[1,0],[2,0],[3,0],[4,0],[3,4]]){
        const group=worlds.filter(r=>r.tick===time&&(r.seed<=71024)===(arm<=2));
        if(!group.length)continue;
        compare('minute'+time/960,worldNames[arm],worldNames[base],group.filter(r=>r.arm===arm),group.filter(r=>r.arm===base),
            ['foodRate','food','seconds','births','extinct','empty','effective','gifts','pearls','shared','turnPct','generation','marker','spread']);
    }
}
save('Forecasts',forecasts);save('Effects',effects);save('Worlds',worlds);
save('Examples',examples);
save('Model',place[0].map((_,i)=>({feature:i,localMinus:local[0][i]??null,localPlus:local[1][i]??null,placeMinus:place[0][i],placePlus:place[1][i]})));
save('Cohort',batches.map(rows=>({seed:rows[0].seed,role:rows[0].seed<=71012?'fit':'evaluation',sampled:rows.length,emptySlots:290-rows.length})));
console.log('Matched',worlds.length/6,'archived 30-minute trajectories and',batches.flat().length,'untouched six-second copies.');
