// Unquoted, finite native and study tables. Reject partial or empty fields.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
function* rows(file,strings=[]){
    const lines=fs.readFileSync(file,'utf8').trimEnd().split(/\r?\n/);
    const keys=lines[0].split(',');
    assert(keys.every(Boolean)&&new Set(keys).size===keys.length,file);
    for(let i=1;i<lines.length;i++){
        const values=lines[i].split(',');
        assert.equal(values.length,keys.length,file+' line '+(i+1));
        const r={};
        for(let j=0;j<keys.length;j++){
            const k=keys[j],v=values[j];
            assert(v.trim()&&(strings.includes(k)||Number.isFinite(+v)),file+' '+k);
            r[k]=strings.includes(k)?v:+v;
        }
        yield r;
    }
}
function archive(file,strings){
    return [...rows(path.join(__dirname,'../../Notes/Data',file),strings)];
}
function write(file,data,emptyHeader){
    const keys=data.length?Object.keys(data[0]):emptyHeader;
    const lines=data.map(r=>keys.map(k=>{
        const value=r[k];
        if(value===null)return '';
        if(typeof value==='string'){
            assert(!/[,\r\n]/.test(value));
            return value;
        }
        assert(Number.isFinite(value),file+' '+k);
        return value;
    }).join(','));
    fs.writeFileSync(file,[keys.join(','),...lines,''].join('\n'));
}
module.exports={archive,rows,write,ticks:[1920,9600,11520,28800]};
