'use strict';
// A private build of the native hand with one extra, initially zero column.
// Leave the saved-world format and the normal test executable untouched.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(__dirname,'../..'),scratch=path.resolve('src');
assert.equal(path.dirname(path.dirname(scratch)),path.join(root,'Saved','Practice102G'));
fs.mkdirSync(scratch);
const changes={
    'LumenCore/Core/engine.c':[['/* TEST:extra-palm-inputs */','+1']],
    'LumenCore/Core/shore_body.h':[['PALM_INPUTS==22','PALM_INPUTS==23']],
    'LumenCore/Core/palm.h':[
        // Spawn clears all weights. Preserve the original founder draws for
        // each axis, leaving the appended policy, origin and trace at zero.
        ['for(int j=0;j<PALM_AXES;j++)for(int i=0;i<PALM_INPUTS;i++){',
         'for(int j=0;j<PALM_AXES;j++)for(int i=0;i<22;i++){'],
        ['float strength=mx(z[0],z[5]);','z[22]=contactInput;\n  float strength=mx(z[0],z[5]);']
    ]
};
const copied=new Set();
function include(file){
    if(copied.has(file))return;
    assert(/^(LumenCore|Source\/ThirdParty\/Lumen|Tests)\//.test(file));
    copied.add(file);
    let source=fs.readFileSync(path.join(root,file),'utf8');
    for(const [match,replace] of changes[file]??[]){
        assert.equal(source.split(match).length,2,'Check fixture at '+file+' '+match);
        source=source.replace(match,replace);
    }
    const destination=path.join(scratch,file);
    fs.mkdirSync(path.dirname(destination),{recursive:true});
    fs.writeFileSync(destination,source);
    for(const [,relative] of source.matchAll(/^\s*#include\s+"([^"]+)"/gm))
        include(path.posix.join(path.posix.dirname(file),relative));
}
include('Tests/Practice/Pressure.c');
for(const file of Object.keys(changes))assert(copied.has(file),file);
