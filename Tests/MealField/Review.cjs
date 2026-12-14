'use strict';
const assert = require('node:assert/strict');
const path = require('node:path');
const fs = require('node:fs');
const {root,read,index} = require('../BlueprintField/Tables.cjs');
const {compare,pilot,seas} = require('./Margins.cjs');
const {inspect,digest} = require('./Checks.cjs');
const {records,verifyMeal,sum,count} = require('./Trace.cjs');
const {atStop,aggregate,examples,firstFamily,audience} = require('./Summary.cjs');

const mode = process.argv[2] ?? 'Archive';
assert(['Archive','Pilot','Survey'].includes(mode));
const review = mode==='Archive';
const folder = review ? path.join(root,'11.2/Field') : 'Generated';
if (!review) fs.mkdirSync(folder,{recursive:true});
const raw = file => fs.readFileSync(file,'utf8').replaceAll('\r\n','\n');

function csv(rows) {
    assert(rows.length);
    const keys = Object.keys(rows[0]);
    const lines=rows.map(row => {
        assert.deepEqual(Object.keys(row),keys);
        return Object.values(row).map(v => {
            assert(v===null || Number.isFinite(v) || (typeof v==='string' && /^[\w.]+$/.test(v)));
            return v;
        }).join(',');
    });
    return [keys.join(','),...lines,''].join('\n');
}
function save(name,rows) {
    const filename = path.join(folder,name+'.csv');
    const data = csv(rows);
    if (review) assert(raw(filename)===data,'Discrepancy in '+name);
    else fs.writeFileSync(filename,data);
}
function inputs(prefix,base) {
    const load=name => read(path.join(base,prefix+name+'.csv'));
    return {audit:load('Stops'),budget:load('Budget'),exposure:load('Exposure')};
}
function recordFiles(data,prefix) {
    save(prefix+'Stops',data.audit);
    save(prefix+'Budget',data.budget);
    save(prefix+'Exposure',data.exposure);
}
function report(margins,warnings) {
    for (const control of [3,100,110]) {
        const set=margins.filter(r => r.control===control);
        const pooled=set.filter(r => r.n===48);
        const risks=warnings.filter(r => r.control===control && (r.harm || r.repeated));
        console.log('Against',control,'pooled clear',count(pooled,r => r.clear),
            'harm',count(pooled,r => r.status==='harm'),'unresolved',count(pooled,r => r.status==='unresolved'),
            'adverse block or pooled estimates',count(set,r => r.adverse));
        for (const r of risks) console.log('WARNING',control,r.minutes,r.metric,'harm',r.harm,'repeated',r.repeated);
    }
}
function auditTraces(data,seeds) {
    const population=[],cases=[],families=[],opportunities=[],hashes=[];
    for (const seed of seeds) {
        const trace=records(seed,data);
        for (const name of ['Items','Meals','Lives']) {
            const filename=name+seed+'.csv';
            const text=raw(filename);
            hashes.push({seed,filename,bytes:Buffer.byteLength(text),sha256:digest(text)});
        }
        population.push(...trace.population);
        cases.push(...examples(seed,trace));
        families.push(...firstFamily(seed,trace.lives));
        opportunities.push(audience(seed,trace.lives));
    }
    return {population,cases,families,opportunities,hashes};
}
function comparePilot(data,reference) {
    const tables = ['audit','budget','exposure'];
    for (const key of tables) {
        const cells=key==='budget'?['seed','tick','source']:['seed','tick'];
        const get=index(data[key],cells);
        for (const r of reference[key].filter(r => r.arm===2)) assert.deepEqual(get(...cells.map(c=>r[c])),r);
    }
}
function checkStoredExamples() {
    const text=raw(path.join(folder,'Examples.csv')).trim().split('\n');
    const columns=text.shift().split(',');
    for (const line of text) {
        const values=line.split(',');
        const row=Object.fromEntries(columns.map((k,i) => [k,k==='reason'?values[i]:+values[i]]));
        const {bound,swapped}=verifyMeal(row);
        assert.equal(row.ceiling,bound);
        assert.equal(row.exchange,swapped);
        assert.equal(row.direction,Math.sign(row.absorbed-row.neutral));
    }
    const links=read(path.join(folder,'Families.csv'));
    for (let j=0;j<links.length;j+=3) {
        const [a,b,c]=links.slice(j,j+3);
        assert(a.seed===b.seed && a.seed===c.seed && a.era===b.era && a.era===c.era);
        assert(a.units && a.units===b.units && a.units===c.units);
        assert(a.origin===b.origin && b.origin===c.origin && b.parent===a.id && c.parent===b.id);
        assert(a.entry<b.entry && b.entry<c.entry && c.links>=2);
    }
}

function run() {
    const data=inputs('',review?folder:'.');
    if (mode==='Pilot') {
        inspect(data,true);
        const traces=auditTraces(data,pilot);
        console.log('Checked pilot supply, meals and inheritance for',sum(traces.opportunities,'lives'),'lives');
        return;
    }
    inspect(data,false);
    const {margins,warnings}=compare(data.audit);
    report(margins,warnings);
    const prior=review?inputs('Pilot',folder):inputs('',process.argv[3]);
    inspect(prior,true);
    comparePilot(data,prior);
    const divergence=read(path.join(review?folder:process.argv[3],'Divergence.csv'));
    assert.deepEqual(divergence.map(r => [r.seed,r.physical,r.random]),
        [[71001,3275,3665],[71038,1002,1388],[71013,612,908]]);
    let population,opportunities;
    if (review) {
        population=read(path.join(folder,'Population.csv'));
        opportunities=read(path.join(folder,'Opportunity.csv'));
        checkStoredExamples();
    } else {
        const calculated=auditTraces(data,seas);
        ({population,opportunities}=calculated);
        save('Examples',calculated.cases);
        save('Families',calculated.families);
        save('Traces',calculated.hashes);
    }
    assert.equal(population.length,192);
    assert.equal(opportunities.length,48);
    const final=index(population,['seed','tick']);
    for (const a of opportunities) {
        const p=final(a.seed,28800);
        assert.equal(a.lives,p.lives);
        assert.equal(a.bothPaid,p.bothPaid);
        assert.equal(a.noPaid,p.noPaid);
        assert.equal(a.gainLoss,p.bothDirections);
        assert.equal(a.deadNonzero+a.aliveNonzero,p.nonzero);
        assert(a.noDecision<=a.noneInRange && a.noneInRange<=a.noSolitarySignal);
    }
    const activity=atStop(data,population);
    const groups=aggregate(activity);
    recordFiles(data,'');
    recordFiles(prior,'Pilot');
    save('Divergence',divergence);
    save('Population',population);
    save('Opportunity',opportunities);
    save('Activity',activity);
    save('Blocks',groups);
    save('Margins',margins);
    save('Warnings',warnings);
    const files=fs.readdirSync(folder).filter(f => f.endsWith('.csv')).sort();
    const manifest=files.map(name => name+','+digest(raw(path.join(folder,name)))).join('\n');
    assert.equal(digest(manifest),'3e4e2159acc7893e3913246ee589b6612a72d3ed74945682e9f8575dfaf0d2fa',
        'Changed field evidence or trace digest');
    const last=groups.at(-1);
    console.log('Seas',last.n,'both directions',last.bothSeas,'chain seas',last.chainSeas,
        'meals',last.meals,'gains',last.gain,'losses',last.loss,'ties',last.tie,'zero',last.zero);
}
run();
