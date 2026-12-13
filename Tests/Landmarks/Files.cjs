'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [root,check]=process.argv.slice(2);
const archive=path.join(root,'Notes/Data/9.2/Landmarks');
function read(file){
    const [header,...lines]=fs.readFileSync(file,'utf8').trim().split(/\r?\n/);
    const keys=header.split(',');
    return lines.map(line=>{
        const parts=line.split(',');
        assert.equal(parts.length,keys.length,line);
        return Object.fromEntries(parts.map((v,i)=>{
            assert(v&&Number.isFinite(+v),line);
            return [keys[i],+v];
        }));
    });
}
function save(name,rows){
    assert(rows.length,name);
    const keys=Object.keys(rows[0]),file=name+'.csv';
    const lines=rows.map(r=>{
        assert.deepEqual(Object.keys(r),keys);
        return keys.map(k=>{
            const v=r[k];
            if(typeof v==='string'){assert(v&&!/[,\r\n]/.test(v));return v;}
            assert(Number.isFinite(v),file+' '+k);
            return +v.toFixed(6);
        }).join(',');
    });
    const data=[keys.join(','),...lines,''].join('\n');
    fs.mkdirSync('Summary',{recursive:true});
    fs.writeFileSync(path.join('Summary',file),data);
    if(+check)assert.equal(fs.readFileSync(path.join(archive,file),'utf8').replaceAll('\r\n','\n')===data,true,'Archive mismatch in '+file);
}
module.exports={root,read,save};
