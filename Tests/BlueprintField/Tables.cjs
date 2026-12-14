'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');

const root = path.join(__dirname, '../../Notes/Data');
const horizons = [1920, 9600, 11520, 28800];
const blocks = [[71001,24],[71025,24],[71001,48]];
const fixtures = new Map([[71001,4800],[71013,7900],[71038,9600]]);
const arms = [3,100,10101,10102,101];
const reference = {
    '10.0/Field': '7d35d4a03ff83d0a84150ecf266cfd5b7911b408fa493c4f6ed0cb50b71cb4ff',
    '10.1/Field': '07657bd9157e90271805e1c9e26429e5b360640cff6eac49d2e488802bf5293a',
    '10.1/Births': 'fd3548ad3b7cb9ad7ff48138d6807293b25be47ade83fb601a50ef5180252600',
    '10.1/Divergence': '66cd28a9a2fb56d625c9a585872e63359cf7f477919a96fac207b91d83ecc3e8'
};

// Raw field files require numbers. Permit missing values only on the
// explicitly nullable columns of a derived table.
function read(file, digest, nullable=[]) {
    const input = fs.readFileSync(file,'utf8').replaceAll('\r\n','\n');
    if (digest) assert.equal(crypto.createHash('sha256').update(input).digest('hex'),digest,file);
    const [heading,...rows] = input.trimEnd().split('\n');
    const keys = heading.split(',');
    assert.equal(new Set(keys).size,keys.length,file);
    assert(rows.length && keys.every(k=>/^[a-zA-Z]\w*$/.test(k)),file);
    return rows.map((row,i)=>{
        const cells = row.split(',');
        assert.equal(cells.length,keys.length,file+' row '+(i+2));
        const entry = {};
        keys.forEach((key,j)=>{
            const value = cells[j];
            if (value==='' && nullable.includes(key)) entry[key] = null;
            else if (['metric','test','status','type'].includes(key)) {
                assert(/^[\w.]+$/.test(value),file);
                entry[key] = value;
            }
            else {
                assert(/^-?\d+(\.\d+)?([eE][-+]?\d+)?$/.test(value) && Number.isFinite(+value),
                    [file,i+2,key,value].join(' '));
                entry[key] = +value;
            }
        });
        return entry;
    });
}
function archive(version,name,nullable=[]) {
    return read(path.join(root,version,'Field',name+'.csv'),reference[version+'/'+name],nullable);
}
function write(name,rows) {
    const keys = Object.keys(rows[0]);
    const lines = rows.map(row=>{
        assert.deepEqual(Object.keys(row),keys,name);
        return keys.map(key=>{
            const x = row[key];
            assert(x===null || Number.isFinite(x) || (typeof x==='string' && /^[\w.]+$/.test(x)),key);
            return x;
        }).join(',');
    });
    fs.writeFileSync(name+'.csv',[keys.join(','),...lines,''].join('\n'));
}
function index(rows,keys) {
    const map = new Map();
    for (const row of rows) {
        const key = keys.map(k=>row[k]).join('/');
        assert(!map.has(key),'Duplicate '+key);
        map.set(key,row);
    }
    return (...values)=>{
        const key = values.join('/');
        assert(map.has(key),'Missing '+key);
        return map.get(key);
    };
}
const mean = values=>values.reduce((a,b)=>a+b,0)/values.length;
const round = x=>+x.toFixed(8);
module.exports = {root,read,archive,write,index,horizons,blocks,fixtures,arms,mean,round};
