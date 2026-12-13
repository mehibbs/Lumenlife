const {chromium}=require('playwright'),{pathToFileURL}=require('url'),fs=require('fs');
const url=pathToFileURL(__dirname+'/index.html').href;
(async()=>{
 const b=await chromium.launch({headless:true,executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--mute-audio','--autoplay-policy=no-user-gesture-required']});
 try{
 const [seed=306,version='g1',W=1104,...frames]=process.argv.slice(2);
 if(!/^\d+$/.test(String(seed))||!/^[-\w]+$/.test(version))throw Error('Use a numeric seed and a short alphanumeric label');
 const errors=[];
 const p=await b.newPage({viewport:{width:+W,height:Math.round(W*9/16)}});
 p.on('pageerror',e=>errors.push(e.message));
 p.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
 await p.goto(url);await p.waitForFunction(()=>typeof booted!=='undefined'&&booted);
 console.log(await p.evaluate(async seed=>{
   firstLesson=false;endIntro();play(false);if(modal.open){beforeModal=false;modal.close()}
   let t=new Timeline(seed,'Opal Deep');t.advance(225*16);
   while(!t.live.h[12]&&t.live.tick<600*16)t.advance(16);
   await install(t,'',false);panelVisible(false);cinema(true);
   booted=false;scene.filmCapture=true;ensureShore(scene);scene.shore.draw(scene,time.view,0,null);
   scene.draw(time.view,0);sound.set(false);
   startCrossing(time.log.find(e=>e.type===10));
   return [opening.event,scene.shore.software];
 },+seed));
 for(let t of (frames.length?frames.map(Number):[6.38,6.72,6.99,7.12,7.34,7.80,8.14,8.5,9.04,10.0,21.5])){
  let [plant,url]=await p.evaluate(t=>{
    opening.shot(t);
    scene.shore.draw(scene,time.view,fraction,opening);opening.overlay(scene.c,scene);
    return [scene.shore.actors.plant,ocean.toDataURL("image/png")];
  },t);
  console.log(t,plant?Object.entries(plant).map(([k,v])=>typeof v==='number'?v.toFixed(2):v).join(' '):'-');
  fs.writeFileSync(__dirname+'/'+version+'-'+seed+'-'+t+'.png',Buffer.from(url.split(',')[1],'base64'));
 }
 if(errors.length)throw Error(errors.join('\n'));
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});



