// Offline, local renderer for the existing Lumenlife 3.0 Debussy cue and
// separate unpitched ambience. Chrome is muted. Never use a system recorder.
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url');
const assert=require('node:assert/strict'),{chromium}=require('playwright');
const source=path.resolve(process.argv[2]||path.join(__dirname,'../../../../v3/src'));
const sampleRate=48000;
function wav(name,pcm,seconds) {
  const n=pcm.length/4;assert.equal(n,seconds*sampleRate);
  const header=Buffer.alloc(44);
  header.write('RIFF');header.writeUInt32LE(pcm.length+36,4);header.write('WAVEfmt ',8);
  header.writeUInt32LE(16,16);header.writeUInt16LE(1,20);header.writeUInt16LE(2,22);
  header.writeUInt32LE(sampleRate,24);header.writeUInt32LE(sampleRate*4,28);
  header.writeUInt16LE(4,32);header.writeUInt16LE(16,34);header.write('data',36);
  header.writeUInt32LE(pcm.length,40);
  let peak=0,energy=0,side=0;
  for(let i=0;i<pcm.length;i+=4){
    const l=pcm.readInt16LE(i)/32768,r=pcm.readInt16LE(i+2)/32768;
    peak=Math.max(peak,Math.abs(l),Math.abs(r));
    energy+=l*l+r*r;side+=(l-r)**2;
  }
  const dB=x=>+(10*Math.log10(x)).toFixed(2);
  console.log(name,{n,seconds,peakDB:dB(peak*peak),rmsDB:dB(energy/(2*n)),sideDB:dB(side/(4*n))});
  assert(peak<.9&&peak>.01&&side>0);
  fs.writeFileSync(path.join(__dirname,name+'.wav'),Buffer.concat([header,pcm]));
}
(async()=>{
  const browser=await chromium.launch({headless:true,executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--mute-audio']});
  try {
    const page=await browser.newPage(),errors=[];
    page.on('pageerror',err=>errors.push(err.message));
    await page.goto(pathToFileURL(path.join(source,'random.js')).href);
    await page.setContent('<button id="sound"></button>');
    const src=['random','repertoire','music'].map(n=>fs.readFileSync(path.join(source,n+'.js'),'utf8')).join('\n')
      .replace("new AudioContext({latencyHint:'playback'})","new OfflineAudioContext(2,48000*window.duration,48000)")
      .replace('      unlock();','').replace('this.timer=setInterval(()=>this.schedule(),450);','');
    await page.addScriptTag({content:'const $=id=>document.getElementById(id);\n'+src});
    for(const film of [true,false]){
      const encoded=await page.evaluate(async film=>{
        const rate=48000;
        window.duration=film?23.5:28;
        const s=new Soundscape(),ctx=s.ctx;
        if(!(ctx instanceof OfflineAudioContext))throw Error('Expected an offline audio graph.');
        if(film){
          // Historical piano score, unchanged arrangement and tempi, timed
          // to the observed Opal Deep contact in the 3.0 fixed-rate capture.
          s.landfall();
          if(s.track!=='debussy')throw Error('The expected historic score was not selected.');
          s.schedule(23.5);
          s.out.gain.setValueAtTime(s.volume,21.6);
          s.out.gain.linearRampToValueAtTime(0,23.47);
          const tick=t=>Math.round(t*rate/128)*128/rate;
          const schedule=(time,fn)=>ctx.suspend(tick(time)+.25/rate).then(async()=>{try{fn()}finally{await ctx.resume()}});
          const cue=schedule(6.9,()=>{if(!s.touchdown(.04249053257802515,true,.4886346161365509))throw Error('Missing toe contact.')});
          const end=schedule(21.6,()=>s.endLandfall());
          window.rendered=(await Promise.all([ctx.startRendering(),cue,end]))[0];
        }else{
          // Broadband noise only. Reuse the same surf bus and filters as the
          // 3.0 shore effects. Suppress the one-shot splash and title impacts.
          s.shores=()=>{};s.beginSurf(0);
          s.surf.gain.cancelScheduledValues(0);s.surf.gain.value=1;
          const rand=new Stream('Opal Deep / wind and shore');
          for(let t=0;t<28;t+=rand.range(1.12,2.94)){
            s.air(t,rand.range(.9,2.4),rand.range(3.6,6.4),rand.range(.065,.125),140,480,rand.range(1700,3200),rand.range(-.75,.75));
            s.air(t+.26,rand.range(.6,1.4),rand.range(2.1,4.2),rand.range(.26,.49),45,430,124,rand.range(-.4,.4));
            s.air(t+.67,rand.range(.15,.48),rand.range(1.4,3.2),rand.range(.031,.076),600,rand.range(3400,5600),760,rand.range(-.76,.76));
          }
          if(s.bus)throw Error('Ambience must not have a score bus.');
          window.rendered=await ctx.startRendering();
        }
        const samples=[rendered.getChannelData(0),rendered.getChannelData(1)];
        const frames=film?rendered.length:rate*24;
        const pcm=new Int16Array(frames*2);
        for(let i=0;i<frames;i++)for(let k=0;k<2;k++){
          const ch=samples[k];let x=ch[i];
          if(!film&&i<4*rate){
            // Phase-continuous loop seam. The head contains the source tail.
            const fade=i/(4*rate)*Math.PI/2;
            x=ch[frames+i]*Math.cos(fade)+ch[i]*Math.sin(fade);
          }
          if(!Number.isFinite(x)||Math.abs(x)>=.99)throw Error('Invalid sample');
          pcm[i*2+k]=Math.round(32767*x);
        }
        const bytes=new Uint8Array(pcm.buffer),blocks=[];
        for(let j=0;j<bytes.length;j+=24576)blocks.push(btoa(String.fromCharCode(...bytes.subarray(j,j+24576))));
        return blocks.join('');
      },film);
      assert.deepEqual(errors,[]);
      wav(film?'S_Crossing':'S_Water',Buffer.from(encoded,'base64'),film?23.5:24);
    }
  } finally {await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
