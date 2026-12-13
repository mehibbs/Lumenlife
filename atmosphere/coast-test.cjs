// Run after "node build.js". Playback stays muted in the test browser.
const {chromium}=require('playwright');
const {pathToFileURL}=require('node:url');
const path=require('node:path');
const assert=require('node:assert/strict');
const software=process.argv.includes('--software');
const width=process.argv.includes('--uhd')?3840:1440,height=width===3840?2160:900;
const url=pathToFileURL(path.resolve(__dirname,process.env.LUMEN_BUNDLE||'../dist/index.html')).href;
(async()=>{
 const errors=[];
 const browser=await chromium.launch({
   headless:true,executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',
   args:['--mute-audio','--autoplay-policy=no-user-gesture-required','--enable-unsafe-swiftshader',
     ...(software?['--disable-gpu','--use-angle=swiftshader']:[])]
 });
 try{
   const p=await browser.newPage({viewport:{width,height}});
   p.on('pageerror',e=>errors.push(e.message));
   p.on('console',m=>{if(m.type()==='error'||/INVALID_|GL_INVALID|bypassed/.test(m.text()))errors.push(m.text().slice(0,440))});
   await p.goto(url);await p.waitForFunction(()=>typeof booted!=='undefined'&&booted);
   await p.evaluate(()=>{
     booted=false;firstLesson=false;endIntro();if(modal.open)modal.close();
     scene.fullDetail=true;panelVisible(false);cinema(true);play(false);
   });
   for(const seed of [306,101,9874]){
     const result=await p.evaluate(async seed=>{
       const w=new Timeline(seed,'Dusk');
       w.advance(305*HZ);
       await install(w,'',false);panelVisible(false);cinema(true);play(false);
       const event=time.log.find(e=>e.type===10);
       if(!event)throw Error('No natural crossing '+seed);
       startCrossing(event);
       const shot=opening,s=scene.shore,g=s.renderer,gl=g.getContext();
       const live=check(time.live.data),hashes=[],areas=[],states=[],pictures=[];
       const c=makeCanvas(216,135).getContext('2d',{willReadFrequently:true});
       for(const t of [8.5,3.45,13.75,20.5,8.5]){
          shot.shot(t);
          const replay=check(time.view.data);
          s.draw(scene,time.view,fraction,shot);
          if(check(time.view.data)!==replay||check(time.live.data)!==live)throw Error('Rendering changed the simulation');
          const error=gl.getError();if(error)throw Error('WebGL error '+error);
          c.drawImage(ocean,0,0,216,135);
          const px=c.getImageData(0,0,216,135).data;
          hashes.push(check(px));
          if(t===8.5){
            pictures.push(px);
            states.push([time.view.tick,replay,fraction,s.camera.position.toArray(),s.garden.layers.map(l=>l.count),s.actors.bones.n,s.uniforms.level.value]);
          }
          let clip=0,mid=0;
          for(let i=0;i<px.length;i+=4){
            const y=px[i]*.2126+px[i+1]*.7152+px[i+2]*.0722;
            if(y>251)clip++;
            if(y>18&&y<218)mid++;
          }
          if(mid<px.length/4*.12)throw Error('Unusable lighting');
          areas.push(400*clip/px.length);
       }
       const same=hashes[0]===hashes.at(-1),match=JSON.stringify(states[0])===JSON.stringify(states[1]);
       let diff=0,sum=0,max=0;
       pictures[0].forEach((v,i)=>{let d=Math.abs(v-pictures[1][i]);if(d)diff++;sum+=d;max=Math.max(max,d)});
       const snap=s.solar?.target.width||0;
       const cast=s.uniforms.casterWeight?.value||0;
       const size=[g.domElement.width,g.domElement.height];
       const software=s.software;
       endIntro();play(false);
       return {seed,software,size,snap,cast,same,diff,sum,max,match,maxClip:+Math.max(...areas).toFixed(2)};
     },seed);
     console.log(result);
     if(software)assert.ok(result.software);
     assert.ok(result.match,'Scrubbing changed the world state, camera position or instance counts');
     // The final canvas downsample and colour conversion can round an
     // occasional 8-bit channel differently. Check both peak and total error.
     assert.ok(result.max<=2&&result.sum<=145,'Scrubbed view differs from the same fixed shot');
     assert.ok(result.maxClip<4,'Unexpected clipping');
     if(!result.software){
       assert.equal(result.snap,1024);
       assert.ok(result.cast>.75);
       assert.deepEqual(result.size,[width,height]);
     }
   }
   assert.deepEqual(errors,[]);
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});

