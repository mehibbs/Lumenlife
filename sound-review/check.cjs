const {chromium}=require('playwright'),fs=require('fs');
(async()=>{
const browser=await chromium.launch({headless:true,executablePath:'C:/Program Files/Google/Chrome/Application/chrome.exe',args:['--mute-audio','--autoplay-policy=no-user-gesture-required']});
try{
const js=['random','music'].map(f=>fs.readFileSync(__dirname+'/../src/'+f+'.js','utf8')).join('\n');
const p=await browser.newPage();p.on('pageerror',e=>console.log('Error',e.message));
await p.setContent('<button id="sound"></button>');
await p.addScriptTag({content:'const $=name=>document.getElementById(name);\n'+js.replace("new AudioContext({latencyHint:'playback'})","new OfflineAudioContext(2,44100*83,44100)").replace('this.next<a.currentTime+8','this.next<82').replace('      unlock();','').replace("this.timer=setInterval(()=>this.schedule(),450);","")});
let result=await p.evaluate(async()=>{
 const m=new Soundscape();m.beginIntro();
 const buf=await m.ctx.startRendering(),l=buf.getChannelData(0),r=buf.getChannelData(1);
 const db=x=>+(20*Math.log10(Math.max(x,1e-9))).toFixed(2);
 function chunk(t,span){
 let peak=0,sum=0,side=0,count=0,gr=0;
 for(let i=t*44100;i<(t+span)*44100;i++){
 const x=l[i],y=r[i]; if(!isFinite(x)||!isFinite(y))throw Error('Not finite');
 sum+=x*x+y*y; side+=(x-y)*(x-y);peak=Math.max(Math.abs(x),Math.abs(y),peak);if(Math.abs(x)>.55*.38||Math.abs(y)>.55*.38)gr++;count++}
 return [t,span,+peak.toFixed(3),db(peak),db(Math.sqrt(sum/(2*count))),db(Math.sqrt(side/(2*sum))),Math.round(10000*gr/count)/100+'%'];
 }
 return {stats:[chunk(0,82),chunk(0,3),chunk(0,15),chunk(15,61),chunk(21,50),...Array.from({length:33},(_,i)=>chunk(i*.5,.5))]};
});
console.table(result.stats);
const live=await browser.newPage();live.on('pageerror',e=>console.error(e.message));
await live.setContent('<button id="sound"></button>');
await live.addScriptTag({content:'const $=name=>document.getElementById(name);\n'+js});
console.log(await live.evaluate(async()=>{
const m=new Soundscape();m.beginIntro();
const wait=()=>new Promise(r=>setTimeout(r,150));await wait();m.endIntro();m.set(false);m.beginIntro();await wait();m.endIntro();m.set(true);await wait();m.beginIntro();await wait();
const out=[m.bar,m.on,m.active,m.ctx.state,m.next,m.ctx.currentTime];
clearInterval(m.timer);await m.ctx.close();return out;
}));
}finally{await browser.close()}
})();
