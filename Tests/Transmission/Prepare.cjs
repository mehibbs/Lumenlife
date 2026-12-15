// Instrument the scratch copy only. In particular, leave visibility and emission alone.
'use strict';
const fs = require('node:fs'), path = require('node:path'), assert = require('node:assert/strict');
const root = path.resolve(__dirname, '../..'), out = path.resolve('src');
assert(path.relative(path.join(root, 'Saved'), out).split(path.sep)[0].startsWith('Transmission'));
function copy(file) {
    let body = fs.readFileSync(path.join(root, file), 'utf8').replaceAll('\r\n','\n');
    function replace(anchor, code) {
        assert.equal(body.split(anchor).length, 2, 'Check instrumentation at '+anchor);
        body = body.replace(anchor, () => code);
    }
    if (file === 'LumenCore/Core/engine.c') {
        replace('/* TEST:before-signals */',[
            'static void admit(Mote *), emission(void), observe(Mote *,Mote *,Mote *,float *);',
            'static void acted(Mote *), learned(Mote *,Mote *), display(Mote *,int);',
            'static float received(Mote *,Mote *);',
            // The same receiver intervention applies to the bands and nearest peer.
            '#define LL_TEST_PULSE(actor,peer,pulse) received(actor,peer)'].join('\n'));
        replace('/* TEST:generation-recorded */', 'admit(a);');
        replace('/* TEST:traces-ready */', 'emission();');
        replace('/* TEST:display-ready */', 'display(a,kind);');
        replace('/* TEST:motors-ready */', 'acted(a);');
    } else if (file === 'LumenCore/Core/brain.h') {
        for (const site of ['#ifndef LL_TEST_PULSE','#ifdef LL_TEST_SCENE','#ifdef LL_TEST_TAUGHT'])
            assert.equal(body.split(site).length, 2, 'Check instrumentation at '+site);
        body = [
            '#define LL_TEST_SCENE(actor,peer,teacher,inputs) observe(actor,peer,teacher,inputs)',
            '#define LL_TEST_TAUGHT(actor,teacher) learned(actor,teacher)',
            body
        ].join('\n');
    } else if (file === 'LumenCore/Core/signals.h') {
        assert.equal(body.split('#ifdef LL_TEST_PULSE').length,2,'Check band reception');
    }
    const dest=path.join(out,file);
    fs.mkdirSync(path.dirname(dest), {recursive:true});
    fs.writeFileSync(dest,body);
}
for(const dir of ['LumenCore','LumenCore/Core','Source/ThirdParty/Lumen'])
    for(const name of fs.readdirSync(path.join(root,dir)))
        if(/\.(h|c|inc)$/.test(name)) copy(dir+'/'+name);
copy('Tests/Lab.h'); copy('Tests/Transmission/Study.c');
for(const file of ['Light.h','Teaching.h','Solo.h']) copy('Tests/Transmission/'+file);
