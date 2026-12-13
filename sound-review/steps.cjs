// Render the opening of the shore sequence offline. Runs without speakers.
const fs=require('node:fs'),assert=require('node:assert/strict'),{chromium}=require('playwright');
(async()=>{
  const b=await chromium.launch({headless:true,executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--mute-audio','--autoplay-policy=no-user-gesture-required']});
  try{
    const p=await b.newPage(),errors=[];
    p.on('pageerror',e=>errors.push(e.message));
    await p.setContent('<button id="sound"></button>');
    const src=['random','repertoire','music'].map(f=>fs.readFileSync(__dirname+'/../src/'+f+'.js','utf8')).join('\n')
      .replace("new AudioContext({latencyHint:'playback'})","new OfflineAudioContext(2,48000*15,48000)")
      .replace('      unlock();','').replace("this.timer=setInterval(()=>this.schedule(),450);","");
    await p.addScriptTag({content:'const $=id=>document.getElementById(id);\n'+src});
    const result=await p.evaluate(async()=>{
      const hz=48000,check=(x,s)=>{if(!x)throw Error(s)};
      async function render(mode){
        const sound=new Soundscape(),a=sound.ctx;
        const manual=mode!=='mix';
        if(manual){
          sound.choose('bach');
          // Silence just the score to measure the shoreline in isolation.
          sound.bus.gain.value=0;
        }
        const start=sound.bus;
        sound.landfall();
        if(manual)check(sound.bus===start&&sound.track==='bach','Manual choice replaced');
        if(mode==='late'){
          sound.endLandfall();sound.beginSurf(9);
        }
        if(mode==='mute')sound.set(false);
        if(mode==='skip')sound.endLandfall();
        a.suspend(6.97).then(()=>{
          const works=mode==='wet'||mode==='dry'||mode==='mix';
          if(mode!=='late'&&mode!=='base'){
            check(sound.touchdown(.65,mode!=='dry',.54)===works,'First contact '+mode);
            check(!sound.touchdown(.65,true,.54),'Repeated contact');
          }
          sound.schedule(15);return a.resume();
        });
        const buf=await a.startRendering(),l=buf.getChannelData(0),r=buf.getChannelData(1);
        function db(start,end,channel){
          let d=0;
          for(let i=Math.round(start*hz);i<Math.round(end*hz);i++)
            d+=channel?channel[i]**2:(l[i]**2+r[i]**2)/2;
          return +(10*Math.log10(1e-14+d/(hz*(end-start)))).toFixed(2);
        }
        let peak=0;
        for(let i=0;i<l.length;i++)peak=Math.max(peak,Math.abs(l[i]),Math.abs(r[i]));
        check(peak<.38,'Peak exceeds headroom');
        return {mode,splash:db(5.72,6),left:db(6.98,7.07,l),right:db(6.98,7.07,r),drops:db(7.125,7.25),
          hush:db(12.78,13.31),wide:db(13.6,14),lateWide:db(4.6,5),peak:+peak.toFixed(4)};
      }
      const rows=[];
      for(const m of ['base','wet','dry','skip','mute','late','mix'])rows.push(await render(m));
      return rows;
    });
    console.table(result);assert.deepEqual(errors,[]);
    const [base,wet,dry,skip,mute,late,mix]=result;
    assert.ok(wet.right>wet.left+2&&wet.right>base.right+5);
    assert.ok(wet.drops>dry.drops+2&&wet.wide>wet.hush+12);
    assert.ok(skip.wide< -90&&mute.wide< -90&&late.wide< -90&&late.lateWide> -36);
    assert.ok(mix.wide>mix.hush+2&&mix.peak<.38);
  }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
