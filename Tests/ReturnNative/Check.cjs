'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');

const metrics = ['rawUs','historyUs','copyUs','replay159Us','seekUs','p50Us','p95Us','p99Us','maxUs'];
const schedule = ['seed','rule','round','order','version','first','count','batches','historyFirst','stampTick','seekTick','tick'];
const state = 'min max bodies holds decisions opening stamp replay final rng world tide memory rules body lights blueprint taste history'.split(' ');
const seeds = [91932,91638];
const rules = [3,4,100,101,110,112];

function read(file, header) {
    const [head,...lines] = fs.readFileSync(file,'utf8').trimEnd().split(/\r?\n/);
    assert.equal(head,header.join(','));
    return lines.map(line => {
        const fields = line.split(',');
        assert.equal(fields.length,header.length);
        return Object.fromEntries(header.map((key,i) => {
            assert(/^\d+(\.\d+)?$/.test(fields[i]) && Number.isFinite(+fields[i]),key);
            if (!metrics.includes(key)) assert(Number.isSafeInteger(+fields[i]));
            return [key,+fields[i]];
        }));
    });
}

const controls = read(path.join(__dirname,'Expected.csv'),['seed','rule','tick',...state]);
assert.equal(controls.length,24);

function median(values) {
    const sorted = [...values].sort((a,b) => a-b);
    assert.equal(sorted.length,8);
    return (sorted[3]+sorted[4])/2;
}

function summary(seed,rule,pairs) {
    return metrics.map(metric => {
        const prior = pairs.map(pair => pair[112][metric]);
        const candidate = pairs.map(pair => pair[128][metric]);
        const changes = prior.map((before,i) => 100*(candidate[i]/before-1));
        const middle = median(changes);
        return [seed,rule,metric,median(prior),median(candidate),Math.min(...changes),middle,
            Math.max(...changes),middle>20?'investigate':'within'].join(',');
    });
}

function audit(rows,smoke) {
    const rounds = smoke?2:8;
    const tick = smoke?416:11760;
    assert.equal(rows.length,seeds.length*rules.length*rounds*2);
    let index = 0;
    const report = [];
    for (const [scene,seed] of seeds.entries()) for (const [mode,rule] of rules.entries()) {
        const expected = controls.filter(r => r.seed===seed && r.rule===rule && r.tick===tick);
        assert.equal(expected.length,1);
        const pairs = [];
        for (let round=1;round<=rounds;round++) {
            const pair = {};
            for (const order of [1,2]) {
                const version = (round+order+scene)%2 ? 128 : 112;
                const row = rows[index++];
                const plan = {seed,rule,round,order,version,tick,first:smoke?160:9600,count:smoke?256:2160,
                    batches:smoke?1:scene?2:8,historyFirst:(mode+round)%2,
                    stampTick:smoke?176:11520,seekTick:smoke?319:11679};
                for (const [key,value] of Object.entries({...plan,...expected[0]}))
                    assert.equal(row[key],value,[seed,rule,round,order,key].join('/'));
                for (const key of metrics) assert(smoke ? row[key]===0 : row[key]>0,key);
                assert(row.p50Us<=row.p95Us && row.p95Us<=row.p99Us && row.p99Us<=row.maxUs);
                pair[version] = row;
            }
            pairs.push(pair);
        }
        if (!smoke) report.push(...summary(seed,rule,pairs));
    }
    return report;
}

const [mode,file] = process.argv.slice(2);
assert(['smoke','report'].includes(mode));
const rows = read(file,[...schedule,...metrics,...state]);
if (mode==='smoke') {
    audit(rows,true);
    for (const key of ['order','version','batches','rawUs','stamp','replay','history','seekTick','taste']) {
        const damaged = rows.slice();
        damaged[0] = {...rows[0],[key]:rows[0][key]+1};
        assert.throws(() => audit(damaged,true),assert.AssertionError);
    }
    assert.throws(() => audit(rows.slice(1),true),assert.AssertionError);
    // Offline arithmetic check only. Never write example costs into a result.
    const pairs = Array.from({length:8},(_,i) => ({
        112:Object.fromEntries(metrics.map(k => [k,100])),
        128:Object.fromEntries(metrics.map(k => [k,i<3?90:121]))
    }));
    assert(summary(91932,3,pairs).every(line => line.endsWith(',investigate')));
    console.log('PASS 48 untimed arms, 12 historical controls, reversed orders, 10 negative checks and paired median alert');
} else {
    const lines = audit(rows,false);
    console.log('seed,rule,metric,priorMedianUs,candidateMedianUs,minChangePct,medianChangePct,maxChangePct,decision');
    console.log(lines.join('\n'));
}
