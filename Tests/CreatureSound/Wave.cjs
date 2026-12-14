// Model linear fades on the original PCM at unity pitch and close range.
// No codec, audio device, frame scheduling, spatialisation or perceived
// loudness claim. Matching whole-take RMS isolates the onset shape.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const names = ['Feed','Share','Give','Take','Bud','Loss','Scavenge','Pursuit'];
const bank = path.resolve(__dirname,'../../Bridge/Audio');
const frames = require(path.join(bank,'LifeSounds.json'));
const envelopes = fs.readFileSync('Envelope.csv','utf8').trim().split(/\r?\n/);
assert.equal(envelopes.length,names.length);
const results = ['take,wholeChangeDb,first50msChangeDb,matchedFirst50msChangeDb'];
const db = (before,after) => 10*Math.log10(after/before);

function measure(name, take, [kind,attack,level,releaseAt,release]){
    assert.equal(names[kind-1],name);
    const key = 'S_'+name+take;
    const data = fs.readFileSync(path.join(bank,key+'.wav'));
    assert.equal(data.readUInt16LE(22),1);
    assert.equal(data.readUInt32LE(24),48000);
    assert.equal(data.readUInt16LE(34),16);
    assert.equal(data.length,44+2*frames[key]);
    let before=0, after=0, earlyBefore=0, earlyAfter=0;
    for(let i=0;i<frames[key];i++){
        const seconds = i/48000;
        const sample = data.readInt16LE(44+2*i)/32768;
        const rise = attack ? Math.min(1,seconds/attack) : 1;
        const fall = release ? Math.max(0,Math.min(1,1-(seconds-releaseAt)/release)) : 1;
        const gain = level*rise*fall;
        assert.ok(gain>=0 && gain<=1);
        // Preserve the close of the sip, second release and membrane opening.
        if(name==='Feed' && seconds>=.115 && seconds<=.16)assert.ok(gain>=.85);
        if(name==='Share' && seconds>=.12 && seconds<=.28)assert.ok(gain>=.8);
        if(name==='Bud' && seconds>=.19 && seconds<=.36)assert.ok(gain>=.9);
        before+=sample**2;
        after+=(sample*gain)**2;
        if(seconds<.05){
            earlyBefore+=sample**2;
            earlyAfter+=(sample*gain)**2;
        }
    }
    const whole = db(before,after);
    const early = db(earlyBefore,earlyAfter);
    const matched = early-whole;
    if(['Feed','Share','Bud'].includes(name)){
        assert.ok(whole>-5 && whole<0,key+' whole level');
        assert.ok(matched < -3,key+' onset at equal RMS');
        if(name!=='Bud')assert.ok(release>0 && releaseAt+release<frames[key]/48000);
    }else{
        assert.equal(whole,0,key);
        assert.equal(early,0,key);
    }
    results.push([key,...[whole,early,matched].map(value=>value.toFixed(2))].join(','));
}
for(const [index,row] of envelopes.entries()){
    for(const take of [1,2])measure(names[index],take,row.split(',').map(Number));
}
fs.writeFileSync('Levels.csv',results.join('\n')+'\n');
console.log(results.join('\n'));
console.log('PASS 16 source takes, relative attacks, retained releases and unchanged close controls');
