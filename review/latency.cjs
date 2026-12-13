const {chromium}=require('playwright'),{pathToFileURL}=require('url'),path=require('path');
(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',headless:true,args:['--mute-audio','--autoplay-policy=no-user-gesture-required']});
 try{
 const p=await b.newPage({viewport:{width:1440,height:900}});
 p.on('pageerror',e=>console.error(e));p.on('console',m=>{if(m.type()==='error')console.error(m.text())});
 await p.goto(pathToFileURL(path.resolve(__dirname,'../dist/index.html')).href);
 await p.waitForFunction(()=>typeof booted!=='undefined'&&booted);
 await p.evaluate(()=>{
  window.rows=[];window.bins=Array(50).fill(0);const zero=performance.now();
  window.probe=(fn,tag)=>function(...args){let ms=performance.now();const result=fn.apply(this,args);let end=performance.now();if(end-ms>3)rows.push([tag,ms|0,Math.round(end-ms)]);return result};
  for(const [obj,name] of [[THREE.WebGLRenderer.prototype,'compileAsync'],[Shore.prototype,'warm'],[Scene.prototype,'changeSeed'],[Scene.prototype,'draw'],[Shore.prototype,'draw'],[Biosphere.prototype,'seedWorld'],[CoastLens.prototype,'paint']]){
    if(obj[name])obj[name]=probe(obj[name],name);
  }
  ensureShore=probe(ensureShore,'3D setup');
  let last=performance.now();const watch=()=>{let t=performance.now();if(t-zero<49000)bins[Math.floor((t-zero)/1000)]++;if(t-last>28)rows.push(['frame',last|0,Math.round(t-last)]);last=t;requestAnimationFrame(watch)};
  requestAnimationFrame(watch);
  window.longObs=new PerformanceObserver(v=>v.getEntries().forEach(e=>rows.push(['task',Math.round(e.startTime),Math.round(e.duration)])));
  longObs.observe({type:'longtask'});
 });
 if(process.argv.includes('--full'))await p.waitForFunction(()=>!opening,undefined,{timeout:42000});
 else await p.evaluate(()=>endIntro());
 await p.waitForTimeout(3200);
 console.log('Before click',await p.evaluate(()=>[bins.filter(Boolean),rows.filter(r=>r[2]>28).slice(0,25)]));
 await p.evaluate(async()=>{rows.length=0;const t=performance.now();await witnessLandfall();rows.push(['clicked to ready',t|0,Math.round(performance.now()-t)])});
 await p.waitForTimeout(2400);
 console.log('After click',await p.evaluate(()=>rows.filter(r=>r[2]>8)));
 }finally{await b.close()}
})();
