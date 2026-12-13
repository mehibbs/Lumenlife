const {chromium}=require('playwright'),fs=require('fs'),{pathToFileURL}=require('url');
(async()=>{
const b=await chromium.launch({executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',headless:true,args:['--mute-audio']});
try{
 const [build='index',label=build]=process.argv.slice(2);
 if(![build,label].every(v=>/^[\w-]+$/.test(v)))throw Error('Use short alphanumeric labels');
 const p=await b.newPage({viewport:{width:1280,height:720}}),errors=[];
 p.on('pageerror',e=>errors.push(e.message));p.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
 await p.goto(pathToFileURL(__dirname+'/'+build+'.html').href);
 await p.waitForFunction(()=>typeof booted!=='undefined'&&booted);
 const [hash,url]=await p.evaluate(()=>{
   firstLesson=false;endIntro();play(false);if(modal.open){beforeModal=false;modal.close()}booted=false;
   const sample=new Timeline(91,'Portraits');sample.advance(11*HZ);
   const w=sample.live,tag=check(w.data);
   const cv=document.createElement('canvas');cv.width=1280;cv.height=756;
   const c=cv.getContext('2d');c.fillStyle='#030d1a';c.fillRect(0,0,1280,756);
   let seen=new Set(),i=0;
   for(const a of w.life){
    if(!seen.has(a.clan)){
      organism(c,a,230+422*(i%3),216+360*(Math.floor(i/3)),92,11,1,true);
      seen.add(a.clan);i++;
    }
   }
   organism(c,w.life[4],1068,543,111,11,1,true);
   if(check(w.data)!==tag)throw Error("Simulation changed during paint");
   return [tag,cv.toDataURL('image/png')];
 });
 if(errors.length)throw Error(errors.join('\n'));
 fs.writeFileSync(__dirname+'/'+label+'-portraits.png',Buffer.from(url.split(',')[1],'base64'));console.log({hash,errors});
}finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
