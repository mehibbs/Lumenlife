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
for(const folder of ['LumenCore','LumenCore/Core','Source/ThirdParty/Lumen']){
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
    const brain=read('LumenCore/Core/brain.h');
    for(const site of ['#ifdef LL_TEST_SCALE','#ifndef LL_TEST_ACTION_DECAY'])
        assert.equal(brain.split(site).length,2,site);
    write('LumenCore/Core/brain.h',[
        '#ifdef CREDIT_TEST',
        'static float actionRetention, actionStep;',
        '#define LL_TEST_SCALE(scale) (scale) *= actionStep',
        '#define LL_TEST_ACTION_DECAY(decay) actionRetention',
        '#endif',
        brain
    ].join('\n'));
    const credit=path.join(dest,'Tests/Credit.c');
    fs.writeFileSync(credit,'#define CREDIT_TEST 1\n'+fs.readFileSync(credit,'utf8'));
}
if(phase!=='Credit'){
    for(const file of ['Field.c','Recorder.h'])write('Tests/'+file,fs.readFileSync(path.join(__dirname,file),'utf8'));
    const hooks=[
        ['/* TEST:after-palm */','#include "../../Tests/Recorder.h"'],
        ['/* TEST:before-inherit */','if(p)alternate_birth(a,p);'],
        ['/* TEST:age-assigned */','if(recording)admit(a,p);'],
        ['/* TEST:after-lab-gain */','if(recording&&kind!=LL6_DRAIN)book[a->id].now.food+=amount;'],
        ['/* TEST:movement-charged */','if(recording)observe_cost(a,cost);'],
        ['/* TEST:meet */','if(recording)touch(a,b);'],
        ['/* TEST:before-drain */','if(suppressed(a,b))return;'],
        ['/* TEST:attack-recorded */','if(recording)exchange(a,b,q,conversion,credited);'],
        ['/* TEST:gift-recorded */','if(recording)gift(a,b,q);'],
        ['/* TEST:before-contacts */','if(recording)observe_courses();'],
        ['/* TEST:before-tide-remove */','if(recording)finish_life(a);']
    ].map(([site,code])=>[site,'#ifdef FIELD_TEST\n'+code+'\n#endif']);
    write('LumenCore/Core/engine.c',edit(read('LumenCore/Core/engine.c'),hooks));
}
