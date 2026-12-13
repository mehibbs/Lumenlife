// Join the raw *ordinary* histories produced by the Bonds and Homes runners.
// Usage: node Tests/Horizons/Neighbours.cjs <checkout> <Saved> [alternate raw root]
'use strict';
const path=require('node:path'),assert=require('node:assert/strict');
const [root,out,raw]=process.argv.slice(2);
const {read,save,sum,mean}=require(path.resolve(root,'Tests/Balance/Stats.cjs'));
const perSea=[],totals=[],cases=[];
const load=(dir,file)=>read(path.relative(out,path.join(dir,file)));
for(let seed=71001;seed<=71048;seed++){
    const repeat=seed>71024,cohort=repeat?'Repeat':'Survey';
    const b=raw?path.join(raw,'Bonds',repeat?'RawRepeat':'Raw'):path.join(out,repeat?'Bonds-repeat':'Bonds');
    const h=path.join(raw||out,'Homes',cohort);
    const [checks]=load(b,'check-'+seed+'.csv'),[wild]=load(h,'world-'+seed+'-usual.csv');
    for(const k of ['hash','tideHash','epoch','births','deaths','tick','seed'])assert.equal(checks[k],wild[k],k);
    const scenes=load(b,'scenes-'+seed+'.csv'),visits=load(h,'visits-'+seed+'-usual.csv');
    assert.equal(scenes.length,checks.scenes);
    const people=new Map(load(h,'people-'+seed+'-usual.csv').map(a=>[a.id,a]));
    const episodes=new Map(load(h,'groups-'+seed+'-usual.csv').map(a=>[a.episode,a]));
    const byLife=new Map();
    function valid(id,epoch,tick){
        const l=people.get(id);
        assert(l&&l.epoch===epoch&&l.entry<=tick&&(!l.death||l.death>=tick));
        return l;
    }
    for(const v of visits){
        if(!v.guest||!v.episode)continue;
        const e=episodes.get(v.episode);
        assert(e.epoch===v.epoch&&e.begin<=v.tick&&v.tick<=e.end);
        valid(v.user,v.epoch,v.tick);
        if(!byLife.has(v.user))byLife.set(v.user,new Map());
        const map=byLife.get(v.user);
        if(!map.has(v.episode))map.set(v.episode,v.tick);
    }
    const prior=(id,t)=>[...(byLife.get(id)||[])].filter(([,tick])=>tick<t);
    for(const e of scenes){
        assert.equal(valid(e.a,e.epoch,e.tick).root,e.rootA);
        assert.equal(valid(e.b,e.epoch,e.tick).root,e.rootB);
        const a=prior(e.a,e.tick),b=new Map(prior(e.b,e.tick));
        const common=a.find(([episode])=>b.has(episode));
        e.group=common?'same':a.length&&b.size?'different':'missing';
        if(common){
            const [episode,firstA]=common;
            cases.push({seed,epoch:e.epoch,tick:e.tick,a:e.a,b:e.b,rootA:e.rootA,rootB:e.rootB,
                episode,firstA,firstB:b.get(episode),gift:e.gift,maskGift:e.maskGift});
        }
    }
    for(const group of ['same','different','missing']){
        const rows=scenes.filter(r=>r.group===group);
        perSea.push({seed,cohort,group,n:rows.length,lines:sum(rows,r=>r.rootA!==r.rootB),
            gifts:sum(rows,r=>r.gift),masked:sum(rows,r=>r.maskGift),flips:sum(rows,r=>r.maskGift!==r.gift)});
    }
}
for(const cohort of ['Survey','Repeat']){
    const rows=perSea.filter(r=>r.cohort===cohort);
    const shared=rows.filter(x=>x.group==='same'&&x.n&&rows.some(r=>x.seed===r.seed&&r.group==='different'&&r.n)).map(x=>x.seed);
    for(const group of ['same','different','missing']){
        const data=rows.filter(x=>x.group===group),sample=data.filter(r=>shared.includes(r.seed)&&r.n);
        totals.push({cohort,group,n:sum(data,r=>r.n),lines:sum(data,r=>r.lines),gifts:sum(data,r=>r.gifts),masked:sum(data,r=>r.masked),
            flips:sum(data,r=>r.flips),present:sum(data,r=>r.n>0),common:sample.length,
            ordinary:sample.length?mean(sample,r=>r.gifts*100/r.n):null,mask:sample.length?mean(sample,r=>r.masked*100/r.n):null});
    }
}
assert.equal(sum(totals,x=>x.n),22810);
save('Neighbours',perSea);save('NeighbourTotals',totals);
if(cases.length)save('NeighbourExamples',cases);
console.table(totals);
