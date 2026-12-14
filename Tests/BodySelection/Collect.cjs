'use strict';
const assert=require('node:assert/strict');
const {rows,write,ticks}=require('../WorkingShore/Tables.cjs');
const {arms,validate}=require('./Safety.cjs');
const {at}=require('./Selection.cjs');
function collect(last){
    assert([71004,71024,71048].includes(last));
    const world=[],families=[],splits=[];
    for(let seed=71001;seed<=last;seed++){
        const data=[...rows(seed+'-Field.csv')],lives=[...rows(seed+'-Lives.csv')];
        const divergence=[...rows(seed+'-Divergence.csv')];
        validate(data,seed,1);
        assert.equal(divergence.length,10);
        for(const [i,rules] of arms.entries()){
            const group=lives.filter(r=>r.rules===rules);
            for(const r of data.filter(r=>r.rules===rules)){
                const f=at(group,r.tick);
                assert.equal(f.seed,seed);
                assert.equal(f.births,r.births);
                assert.equal(f.deaths,r.deaths);
                assert.equal(f.retained,r.lines);
                assert.equal(f.founders+f.births-f.deaths,r.population);
                assert(r.picked<=r.ready&&r.ready<=r.freeTicks&&r.nonfront<=r.held);
                assert(r.noPush<=r.held&&r.nonfrontMoves<=r.moves&&!r.unresolved);
                if(i>=2)assert.equal(r.water+r.mixed+r.land,r.held);
                if(r.tick===28800)assert.equal(group.reduce((n,p)=>n+p.carrying,0),r.held);
                families.push({...f,groups:f.groups??0,informative:f.informative??0,children:f.children??0,
                    excluded:f.excluded??f.eligible120,shiftValid:+Number.isFinite(f.shift),shift:f.shift??0});
            }
            for(const candidate of arms.slice(i+1)){
                const pair=divergence.find(r=>r.seed===seed&&r.control===rules&&r.candidate===candidate);
                assert(pair&&pair.firstSplit<=28800&&pair.firstDraw<=28800);
                if(rules===10101&&candidate===10102)assert(!pair.firstSplit&&!pair.firstDraw);
            }
        }
        for(const t of ticks){
            const a=data.find(r=>r.tick===t&&r.rules===10101),b=data.find(r=>r.tick===t&&r.rules===10102);
            for(const k of Object.keys(a))if(!['rules','ruleHash','bodyHash'].includes(k))assert.equal(a[k],b[k],seed+' '+k);
        }
        assert.equal(lives.length,data.filter(r=>r.tick===28800).reduce((n,r)=>n+r.population+r.deaths,0));
        world.push(...data);splits.push(...divergence);
    }
    write('Field.csv',world);
    write('Births.csv',families);
    write('Divergence.csv',splits);
    console.log('PASS through',last,world.length,'checkpoints, legacy control hashes, births, neutral marker and contacts');
}
if(require.main===module)collect(+process.argv[2]);
