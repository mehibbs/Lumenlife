// No game or timers. Check native coverage before accepting any launch.
'use strict';
const assert=require('node:assert/strict');
const path=require('node:path');
const {read,uint}=require('../FormsDelivery/Common.cjs');
const modes=['Blueprint','Taste'],seeds=[91932,91638],rates=[.25,1,3,10];
const hashes=['world','tide','memory','rules','body','lights','blueprint','taste','history'];
const key=r=>[r.seed,r.mode,r.speed].join('/');
const openingKey=r=>[r.seed,r.mode].join('/');
const prior=read(path.join(__dirname,'../BlueprintPerformance/Blueprint.csv'));
const previous=new Map(prior.map(r=>[key(r),r]));

function identity(row,rule){
    assert([110,112].includes(rule));
    for(const k of ['rng',...hashes])uint(row,k);
    assert.equal(+row.rules,rule===112?1221723141:655854939,'rule hash');
    assert.equal(+row.memory,0);
    assert(+row.blueprint>0&&+row.body>0&&+row.lights>0);
    assert.equal(+row.taste!==0,rule===112,'taste hash domain');
}
function same(a,b,keys){
    for(const k of keys)assert.equal(uint(a,k),uint(b,k),k+' at '+a.tick);
}
function endpoints(dir,smoke=false){
    const prefix=smoke?'Smoke':'',start=smoke?0:9600;
    const rows=read(path.join(dir,prefix+'Endpoints.csv'));
    const initial=read(path.join(dir,prefix+'Openings.csv'));
    const table=new Map(),openings=new Map();
    let i=0,j=0;
    for(const seed of smoke?[71038]:seeds)for(const mode of modes){
        const rule=mode==='Blueprint'?110:112;
        const a=initial[j++];
        assert(a&&+a.seed===seed&&a.mode===mode&&+a.tick===start);
        assert(uint(a,'pop')<=256&&uint(a,'lives')>=+a.pop);
        identity(a,rule);
        openings.set(openingKey(a),a);
        for(const speed of rates){
            const r=rows[i++];
            assert(r&&+r.seed===seed&&r.mode===mode&&+r.speed===speed);
            assert(uint(r,'min')<=uint(r,'max')&&+r.max<=256&&+r.tick===start+216*speed);
            identity(r,rule);
            if(!smoke&&rule===110){
                const expected=previous.get(key(r));
                assert(expected);
                for(const k of Object.keys(expected))assert.equal(r[k],expected[k],'rule 110 '+key(r)+' '+k);
            }
            table.set(key(r),r);
        }
    }
    assert.equal(initial.length,j);
    assert.equal(rows.length,i);
    if(smoke){
        // On 71038 the first non-neutral contact occurs at tick 1002.
        for(let n=0;n<3;n++)same(rows[n],rows[n+4],['min','max','rng','world','tide','body','lights']);
        assert.notEqual(rows[3].world,rows[7].world);
        same(rows[7],{world:60943341,blueprint:1530590238,taste:2010395141,history:3953946284},
            ['world','blueprint','taste','history']);
    }
    return {table,openings};
}
function trace(rows,first,last,saves,opening){
    assert.equal(rows.length,last-first+1,'native tick coverage');
    if(opening)same(rows[0],opening,['tick','pop','lives','rng',...hashes]);
    assert(!saves.length||saves.length===2&&saves[0]>first&&saves[0]<saves[1]&&saves[1]<=last);
    let hauls=0,effects=0,meals=0;
    for(const [i,r] of rows.entries()){
        const tick=first+i;
        assert.equal(uint(r,'tick'),tick);
        assert(uint(r,'pop')<=256&&uint(r,'lives')>=+r.pop&&uint(r,'held')<=+r.pop);
        assert(uint(r,'hauls')<=192&&uint(r,'effects')<=320&&uint(r,'meals')<=320);
        for(const k of ['rng','decisions','sequence'])uint(r,k);
        if(i===0){
            assert(+r.decisions===0&&+r.sequence===2166136261&&!+r.hauls&&!+r.effects&&!+r.meals);
        }else{
            const p=rows[i-1];
            const count=+r.decisions-Number(p.decisions);
            assert(+r.lives>=+p.lives&&count>=0&&count<=256);
            if(!count)assert.equal(+r.sequence,+p.sequence);
        }
        if(!i||tick===last||saves.includes(tick))identity(r,112);
        else for(const k of hashes)assert.equal(r[k],'','unexpected hash at '+tick);
        hauls+=+r.hauls;
        effects+=+r.effects;
        meals+=+r.meals;
    }
    return {hauls,effects,meals};
}
if(require.main===module){
    const [mode,dir]=process.argv.slice(2);
    assert(['smoke','endpoints'].includes(mode));
    const smoke=mode==='smoke';
    const data=endpoints(dir,smoke);
    if(smoke){
        const rows=read(path.join(dir,'SmokeLive.csv'));
        const counts=trace(rows,980,1020,[],null);
        assert(counts.meals&&+rows.at(-1).decisions);
        same(rows.at(-1),{decisions:219,sequence:4184760866,world:3886291137,taste:3049222390},
            ['decisions','sequence','world','taste']);
    }
    console.log('PASS native launch checks',data.table.size,'endpoints,',data.openings.size,'openings');
}
module.exports={hashes,key,openingKey,endpoints,same,trace,prior};
