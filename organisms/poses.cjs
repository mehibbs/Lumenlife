// Run from a clean source tree with 'node build.js organisms' and Playwright.
const {chromium}=require('playwright'),fs=require('fs'),{pathToFileURL}=require('url'),assert=require('assert/strict');
(async()=>{
 const soft=process.argv.includes('--software');
 const browser=await chromium.launch({headless:true,executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--mute-audio','--autoplay-policy=no-user-gesture-required','--enable-unsafe-swiftshader',...(soft?['--disable-gpu','--use-angle=swiftshader']:[])]});
 try{
  const p=await browser.newPage({viewport:{width:1280,height:720}}),errors=[];
  p.on('pageerror',e=>errors.push(e.message));p.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,512))});
  await p.goto(pathToFileURL(__dirname+'/index.html').href);await p.waitForFunction(()=>typeof booted!=='undefined'&&booted);
  const result=await p.evaluate(async soft=>{
   firstLesson=false;endIntro();play(false);if(modal.open){beforeModal=false;modal.close()}
   const w=new Timeline(306,'Opal Deep');w.advance(225*HZ);
   await install(w,'',false);panelVisible(false);cinema(true);booted=false;scene.filmCapture=true;ensureShore(scene);
   const shore=scene.shore,actor=shore.actors;
   shore.draw(scene,time.view,0,null);scene.draw(time.view,0);sound.set(false);
   startCrossing(time.log.find(e=>e.type===10));
   const fixed=check(time.live.data);
   for(const t of [3,6.9,7.12,8.6,9.1,11,14,21.6,8.6]){
     opening.shot(t);shore.draw(scene,time.view,fraction,opening);
     if(shore.renderer.getContext().getError())throw Error('driver error at '+t);
   }
   if(fixed!==check(time.live.data))throw Error('capture changed live world');
   const result={software:shore.software,rendered:9,poses:0,reversed:0,legs:{},worstDrift:0,updateP95:0,perWorld:[]};
   const elapsed=[];
   for(const seed of (soft?[306,91,101]:[306,91,101,3,7,11,19,33,77,311,1524])){
     time=new Timeline(seed,'Pose test');time.advance(225*HZ);
     while(!time.live.h[12]&&time.live.tick<600*HZ)time.advance(16);
     const event=time.log.find(e=>e.type===10);
     if(!event)throw Error('No crossing for seed '+seed);
     const film=Object.assign(Object.create(Landfall.prototype),{event,span:21.6,startTick:event.t-6*HZ,id:event.a});
     const mark=check(time.live.data);
     time.seek(film.startTick);shore.setWorld(time.view);film.scout(shore);
     const points=[],vel=[],cam=new THREE.PerspectiveCamera(50,16/9,.8,14000);
     let prev=null,first=null,miss=0;
     const sample=i=>{
       const t=i/30,pos=film.at(t),tick=Math.floor(pos);
       if(time.view.tick>tick)time.seek(tick);else if(time.view.tick<tick)time.advance(tick-time.view.tick);
       const view=time.view,a=view.get(event.a);if(!a)return null;
       const pose=film.poseAt(t);shore.uniforms.level.value=view.api.level();
       cam.position.set(pose.x,55,pose.z+125);cam.lookAt(pose.x,20,pose.z);
       const subset={seed,life:[a],tick,topo:view.topo,api:view.api,slots:view.slots,count:view.count};
       const start=performance.now();
       actor.update(subset,pos-tick,event.a,shore.surfaceAt,cam,-1,pose);
       elapsed.push(performance.now()-start);
       if(!actor.bones.n)throw Error('No bones for '+i);
       const g=actor.bones.g;
       for(const key of ['position','normal','dye','edge']){
        const attr=g.attributes[key];
        if(!attr.array.subarray(0,actor.bones.n*attr.itemSize).every(Number.isFinite))throw Error('invalid '+key);
       }
       if(!g.index.array.subarray(0,actor.bones.indices).every(j=>j<actor.bones.n))throw Error('bad index');
       if(actor.plant&&actor.plant.y!==shore.surfaceAt(actor.plant.x,actor.plant.z))throw Error('floating support');
       return {plant:actor.plant,verts:g.attributes.position.array.subarray(0,actor.bones.n*3)};
     };
     for(let i=174;i<=648;i++){
       const shot=sample(i);if(!shot)continue;result.poses++;
       const {plant}=shot;
       if(plant){
        if(first===null)first=i/30;
        if(prev&&prev.leg===plant.leg&&Math.abs(prev.phase-plant.phase)<.10)vel.push(Math.hypot(prev.x-plant.x,prev.z-plant.z)/actor.r);
       }else if(first!==null)miss++;
       prev=plant;
       if([180,209,240,258,360,420,540,630].includes(i))points.push([i,JSON.stringify(plant),shot.verts.slice()]);
     }
     for(const [i,plant,verts] of points.reverse()){
       const shot=sample(i);
       if(plant!==JSON.stringify(shot.plant)||verts.length!==shot.verts.length||!verts.every((v,j)=>v===shot.verts[j]))throw Error('replay mismatch seed '+seed+' frame '+i);
       result.reversed++;
     }
     if(check(time.live.data)!==mark)throw Error('pose test moved world');
     vel.sort((a,b)=>a-b);result.legs[event.extra*2]=(result.legs[event.extra*2]||0)+1;
     result.perWorld.push({seed,first,miss,legs:event.extra*2,driftP95:vel[Math.floor(vel.length*.95)],driftMax:vel.at(-1)});
     result.worstDrift=Math.max(result.worstDrift,vel.at(-1)||0);
   }
   elapsed.sort((a,b)=>a-b);result.updateP95=elapsed[Math.floor(elapsed.length*.95)];return result;
  },soft);
  console.log({...result,errors});
  assert.equal(soft,result.software);assert.deepEqual(errors,[]);
  assert.ok(result.perWorld.every(w=>w.first!==null&&w.miss===0),'Incomplete support sequence');
  assert.equal(result.reversed,result.perWorld.length*8);
  assert.deepEqual(Object.keys(result.legs),['4','6','8']);
  fs.writeFileSync(__dirname+(soft?'/software.json':'/hardware.json'),JSON.stringify({...result,errors},null,2));
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
