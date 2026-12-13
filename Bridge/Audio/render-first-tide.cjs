// Re-render the 3.0 title and its own quiet-world continuation, offline.
// Run with Node, Playwright and Chrome. No new notes or audio playback.
'use strict';
const fs=require('node:fs'), path=require('node:path'), crypto=require('node:crypto');
const {pathToFileURL}=require('node:url');
const assert=require('node:assert/strict');
const {chromium}=require('playwright');
const source=path.resolve(process.argv[2]||path.join(__dirname,'../../../../v3/src'));
const sampleRate=48000, seconds=180, frames=sampleRate*seconds;
function writeMaster(name,pcm,n){
  assert.equal(pcm.length,n*4);
  const header=Buffer.alloc(44);
  header.write('RIFF');header.writeUInt32LE(pcm.length+36,4);header.write('WAVEfmt ',8);
  header.writeUInt32LE(16,16);header.writeUInt16LE(1,20);header.writeUInt16LE(2,22);
  header.writeUInt32LE(sampleRate,24);header.writeUInt32LE(sampleRate*4,28);
  header.writeUInt16LE(4,32);header.writeUInt16LE(16,34);header.write('data',36);
  header.writeUInt32LE(pcm.length,40);
  let peak=0,total=0,side=0;
  for(let f=0;f<n;f++){
    const a=pcm.readInt16LE(4*f)/32768,b=pcm.readInt16LE(4*f+2)/32768;
    peak=Math.max(peak,Math.abs(a),Math.abs(b));total+=a*a+b*b;side+=(a-b)**2;
  }
  assert(peak>.004&&peak<.9&&side>0,'Unexpected signal');
  const wav=Buffer.concat([header,pcm]);
  const db=x=>+(10*Math.log10(x)).toFixed(2);
  const meta={name,frames:n,seconds:n/sampleRate,peakDB:db(peak*peak),
    rmsDB:db(total/(2*n)),sideDB:db(side/(4*n)),
    sha256:crypto.createHash('sha256').update(wav).digest('hex')};
  fs.writeFileSync(path.join(__dirname,name+'.wav'),wav);
  console.log(JSON.stringify(meta));
}
function sea(){
  // Reuse the complete unpitched surf loop. Give it the muffled timbre
  // of the pressure dive. The first cycle primes the filters for the seam.
  const wav=fs.readFileSync(path.join(__dirname,'S_Water.wav'));
  assert.equal(wav.toString('ascii',36,40),'data');
  assert.equal(wav.readUInt32LE(24),sampleRate);
  const n=24*sampleRate;
  assert.equal(wav.length,44+n*4);
  const pcm=Buffer.alloc(n*4);
  const k=1-Math.exp(-2*Math.PI*370/sampleRate);
  for(let c=0;c<2;c++){
    let l=0,r=0;
    for(let pass=0;pass<2;pass++)for(let i=0;i<n;i++){
      const v=wav.readInt16LE(44+4*i+2*c);
      l+=k*(v-l);r+=k*(l-r);
      if(pass)pcm.writeInt16LE(Math.round(r),4*i+2*c);
    }
    const seam=Math.abs(pcm.readInt16LE(c*2)-pcm.readInt16LE((n-1)*4+c*2));
    assert(seam<64,'Unexpected surf discontinuity');
    console.log('Loop seam, channel',c,seam,'PCM steps');
  }
  writeMaster('S_Sea',pcm,n);
}
(async()=>{
  const browser=await chromium.launch({headless:true,executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--mute-audio']});
  try{
    const page=await browser.newPage(),errors=[];
    page.on('pageerror',e=>errors.push(e.message));
    await page.goto(pathToFileURL(path.join(source,'random.js')).href);
    await page.setContent('<button id="sound"></button>');
    const program=['random','repertoire','music'].map(n=>fs.readFileSync(path.join(source,n+'.js'),'utf8')).join('\n')
      .replace("new AudioContext({latencyHint:'playback'})","new OfflineAudioContext(2,8640000,48000)")
      .replace('      unlock();','').replace('this.timer=setInterval(()=>this.schedule(),450);','');
    if(program.includes('setInterval('))throw Error('Unexpected real-time scheduler');
    await page.addScriptTag({content:'const $=id=>document.getElementById(id);\n'+program});
    const info=await page.evaluate(async()=>{
      const s=new Soundscape(), ctx=s.ctx, sr=48000;
      if(!(ctx instanceof OfflineAudioContext))throw Error('No offline renderer');
      const tracks=[],start=s.startScore.bind(s);
      s.startScore=(...args)=>{start(...args);tracks.push({track:s.track,at:s.started});};
      s.beginIntro();
      const events=new Map();
      function at(time,fn){
        const quantum=Math.round(time*sr/128);
        if(!events.has(quantum))events.set(quantum,[]);
        events.get(quantum).push(fn);
      }
      let endIntro;
      at(24,()=>{s.endIntro();endIntro=ctx.currentTime;});
      // Run the original 450 ms scheduler on the audio clock. A quiet-world
      // reading uses exactly the project's default continuation sequence.
      for(let i=1;i*450<180000;i++)at(i*.45,()=>s.schedule());
      s.out.gain.setValueAtTime(s.volume,173.5);
      s.out.gain.linearRampToValueAtTime(0,179.96);
      const tasks=[...events].map(([q,fns])=>ctx.suspend((q*128+.25)/sr).then(async()=>{
        try{for(const fn of fns)fn()}finally{await ctx.resume()}
      }));
      const [buf]=await Promise.all([ctx.startRendering(),...tasks]);
      window.samples=[buf.getChannelData(0),buf.getChannelData(1)];
      return {length:buf.length,tracks,endIntro};
    });
    assert.equal(info.length,frames);assert.equal(info.endIntro,24);
    assert.deepEqual(info.tracks.map(t=>t.track),['satie','bach','beethoven']);
    console.log(JSON.stringify(info));
    // Transfer slices rather than serialising a single long JSON message.
    const pcm=Buffer.alloc(frames*4),slice=sampleRate*6;
    for(let start=0;start<frames;start+=slice){
      const block=await page.evaluate(([start,n])=>{
        const out=new Int16Array(2*n);
        for(let i=0;i<n;i++)for(let ch=0;ch<2;ch++){
          const x=samples[ch][start+i];
          if(!Number.isFinite(x)||Math.abs(x)>.99)throw Error('Invalid PCM');
          out[i*2+ch]=Math.round(x*32767);
        }
        const bytes=new Uint8Array(out.buffer),segments=[];
        for(let j=0;j<bytes.length;j+=24576)segments.push(btoa(String.fromCharCode(...bytes.subarray(j,j+24576))));
        return segments.join('');
      },[start,slice]);
      const chunk=Buffer.from(block,'base64');
      assert.equal(chunk.length,slice*4);
      chunk.copy(pcm,4*start);
    }
    assert.deepEqual(errors,[]);
    writeMaster('S_FirstTide',pcm,frames);
    sea();
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
