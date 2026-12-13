// Optional diagnostic. Node and Playwright, no audio devices or network needed.
const {chromium}=require('playwright'),fs=require('node:fs'),assert=require('node:assert/strict');
(async()=>{
  const browser=await chromium.launch({headless:true,executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--mute-audio','--autoplay-policy=no-user-gesture-required']});
  const errors=[];
  try{
    const js=['random','repertoire','music'].map(f=>fs.readFileSync(__dirname+'/../src/'+f+'.js','utf8')).join('\n');
    async function page(code){
      const p=await browser.newPage();p.on('pageerror',e=>errors.push(e.message));
      await p.setContent('<button id="sound"></button>');
      await p.addScriptTag({content:'const $=name=>document.getElementById(name);\n'+code});
      return p;
    }
    const offline=await page(js.replace("new AudioContext({latencyHint:'playback'})","new OfflineAudioContext(2,44100*82,44100)")
                              .replace('      unlock();','').replace("this.timer=setInterval(()=>this.schedule(),450);",""));
    const scores=await offline.evaluate(()=>Object.keys(REPERTOIRE));
    const results=[];
    for(const id of scores){
      const result=await offline.evaluate(async id=>{
        const m=new Soundscape();
        if(id==='satie')m.beginIntro();else if(id==='debussy')m.landfall();else m.choose(id);
        // Match the game's lookahead instead of asking Chromium to keep
        // hundreds of silent future voices alive throughout an entire piece.
        const sec=REPERTOIRE[id].seconds;
        for(let t=4;t<sec-1;t+=4)m.ctx.suspend(t).then(()=>{
          m.schedule();return m.ctx.resume();
        });
        const buf=await m.ctx.startRendering(),l=buf.getChannelData(0),r=buf.getChannelData(1);
        const db=x=>+(20*Math.log10(Math.max(x,1e-9))).toFixed(2);
        function measure(start,end){
          let peak=0,energy=0,side=0,count=0;
          for(let i=Math.round(start*44100);i<Math.round(end*44100);i++){
            const x=l[i],y=r[i];
            if(!Number.isFinite(x+y))throw Error('Nonfinite sample');
            energy+=x*x+y*y;side+=(x-y)*(x-y);peak=Math.max(Math.abs(x),Math.abs(y),peak);count++;
          }
          return {peak:db(peak),maxVolume:db(peak/.38),rms:db(Math.sqrt(energy/(2*count))),side:db(Math.sqrt(side/(2*energy)))};
        }
        const moments=id==='satie'?[0,4.8,8.4,9.6,14.2,17.7,19.1,23.4,31]:id==='debussy'?[.6,3.85,7.1,10.35,13.6,17.3,21.4,24.5,35]:[];
        return {id,seconds:+sec.toFixed(1),bars:m.bar,levels:measure(0,sec+.5),cues:moments.map(t=>({t,...measure(t,t+.5)}))};
      },id);
      assert.ok(result.levels.maxVolume<-.3&&result.levels.rms>-37);
      assert.ok(Number.isFinite(result.levels.side));
      results.push({piece:id,bars:result.bars,length:result.seconds,...result.levels});
      if(result.cues.length){console.log(id,'cue levels (dBFS)');console.table(result.cues)}
    }
    console.log('All pieces, dBFS');console.table(results);await offline.close();
    const live=await page(js);
    const check=await live.evaluate(async()=>{
      const m=new Soundscape(),ok=(x,msg)=>{if(!x)throw Error(msg)};
      const wait=()=>new Promise(r=>setTimeout(r,120));
      m.beginIntro();await wait();ok(m.active&&m.track==='satie','Intro');
      m.endIntro();m.set(false);m.beginIntro();await wait();m.endIntro();m.set(true);await wait();
      for(const {id} of m.choices.slice(1)){
        m.choose(id);ok(m.track===id&&m.mode===id,'Manual '+id);
        m.landfall();ok(m.track===id,'Manual lock');m.schedule();await wait();
      }
      m.choose('satie');m.choose('auto');
      const w={tick:1,count:30,h:new Int32Array(16)};
      m.observe(w,{});m.started-=48;w.tick++;w.h[4]=4;m.observe(w,{});
      ok(m.track==='bach','Growth');
      m.started-=31;w.tick++;w.count=2;m.observe(w,{isPast:true});
      ok(m.track==='bach','History seek ignored');m.observe(w,{});
      ok(m.track==='beethoven','Weight of losses');
      m.landfall();ok(m.track==='debussy'&&m.landing,'Landfall');
      m.bar=REPERTOIRE.debussy.bars.length;m.next=m.ctx.currentTime+.15;m.schedule();
      ok(m.track!=='debussy','Natural advance');
      m.beginIntro();await wait();m.endIntro();ok(!m.active&&m.ctx.state==='running','Repeat intro');
      clearInterval(m.timer);await m.ctx.close();
      return 'Opening, mute, skip, four manual tracks, auto, growth, peril, replay isolation, landing and natural advance passed.';
    });
    assert.deepEqual(errors,[]);console.log(check);
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
