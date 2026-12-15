'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [repo,output]=process.argv.slice(2);
const bearing=process.argv[4]==='Bearing';
const stage=path.resolve(output,'src');
assert(path.resolve(repo).toLowerCase()!==stage.toLowerCase());
function copy(dir,filename){
    let text=fs.readFileSync(path.join(dir,filename),'utf8').replaceAll('\r\n','\n');
    function add(before,after){
        assert.equal(text.split(before).length,2,'Check anchor '+before);
        text=text.replace(before,()=>after);
    }
    if(bearing&&filename==='LumenCore/Core/engine.c'){
        add('/* TEST:before-brain */','#include "../../Tests/Bearing.h"');
        add('/* TEST:before-signals-birth */','admit(a,p);');
        add('/* TEST:before-reward */','if(kind!=LL6_DRAIN)life[a->id].food+=amount;');
        add('/* TEST:before-contacts */','snapshot();');
        add('/* TEST:drain-offer */','draw=scale_offer(a,b,draw);');
        add('/* TEST:attack-recorded */','log_drain(a,b,q,credited);');
        add('/* TEST:before-tide-death */','life[a->id].end=s.tick;');
    }else if(filename==='LumenCore/Core/engine.c'){
        add('/* TEST:before-brain */','#include "../../Tests/Trial.h"');
        add('/* TEST:before-signals-birth */','on_birth(a,p);');
        add('/* TEST:before-reward */','on_gain(a,amount,kind);');
        add('/* TEST:motors-ready */','on_turn(a);');
    }
    if(!bearing&&filename==='LumenCore/Core/brain.h'){
        // Scale both coefficients before multiplying by the learned change.
        assert.equal(text.match(/\bLL_TEST_RETENTION\s*\(/g)?.length,3,'Check both inheritance sites and default');
        text='#define LL_TEST_RETENTION(rate) ((rate)*factor)\n'+text;
    }
    // palm.h follows brain.h and uses the same coefficient hook.
    if(!bearing&&filename==='LumenCore/Core/palm.h')
        assert.equal(text.match(/\bLL_TEST_RETENTION\s*\(/g)?.length,1,'Check hand inheritance');
    const target=path.join(stage,filename);
    fs.mkdirSync(path.dirname(target),{recursive:true});fs.writeFileSync(target,text);
}
for(const folder of ['LumenCore','LumenCore/Core','Source/ThirdParty/Lumen']){
    for(const name of fs.readdirSync(path.join(repo,folder)))if(/\.(h|c|inc)$/.test(name))copy(repo,folder+'/'+name);
}
for(const name of (bearing?['Bearing.h','Bearing.c']:['Trial.h','Horizons.c'])){
    fs.mkdirSync(path.join(stage,'Tests'),{recursive:true});
    fs.copyFileSync(path.join(__dirname,name),path.join(stage,'Tests',name));
}
