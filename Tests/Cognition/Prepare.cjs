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
    if(file==='Bridge/Core/engine.c'&&phase==='Birth'){
        edit('#include "palm.h"','#include "palm.h"\n#include "../../Tests/Transfer.h"');
        edit('signals_birth(a,p);inherit(a,p);palm_inherit(a,p);',
            'signals_birth(a,p);prepare_birth(a,p);inherit(a,p);palm_inherit(a,p);verify_birth(a);');
    }
    if(phase==='Capacity'&&file==='Bridge/Core/engine.c'){
        edit('#include "brain.h"','#include "../../Tests/CapacityHooks.h"\n#include "brain.h"');
        edit('signals_birth(a,p);','assign_capacity(a,p);signals_birth(a,p);');
        edit('s.rain+=(1.96f','float previous=s.rain;\n  s.rain+=(1.96f');
        edit('while(s.rain>=1)', 'if(lean&&s.tick>SHIFT)s.rain=previous+.75f*(s.rain-previous);\n  while(s.rain>=1)');
        edit('for(int i=0;i<s.n;i++)move(&s.life[i]);','set_price();\n  for(int i=0;i<s.n;i++)move(&s.life[i]);');
        edit('a->energy-=cost;a->reward-=cost;','a->energy-=cost;a->reward-=cost;\n  if(a->think==s.tick+6)pay(a);');
    }
    if(phase==='Capacity'&&file==='Bridge/Core/brain.h'){
        // Keep the original matrix, draw count and mutation stream. Disable
        // both evaluations and the reverse path of the dormant cell.
        edit('float f[F],origin[F];','float f[F],origin[F];int count=active_cells(a);');
        edit('f[IN+j]=h+leak(j)*(sat(dot(a->hidden[j],x))-h);',
            'f[IN+j]=j<count?h+leak(j)*(sat(dot(a->hidden[j],x))-h):0;');
        edit('float h=x[IN+j],z=dot(a->hidden[j],x),inv=1/root(1+z*z);',
            'if(j>=count){f[IN+j]=origin[IN+j]=a->slope[0][j]=a->memory[j]=0;continue;}\n    float h=x[IN+j],z=dot(a->hidden[j],x),inv=1/root(1+z*z);');
    }
    const dest=path.join(dir,'src-'+phase,file);
    fs.mkdirSync(path.dirname(dest),{recursive:true});
    fs.writeFileSync(dest,source);
}
for(const folder of ['Bridge','Bridge/Core','Source/ThirdParty/Lumen']){
    for(const name of fs.readdirSync(path.join(root,folder)))if(/\.(h|c|inc)$/.test(name))copy(folder+'/'+name);
}
copy('Tests/Lab.h');
if(phase==='Capacity'){
    copy('Tests/Social/Survey.c');
    copy('Tests/CapacityHooks.h','Tests/Cognition/CapacityHooks.h');
}
for(const name of ['Common.h',phase+'.c',...(phase==='Birth'?['Transfer.h','Garden.h']:['Recall.h'])])
    copy('Tests/'+name,'Tests/Cognition/'+name);
