'use strict';
const assert=require('node:assert/strict');
const {sum,check,returned}=require('./Census.cjs');
const {vacancy,activity,residency}=require('./Sites.cjs');

function boundaries(){
    const edge={previous:200,tick:296,away:201};
    assert(!returned(edge));
    assert(returned({...edge,tick:297}));
    assert(!returned({...edge,tick:297,away:0}));
    assert(!returned({...edge,tick:297,away:297}));
    // A long absence of credits while another body remains is not vacancy.
    const stays=[{id:1,from:1,to:240,away:241},{id:2,from:230,to:1200,away:0},
        {id:1,from:1201,to:1440,away:0}];
    assert.deepEqual(vacancy(stays,1440),[]);
    const parts=[stays[0],stays[2]];
    assert.equal(vacancy(parts,1440)[0].length,960);
    assert.equal(vacancy([stays[0]],1201)[0].length,961);
    assert.equal(vacancy([stays[0]],1201)[0].next,0);
    assert.equal(activity(stays,240,1201).ticks,963);
    const visits=[{user:1,tick:5},{user:1,tick:1440}];
    assert.equal(residency([null,{id:1,gen:2}],visits,stays).residents,1);
    assert.equal(residency([null,{id:1,gen:2}],visits.slice(0,1),stays).residents,0);
    assert.equal(residency([null,{id:1,gen:2}],visits,[{...stays[0],away:0},stays[2]]).residents,0);
}
function validate(out,seeds){
    boundaries();
    const {Handoff,Use,Presence,Locations,Pairs,Vacancy}=out;
    assert.equal(Handoff.length,14);
    Handoff.forEach((v,i)=>{
        check(v,{tick:13881+i,user:148,maker:105,visit:+(i===13)},'tick user maker visit');
        assert(v.noRenewal>v.wear);
    });
    assert(sum(Handoff,v=>v.credit)>=.056&&sum(Handoff,v=>v.otherCredit)<.056);
    assert.equal(Handoff[0].alternativeFrond,8);
    assert(Handoff[0].alternativeCredit>0&&Handoff[0].otherCredit===0);
    assert.equal(out.Seas.length,seeds.length*6);
    for(const l of Locations){
        assert(l.start<=l.enrol&&l.enrol<=l.endEra);
        assert(l.linked<=l.sharedMaterial&&l.sharedMaterial+l.noMaterial===l.otherEpisodes);
        assert(l.replaced<=l.otherStock&&l.usedRepair>=l.originalLink);
        assert(l.gap30<=l.gap60&&l.gap60<=l.gap120);
        if(l.candidate)assert(l.equalInput&&l.type==='pair'&&l.generations>=2&&l.firstRenewed>l.allDead);
    }
    if(seeds.includes(71003)){
        const user=Use.find(x=>x.seed===71003&&!x.social&&x.tick===13894&&x.user===148);
        check(user,{maker:105,death:12585,placed:12585,episode:96,repair:1,overlap:4,continuous:3},'maker death placed episode repair overlap continuous');
        const move=out.Repairs.find(v=>v.seed===71003&&!v.social&&v.maker===105&&v.tick===12585);
        check(move,{grab:9410,p:118,q:115,restored:0,wasGuest:1},'grab p q restored wasGuest');
        const both=out.Meetings.filter(e=>e.seed===71003&&!e.social&&e.tick===11611);
        assert.deepEqual(both.map(v=>v.kind),[4,3]);
        assert(both.every(e=>e.commonEpisode&&!e.sameLine));
    }
    if(seeds.includes(71028)){
        const n=Pairs.find(x=>x.seed===71028&&!x.social&&x.a===312&&x.b===290);
        check(n,{start:18344,end:21260,users:4,both:0},'start end users both');
    }
    if(seeds.includes(71012)){
        const empty=Vacancy.find(v=>v.seed===71012&&v.social&&v.type==='pair'&&v.from===19592);
        check(empty,{lastId:214,nextId:242,length:2122,next:21714},'lastId nextId length next');
        assert(!Presence.some(v=>v.seed===71012&&v.social&&v.from<=empty.to&&v.to>=empty.from));
        assert(Presence.some(v=>v.seed===71012&&v.social&&v.id===234&&v.parent===214&&v.from===21852));
        const child=Use.find(v=>v.seed===71012&&v.social&&v.tick===21946&&v.user===234);
        assert(child.parent===214&&child.continuous===6&&child.overlap===7);
    }
    if(seeds.includes(71013)){
        const swap=out.Replacements.find(v=>v.seed===71013&&v.social&&v.tick===24422);
        check(swap,{original:42,episode:766,frond:82,maker:284,user:252},'original episode frond maker user');
        const parts=id=>out.Pieces.filter(p=>p.seed===71013&&p.social&&p.site===swap.site&&p.episode===id);
        assert.equal(parts(42).length,4);assert.equal(parts(766).length,3);
        assert(parts(42).every(v=>!parts(766).some(u=>u.frond===v.frond&&u.born===v.born)));
    }
    console.log('Verified visit and vacancy boundaries, life records, copied controls and selected histories');
}
module.exports={validate};
if(require.main===module){
    const fs=require('node:fs'),path=require('node:path');
    const dir=path.resolve(__dirname,'../../Notes/Data/9.6/Continuity');
    const seeds=new Set(process.argv.slice(2).map(Number));
    const rows=p=>fs.readFileSync(p,'utf8').trimEnd().split(/\r?\n/);
    let files=0;
    for(const file of fs.readdirSync(dir).filter(f=>f.endsWith('.csv'))){
        if(file==='Attribution.csv')continue; // independently checked by the observer
        let expected=rows(path.join(dir,file));
        if(seeds.size<48){
            if(['Counts.csv','Effects.csv'].includes(file))continue;
            expected=expected.filter((s,i)=>!i||seeds.has(+s.split(',')[0]));
        }
        assert.deepEqual(rows(path.join('Summary',file)),expected,file);
        files++;
    }
    assert.equal(files,seeds.size===48?19:17);
    console.log('Verified',files,'archived tables for',seeds.size,'development seeds');
}
