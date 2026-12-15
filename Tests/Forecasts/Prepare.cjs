// Instrument disposable copies. Keep the original survey's definitions and units.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [repo,out,phase]=process.argv.slice(2);
assert(['Ecology','Score','Steer'].includes(phase));
const stage=path.join(out,'src');
assert.equal(path.dirname(path.resolve(out)),path.resolve(repo,'Saved/Forecasts'));
const eco=phase==='Ecology';
function copy(file){
    let code=fs.readFileSync(path.join(repo,file),'utf8').replaceAll('\r\n','\n');
    function replace(from,to){
        assert.equal(code.split(from).length,2,'Review anchor in '+file+' '+from);
        code=code.replace(from,()=>to);
    }
    if(file==='Tests/Social/Survey.c'){
        replace('/* TEST:survey-declarations */','#define LL_FORECAST_STUDY 1\n#include "../Measure.h"');
        replace('/* TEST:survey-before-init */','study_begin(seed,social);');
        replace('/* TEST:survey-before-exposure */','study_before();');
        replace('/* TEST:survey-after-admissions */','study_after();');
        replace('/* TEST:survey-extra-fields */','study_row();');
    }
    if(eco){
        if(file==='LumenCore/Core/engine.c'){
            replace('/* TEST:before-wild */','#include "../../Tests/Opportunity.h"');
            replace('/* TEST:random-light */','if(fromRain)type=rain_type(type);');
            replace('/* TEST:before-rain */','fromRain=1;');
            replace('/* TEST:after-rain */','fromRain=0;');
            replace('/* TEST:light-site */','if(!fromRain)extraLights++;');
            replace('/* TEST:after-tide-cost */','charge(a,&cost);');
        }
        if(file==='LumenCore/Core/wild.h'){
            for(const site of ['#ifndef LL_TEST_COVER_BONUS','#ifdef LL_TEST_VISIBILITY'])
                assert.equal(code.split(site).length,2,site);
            code='#define LL_TEST_COVER_BONUS cover_bonus\n#define LL_TEST_VISIBILITY visibility\n'+code;
        }
    }else if(file.startsWith('LumenCore/Core/')){
        require('./Predict.cjs')(file,replace);
    }
    const dest=path.join(stage,file);
    fs.mkdirSync(path.dirname(dest),{recursive:true});
    fs.writeFileSync(dest,code);
}
for(const dir of ['LumenCore','LumenCore/Core','Source/ThirdParty/Lumen']){
    for(const file of fs.readdirSync(path.join(repo,dir)))if(/\.(c|h|inc)$/.test(file))copy(dir+'/'+file);
}
for(const file of ['Tests/Lab.h','Tests/Social/Survey.c'])copy(file);
for(const file of fs.readdirSync(__dirname))if(/\.(c|h)$/.test(file)){
    fs.copyFileSync(path.join(__dirname,file),path.join(stage,'Tests',file));
}
fs.writeFileSync(path.join(stage,'Tests/Phase.h'),'#define '+phase.toUpperCase()+' 1\n');
