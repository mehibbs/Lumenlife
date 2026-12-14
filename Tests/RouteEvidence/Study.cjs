'use strict';
const fs=require('node:fs'),path=require('node:path');
const assert=require('node:assert/strict');
const {rows,write}=require('../WorkingShore/Tables.cjs');
const {study,same}=require('./Selection.cjs');
const {readWorld,stays,useAt,connect,follow}=require('./Travel.cjs');
const {calculate}=require('./Traffic.cjs');
const {verify,fixtures}=require('./Verify.cjs');
const published=path.resolve(__dirname,'../../Notes/Data/10.6/Routes');
const names={States:[],Projector:[],Stays:[],Credits:[],Legs:[],Paths:[],Interruptions:['reason'],Local:[],Controls:['method']};
function fromNative(){
    const data=Object.fromEntries(Object.keys(names).map(k=>[k,[]]));
    const choices=[...rows('Choices.csv')];
    for(const sites of study()){
        const w=sites[0];
        const read=k=>[...rows(w.seed+'-'+k+'.csv')];
        const world=readWorld(w,read('Life')),paid=read('Payments');
        const visits=sites.flatMap(site=>stays(world,site,site.start,site.end));
        const credits=sites.flatMap(site=>useAt(world,site,paid));
        const {legs,interruptions}=connect(sites,visits,credits,w.end);
        data.States.push(...read('States'));data.Projector.push(...read('Story'));
        data.Stays.push(...visits);data.Credits.push(...credits);data.Interruptions.push(...interruptions);
        for(const row of legs){
            const {leg,points}=follow(world,row,data.Legs.length+1);
            data.Legs.push(leg);data.Paths.push(...points);
        }
        const comparisons=calculate(world,sites,choices.filter(r=>same(w,r)));
        data.Local.push(...comparisons.local);data.Controls.push(...comparisons.rows);
    }
    return data;
}
function run(mode){
    assert(['report','check','verify'].includes(mode));
    fixtures();
    const data=mode==='check'?Object.fromEntries(Object.entries(names).map(([name,strings])=>
        [name,[...rows(path.join(published,name+'.csv'),strings)]])):fromNative();
    const result=verify(data);
    const tables={Pairs:result};
    if(mode!=='check')Object.assign(tables,data);
    fs.mkdirSync('Compact',{recursive:true});
    const text=name=>fs.readFileSync(name,'utf8').replaceAll('\r\n','\n');
    for(const [name,list] of Object.entries(tables)){
        const file=name+'.csv',dest=path.join('Compact',file);
        write(dest,list);
        if(mode!=='report')assert(text(dest)===text(path.join(published,file)),file+' differs from archive');
    }
    console.log('PASS',data.States.length,'unchanged replays,',data.Stays.length,'stays,',data.Credits.length,
        'local payments,',data.Legs.length,'legs,',data.Paths.length,'positions,',data.Controls.length,'traffic rows');
}
run(process.argv[2]);
