// Independent joins and paired estimates. Read each rule set separately.
'use strict';
const fs = require('node:fs'), path = require('node:path'), assert = require('node:assert/strict');
const {createHash} = require('node:crypto');
const {lightReport} = require('./Light.cjs');
const {teachingReport} = require('./Teaching.cjs');
const last = Number(process.argv[2]), check = Number(process.argv[3]);
assert([71001,71048].includes(last) && [0,1].includes(check));
const root = path.resolve(__dirname,'../..'), out = 'Summary';
const archive = path.join(root,'Notes/Data/9.5/Transmission');
fs.mkdirSync(out,{recursive:true});
function read(file) {
    const [header,...lines] = fs.readFileSync(file,'utf8').trim().split(/\r?\n/);
    const keys = header.split(',');
    assert.equal(new Set(keys).size,keys.length,file);
    return lines.map(line => {
        const values = line.split(',');
        assert.equal(values.length,keys.length,file);
        const result = {};
        for (const [i,key] of keys.entries()) {
            assert(values[i] && Number.isFinite(+values[i]),file);
            result[key] = +values[i];
        }
        return result;
    });
}
function write(name,rows) {
    if (!rows.length) {assert.equal(last,71001); return;}
    const keys=Object.keys(rows[0]);
    const lines = rows.map(row => keys.map(k => {
        const x=row[k];
        if (x===null) return '';
        if (typeof x==='string') {assert(!/[,\n]/.test(x)); return x;}
        assert(Number.isFinite(+x),name+' '+k);
        return +(+x).toFixed(9);
    }).join(','));
    const text=[keys.join(','),...lines,''].join('\n');
    fs.writeFileSync(path.join(out,name+'.csv'),text);
    if (check && (last===71048 || ['Seas','LightBySea','Sequences','Demonstrations'].includes(name))) {
        let expected=fs.readFileSync(path.join(archive,name+'.csv'),'utf8').replaceAll('\r\n','\n');
        if (last===71001) expected=expected.split('\n').filter((x,i)=>!i||x.startsWith('71001,')).join('\n')+'\n';
        assert(text===expected,'Difference in '+name);
    }
}
const sum=(a,f=x=>x)=>a.reduce((v,x)=>v+Number(f(x)),0);
const mean=(a,f)=>a.length?sum(a,f)/a.length:null;
const count=(a,f)=>sum(a,x=>!!f(x));
const group=(a,f)=>Object.values(Object.groupBy(a,f));
// A sea contributes its mean paired difference. Repeated people and related
// pupils remain in the same resampled unit. No imputation for an empty sea.
function bounds(values) {
    if(values.length<2)return {lower:null,upper:null};
    let state=912373;
    const draws=new Float64Array(10000);
    for(let j=0;j<draws.length;j++){
        let total=0;
        for(let i=0;i<values.length;i++){
            state=(Math.imul(1664525,state)+1013904223)>>>0;
            total+=values[Math.floor(state*values.length/4294967296)];
        }
        draws[j]=total/values.length;
    }
    draws.sort();
    return {lower:draws[249],upper:draws[9749]};
}
function paired(rows,fn) {
    const bySea=group(rows,x=>x.seed).map(a=>{
        const pairs=a.map(fn);
        return {factual:mean(pairs,u=>u[0]),control:mean(pairs,u=>u[1]),
            wins:count(pairs,u=>u[0]>u[1]),losses:count(pairs,u=>u[0]<u[1])};
    });
    const diff=bySea.map(x=>x.factual-x.control);
    const wins=sum(bySea,x=>x.wins),losses=sum(bySea,x=>x.losses);
    return {seas:bySea.length,n:rows.length,factual:mean(bySea,x=>x.factual),control:mean(bySea,x=>x.control),
        difference:mean(diff),...bounds(diff),wins,losses,ties:rows.length-wins-losses};
}
const field=read(path.join(root,'Notes/Data/9.0/Field/Field.csv'));
const worlds=[];
for (let seed=71001;seed<=last;seed++) for(const social of [0,1]) {
    function load(name) {
        const rows=read(name+'-'+seed+'-'+social+'.csv');
        assert(rows.every(x=>x.seed===seed&&x.social===social));
        return rows;
    }
    const checked=load('World');
    assert.equal(checked.length,8);
    const history=field.filter(x=>x.seed===seed&&x.social===social);
    assert.equal(history.length,4);
    for(const [i,r] of checked.entries()){
        assert.equal(r.pass,i<4?1:3);
        for(const k of ['tick','hash','tideHash','socialHash','epoch','births','deaths','lessons'])
            assert.equal(r[k],history[i%4][k],[seed,social,r.pass,r.tick,k].join('/'));
    }
    const {hash,tideHash,socialHash,epoch,births,deaths,lessons}=checked.at(-1);
    const summary={seed,social,hash,tideHash,socialHash,epoch,births,deaths,lessons};
    const raw=createHash('sha256');
    for(const name of ['World','Light','Pupils','Displays','Courses'])
        raw.update(fs.readFileSync(name+'-'+seed+'-'+social+'.csv','utf8').replaceAll('\r\n','\n'));
    summary.rawSHA256=raw.digest('hex');
    worlds.push({seed,social,load,summary});
}
const stats={sum,mean,count,group,paired,write};
lightReport(worlds,stats);
teachingReport(worlds,stats);
write('Seas',worlds.map(x=>x.summary));
console.log('Verified both passes at four checkpoints in '+worlds.length+' development worlds.');
for(const social of [0,1]){
    const rows=worlds.filter(x=>x.social===social).map(x=>x.summary);
    const keys=Object.keys(rows[0]).slice(6).filter(k=>k!=='rawSHA256');
    console.log(social?'Second Nature':'Ordinary',Object.fromEntries(keys.map(k=>[k,sum(rows,r=>r[k])])));
}
