// Build temporary translation units, leaving the runtime and historical tests untouched.
'use strict';
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict');
const [root,dir,phase]=process.argv.slice(2);
const dest=path.resolve(dir,'src');
assert(!path.resolve(root).toLowerCase().startsWith(dest.toLowerCase()+path.sep) && dest.toLowerCase()!==path.resolve(root).toLowerCase());
function write(file,source){
    const target=path.join(dest,file);
    fs.mkdirSync(path.dirname(target),{recursive:true});
    fs.writeFileSync(target,source);
}
const read=file=>fs.readFileSync(path.join(root,file),'utf8').replaceAll('\r\n','\n');
function edit(source,changes){
    for(const [key,value] of changes){
        assert.equal(source.split(key).length,2,'Expected one exact anchor for '+key);
        source=source.replace(key,()=>value);
    }
    return source;
}
for(const folder of ['Bridge','Bridge/Core','Source/ThirdParty/Lumen']){
    for(const file of fs.readdirSync(path.join(root,folder))){
        if(/\.(c|h|inc)$/.test(file))write(folder+'/'+file,read(folder+'/'+file));
    }
}
for(const file of ['Lab.h','HuntFork.c'])write('Tests/'+file,read('Tests/'+file));
if(phase==='Credit'||phase==='All'){
    const probe=read('Tests/Probe.c');
    write('Tests/Credit.c',edit(probe,[
        ['configure(arm);','configure_credit(arm);'],
        ['static LLContext ctx;',fs.readFileSync(path.join(__dirname,'Credit.h'),'utf8')+'\nstatic LLContext ctx;'],
        ['"norm","cap","bounded","slow"','"hidden94","action94","step63","scaled94","action88","step88","scaled88"'],
        ['for(int k=0;k<8;k++)for(int j=0;j<8;j++)','for(int k=0;k<8;k++)for(int j=0;j<(int)(sizeof arms/sizeof *arms);j++)']
    ]));
    // Hidden traces still use lab.retention. Scope the two switches to the exercise.
    write('Bridge/Core/brain.h',edit(read('Bridge/Core/brain.h'),[
        ['#define TRACE_DECAY lab.retention',
         '#define TRACE_DECAY lab.retention\n#ifdef CREDIT_TEST\nstatic float actionRetention, actionStep;\n#endif'],
        ['float scale=rate*delta;', 'float scale=rate*delta;\n#ifdef CREDIT_TEST\n  scale*=actionStep;\n#endif'],
        ['el[i]=TRACE_DECAY*el[i]+direction*f[i];',
         '#ifdef CREDIT_TEST\n      el[i]=actionRetention*el[i]+direction*f[i];\n#else\n      el[i]=TRACE_DECAY*el[i]+direction*f[i];\n#endif']
    ]));
    const credit=path.join(dest,'Tests/Credit.c');
    fs.writeFileSync(credit,'#define CREDIT_TEST 1\n'+fs.readFileSync(credit,'utf8'));
}
if(phase!=='Credit'){
    for(const file of ['Field.c','Recorder.h'])write('Tests/'+file,fs.readFileSync(path.join(__dirname,file),'utf8'));
    const hooks=[
        ['a->ageLimit=HZ*(138+68*rnd()+a->gene[2]*32);','a->ageLimit=HZ*(138+68*rnd()+a->gene[2]*32);\n#ifdef FIELD_TEST\n  if(recording)admit(a,p);\n#endif'],
        ['lab_gain(a,amount,kind);','lab_gain(a,amount,kind);\n#ifdef FIELD_TEST\n  if(recording&&kind!=LL6_DRAIN)book[a->id].now.food+=amount;\n#endif'],
        ['#include "palm.h"','#include "palm.h"\n#ifdef FIELD_TEST\n#include "../../Tests/Recorder.h"\n#endif'],
        ['signals_birth(a,p);inherit(a,p);','signals_birth(a,p);\n#ifdef FIELD_TEST\n  if(p)alternate_birth(a,p);\n#endif\n  inherit(a,p);'],
        ['a->energy-=cost;a->reward-=cost;', 'a->energy-=cost;a->reward-=cost;\n#ifdef FIELD_TEST\n  if(recording)observe_cost(a,cost);\n#endif'],
        ['static void meet(Mote *a,Mote *b){','static void meet(Mote *a,Mote *b){\n#ifdef FIELD_TEST\n  if(recording)touch(a,b);\n#endif'],
        ['b->energy-=q;b->reward-=q;', '#ifdef FIELD_TEST\n    if(suppressed(a,b))return;\n#endif\n    b->energy-=q;b->reward-=q;'],
        ['tide_attack(a,b,credited);','tide_attack(a,b,credited);\n#ifdef FIELD_TEST\n    if(recording)exchange(a,b,q,conversion,credited);\n#endif'],
        ['tide_beat(LL_GIVE,a,b->id,a->x,a->y,q);','tide_beat(LL_GIVE,a,b->id,a->x,a->y,q);\n#ifdef FIELD_TEST\n    if(recording)gift(a,b,q);\n#endif'],
        ['int offset=s.n?pick(s.n):0;', '#ifdef FIELD_TEST\n  if(recording)observe_courses();\n#endif\n  int offset=s.n?pick(s.n):0;'],
        ['tide_death(a);','tide_death(a);\n#ifdef FIELD_TEST\n      if(recording)finish_life(a);\n#endif']
    ];
    write('Bridge/Core/engine.c',edit(read('Bridge/Core/engine.c'),hooks));
}
