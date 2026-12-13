const {chromium}=require('playwright'),{pathToFileURL}=require('url'),assert=require('node:assert/strict');
(async()=>{
const b=await chromium.launch({executablePath:process.env.CHROME_BIN||'C:/Program Files/Google/Chrome/Application/chrome.exe',headless:true,args:['--mute-audio','--autoplay-policy=no-user-gesture-required']});
try{
const p=await b.newPage({viewport:{width:1440,height:900}}),errors=[];p.setDefaultTimeout(9800);
p.on('pageerror',e=>errors.push(e.message));p.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,600))});
await p.goto(pathToFileURL(__dirname+'/dist/index.html').href);await p.waitForFunction(()=>typeof booted!=='undefined'&&booted);
const original=await p.evaluate(async()=>{
firstLesson=false;endIntro();const t=new Timeline(306,'Opal Deep');t.advance(225*16);await install(t,'',false);t.seek(t.live.h[12]);select(48);follow(48);activateLens(true);panelVisible(true);update(true);
return [check(time.view.data),check(time.live.data),time.view.tick,scene.select]});
await p.click('[data-v="Learning"]');await p.waitForTimeout(270);await p.screenshot({path:'dist/observe.png'});
await p.click('.mind-open');await p.waitForTimeout(200);await p.screenshot({path:'dist/mind.png'});
const txt=await p.innerText('.mind-table');console.log('Brain',txt,original);
await p.click('[data-sense="7"]');assert.notEqual(txt,await p.innerText('.mind-table'));await p.screenshot({path:'dist/probe.png'});
await p.click('#mindPrev');await p.click('#mindNext');await p.click('#mindReset');assert.equal(txt,await p.innerText('.mind-table'));
await p.click('#mindPlay');await p.waitForTimeout(890);await p.click('#mindPlay');
for(const [w,h] of [[1280,720],[900,730],[390,744]]){await p.setViewportSize({width:w,height:h});const layout=await p.evaluate(()=>{const m=document.querySelector('.mind-room');return [m.clientWidth,m.scrollWidth,modal.clientHeight,modal.scrollHeight]});console.log(w,h,layout);assert.ok(layout[1]<=layout[0]+2)}
await p.keyboard.press('Escape');await p.waitForFunction(()=>!modal.open);
assert.deepEqual(await p.evaluate(()=>[check(time.view.data),check(time.live.data),time.view.tick,scene.select]),original);
await p.keyboard.press('i');await p.waitForSelector('.mind-room');await p.keyboard.press('Escape');assert.deepEqual(errors,[]);console.log('Mind controls verified with no mutations or errors.')
}finally{await b.close()}})().catch(e=>{console.error(e);process.exitCode=1})
