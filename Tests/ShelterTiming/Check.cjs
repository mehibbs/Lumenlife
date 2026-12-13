// Cross-check every replay against the appropriate version and checkpoint.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const data=path.resolve(__dirname,'../../Notes/Data'),saved=path.resolve(__dirname,'../../Saved/ShelterTiming');
const source=path.join(data,'9.0/Field'),archive=path.join(data,'9.1/ShelterTiming');
const minute=960,early=12*minute,end=30*minute;
const range=(start,n)=>Array.from({length:n},(_,i)=>start+i);
const study=range(91001,1024),development=range(71001,48);
function read(file){
    const [head,...rows]=fs.readFileSync(file,'utf8').trim().split(/\r?\n/);
    const names=head.split(',');
    assert.equal(names.length,new Set(names).size,file);
    return rows.map(line=>{
        const values=line.split(',');
        assert.equal(values.length,names.length,file);
        return Object.fromEntries(names.map((k,i)=>{
            const v=values[i];
            if(k==='arm')return [k,v];
            assert(v.trim()&&Number.isFinite(+v),file+' '+k);
            return [k,+v];
        }));
    });
}
const key=(seed,arm,tick)=>[seed,arm,tick].join('/');
const index=rows=>{
    const map=new Map(rows.map(r=>[key(r.seed,r.social,r.tick),r]));
    assert.equal(map.size,rows.length,'Duplicate replay');
    return (seed,arm,tick)=>{
        const id=key(seed,arm,tick);
        assert(map.has(id),'Missing '+id);
        return map.get(id);
    };
};
const field=index(['Field.csv','Confirmation/Field.csv'].flatMap(file=>read(path.join(source,file))));
const missed=study.filter(seed=>!field(seed,0,end).firstSite||!field(seed,1,end).firstSite);
assert.deepEqual(missed,[91795,91925]);
const homes=new Map(['Survey','Repeat'].flatMap(folder=>read(path.join(data,'Homes',folder,'Seas.csv')))
    .filter(r=>r.arm==='usual').map(r=>[r.seed,r]));
const chain=['firstThree','firstTwoPlaced','firstOnePaid','firstTwoPaid','firstMovers','firstGuests','firstSpan','firstAge','firstSite'];
function checkTrace(mode,file){
    const old=mode==='Historical',main=mode==='Study';
    const seeds=main?study:mode==='FollowUp'?missed:mode==='Smoke'?[709,71003,71009]:[709,...development];
    const rows=read(file);
    const get=index(rows);
    let checked=0;
    for(const seed of seeds)for(const social of old?[0]:[0,1]){
        for(const tick of seed===709?[9600]:main?[early]:[early,end]){
            const r=get(seed,social,tick);
            const label=key(seed,social,tick);
            checked++;
            for(const [k,v] of Object.entries(r)){
                assert(Number.isSafeInteger(v)&&v>=0,label+' '+k);
                if(k.startsWith('first')||k==='deposit')assert(v<=tick,label+' '+k);
            }
            for(const k of ['terrain','initial'])assert.equal(r[k],get(seed,0,tick)[k],label+' '+k);
            if(seed===709){
                assert.deepEqual([r.hash,r.tideHash,r.socialHash],social?[2582052840,2560111041,1353585997]:[3312381551,3506400662,0]);
            }else{
                const a=field(seed,social,tick);
                for(const k of ['hash','tideHash','socialHash','epoch','births','deaths','population','bodyTicks','emptyTicks',
                                'firstSite','uses','shared','returns'])assert.equal(r[k],a[k],label+' '+k);
                for(const t of [2,10]){
                    const b=field(seed,social,t*minute);
                    assert.deepEqual([r['world'+t],r['tide'+t],r['memory'+t]],[b.hash,b.tideHash,b.socialHash],label+' '+t);
                }
                if(tick===end&&!social&&homes.has(seed)){
                    const historical=homes.get(seed);
                    for(const k of ['hash','tideHash','firstSite','placements','episodes','guestVisits','crossEra','credited',
                                    'multiple','returning','any30','homes'])assert.equal(r[k],historical[k],label+' 8.0 '+k);
                    assert.equal(r.longestTicks,historical.longest*16);
                }
            }
            if(r.deposit)assert.equal(r.deposit,r.firstLand+40*16);
            if(r.deposit===get(seed,0,tick).deposit)assert.equal(r.bed,get(seed,0,tick).bed);
            assert.equal(r.guestVisits+r.crossEra,r.shared);
            assert(r.press<=r.reach&&r.shared<=r.uses&&r.stableVisits<=r.guestVisits&&r.still10<=r.episodes);
            assert(r.homes<=r.returning&&r.homes<=r.any30&&r.any30<=r.multiple&&r.multiple<=r.credited&&r.credited<=r.episodes);
            assert.equal(!!r.firstRepeat,!!r.homes);
            assert.equal(!!r.firstReturn,!!r.returning);
            assert.equal(!!r.firstShared,!!r.shared);
            assert.equal(!!r.firstSite,!!r.siteEpoch);
            if(r.firstSite)assert(r.siteAge>=160&&r.siteMakers>=2&&r.siteUsers>=2&&r.siteEpoch<=r.epoch);
            if(r.siteLater30)assert(r.siteNext>r.firstSite&&r.siteLater30-r.firstSite>=480);
            for(let j=1;j<chain.length;j++){
                const before=r[chain[j-1]],after=r[chain[j]];
                assert(!after||before>0&&before<=after,label+' '+chain[j]);
            }
        }
    }
    assert.equal(checked,rows.length,'Unexpected replay');
    console.log(mode,checked,'rows matched their archive');
    return get;
}
function checkBeds(file,dev){
    const rows=read(file);
    assert.equal(rows.length,4*development.length);
    const get=(seed,arm,donor)=>rows[(seed-development[0])*4+2*arm+donor];
    for(const seed of development)for(const arm of [0,1])for(const donor of [0,1]){
        const r=get(seed,arm,donor),base=dev(seed,arm,early);
        assert.deepEqual([r.seed,r.social,r.donor,r.deposit,r.bed],[seed,arm,donor,base.deposit,dev(seed,donor,early).bed]);
        assert(r.epoch*30+r.births-r.deaths===r.population&&r.firstSite<=early);
        assert(!r.firstSite||r.firstSite>=r.firstShared&&r.firstShared>0);
        if(arm===donor||base.bed===r.bed){
            for(const k of Object.keys(r))if(k!=='donor')assert.equal(r[k],base[k],seed+' '+k);
        }
    }
    console.log('Checked 48 crossed pairs including every native control');
    return get;
}
// Independent reconstruction from the visit records of the two seas that
// finished without a camera trigger. Reuse across different pieces is allowed.
function checkVisits(file,follow){
    const visits=read(file);
    let checked=0;
    for(const seed of missed){
        const arm=Number(!!field(seed,0,end).firstSite);
        const records=visits.filter(r=>r.seed===seed);
        checked+=records.length;
        for(const tick of [early,end]){
            const r=follow(seed,arm,tick),episodes=new Map();
            const seen=records.filter(v=>v.tick<=tick);
            assert.equal(seen.length,r.stableVisits);
            let firstRepeat=0;
            for(const v of seen){
                assert(v.social===arm&&v.guest!==v.mover&&v.pieces>=3&&v.tick>v.start);
                assert(v.born<=v.placed&&v.placed<=v.start&&v.revision>=1);
                if(!episodes.has(v.episode))episodes.set(v.episode,{first:v,last:new Map()});
                const e=episodes.get(v.episode);
                for(const k of ['epoch','pieces','start'])assert.equal(v[k],e.first[k]);
                assert.equal(v.previous,e.last.get(v.guest)||0);
                if(v.away)assert(v.previous&&v.previous<v.away&&v.away<v.tick);
                if(v.away&&v.tick-v.previous>96)e.back=true;
                e.last.set(v.guest,v.tick);
                if(e.last.size>=2&&v.tick-e.first.tick>=480)e.span=true;
                if(!firstRepeat&&e.back&&e.span)firstRepeat=v.tick;
            }
            const groups=[...episodes.values()];
            assert.equal(r.credited,groups.length);
            assert.equal(r.returning,groups.filter(e=>e.back).length);
            assert.equal(r.any30,groups.filter(e=>e.span).length);
            assert.equal(r.homes,groups.filter(e=>e.back&&e.span).length);
            assert.equal(r.firstRepeat,firstRepeat);
        }
    }
    assert.equal(visits.length,checked);
    console.log('Verified',checked,'guest credits in unchanged groups in the two missed worlds');
}
if(require.main===module){
    const [mode='Smoke']=process.argv.slice(2);
    assert(['Smoke','Study','Development','Historical','Beds','FollowUp'].includes(mode));
    const file=path.join(saved,mode,'Trace.csv');
    if(mode==='Beds'){
        const dir=path.join(saved,'Development','Trace.csv');
        checkBeds(file,checkTrace('Development',fs.existsSync(dir)?dir:path.join(archive,'Development.csv')));
    }else{
        const get=checkTrace(mode,file);
        if(mode==='FollowUp')checkVisits(path.join(saved,mode,'Visits.csv'),get);
    }
    // 9.0 cannot check new columns such as the number of repeated-use episodes.
    // A replay of the published study must reproduce those columns as well.
    const expected=path.join(archive,(mode==='Smoke'?'Development':mode)+'.csv');
    if(fs.existsSync(expected)){
        const rows=read(expected);
        const subset=mode==='Smoke'?rows.filter(r=>[709,71003,71009].includes(r.seed)):rows;
        assert.deepEqual(read(file),subset,mode+' differs from the 9.1 replay');
        if(mode==='FollowUp')assert.deepEqual(read(path.join(saved,mode,'Visits.csv')),read(path.join(archive,'Visits.csv')));
        console.log('Matched all recorded diagnostics for',mode);
    }
}
module.exports={source,saved,archive,minute,early,end,study,development,missed,field,chain,checkTrace,checkBeds,checkVisits};
