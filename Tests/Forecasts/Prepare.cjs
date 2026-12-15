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
        replace('static void survey(', '#include "../Measure.h"\nstatic void survey(');
        replace('begin(seed,social);\n    memset(lives','study_begin(seed,social);\n    begin(seed,social);\n    memset(lives');
        replace('exposure+=s.n;', 'study_before();exposure+=s.n;');
        replace('if(prior!=s.serial)admitted();','if(prior!=s.serial)admitted();study_after();');
        replace('%.9f\\n",\n            m->firstSite','%.9f",\n            m->firstSite');
        replace('magnitude);','magnitude);study_row();');
        replace('motorL1");','motorL1," EXTRA_FIELDS);');
        replace('int main(int argc,char **argv){\n    assert(argc==3);','static void header(void){');
        const cut=code.indexOf('    unsigned seed=(unsigned)strtoul');
        const heading=code.indexOf('    puts("seed,social');
        const end=code.indexOf('    survey(seed,social);');
        assert(cut>0&&heading>cut&&end>heading,'Review survey header');
        code=code.slice(0,cut)+code.slice(heading,end)+'}\n#endif\n';
        code=code.replaceAll('printf(','fprintf(worlds,').replace('puts("seed,social','fprintf(worlds,"seed,social').replace('EXTRA_FIELDS);','EXTRA_FIELDS "\\n");');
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
            replace('height<=8?.16f:0;','height<=8?cover_bonus():0;');
            replace('return distance2<sq(range);','return visibility(height,distance2,range);');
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
