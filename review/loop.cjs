// One repeatable Ralph iteration. Build, observe, compare, keep a record.
// The reviewer chooses the next change based on findings in the output,
// then invokes the same stage again. A tag is never overwritten.
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url');
const {execFileSync}=require('node:child_process'),assert=require('node:assert/strict');
const crypto=require('node:crypto'),{chromium}=require('playwright');
const project=path.resolve(__dirname,'..');
const [mode,pass]=process.argv.slice(2);
assert.ok(['graphics','performance','software'].includes(mode)&&/^[a-z0-9_-]+$/i.test(pass||''),'Use node review/loop.cjs graphics g1 or performance p1 or software s1');
const area=path.join(project,'review','runs',mode),dest=path.join(area,pass);
assert.ok(!fs.existsSync(dest),'Use a new tag for each run');
fs.mkdirSync(dest,{recursive:true});
execFileSync(process.execPath,[path.join(project,'build.js'),dest]);
const page=path.join(dest,'index.html'),graphic=mode==='graphics',software=mode==='software';
const report={mode,pass,utc:new Date().toISOString(),bundle:crypto.createHash('sha256').update(fs.readFileSync(page)).digest('hex'),frames:{},errors:[]};
const record=()=>fs.writeFileSync(path.join(dest,'result.json'),JSON.stringify(report,null,2));
(async()=>{
 const browser=await chromium.launch({headless:true,executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--mute-audio','--autoplay-policy=no-user-gesture-required','--enable-unsafe-swiftshader',...(software?['--disable-gpu','--use-angle=swiftshader']:[])]});
 try{
  const p=await browser.newPage({viewport:{width:1440,height:900}});
  p.on('pageerror',e=>report.errors.push(e.message));p.on('console',m=>{if(m.type()==='error')report.errors.push(m.text().slice(0,512))});
  await p.goto(pathToFileURL(page).href);await p.waitForFunction(()=>typeof booted!=='undefined'&&booted);
  report.setup=await p.evaluate(async()=>{
    booted=false;firstLesson=false;endIntro();if(modal.open)modal.close();
    const w=new Timeline(306,'Opal Deep');w.advance(16*6);
    await install(w,'',false);panelVisible(false);cinema(true);play(false);
    window.focusWorld=()=>{
      if(!time.live.h[12])time.advance(225*HZ-time.live.tick);
      startCrossing(time.log.find(e=>e.type===10));
      window.coast=opening;window.fixed=check(time.live.data);
    };
    window.paint=(v,j=0)=>{
      if(v==='ocean'||v==='cell'){
        if(v==='cell'){scene.z=8.65;scene.follow=true;scene.select=8}
        else scene.reset();
        scene.draw(time.view,(j%6)/6);
      }else if(v==='midnight'){
        const s=scene.shore;
        s.draw(scene,time.view,(j%6)/6,null);
      }else{
        const t=Number(v)+j/240;
        coast.shot(t);scene.shore.draw(scene,time.view,fraction,coast);coast.overlay(scene.c,scene);
      }
    };
    window.gaps=[];let since=performance.now();
    const monitor=()=>{let t=performance.now();gaps.push(t-since);since=t;requestAnimationFrame(monitor)};
    requestAnimationFrame(monitor);
    return {userAgent:navigator.userAgent};
  });
  async function sample(id,v){
    const out=await p.evaluate(async({v,graphic,software})=>{
      const start=check(time.live.data),timings=[];
      const n=graphic?1:software?17:73;
      const renderer=scene.shore?.renderer;
      if(renderer)renderer.info.autoReset=false;
      for(let j=0;j<n;j++){
        if(!graphic)await new Promise(requestAnimationFrame);
        renderer?.info.reset();let t=performance.now();paint(v,j);timings.push([t,performance.now()-t]);
      }
      if(check(time.live.data)!==start)throw Error('Production renderer changed simulation');
      const gl=renderer?.getContext(),ext=gl?.getExtension('WEBGL_debug_renderer_info');
      const thumb=makeCanvas(216,135).getContext('2d');thumb.drawImage(ocean,0,0,216,135);
      const a=thumb.getImageData(0,0,216,135).data;
      let sum=0,sq=0,hot=0,total=a.length/4;
      for(let i=0;i<a.length;i+=4){const l=a[i]*.2126+a[i+1]*.7152+a[i+2]*.0722;sum+=l;sq+=l*l;if(l>251)hot++}
      function stat(a,p){return +a.sort((x,y)=>x-y)[Math.floor(p*a.length)]?.toFixed(3)}
      const stable=timings.slice(software?3:13),pacing=stable.slice(1).map((e,i)=>e[0]-stable[i][0]),draw=stable.map(e=>e[1]);
      return {image:graphic?ocean.toDataURL('image/png'):null,
        hash:start,mean:+(sum/total).toFixed(2),contrast:+Math.sqrt(sq/total-(sum/total)**2).toFixed(3),clip:+(100*hot/total).toFixed(3),
        ...(v==='ocean'||v==='cell'?{}:{renderer:ext?gl.getParameter(ext.UNMASKED_RENDERER_WEBGL):'unknown',apiError:gl.getError(),calls:renderer.info.render.calls,triangles:renderer.info.render.triangles}),
        ...(!graphic?{medianDraw:stat(draw,.5),p95Draw:stat(draw,.95),p95Interval:stat(pacing,.95),rafHz:+(1000*pacing.length/(stable.at(-1)[0]-stable[0][0])).toFixed(1)}:{})};
    },{v,graphic,software});
    const {image,...stats}=out;
    if(image)fs.writeFileSync(path.join(dest,id+'.png'),Buffer.from(image.split(',')[1],'base64'));
    report.frames[id]=stats;
    if(stats.contrast<4||stats.clip>12||stats.apiError)report.errors.push(id+' quality gate');
    console.log(id,graphic?[stats.mean,stats.contrast,stats.clip]:[stats.medianDraw,stats.p95Draw,stats.p95Interval,stats.rafHz,stats.calls,stats.triangles]);
  }
  await sample('01-ocean','ocean');await sample('02-cell','cell');
  report.longestBefore3D=await p.evaluate(()=>Math.max(...gaps));
  report.warmupMs=await p.evaluate(()=>{const t=performance.now();focusWorld();return performance.now()-t});
  const scenes=graphic?[3.4,5.9,8.5,13.75,18.8]:[5.9,8.5,13.75];
  for(let i=0;i<scenes.length;i++)await sample('0'+(i+3)+'-shore-'+scenes[i],scenes[i]);
  await p.evaluate(()=>{
    endIntro();play(false);time.seek(time.live.tick);time.advance(time.live.h[12]+192*HZ-time.live.tick);
    scene.z=5.3;scene.shore.azimuth=.05;scene.shore.tilt=.49;
    scene.select=0;scene.follow=false;const a=time.live.life.find(a=>a.onLand)||time.live.life[0];
    scene.cx=a?.x??900;scene.cy=a?.y??585;
  });
  await sample('08-midnight','midnight');
  const previous=fs.readdirSync(area).map(s=>path.join(area,s,'result.json')).filter(f=>fs.existsSync(f)).map(f=>JSON.parse(fs.readFileSync(f))).sort((a,b)=>a.utc.localeCompare(b.utc)).at(-1);
  if(previous){
    report.previous=previous.pass;
    for(const [k,v] of Object.entries(report.frames)){
      const prev=previous.frames[k];
      if(prev&&prev.hash!==v.hash)report.errors.push(k+' simulation changed since '+previous.pass);
      if(prev&&v.p95Draw) v.p95ChangeMs=+(v.p95Draw-prev.p95Draw).toFixed(3);
    }
  }
  report.passChecks=report.errors.length===0;
  console.log('Longest frame gap before 3D',report.longestBefore3D,'ms. Warm-up',report.warmupMs,'ms. Previous pass',report.previous||'none');
  assert.deepEqual(report.errors,[]);
 }finally{record();await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
