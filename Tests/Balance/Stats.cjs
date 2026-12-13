'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [root,dir]=process.argv.slice(2);
const summary=path.join(dir,'Summary');
fs.mkdirSync(summary,{recursive:true});
function read(file){
    const [header,...lines]=fs.readFileSync(path.join(dir,file),'utf8').trim().split(/\r?\n/);
    const keys=header.split(',');
    return lines.map(line=>{
        const parts=line.split(',');
        assert.equal(parts.length,keys.length,line);
        const row={};
        parts.forEach((v,i)=>{assert(v!=='');row[keys[i]]=Number.isFinite(+v)?+v:v;});
        return row;
    });
}
function save(file,rows){
    const keys=Object.keys(rows[0]);
    const data=rows.map(row=>keys.map(key=>{
        const v=row[key];
        if(v===null)return '';
        if(typeof v==='string'){assert(!/[\r\n,]/.test(v));return v;}
        assert(Number.isFinite(v),file+' '+key);
        return +v.toFixed(8);
    }).join(','));
    fs.writeFileSync(path.join(summary,file+'.csv'),[keys.join(','),...data,''].join('\n'));
}
const sum=(rows,fn=x=>x)=>rows.reduce((a,v)=>a+Number(fn(v)),0);
function mean(rows,fn){assert(rows.length);return sum(rows,fn)/rows.length;}
function paired(diffs){
    assert(diffs.every(Number.isFinite));
    let rng=90593;
    const sample=[],n=diffs.length;
    if(!n)return {seeds:0,diff:null,lower:null,upper:null,positive:0,negative:0};
    for(let b=0;b<10000;b++){
        let x=0;
        for(let i=0;i<n;i++){
            rng=(Math.imul(rng,1664525)+1013904223)>>>0;
            x+=diffs[Math.floor(rng*n/4294967296)];
        }
        sample.push(x/n);
    }
    sample.sort((a,b)=>a-b);
    return {seeds:n,diff:mean(diffs),lower:sample[249],upper:sample[9749],
        positive:sum(diffs,x=>x>0),negative:sum(diffs,x=>x<0)};
}
module.exports={root,dir,summary,read,save,sum,mean,paired};
