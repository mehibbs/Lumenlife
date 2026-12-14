'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const crypto=require('node:crypto');
const text=p=>fs.readFileSync(p,'utf8').trim();
const json=p=>JSON.parse(text(p));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const validDigest=h=>assert.match(h,/^[A-F0-9]{64}$/);
function read(file){
    const [header,...lines]=text(file).split(/\r?\n/),keys=header.split(',');
    assert(lines.length&&new Set(keys).size===keys.length&&keys.every(k=>/^\w+$/.test(k)),file);
    return lines.map(line=>{
        const cols=line.split(',');
        assert.equal(cols.length,keys.length,file);
        return Object.fromEntries(keys.map((k,i)=>[k,cols[i]]));
    });
}
function number(r,k){
    assert(/^\d+(\.\d+)?$/.test(r[k])&&Number.isFinite(+r[k]),'invalid '+k);
    return +r[k];
}
function uint(r,k){
    const v=number(r,k);
    assert(Number.isInteger(v)&&v<=4294967295,'invalid uint '+k);
    return v;
}
function write(file,rows){
    assert(rows.length,'empty table '+file);
    const names=Object.keys(rows[0]);
    const escape=v=>{
        assert(v!==undefined&&(typeof v!=='number'||Number.isFinite(v)),'invalid cell in '+file);
        const s=String(v??'');
        return /[,"\r\n]/.test(s)?'"'+s.replaceAll('"','""')+'"':s;
    };
    fs.writeFileSync(file,[names.join(','),...rows.map(r=>names.map(k=>escape(r[k])).join(','))].join('\n')+'\n');
}
function plan(){
    const frames=[],live=[];
    const cells=[[91932,.25],[91638,.25],[91638,1],[91932,1],[91932,3],[91638,3],[91932,10],[91638,10]];
    for(let round=1;round<=4;round++)for(const [i,[seed,speed]] of cells.entries()){
        const cell=i+1,scene=seed===91638?'Busy':'Quiet';
        for(const order of [1,2]){
            const arm=(round+order+cell)%2,rule=arm?110:100;
            const flag=arm?'-LumeEndlessForms':'-LumeWorkingShore';
            const pace=speed===.25?'-LumeQuarter':'-LumePace'+speed;
            frames.push({id:'F'+round+'-'+cell+'-'+order,round,cell,order,arm,scene,seed,speed,rule,
                mode:arm?'Blueprint':'Working',options:'-LumeBench -LumeLive -LumeSeed='+seed+' '+flag+' '+pace});
        }
    }
    for(let window=1;window<=11;window++){
        const seconds=window===11?300:30;
        live.push({id:'L'+window,window,seed:91638,speed:10,rule:110,seconds,
            options:'-LumeBench -LumeLive -LumeSeed=91638 -LumeEndlessForms -LumePace10 -LumeLiveCheck'+
                (seconds===300?' -LumeSustained110':'')});
    }
    return {frames,live};
}
// The launcher hashes the raw game files immediately after process exit.
// A rejected overlap is still a full observation and must pass these checks.
function load(dir,job,attempt,digest,files){
    const a=json(path.join(dir,'Load.json'));
    assert.equal(a.id,job.id);
    assert.equal(a.attempt,attempt);
    assert.equal(a.options,job.options,'launch options');
    assert.equal(a.sha256,digest,'binary digest');
    assert.equal(a.exitCode,0);
    for(const k of ['polls','overlap','peakWS','maxPrivate'])assert(Number.isSafeInteger(a[k])&&a[k]>=0,k);
    assert(a.polls>=2&&a.overlap<=a.polls&&a.peakWS>0&&a.maxPrivate>0,'monitor');
    assert.deepEqual(Object.keys(a.files).sort(),[...files].sort(),'capture set');
    for(const name of files)assert.equal(a.files[name],sha(path.join(dir,'Saved',name)),'changed '+name);
    return {run:job.id+'-'+attempt,attempt,polls:a.polls,overlap:a.overlap,peakWS:a.peakWS,
        maxPrivate:a.maxPrivate,sha256:digest};
}
// Iterate by experimental unit. An overlap repeats both launches of a pair.
// Extra, skipped and out-of-order attempts invalidate the schedule.
function collect(dir,jobs,size,sample){
    const all=[],expected=[];
    const {power}=json(path.join(dir,'Host.json'));
    assert(power&&typeof power==='string','host record');
    let sequence=0;
    for(let i=0;i<jobs.length;i+=size){
        for(let attempt=1;attempt<=3;attempt++){
            const group=jobs.slice(i,i+size).map(job=>{
                const run=job.id+'-'+attempt,folder=path.join(dir,run);
                expected.push(run);
                const log=json(path.join(folder,'Load.json'));
                assert.equal(log.sequence,++sequence,'launch sequence');
                assert(log.power===power&&log.endPower===power,'power changed');
                return sample(job,folder,attempt);
            });
            const ok=group.every(r=>!r.overlap);
            for(const r of group)all.push({...r,accepted:+ok});
            if(ok)break;
            assert(attempt<3,'three contaminated attempts');
        }
    }
    const seen=fs.readdirSync(dir,{withFileTypes:true}).filter(d=>d.isDirectory()).map(d=>d.name);
    assert.deepEqual(seen.sort(),expected.sort(),'unexpected trial directory');
    return all;
}
module.exports={text,json,sha,validDigest,read,write,number,uint,plan,load,collect};
