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
    if(bearing&&filename==='Bridge/Core/engine.c'){
        add('#include "brain.h"','#include "../../Tests/Bearing.h"\n#include "brain.h"');
        add('signals_birth(a,p);inherit(a,p);','admit(a,p);signals_birth(a,p);inherit(a,p);');
        add('a->reward+=amount;a->flash=1;','if(kind!=LL6_DRAIN)life[a->id].food+=amount;\n  a->reward+=amount;a->flash=1;');
        add('int offset=s.n?pick(s.n):0;', 'snapshot();\n  int offset=s.n?pick(s.n):0;');
        add('draw=tide_draw(a,b,draw);','draw=scale_offer(a,b,tide_draw(a,b,draw));');
        add('tide_attack(a,b,credited);','tide_attack(a,b,credited);log_drain(a,b,q,credited);');
        add('tide_death(a);','life[a->id].end=s.tick;tide_death(a);');
    }else if(filename==='Bridge/Core/engine.c'){
        add('#include "brain.h"','#include "../../Tests/Trial.h"\n#include "brain.h"');
        add('signals_birth(a,p);inherit(a,p);','on_birth(a,p);signals_birth(a,p);inherit(a,p);');
        add('a->reward+=amount;a->flash=1;','on_gain(a,amount,kind);a->reward+=amount;a->flash=1;');
        add('if(s.materials.count)palm_decide(a,a->lessons!=seen?a->mentor:0);',
            'if(s.materials.count)palm_decide(a,a->lessons!=seen?a->mentor:0);\n    on_turn(a);');
    }
    if(!bearing&&filename==='Bridge/Core/brain.h'){
        // Scale both coefficients before multiplying by the learned change.
        assert.equal(text.match(/\bLL_TEST_RETENTION\s*\(/g)?.length,3,'Check both inheritance sites and default');
        text='#define LL_TEST_RETENTION(rate) ((rate)*factor)\n'+text;
    }
    if(!bearing&&filename==='Bridge/Core/palm.h')add('.6f*(p->palm.policy','.6f*factor*(p->palm.policy');
    const target=path.join(stage,filename);
    fs.mkdirSync(path.dirname(target),{recursive:true});fs.writeFileSync(target,text);
}
for(const folder of ['Bridge','Bridge/Core','Source/ThirdParty/Lumen']){
    for(const name of fs.readdirSync(path.join(repo,folder)))if(/\.(h|c|inc)$/.test(name))copy(repo,folder+'/'+name);
}
for(const name of (bearing?['Bearing.h','Bearing.c']:['Trial.h','Horizons.c'])){
    fs.mkdirSync(path.join(stage,'Tests'),{recursive:true});
    fs.copyFileSync(path.join(__dirname,name),path.join(stage,'Tests',name));
}
