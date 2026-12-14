'use strict';
const assert=require('node:assert/strict');
const threshold=.056;
function direction(people,id){
    const chain=[];
    for(let child=null;id;){
        const row=people.find(r=>r.id===id);
        assert(row&&!chain.includes(id)&&row.gen>0&&row.epoch===1,'Unknown or repeated ancestor');
        if(child){
            assert(row.gen+1===child.gen&&row.birth<child.birth&&(!row.death||row.death>child.birth));
        }
        chain.push(id);
        child=row;
        id=row.parent;
    }
    assert(chain.length&&chain.length===people.find(r=>r.id===chain[0]).gen);
    return chain;
}
function classify(v){
    const service=v.sameEra&&v.complete&&v.unchanged&&v.stable&&v.guest&&v.saved>=threshold&&
        v.without<threshold&&v.passive<threshold&&v.disabledGain>=threshold&&v.passiveGain>=threshold;
    const loss=v.oldGuest&&v.oldStable&&v.connectionAbsent&&v.observedOpportunity&&
        v.intact>=threshold&&v.observed===0&&v.lossTick>v.oldUse&&v.lossTick<v.lift;
    const living=v.workerKnown&&v.grabKnown&&(v.motor||v.strain)&&!v.depleted&&!v.aged&&
        (!v.workerDeath||v.workerDeath>v.release)&&v.release>=v.lift;
    const later=v.lineage&&v.everyMakerKnown&&v.lastDeath>0&&v.lastDeath<v.lift&&
        v.workerGeneration>v.oldGeneration&&v.release<v.guestTick;
    return {addition:+!!service,loss:+!!loss,living:+!!living,later:+!!later,
        restoration:+!!(service&&loss&&living&&later)};
}
function vacancy(rows,first,last){
    assert.equal(rows.length,last-first+1,'Missing occupancy');
    let length=0,longest=0,end=0,occupied=0;
    for(const [i,r] of rows.entries()){
        assert.equal(r.tick,first+i,'Discontinuous occupancy');
        assert(r.count>=0&&!!r.count===!!r.first);
        if(r.count){length=0;occupied++;}
        else if(++length>longest){longest=length;end=r.tick;}
    }
    const start=end-longest+1;
    assert(longest&&start>first&&end<last);
    return {first,last,occupied,start,end,length:longest,previous:rows[start-first-1].first,
        next:end+1,returner:rows[end-first+1].first};
}
function fixtures(){
    const evidence={sameEra:1,complete:1,unchanged:1,stable:1,guest:1,saved:.07,without:0,passive:.01,
        disabledGain:.06,passiveGain:.056,oldGuest:1,oldStable:1,connectionAbsent:1,observedOpportunity:1,
        intact:.056,observed:0,oldUse:20,lossTick:40,lift:45,release:60,workerKnown:1,grabKnown:1,motor:1,
        strain:0,depleted:0,aged:0,workerDeath:70,lineage:1,everyMakerKnown:1,lastDeath:31,
        workerGeneration:6,oldGeneration:5,guestTick:80};
    const check=extra=>classify({...evidence,...extra});
    assert(check({}).restoration);
    for(const k of ['sameEra','complete','unchanged','stable','guest','oldGuest','oldStable','connectionAbsent',
        'observedOpportunity','workerKnown','grabKnown','motor','lineage','everyMakerKnown'])assert(!check({[k]:0}).restoration,k);
    for(const extra of [{aged:1},{depleted:1},{workerDeath:60},{lastDeath:45},{oldGeneration:6},{intact:.055},
        {lossTick:45},{observed:.0001},{passive:.056},{without:.056},{passiveGain:.055},{disabledGain:.055},
        {saved:.055},{release:80}])assert(!check(extra).restoration);
    assert(check({motor:0,strain:1}).restoration);
    assert(!check({aged:1,motor:1}).living);
    assert(!check({oldStable:0,observedOpportunity:0}).loss);
    assert(!check({saved:.05894,passive:.05225,passiveGain:.00669}).addition);
    assert.throws(()=>vacancy([{tick:10,count:1,first:3},{tick:12,count:1,first:4}],10,12),/Missing/);
    assert.throws(()=>direction([{id:5,parent:6,gen:2,epoch:1}],5),/Unknown/);
    console.log('PASS exposure, chronology, death plus motor, passive survival, missing history and stale lineage controls');
}
module.exports={classify,direction,vacancy,threshold,fixtures};
