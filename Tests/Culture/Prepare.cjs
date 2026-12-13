// Scope the intervention to a single learner after sensing but before the response.
// The simulator files in the project are never edited.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const [root,out]=process.argv.slice(2);
const scratch=path.resolve(out,'source');
assert(!path.resolve(root).toLowerCase().startsWith(scratch.toLowerCase()));
for(const directory of ['Bridge','Bridge/Core','Source/ThirdParty/Lumen','Tests']){
    const source=path.join(root,directory),target=path.join(scratch,directory);
    fs.mkdirSync(target,{recursive:true});
    const files=directory==='Tests'?['Lab.h']:fs.readdirSync(source).filter(k=>/\.(h|c|inc)$/.test(k));
    for(const file of files)fs.copyFileSync(path.join(source,file),path.join(target,file));
}
const brain=path.join(scratch,'Bridge/Core/brain.h');
const text=fs.readFileSync(brain,'utf8'),anchor='respond(a,sensors,teacher);';
assert.equal(text.split(anchor).length,2,'Check the decision instrumentation anchor');
const hook=[
    'if(watch6 && s.tick==watch6->key.tick && s.epoch==watch6->key.epoch &&',
    '     a->id==watch6->key.pupil && teacher && teacher->id==watch6->key.teacher){',
    '#ifdef SECOND_PASS',
    '    if(treatment==TRANSFER){',
    '       float old=teacher->shown[0];teacher->shown[0]=changedTurn;',
    '       respond(a,sensors,teacher);teacher->shown[0]=old;return;',
    '    }',
    '#endif',
    '    if(treatment==MASK){',
    '       if(sensors[12])sensors[12]=0;',
    '       if(sensors[13])sensors[13]=0;',
    '       if(sensors[27])sensors[27]=0;', // signed zero must stay bit-identical
    '    }',
    '    if(treatment==INVERT&&(sensors[12]!=sensors[13]||sensors[27])){',
    '       float old=sensors[12];sensors[12]=sensors[13];sensors[13]=old;sensors[27]=-sensors[27];',
    '    }',
    '    if(treatment==MIRROR){',
    '       float old=teacher->shown[0];teacher->shown[0]=-old;',
    '       respond(a,sensors,teacher);teacher->shown[0]=old;return;',
    '    }',
    '  }',
    '  '+anchor
].join('\n');
fs.writeFileSync(brain,text.replace(anchor,hook));
fs.copyFileSync(path.join(__dirname,'Culture.c'),path.join(scratch,'Tests/Culture.c'));
// The second pass keeps a replay of the middle pupil's decision process only.
function once(file,needle,value){
    const code=fs.readFileSync(file,'utf8');
    assert.equal(code.split(needle).length,2,needle);
    fs.writeFileSync(file,code.replace(needle,value));
}
const engine=path.join(scratch,'Bridge/Core/engine.c');
const declaration='static void decide(Mote *a){';
once(brain,declaration,'#ifdef SECOND_PASS\nstatic void trace_decision(Mote*,Mote*,float*);\nstatic void trace_gain(Mote*);\nstatic void trace_check(Mote*);\n#endif\n'+declaration);
once(brain,hook,'#ifdef SECOND_PASS\n  trace_decision(a,teacher,sensors);\n#endif\n  '+hook);
const gain='if(s.materials.count)a->palm.shown[0]=a->grip;';
once(engine,gain,gain+'\n#ifdef SECOND_PASS\n  trace_gain(a);\n#endif');
const hand='if(s.materials.count)palm_decide(a,a->lessons!=seen?a->mentor:0);';
once(engine,hand,hand+'\n#ifdef SECOND_PASS\n    trace_check(a);\n#endif');
fs.copyFileSync(path.join(__dirname,'Relay.c'),path.join(scratch,'Tests/Relay.c'));
