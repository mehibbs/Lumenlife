// Muted desktop input, gating and simulation checks. Run node build.js first.
const {chromium}=require('playwright'),{pathToFileURL}=require('node:url');
const path=require('node:path'),assert=require('node:assert/strict');
(async()=>{
 const b=await chromium.launch({headless:true,executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--mute-audio','--autoplay-policy=no-user-gesture-required']});
 try{
  const p=await b.newPage({viewport:{width:1280,height:720}}),errors=[];
  p.on('pageerror',e=>errors.push(String(e)));
  await p.goto(pathToFileURL(path.join(__dirname,'../dist/index.html')).href);
  const ready=()=>p.waitForFunction(()=>typeof booted!=='undefined'&&booted);
  await ready();
  await p.evaluate(()=>{firstLesson=false;endIntro();if(modal.open)modal.close();play(false)});
  await p.click('#sound');
  assert.equal(await p.locator('#voiceToggle').getAttribute('aria-pressed'),'false');
  await p.click('#voiceToggle');
  assert.equal(await p.locator('#voiceToggle').getAttribute('aria-pressed'),'true');
  await p.locator('#voiceLevel').fill('62');
  await p.keyboard.press('Escape');
  await p.evaluate(async()=>{await window.lumenBeforeClose()});
  await p.reload();await ready();
  const proof=await p.evaluate(()=>{
    const checkIf=(v,m)=>{if(!v)throw Error(m)};
    checkIf(voices.volume===.62,'Voice level persistence');
    play(false);if(modal.open)modal.close();
    const w=new Engine(91),other=new Engine(91);
    const c=new LumeCalls();c.set(.52);
    const positions=()=>w.life.map((a,i)=>({a,px:200+i*9,py:120+i*3,r:10,alpha:1}));
    const v={c:makeCanvas(960,560).getContext('2d'),z:1,sc:1,fieldW:960,w:960,h:560,dpr:1,highlight:-1,select:0};
    const clean=check(w.data);let calls=0,pairs=0,peak=0;
    const orig=c.mark.bind(c);c.mark=(cue,t,d)=>{
      checkIf(Math.abs(cue.band)>=.3&&cue.band===cue.p.a.calls[3],'unverified signal');
      if(cue.from){const src=c.world.get(cue.from);
        checkIf(src&&src.id!==cue.p.a.id,'repeated speaker');
        checkIf(t>=c.first.after&&t<=c.first.until,'turn timing');pairs++;
      }
      calls++;orig(cue,t,d);
    };
    for(let i=0;i<300*HZ;i++){
      w.advance(1);v.points=positions();
      const cue=c.pick(w,v.points,w.tick/HZ,0);
      if(!cue)continue;
      const buf=lumeVoice(sound.ctx,cue.p.a,cue.band);
      const samples=buf.getChannelData(0);
      checkIf(buf.duration<.7&&buf.duration>.19,'duration');
      for(const sample of samples)peak=Math.max(peak,Math.abs(sample));
      c.mark(cue,w.tick/HZ,buf.duration);
    }
    other.advance(300*HZ);
    checkIf(check(other.data)===check(w.data)&&clean!==check(w.data),'changed simulation');
    checkIf(calls>0&&calls<65&&pairs>0&&peak<.8,'sparsity, pairs or clipping');
    const d=new Engine(3);sound.set(true);c.reset();
    for(let i=0;i<300&&!c.bus;i++){
      d.advance(1);v.points=d.life.map((a,j)=>({a,px:200+j*9,py:120+j*3,r:10,alpha:1}));
      c.observe(v,d,d.tick/HZ,sound);
    }
    checkIf(c.bus&&c.highlights.length===1,'audio and visual connection');
    c.reset();sound.set(false);
    for(let i=0;i<300;i++){
      d.advance(1);v.points=d.life.map((a,j)=>({a,px:200+j*9,py:120+j*3,r:10,alpha:1}));
      c.observe(v,d,d.tick/HZ,sound)
    }
    checkIf(!c.bus,'master mute');
    c.set(0);checkIf(!c.highlights.length&&!c.first,'toggle reset');
    voices.world=w;setRate(3);checkIf(!voices.world,'fast-forward reset');
    return {calls,pairs,peak,checksum:check(w.data)};
  });
  console.log('Input, persistence, verified calls, nearby responses, mute and replay integrity passed',proof);
  assert.deepEqual(errors,[]);
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
