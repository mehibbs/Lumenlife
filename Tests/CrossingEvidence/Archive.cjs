// Compact outputs retain the entire selected sample, aggregate the full
// census separately by entry load and keep a route for every near miss.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const {rows,write}=require('../WorkingShore/Tables.cjs');
const {check,compare,blocks,rules,pairs}=require('./Ecology.cjs');
const {journeys,examples,compact,validate,rollup}=require('./Breakdown.cjs');
const publicDir=path.join(__dirname,'../../Notes/Data/10.4/Crossings');
const seeds=[709,...Array.from({length:48},(_,i)=>71001+i)];
const count=(a,f)=>a.filter(f).length;
const selected=(a,first,n)=>a.filter(r=>r.seed>=first&&r.seed<first+n);
function checks(field,ledger,passages,trials,differences){
    check(field,seeds);
    validate(field,ledger,passages,trials);
    const unique=new Set(seeds.flatMap(seed=>pairs.map(arms=>[seed,...arms].join('/'))));
    for(const r of differences){
        assert(unique.delete([r.seed,r.control,r.candidate].join('/')));
        for(const k of ['travel','materials','rng'])assert(Number.isSafeInteger(r[k])&&r[k]>=0&&r[k]<=28800);
    }
    assert(!unique.size);
    for(const r of field){
        assert(r.closed<=r.entries&&r.spans<=r.passes&&r.recovered<=r.bearing&&r.bearing<=r.edge);
        assert(r.passes===r.unassisted+r.partial+r.spans&&r.guests<=r.spans);
        assert(r.matched===Math.min(32,r.eligible)&&r.verified<=r.matched);
        assert(r.cost>=r.grip+r.carry&&Math.abs(r.cost-r.signalCost-r.debit)<1e-5);
        assert(Math.abs(r.wear-r.totalWear)<1e-4&&r.totalWear>=0);
        if(r.rules===100||r.rules===103)assert(!r.bearing&&!r.recovered&&!r.wear&&!r.matched);
    }
}
function summarize(field,ledger,trials){
    const totals=[],tests=[],means=[],safety=[];
    for(const [first,n] of blocks){
        for(const arm of rules)totals.push(rollup(field,ledger,trials,first,n,arm));
        const result=compare(field,first,n);
        tests.push(...result.tests);
        means.push(...result.means.filter(r=>r.minutes===30));
        for(const [control,candidate] of pairs){
            const group=result.tests.filter(r=>r.candidate===candidate);
            assert.equal(group.length,15);
            const net=means.find(r=>r.first===first&&r.n===n&&r.candidate===candidate&&r.metric==='net');
            const row={first,n,control,candidate,clear:count(group,r=>r.clear),unresolved:count(group,r=>r.status==='unresolved'),
                harm:count(group,r=>r.status==='harm'),adverse:count(group,r=>r.adverse),
                net:net.difference,low:net.low,high:net.high};
            safety.push(row);
            const t=totals.find(t=>t.first===first&&t.n===n&&t.rules===candidate);
            console.log(first,n,candidate,t.bearing,'bearing ticks,',t.passes,'passages,',t.partial,'partial,',
                t.spans,'spans,',t.benefits,'benefits,',row.clear,'clear,',row.harm,'harm');
        }
    }
    return {Totals:totals,Margins:tests,Allocation:means,Comparisons:safety};
}
function negativeChecks(field,ledger,passages,trials,differences){
    // A smaller cost with earlier arrival and incomplete wet support is
    // still a false positive. Test the real failing route on both readers.
    const i=trials.findIndex(r=>r.seed===71004&&r.rules===104&&r.entry===10985&&r.id===103);
    const near=trials[i];
    assert(near&&near.onSteps<near.offSteps&&near.onCost<near.offCost&&near.onRelief<near.onWet&&!near.benefit);
    const faulty=trials.slice();
    faulty[i]={...near,benefit:1};
    assert.throws(()=>validate(field,ledger,passages,faulty));
    const active=trials.find(t=>t.seed===71044&&t.rules===10401&&t.entry===15658&&t.id===176);
    assert(active.onRelief===active.onWet&&active.onSteps<active.offSteps&&!active.onSpan&&!active.benefit);
    const span=trials.find(t=>t.seed===71047&&t.rules===104&&t.entry===8108&&t.id===68);
    assert(span.onSpan&&!span.onGuest&&!span.maker&&span.onSteps===span.offSteps&&!span.benefit);
    assert.throws(()=>validate(field,ledger,passages,trials.slice(1)));
    assert.throws(()=>checks(field,ledger,passages,trials,differences.slice(1)));
}
function fromSurvey(){
    const read=name=>[...rows(name+'.csv')];
    const field=read('Field'),differences=read('Differences'),raw=read('Pairs');
    const ledger=[],passages=[];
    for(const seed of seeds){
        const events=rules.flatMap(arm=>read([seed,arm,'Routes'].join('-')));
        ledger.push(...journeys(selected(field,seed,1),events));
        passages.push(...examples(events));
    }
    const trials=compact(raw);
    return {Field:field,Differences:differences,Ledger:ledger,Passages:passages,Trials:trials};
}
function fromArchive(){
    const names=['Field','Differences','Ledger','Passages','Trials'];
    return Object.fromEntries(names.map(name=>[name,[...rows(path.join(publicDir,name+'.csv'))]]));
}
function run(mode){
    assert(['check','report','verify'].includes(mode));
    const source=mode==='check'?fromArchive():fromSurvey();
    const {Field:field,Ledger:ledger,Passages:passages,Trials:trials,Differences:differences}=source;
    checks(field,ledger,passages,trials,differences);
    negativeChecks(field,ledger,passages,trials,differences);
    const results=summarize(field,ledger,trials);
    if(mode!=='check')Object.assign(results,source);
    const folder=mode==='check'?'Offline':'Compact';
    fs.mkdirSync(folder,{recursive:true});
    const text=f=>fs.readFileSync(f,'utf8').replaceAll('\r\n','\n');
    for(const [name,data] of Object.entries(results)){
        const file=name+'.csv',dest=path.join(folder,file);
        write(dest,data);
        if(mode!=='report')assert(text(dest)===text(path.join(publicDir,file)),name+' changed');
    }
    console.log('PASS',field.length,'checkpoints,',trials.length,'paired starts,',ledger.length,
        'load groups,',results.Margins.length,'margins and false positive controls');
}
if(require.main===module)run(process.argv[2]);
