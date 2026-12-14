// Check the public tables without a package or a live machine reservation.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const dir=path.join(__dirname,'../../Notes/Data/11.0/Performance');
const reference='8CEE042B9A6AD7796158F0B38CC618EDA3737C2C942ACCE9E4AD7FB3633A7C15';
const candidate='03545EB49725DA82DF81C008216E076C4E4F920F6BBD01689ADDC111B3E3C21B';
const diagnostic='62F5539311F7EBE5FE24CB615F50919CEDA7C7DDB315AC140D42F6D5F0DDCE28';
function table(group,name){
    const lines=fs.readFileSync(path.join(dir,group,name+'.csv'),'utf8').trim().split(/\r?\n/);
    const keys=lines.shift().split(',');
    assert.equal(keys.length,new Set(keys).size);
    return lines.map(line=>{
        const cells=line.split(',');
        assert.equal(cells.length,keys.length);
        return Object.fromEntries(keys.map((k,i)=>[k,cells[i]]));
    });
}
function near(a,b,tolerance=1e-7){assert(Math.abs(a-b)<=tolerance,a+' differs from '+b);}
function check(group,rounds){
    const rows=table(group,'Frames'),times=table(group,'Frames-ms'),pairs=table(group,'Pairs');
    const summary=table(group,'Summary'),endpoints=table('Native','Endpoints');
    const legacy=group==='Legacy';
    assert.equal(rows.length,16*rounds);
    assert.equal(times.length,720);
    assert.equal(summary.length,16);
    assert.equal(pairs.length,8*rounds);
    const map=new Map(rows.map(r=>[r.run,r]));
    assert.equal(map.size,rows.length);
    const seen=new Set();
    for(const r of rows){
        assert(+r.accepted===1&&+r.overlap===0&&+r.polls>1);
        assert.equal(r.sha256,legacy&&!+r.arm?reference:candidate);
        const e=endpoints.find(e=>e.seed===r.seed&&e.mode===r.mode&&e.speed===r.speed);
        assert(e,r.run);
        for(const k of ['tick','min','max','world','tide','rules','body','lights','blueprint']){
            assert.equal(+(r[k]||0),+e[k],r.run+' '+k);
        }
        const ms=times.map(t=>+t[r.run]).sort((a,b)=>a-b);
        assert(ms.every(v=>v>0&&Number.isFinite(v)));
        near(r.mean,ms.reduce((a,b)=>a+b,0)/720,.000051);
        for(const [k,i] of [['p50',360],['p95',684],['p99',712]])near(r[k],ms[i],.005051);
    }
    const high=[];
    for(let cell=1;cell<=8;cell++){
        const block=pairs.filter(p=>+p.cell===cell);
        assert.deepEqual(block.map(p=>+p.round),Array.from({length:rounds},(_,i)=>i+1));
        const changes=block.map(p=>{
            const a=map.get(p.control),b=map.get(p.trial);
            assert(+a.arm===0&&+b.arm===1&&a.order!==b.order);
            for(const r of [a,b]){
                for(const k of ['cell','round','speed','seed'])assert.equal(r[k],p[k]);
                assert(!seen.has(r.run));seen.add(r.run);
            }
            near(p.p95ChangePct,100*(b.p95/a.p95-1));
            return +p.p95ChangePct;
        }).sort((a,b)=>a-b);
        const midpoint=(changes[rounds/2-1]+changes[rounds/2])/2;
        const groupRows=summary.filter(r=>+r.cell===cell);
        assert.equal(groupRows.length,2);
        for(const r of groupRows){
            near(r.pairedP95ChangePct,midpoint);
            assert.equal(+r.over10,Number(midpoint>10));
        }
        if(midpoint>10)high.push(cell);
    }
    assert.deepEqual(high,legacy?[]:[1,4,5,7]);
    console.log('PASS',group,rows.length,'launches, over 10%:',high.join(',')||'none');
}
check('Legacy',2);
check('Growth',4);
check('Repeat',4);
const windows=table('Growth','LiveSummary'),states=table('Growth','LiveStates');
assert.equal(windows.length,11);
assert.equal(states.length,33);
for(const [i,r] of windows.entries()){
    assert.equal(r.run,'L'+(i+1)+'-1');
    assert.equal(r.sha256,diagnostic);
    assert.equal(+r.seconds,i===10?300:30);
    assert(+r.wall>=+r.seconds&&+r.first===9600&&+r.ticks===r.last-r.first);
    near(+r.ticks-160*r.wall,r.wallError);
    assert(+r.accepted&&+r.pass&&+r.overlap===0&&Math.abs(r.wallError)<=1);
    const [start,warm,end]=states.filter(s=>s.run===r.run);
    assert(warm.event==='warm'&&warm.tick===start.tick);
    assert(start.event==='start'&&end.event==='finish'&&start.tick===r.first&&end.tick===r.last);
    for(const k of ['world','tide','memory','rules','body','lights','blueprint','history','rng','sha256']){
        assert.equal(start[k],warm[k]);
        assert.equal(end[k],r[k]);
    }
}
assert.equal(+windows[10].decisions,384549);
console.log('PASS live endpoints and elapsed delivery, including sustained run');
