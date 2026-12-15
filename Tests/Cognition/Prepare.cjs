// Instrument one isolated translation unit. Never patch the game or its test suite.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [root,dir,phase]=process.argv.slice(2);
assert(['Birth','Capacity','Family'].includes(phase));
assert(['Cognition','Cognition-smoke'].some(name=>path.resolve(root,'Saved',name)===path.resolve(dir)));
function copy(file,from=file){
    let source=fs.readFileSync(path.join(root,from),'utf8').replaceAll('\r\n','\n');
    function edit(key,text){
        assert.equal(source.split(key).length,2,'Check anchor '+key);
        source=source.replace(key,()=>text);
    }
    if(file==='LumenCore/Core/engine.c'&&phase==='Birth'){
        edit('/* TEST:after-palm */','#include "../../Tests/Transfer.h"');
        edit('/* TEST:before-inherit */','prepare_birth(a,p);');
        edit('/* TEST:after-inherit */','verify_birth(a);');
    }
    if(phase==='Capacity'&&file==='LumenCore/Core/engine.c'){
        edit('/* TEST:before-brain */','#include "../../Tests/CapacityHooks.h"');
        edit('/* TEST:before-signals-birth */','assign_capacity(a,p);');
        edit('/* TEST:before-rain-accrual */','float previous=s.rain;');
        edit('/* TEST:before-rain */','if(lean&&s.tick>SHIFT)s.rain=previous+.75f*(s.rain-previous);');
        edit('/* TEST:ordinary-move */','set_price();');
        edit('/* TEST:movement-charged */','if(a->think==s.tick+6)pay(a);');
    }
    if(phase==='Capacity'&&file==='LumenCore/Core/brain.h'){
        // Keep the original matrix, draw count and mutation stream. Disable
        // both evaluations and the reverse path of the dormant cell.
        assert.equal(source.split('#ifdef LL_TEST_CAPACITY').length,4,'Check both cell evaluations');
        source='#define LL_TEST_CAPACITY(actor) active_cells(actor)\n'+source;
    }
    const dest=path.join(dir,'src-'+phase,file);
    fs.mkdirSync(path.dirname(dest),{recursive:true});
    fs.writeFileSync(dest,source);
}
for(const folder of ['LumenCore','LumenCore/Core','Source/ThirdParty/Lumen']){
    for(const name of fs.readdirSync(path.join(root,folder)))if(/\.(h|c|inc)$/.test(name))copy(folder+'/'+name);
}
copy('Tests/Lab.h');
if(phase==='Capacity'){
    copy('Tests/Social/Survey.c');
    copy('Tests/CapacityHooks.h','Tests/Cognition/CapacityHooks.h');
}
for(const name of ['Common.h',phase+'.c',...(phase==='Birth'?['Transfer.h','Garden.h']:['Recall.h'])])
    copy('Tests/'+name,'Tests/Cognition/'+name);
