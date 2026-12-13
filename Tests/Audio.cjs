// Independent checks on the game submix. No audio device or external packages.
// node Tests/Audio.cjs --self-test
// node Tests/Audio.cjs <Saved/AudioProof>
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');

const events = 'Water Music Pause Mute Resume Next1 Next2 Next3 Next4 Zero MaraSeek Mara TaraSeek Tara EosSeek Eos Shore Rise RiseSolo Skip Orbit Opal Weave Dawn Inspect Continue Handoff Replay Early End'.split(' ');
const targets = {Mara:9465, Tara:40641, Eos:40749};
const loops = ['Sea','Water','Drift','Foam','Drizzle'];
const features = ['Crossing','Weave','FirstTide','Rain','Deep','Dawn','Distance','Rise'];
const actions = ['Feed','Share','Give','Take','Bud','Loss','Scavenge','Pursuit'].flatMap(k=>[k+'1',k+'2']);
const names = [...loops,...features,...actions].map(k=>'S_'+k);
function seedFor(key){
    if(/^(Tara|Eos)/.test(key))return 71044;
    return ['Orbit','Opal','Weave'].includes(key)?306:709;
}
const read = file => fs.readFileSync(file,'utf8').replace(/^\uFEFF/,'').trim().replace(/\r\n/g,'\n');
function table(file, header) {
    const [first,...rows] = read(file).split('\n');
    assert.equal(first, header);
    const result = new Map();
    for (const line of rows) {
        const [key,...fields] = line.split(',');
        assert.ok(!result.has(key) && fields.length===3 && fields.every(x=>/^\d+(\.\d+)?$/.test(x)), line);
        result.set(key, fields.map(Number));
    }
    return result;
}

function header(b, bytes) {
    assert.equal(b.toString('ascii',0,4),'RIFF');
    assert.equal(b.toString('ascii',8,16),'WAVEfmt ');
    assert.equal(b.readUInt32LE(16),16);
    assert.equal(b.readUInt16LE(20),1);
    assert.equal(b.readUInt16LE(34),16);
    assert.equal(b.toString('ascii',36,40),'data');
    assert.equal(b.readUInt32LE(4)+8, bytes);
    assert.equal(b.readUInt32LE(40)+44, bytes);
    const channels=b.readUInt16LE(22), hz=b.readUInt32LE(24), frames=(bytes-44)/(channels*2);
    assert.ok(channels>=1 && channels<=8 && hz>=8000 && hz<=192000 && Number.isSafeInteger(frames) && frames>0);
    assert.equal(b.readUInt16LE(32),2*channels);
    assert.equal(b.readUInt32LE(28),2*channels*hz);
    return {channels,hz,frames};
}

function checkAssets(assets) {
    assert.deepEqual([...assets.keys()].sort(),names.slice().sort());
    for(const name of names){
        const [channels,loop,seconds] = assets.get(name);
        const file=path.resolve(__dirname,'../Bridge/Audio',name+'.wav');
        const fd=fs.openSync(file,'r'), h=Buffer.alloc(44);
        try{assert.equal(fs.readSync(fd,h,0,44,0),44)}finally{fs.closeSync(fd)}
        const src=header(h,fs.statSync(file).size);
        assert.equal(src.hz,48000,name);
        assert.equal(channels,src.channels,name);
        assert.equal(channels,actions.includes(name.slice(2))?1:2,name);
        assert.equal(loop,Number(loops.includes(name.slice(2))),name);
        assert.ok(seconds>0 && Math.abs(seconds-src.frames/src.hz)<.05,name+' duration differs from master');
    }
}

function analyse(b, marks) {
    const {channels,hz,frames}=header(b,b.length);
    assert.deepEqual([...marks.keys()],events,'missing or reordered mix sections');
    const start={};
    let prev=-1;
    for(const [key,[frame,seed,tick]] of marks){
        assert.ok(Number.isSafeInteger(frame) && frame>prev,key+' has an invalid frame offset');
        assert.equal(seed,seedFor(key),key+' seed');
        const target=targets[key.replace(/Seek$/,'')];
        if(target)assert.equal(tick,target,key+' event tick');
        start[key]=frame;
        prev=frame;
    }
    assert.equal(start.Water,0);
    assert.equal(start.End,frames);
    assert.equal(marks.get('Pause')[2],marks.get('Mute')[2],'tick moved during pause');
    assert.ok(marks.get('Resume')[2]>marks.get('Mute')[2],'mute froze playback');
    const result=[];
    function test(label,a,z,mode='sound'){
        const begin=Math.round(a),end=Math.round(z);
        assert.ok(begin>=0 && end<=frames && end-begin>=hz*.15,label+' window truncated');
        let peak=0, power=0, mono=0;
        for(let t=begin;t<end;++t){
            let sum=0;
            for(let c=0;c<channels;++c){
                const x=b.readInt16LE(44+2*(t*channels+c))/32768;
                sum+=x;
                peak=Math.max(peak,Math.abs(x));
                power+=x*x;
            }
            mono+=(sum/channels)**2;
        }
        const rms=Math.sqrt(power/((end-begin)*channels));
        const db=x=>x?+(20*Math.log10(x)).toFixed(2):'-inf';
        const failure=label+' peak '+db(peak)+' dBFS, RMS '+db(rms)+' dBFS';
        if(mode==='quiet')assert.ok(peak<=8/32768,failure+' should be silent');
        else {
            const minimum=mode==='contact' ? .002 : .0003;
            assert.ok(peak>minimum && rms>.00004,failure+' missing sound');
            if(mode==='contact')assert.ok(Math.sqrt(mono/(end-begin))>.00004,failure+' lost in mono');
        }
        assert.ok(peak<10**(-3/20),failure+' less than 3 dB sample headroom');
        result.push({section:label,start_s:+(begin/hz).toFixed(3),end_s:+(end/hz).toFixed(3),
            peak_dBFS:db(peak),rms_dBFS:db(rms),mono_rms_dBFS:db(Math.sqrt(mono/(end-begin)))});
    }
    const s=start;
    test('All',0,frames);
    test('Water',hz,3*hz);
    test('Music',s.Music+.45*hz,s.Pause-.05*hz);
    for(const [name,next] of [['Pause','Mute'],['Mute','Resume'],['Zero','MaraSeek']])
        test(name,s[name]+.45*hz,s[next]-.05*hz,'quiet');
    test('Resume',s.Resume+.35*hz,s.Next1-.05*hz);
    for(let i=1;i<=4;i++)test('Next'+i,s['Next'+i]+2*hz,(i===4?s.Zero:s['Next'+(i+1)])-.05*hz);
    // The visible tick is logged on the next game frame after the event.
    // Allow for the previous frame and for blocks already enqueued in UE.
    for(const name of Object.keys(targets)){
        test(name+'Seek',s[name+'Seek'],s[name]-.25*hz,'quiet');
        test(name,s[name]-.25*hz,s[name]+hz,'contact');
    }
    test('Shore',s.Shore+.35*hz,s.Rise-.05*hz);
    assert.ok(s.Skip-s.Rise>=16*hz,'wild crossing truncated');
    test('Rise',s.Rise+13.6*hz,s.RiseSolo-.1*hz);
    test('RiseSolo',s.RiseSolo+.45*hz,s.Skip-.15*hz);
    test('Skip',s.Skip+.85*hz,s.Orbit-.05*hz);
    test('Orbit',s.Orbit+32*hz,s.Opal-.1*hz);
    test('Opal',s.Opal+6*hz,s.Weave-.1*hz);
    test('Weave',s.Weave+8*hz,s.Dawn-.1*hz);
    assert.equal(marks.get('Inspect')[2],marks.get('Continue')[2],'decision changed while paused');
    for (const key of ['Handoff','Early'])assert.equal(marks.get(key)[2],277,key+' left the opening at a different tick');
    test('BeforeDawn',s.Dawn+hz,s.Dawn+13*hz,'quiet');
    test('Dawn',s.Dawn+17*hz,s.Inspect-.1*hz);
    test('Inspect',s.Inspect+.45*hz,s.Continue-.05*hz,'quiet');
    test('Continue',s.Continue+.35*hz,s.Handoff-.1*hz);
    // Only the music bus is up. Leave room for the tail before checking
    // that the film has released its voice and the wild cue starts alone.
    test('Handoff',s.Handoff+hz,s.Handoff+3.5*hz,'quiet');
    test('Live',s.Handoff+6*hz,s.Replay-.1*hz);
    test('OrbitBed',s.Replay+2*hz,s.Replay+13*hz);
    test('Replay',s.Replay+16*hz,s.Early-.1*hz);
    test('Early',s.Early+.85*hz,s.End-.05*hz,'quiet');
    return result;
}

function check(folder) {
    const report = name=>path.resolve(folder,name);
    assert.equal(read(report('Verified.txt')),[
        'LUMEN_AUDIO_DONE',
        'seed=709 tick=9600 world=3312381551 tide=3506400662',
        'seed=71044 tick=40789 world=3294524006 tide=2207751145'
    ].join('\n'));
    checkAssets(table(report('Assets.csv'),'name,channels,loop,seconds'));
    const levels=analyse(fs.readFileSync(report('Mix.wav')),table(report('Sections.csv'),'section,frame,seed,tick'));
    console.table(levels);
    fs.writeFileSync(report('Levels.csv'),Object.keys(levels[0]).join(',')+'\n'+levels.map(row=>Object.values(row).join(',')).join('\n')+'\n');
    console.log('PASS 29 sound assets, replay hashes, mute, pause, levels, five live selections, three moving contacts, both crossings, both openings, handoff, skip and shelter');
}

// In-memory test values only. Exercise valid and broken recordings without Unreal.
function selfTest(){
    const marks=new Map(),hz=8000;
    const times=[0,8,10,11,12,13.5,18.5,23.5,28.5,33.5,34.5,36.5,38,40,41.5,43.5,45,47,71,75,76.5,112,120.5,132,162,163.5,173,180.5,199,200.5];
    const ticks=[0,128,160,160,208,448,528,608,688,768,9465,9465,40641,40641,40749,40749,3200,3136,3154,3250,0,3404,8700,0,217,217,277,397,277,301];
    for(const [i,key] of events.entries())marks.set(key,[times[i]*hz,seedFor(key),ticks[i]]);
    const b=Buffer.alloc(44+4*hz*times.at(-1));
    b.write('RIFF');b.writeUInt32LE(b.length-8,4);b.write('WAVEfmt ',8);b.writeUInt32LE(16,16);
    b.writeUInt16LE(1,20);b.writeUInt16LE(2,22);b.writeUInt32LE(hz,24);b.writeUInt32LE(4*hz,28);
    b.writeUInt16LE(4,32);b.writeUInt16LE(16,34);b.write('data',36);b.writeUInt32LE(b.length-44,40);
    const set=(buf,start,stop,value)=>buf.fill(value,44+4*hz*start,44+4*hz*stop);
    for(const [a,z] of [[0,10],[12,33.5],[36.5,37],[40,40.5],[43.5,44],[45,132],[147,162],[163.5,173],[178,199]])set(b,a,z,2);
    analyse(b,marks);
    for(const [a,z,level,reason] of [[10,12,5,/Pause/],[11,12,3,/Mute/],[33.5,34.5,3,/Zero/],
        [34.5,35,1,/MaraSeek/],[36.5,37,0,/Mara/],[40,40.5,0,/Tara/],[43.5,44,0,/Eos/],
        [60,71,0,/Rise/],[71,75,0,/RiseSolo/],[112,120.5,0,/Opal/],[121,132,0,/Weave/],[23.5,28.5,0,/Next3/],[12,13.5,0,/Resume/],[57,58,120,/headroom/],
        [133,146,2,/BeforeDawn/],[147,162,0,/Dawn/],[162,163.5,4,/Inspect/],[174,176,3,/Handoff/],[178,180.5,0,/Live/],
        [182,194,0,/OrbitBed/],[199,200.5,4,/Early/]]){
        const changed=Buffer.from(b);
        set(changed,a,z,level);
        assert.throws(()=>analyse(changed,marks),reason);
    }
    assert.throws(()=>analyse(b.subarray(0,b.length-4),marks));
    marks.get('Eos')[2]--;
    assert.throws(()=>analyse(b,marks),/event tick/);
    console.log('PASS mix verifier rejects leaks, absent cues, clipping, truncation and a mistimed replay');
}
if(process.argv[2]==='--self-test')selfTest();
else if(process.argv[2])check(process.argv[2]);
else throw Error('Supply an audio proof directory or --self-test');
