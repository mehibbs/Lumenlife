const root=$('universe'),ocean=$('ocean'),scene=new Scene(ocean);
scene.film=true;
scene.fullDetail=typeof window.lumenSaveAs==='function';
try{const saved=localStorage.getItem('lumen-high-detail');if(saved!==null)scene.fullDetail=saved==='1'}catch{}
const mobile=()=>innerWidth<=1020;
const randomSeed=()=>crypto.getRandomValues(new Uint32Array(1))[0];
let opening=null,queuedLanding=null,roamProjection=false,peakStop=null;
let time=null,db=null,activeSlot='',rate=1,playing=true,fraction=0,renderNow=true;
let lastClock=performance.now(),lastPaint=0,lastUI=-10000,lastSaveTick=-1,booted=false;
let toastTimer,cinemaTimer,pop='',sound=null;
let archive=[],migration=false;
function localWarning(value=true){
  $('save').classList.toggle('storageError',value);
  $('save').title=value?'Local autosave unavailable. Click to save a file.':'Save this moment to a file  ·  Ctrl S';
  if(value)message('Local autosave unavailable. Use Save before closing.');
}
const panel=new Observatory($('panel'),{
  collapse:()=>panelVisible(false),select,follow,replay,guide,message,
  highlight:clan=>{scene.highlight=clan;renderNow=true;update(true)}
});
const tour=new LivingTour();
const director=new HabitatDirector();
const voices=new LumeCalls();
const discoveries=typeof DiscoveryFeed==='function'?new DiscoveryFeed():null;
function message(text){
  clearTimeout(toastTimer);
  $('toast').textContent=text;$('toast').hidden=false;
  toastTimer=setTimeout(()=>$('toast').hidden=true,3400);
}
function resize(){
  scene.resize(root.classList.contains('cinema')?0:parseFloat(getComputedStyle(root).getPropertyValue('--rail'))||0);
  renderNow=true;
}
function panelVisible(show){
  root.classList.toggle('closed',!show);hidePopup();resize();
  if(show&&time)panel.update(time,scene,true);
}
function roam(){
  if(director.active){cinema(false);return}
  roamProjection=!!scene.in3d;
  if(!scene.in3d&&!activateLens(true,true))return;
  cinema(true);director.start();
  $('exitCinema').innerHTML='End roaming camera <kbd>C</kbd>';
}
function cinema(on){
  if(!on){const restore=director.active&&!roamProjection;director.stop();if(restore)activateLens(false,true);$('exitCinema').innerHTML='Show interface <kbd>H</kbd>'}
  if(on){tour.stop();cancelInfluence()}
  root.classList.toggle('cinema',on);scene.quiet=on;
  $('tip').hidden=true;scene.hover=0;hidePopup();resize();peek();
}
function peek(){
  if(!root.classList.contains('cinema'))return;
  const b=$('exitCinema');b.classList.add('peek');
  clearTimeout(cinemaTimer);cinemaTimer=setTimeout(()=>b.classList.remove('peek'),1900);
}
function select(id){
  if(scene.follow && scene.select!==id)scene.reset();
  scene.select=id;scene.highlight=-1;
  if(id){panelVisible(true);hintDone()}
  panel.inspect(id);update(true);renderNow=true;
}
function follow(id){
  if(scene.follow){scene.reset()}
  else if(time.view.get(id)){
    scene.select=id;scene.follow=true;scene.z=Math.max(scene.z,4.8);
    if(mobile())panelVisible(false);
  }
  update(true);renderNow=true;
}
function hintDone(){$('hint').style.opacity='0'}
function setRate(x){
  if(x>1&&voices?.world)voices.reset();
  rate=x;document.querySelectorAll('[data-rate]').forEach(b=>{
    b.classList.toggle('active',Number(b.dataset.rate)===rate);
    b.setAttribute('aria-pressed',Number(b.dataset.rate)===rate?'true':'false');
  });
}
function play(on){
  if(!on){peakStop=null;if(voices.world)voices.reset()}
  playing=on;lastClock=performance.now();
  $('toggle').innerHTML=icon(on?'pause':'play');
  $('toggle').title=(on?'Pause':'Play')+'  ·  Space';
  $('toggle').setAttribute('aria-label',on?'Pause':'Play');
  update(true);
}
function seek(tick){
  cancelInfluence();
  peakStop=null;voices.reset();fraction=0;time.seek(tick);renderNow=true;
  update(true);
}
function replay(e){
  if(e.t<time.first){message('That moment is outside the five-minute replay window.');return}
  if(e.peak){
    if(e.t>time.view.tick)return;
    const start=Math.max(time.first,e.t-6*HZ);
    scene.reset();scene.highlight=-1;scene.select=0;panel.inspect(0);
    seek(start);setRate(1);play(start<e.t);
    if(start<e.t)peakStop=e.t;
    else message('World score  ·  '+time.flourishing(e.t).score+' / 100');
    return;
  }
  if(e.type===10&&e.extra>=2&&e.t-6*HZ>=time.first){startCrossing(e);return}
  const pre=e.type?Math.max(time.first,e.t-3*HZ):e.t;
  seek(pre);scene.reset();scene.highlight=-1;
  if(e.type){
    const id=e.type===2||e.type===13?e.b:e.a;
    scene.select=id||0;panel.inspect(scene.select);
    if(scene.select && time.view.get(scene.select)){scene.z=3;scene.follow=true}
    else if(typeof e.x==='number'){scene.z=2.7;scene.cx=e.x;scene.cy=e.y;scene.bound()}
    message(eventTitle(e)+'   ·   '+fmtTime(e.t));
  }
  if(mobile())panelVisible(false);
  setRate(1);play(!!e.type);
}
function jump(dt){
  const t=time.view.tick+dt*HZ;
  if(t>time.live.tick && !time.isPast){
    const prev=time.live.h[12];
    time.advance(Math.round(dt*HZ));fraction=0;update(true);renderNow=true;
    if(playing&&!prev&&time.live.h[12]&&!matchMedia('(prefers-reduced-motion: reduce)').matches)startCrossing(time.log.find(e=>e.type===10&&e.t===time.live.h[12]));
  }
  else seek(t);
}
function goLive(){seek(time.live.tick);play(true)}
function zoom(factor,x,y){
  if(factor===0)scene.reset();
  else if(scene.in3d)scene.z=clamp(scene.z*factor,1,12);
  else scene.zoom(scene.z*factor,x,y);
  if(scene.z<=1.001)scene.reset();
  update(true);renderNow=true;hintDone();
}
function shortClock(t){return fmtTime(t).replace(/^00:/,'')}
let lastTickKey='';
function update(force=false){
  if(!time)return;
  const w=time.view;
  if(scene.follow && !w.get(scene.select)){
    scene.follow=false;scene.bound();
  }
  if(scene.in3d&&!opening){
    const lensNote=$('lensTools').querySelector('span');
    const target=scene.follow&&w.get(scene.select);
    const label=target?'Following '+target.name:'Drag to pan';
    if(lensNote.textContent!==label)lensNote.textContent=label;
  }
  $('age').textContent=fmtTime(w.tick);
  $('gen').textContent='Gen '+w.h[10];
  const daylight=w.api.daylight?.()??1,where=w.api.level()===136?'Islands':'First shores';
  $('phase').textContent=w.h[12]?where+' · '+(daylight<.36?'Night':daylight<.65?'Twilight':'Day'):w.tick>=180*HZ?'Falling tide':'Open water';
  $('phaseWrap').title=w.h[12]?'Each day lasts six minutes. At night, signals reach farther and food favours the shallows.':'The water begins to recede at 03:00.';
  const replaying=time.isPast;
  $('live').classList.toggle('replay',replaying);
  $('live').querySelector('span').textContent=replaying?'Replay':playing?'Live':'Paused';
  $('live').title=replaying?'Return to live  ·  End':'Play live  ·  End';
  const first=time.first,last=time.live.tick,seekBar=$('seek');
  seekBar.min=first;seekBar.max=Math.max(first+1,last);seekBar.value=w.tick;
  seekBar.setAttribute('aria-valuetext',fmtTime(w.tick));
  $('barFill').style.width=(100*(w.tick-first)/(last-first||1))+'%';
  $('from').textContent=shortClock(first);$('until').textContent=shortClock(last);
  $('fit').textContent=+(scene.z.toFixed(1))+'×';
  $('zoomOut').disabled=scene.z<=1;$('zoomIn').disabled=scene.z>=12;
  $('back').disabled=w.tick<=first;
  const tickKey=Math.floor(last/HZ);
  if(lastTickKey!==tickKey||force){
    lastTickKey=tickKey;
    let dots='';
    for(const e of time.log)if(e.t>=first&&[9,10,11,13,14,15,16].includes(e.type))
      dots+='<i style="left:'+((e.t-first)/(last-first||1)*100)+'%"></i>';
    $('ticks').innerHTML=dots;
  }
  $('influence').dataset.left=w.energyStock[0];
  if(!root.classList.contains('closed')&&!root.classList.contains('cinema'))panel.update(time,scene,force);
  if(!opening){sound?.observe(w,time);tour.update();discoveries?.update(time,scene)}
  if(pop==='sound'&&$('nowScore')){$('nowScore').textContent=sound.title;$('nowCredit').textContent=sound.credit}
}
function pump(now){
  if(!booted||migration)return;
  const dt=clamp((now-lastClock)/1000,0,5);lastClock=now;
  if(staging)return;
  if(opening?.isCrossing){
    if(document.hidden&&now-opening.start>=opening.span*1000)endIntro();
    return;
  }
  if(playing){
    fraction+=dt*rate*HZ;
    const n=Math.floor(fraction);
    if(n>0){
      if(peakStop!==null&&time.view.tick+n>=peakStop){
        const target=peakStop;peakStop=null;
        time.seek(target);fraction=0;play(false);renderNow=true;
        message('World score  ·  '+time.flourishing(target).score+' / 100  ·  '+fmtTime(target));
        return;
      }
      const wasReplay=time.isPast,previous=time.live.h[12];
      time.advance(n);fraction-=n;
      if(!previous&&time.live.h[12]&&!wasReplay&&!document.hidden&&!matchMedia('(prefers-reduced-motion: reduce)').matches){
        const landing=time.log.find(e=>e.type===10&&e.t===time.live.h[12]);
        if(landing){if(opening)queuedLanding=landing;else startCrossing(landing)}
      }
      if(wasReplay&&!time.isPast)message('Back to live');
    }
  }
}
function startIntro(){
  if(opening||!time.view.count)return;
  if(root.classList.contains('cinema'))cinema(false);
  peakStop=null;tour.stop();cancelInfluence();activateLens(false);opening=new Genesis(scene,time.view);
  lastClock=performance.now();renderNow=true;
}
function endIntro(){
  if(!opening)return;
  const landing=opening.isCrossing,hero=opening.id;
  opening.finish();opening=null;
  if(landing&&resumeRoaming){resumeRoaming=false;roam()}
  if(!landing&&queuedLanding){
    const e=queuedLanding;queuedLanding=null;
    if(time.first<=e.t&&!document.hidden){startCrossing(e);return}
  }
  if(!landing&&firstLesson)showWelcome(hero);
  setTimeout(hintDone,12500);
}

function frame(){
  const now=performance.now();pump(now);
  if(booted&&!document.hidden&&!migration&&!staging){
    if(renderNow||(playing||opening||director.active)&&now-lastPaint>13){
      if(opening&&!opening.shot((now-opening.start)/1000,time.view,playing?fraction:0))endIntro();
      if(director.active)director.update(now);
      const s=opening?.isCrossing?opening:null,frac=(playing||s)?fraction:0;
      if(scene.in3d&&scene.shore?.error){activateLens(false);message('Graphics device reset. Continuing in overhead view.')}
      if(scene.in3d&&scene.shore&&!scene.shore.error){
        try{scene.shore.draw(scene,time.view,frac,s||(director.active?director:null))}
        catch(err){console.error(err);activateLens(false);scene.draw(time.view,frac)}
      }else scene.draw(time.view,frac);
      if(s)s.overlay(scene.c,scene);
      if(!opening&&!director.active&&!scene.quiet)patchOverlay(scene,time.view);
      if(voices.volume){
        if(!opening&&!director.active&&playing&&rate<=1)voices.observe(scene,time.view,now*.001,sound);
        else if(voices.world)voices.reset();
      }
      renderNow=false;lastPaint=now;
    }
    if(now-lastUI>=270){update();lastUI=now}
  }
  requestAnimationFrame(frame);
}
// Minimized windows can stop receiving animation frames. Save the same live
// engine whether a second instance is playing back a scene or not.
setInterval(()=>{if(booted&&performance.now()-lastClock>180)pump(performance.now())},245);
function dbOpen(){
  return new Promise((resolve,reject)=>{
    const req=indexedDB.open('LumenlifeLandfall3',1);
    req.onupgradeneeded=()=>req.result.createObjectStore('store');
    req.onerror=()=>reject(req.error);req.onsuccess=()=>resolve(req.result);
  });
}
function readSlot(key){
  if(!db)return Promise.resolve(undefined);
  return new Promise((resolve,reject)=>{
    const request=db.transaction('store').objectStore('store').get(key);
    request.onsuccess=()=>resolve(request.result);request.onerror=()=>reject(request.error);
  });
}
function isOpal(id){return typeof id==='string'&&(id==='preview-opal'||id.startsWith('preview-opal-'))}
function isPreview(id){return isOpal(id)||id==='preview-sapphire'}
async function previewWorld(fresh,id){
  if(activeSlot===id)return time;
  if(db&&archive.some(a=>a.id===id)){
    const copy=await readSlot(id);
    if(copy)return Timeline.unpack(copy);
  }
  return fresh;
}
async function saveNow(always=false){
  if(!db||!time||(!always&&time.live.tick===lastSaveTick))return;
  const keep=time.live.tick;
  const pack=time.pack(time.live,true);
  const info={id:activeSlot,name:time.name,t:keep,seed:time.seed};
  // Profile the camera independently of the portable simulation. A temporary
  // film pose must never become the next live view.
  const prior=archive.find(a=>a.id===activeSlot);
  if(!opening&&scene.in3d&&!director.active){
    info.lens={id:scene.follow?scene.select:0,z:scene.z,x:scene.cx,y:scene.cy,
      tilt:scene.shore.tilt,azimuth:scene.shore.azimuth};
  }else if((opening||director.active)&&prior?.lens)info.lens=prior.lens;
  let count=0,visits=0;const expired=[];
  const list=[info,...archive.filter(a=>a.id!==activeSlot)].filter(entry=>{
    // Keep the two most recent Opal timelines and Sapphire outside the ten
    // observer worlds. Replaying an available crossing reuses the same slot.
    if(isOpal(entry.id)?++visits<=2:entry.id==='preview-sapphire'||++count<=10)return true;
    expired.push(entry);return false;
  });
  await new Promise((resolve,reject)=>{
    const tx=db.transaction('store','readwrite'),store=tx.objectStore('store');
    tx.oncomplete=resolve;tx.onerror=()=>reject(tx.error);tx.onabort=()=>reject(tx.error);
    store.put(pack,activeSlot);
    store.put(list,'recent');
    for(const a of expired)store.delete(a.id);
  });
  // Remove only portraits belonging to slots which actually expired.
  for(const a of expired)if(a.seed!==undefined){
    try{localStorage.removeItem('lumen-favourite:'+a.id+':'+a.seed)}catch{}
  }
  if(activeSlot===info.id){lastSaveTick=keep;archive=list;localWarning(false)}
}
window.lumenBeforeClose=async()=>{
  if(!time)return true;
  if(!db)return false;
  try{await saveNow(true);return true}catch{return false}
};
function autosave(){
  if(booted&&!migration)saveNow().catch(()=>localWarning());
}
setInterval(autosave,15000);
document.addEventListener('visibilitychange',()=>{if(document.hidden){voices.reset();autosave()}else renderNow=true});
window.addEventListener('pagehide',autosave);
async function install(next,id='',resume=true){
  if(migration)return;
  if(director.active)cinema(false);
  peakStop=null;tour.stop();cancelInfluence();discoveries?.reset();voices.reset();
  migration=true;
  try{
    if(time&&db)await saveNow(true);
    activateLens(false);
    const oldName=time?.name;
    const lens=id&&archive.find(item=>item.id===id)?.lens;
    activeSlot=id||'world-'+randomSeed().toString(16)+'-'+Date.now();
    lastSaveTick=-1;time=next;namingSeed=time.seed;fraction=0;
    const background=scene.seed===time.seed?null:time.seed===306&&sampleTexture?sampleTexture:prepareTexture(time.seed);
    if(time.seed===306)sampleTexture=null;
    // Set up the WebGL context under the launch veil, while a separate
    // worker builds the underwater texture. Both are reused on lens changes.
    if(!booted&&ensureShore(scene)){
      // If parallel shader compilation stalls, let the 2D world open anyway.
      await Promise.race([scene.shore.warm(time.view),new Promise(r=>setTimeout(r,2400))]);
    }
    if(scene.bg && scene.seed!==time.seed){
      $('loading').hidden=false;await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));
    }
    scene.changeSeed(time.seed,await background);scene.reset();scene.select=0;scene.highlight=-1;
    $('worldName').textContent=time.name;
    if(lens&&[lens.x,lens.y,lens.tilt,lens.azimuth,lens.z].every(Number.isFinite)&&activateLens(true,true)){
      scene.shore.tilt=lens.tilt;scene.shore.azimuth=lens.azimuth;
      scene.z=clamp(lens.z,1,12);scene.cx=lens.x;scene.cy=lens.y;scene.bound();
      if(lens.id&&time.view.get(lens.id)){scene.select=lens.id;scene.follow=true}
    }
    document.title='Lumenlife 3.0 · Landfall · '+time.name;
    hidePopup();panel.reset();if(scene.select)panel.inspect(scene.select);
    setRate(1);play(resume);renderNow=true;
    if(oldName)message('Opened '+time.name);
    if(db)await saveNow(true).catch(()=>localWarning());
    else localWarning();
  }finally{migration=false;if(booted)$('loading').hidden=true}
}
async function sendFile(filename,contents){
  if(window.lumenSaveAs)return await window.lumenSaveAs(filename,contents);
  const blob=typeof contents==='string'?new Blob([contents],{type:'application/json'}):contents;
  const url=URL.createObjectURL(blob),el=document.createElement('a');
  el.href=url;el.download=filename;document.body.appendChild(el);el.click();el.remove();
  setTimeout(()=>URL.revokeObjectURL(url),30000);return true;
}
function fileLabel(){return 'Lumenlife-'+time.name.replace(/[^A-Za-z0-9_-]+/g,'-')+'-'+fmtTime(time.view.tick).replaceAll(':','-')}
async function exportWorld(){
  hidePopup();
  try{
    const txt=JSON.stringify(time.pack(time.view));
    if(await sendFile(fileLabel()+'.lumen',txt))message('World saved with replay history');
  }catch{message('Could not export this world. Try a different location.')}
}
async function snapshot(){
  const name=fileLabel();
  const picture=await new Promise(resolve=>ocean.toBlob(resolve,'image/png'));
  try{if(picture&&await sendFile(name+'.png',picture))message('Habitat snapshot saved')}
  catch{message('Could not save this image.')}
}
$('file').onchange=async e=>{
  const f=e.target.files[0];if(!f)return;e.target.value='';
  try{
    if(f.size>4200000)throw Error('Not a supported save');
    const loaded=Timeline.unpack(JSON.parse(await f.text()));
    await install(loaded,'',false);
    message(loaded.upgraded?'Earlier world imported · Replay starts here':'World loaded and paused');
  }catch{message('This file is damaged or from a different version of Lumenlife.')}
};

const popup=$('popup'),modal=$('modal');
function hidePopup(){popup.hidden=true;pop=''}
function showPopup(name,anchor,html,place){
  pop=name;popup.innerHTML=html;popup.hidden=false;
  const rect=anchor.getBoundingClientRect();
  let x=rect.left,y=rect.bottom+10;
  if(place==='left'){x=rect.right+12;y=rect.bottom-popup.offsetHeight}
  if(place==='right')x=rect.right-popup.offsetWidth;
  popup.style.left=clamp(x,8,innerWidth-popup.offsetWidth-8)+'px';
  popup.style.top=clamp(y,8,innerHeight-popup.offsetHeight-8)+'px';
}
const escaped=t=>String(t).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
function menuButton(key,ico,label){return '<button data-task="'+key+'">'+icon(ico)+escaped(label)+'</button>'}
function worlds(){
  if(pop==='world'){hidePopup();return}
  const backTo=isPreview(activeSlot)?archive.find(a=>!isPreview(a.id)):null;
  const others=archive.filter(s=>s.id!==activeSlot&&s.id!==backTo?.id);
  let list=menuButton('landfall','star','Witness landfall').replace('<button','<button class="golden"')+menuButton('roam','eye','Roaming camera')+menuButton('tour','guide','Take a guided tour')+'<hr>'+menuButton('new','plus','New world')+menuButton('fork','fork','Branch from here')+
    menuButton('load','file','Open a saved file')+menuButton('export','save','Save this moment')+'<hr>'+menuButton('notes','book','Field notes')+menuButton('sapphire','orbit','Explore Sapphire')+menuButton('opening','play','Watch opening')+'<hr>';
  if(backTo)list=menuButton('home','clock','Return to '+backTo.name)+'<hr>'+list;
  if(isOpal(activeSlot))list+='<small>Opal Deep keeps its last two timelines separately. Use Save to keep a permanent copy.</small>';
  if(others.length)list+='<b>Recent worlds</b>'+others.map((a,i)=>menuButton('recent'+i,'clock',a.name+' · '+shortClock(a.t))).join('');
  list+='<small>'+(db?'Autosaves every 15 seconds. Your ten recent worlds and the example worlds stay here.':'Local storage is unavailable. Use Save before closing.')+'<br>Terrain seed '+time.seed+' · Epoch '+time.live.h[3]+'</small>';
  showPopup('world',$('worldButton'),list);
  popup.onclick=async e=>{
    const task=e.target.closest('button')?.dataset.task;if(!task)return;
    hidePopup();
    if(task==='home'&&backTo){
      try{await install(Timeline.unpack(await readSlot(backTo.id)),backTo.id,false)}
      catch{message('Could not reopen that world.')}
    }
    else if(task==='opening')startIntro();
    else if(task==='tour')tour.start();
    else if(task==='roam')roam();
    else if(task==='landfall')witnessLandfall();
    else if(task==='notes')notes();
    else if(task==='sapphire'){
      showModal('Explore Sapphire','<p>Visit a recorded world at 8 minutes 50 seconds. Its ocean has receded and the first Lumes have reached land. Open Field notes to replay encounters between the survivors.</p><p>Return visits continue your saved copy. Your current world stays in Recent worlds when local saves are available.</p><div class="actions"><button class="primary" id="visit">Open Sapphire</button></div>');
      $('visit').onclick=async()=>{
        beforeModal=false;modal.close();
        const t=new Timeline(101,'Sapphire');t.advance(530*HZ);
        try{await install(await previewWorld(t,'preview-sapphire'),'preview-sapphire',false);notes()}catch{message('Could not open Sapphire. Save your current world first.')}
      };
    }
    else if(task==='load')$('file').click();
    else if(task==='export')exportWorld();
    else if(task==='fork'||task==='new')createDialog(task==='fork');
    else if(task.startsWith('recent')){
      const a=others[Number(task.slice(6))];
      try{await install(Timeline.unpack(await readSlot(a.id)),a.id,false)}
      catch{message('Could not open that autosave.')}
    }
  };
}
const fields=[
  ['discoveries','star','Discovery notices'],['oceanLight','wave','Light through water · 2D'],['film','camera','Cinematic lens in 3D'],['fullDetail','layers','Fine reflections · up to 4K'],['trails','trail','Motion trails'],['bonds','bond','Social bonds'],['signals','pulse','Light signals'],
  ['afterglow','star','Signal afterglow · 2D'],['nutrients','orbit','Motes and pearls'],['rich','layers','Food growth map · 2D'],['names','text','Lume names']
];
function layers(refresh=false){
  if(pop==='layers'&&!refresh){hidePopup();return}
  showPopup('layers',$('layers'),'<b>Observation layers</b>'+fields.map(([key,ico,name])=>
    '<button data-layer="'+key+'" aria-pressed="'+(key==='discoveries'?discoveries?.enabled:scene[key])+'">'+icon(ico)+name+'<i>'+((key==='discoveries'?discoveries?.enabled:scene[key])?icon('check',15):'')+'</i></button>').join('')+
    '<hr><small>These overlays don’t change the world.</small>','left');
  popup.onclick=e=>{
    let k=e.target.closest('button')?.dataset.layer;
    if(k==='discoveries'&&discoveries){discoveries.enabled=!discoveries.enabled;layers(true);return}
    if(k==='oceanLight'&&(scene.noGL||scene.lightError||scene.shore?.software)){message('Water lighting requires hardware acceleration.');return}
    if(k==='fullDetail'){
      if(scene.noGL||scene.shore?.software){message('High detail requires a graphics processor.');return}
      try{localStorage.setItem('lumen-high-detail',scene.fullDetail?'0':'1')}catch{}
    }
    if(k==='film'&&(scene.noGL||scene.shore&&scenicSupportMissing())){message('The cinematic lens requires hardware acceleration.');return}
    if(k){scene[k]=!scene[k];if((k==='rich'||k==='afterglow')&&scene[k]&&scene.in3d)activateLens(false);
      layers(true);renderNow=true}
  };
}
function keepAudio(){
  if(!sound?.ctx)return;
  try{localStorage.setItem('lumen-listening',JSON.stringify({on:sound.on,volume:sound.volume,mode:sound.mode,voices:voices.volume}))}catch{}
}
function toggleAudio(){sound.set(!sound.on,sound.volume||.38);keepAudio()}
function audioMenu(refresh=false){
  if(pop==='sound'&&!refresh){hidePopup();return}
  showPopup('sound',$('sound'),menuButton('mute',sound.on?'speaker':'mute',sound.on?'Mute all sound':'Turn on sound')+
    '<input type="range" id="volume" min="0" max="100" value="'+Math.round(sound.volume*100)+'" aria-label="Master volume"><hr>'+
    '<button id="voiceToggle" aria-pressed="'+!!voices.volume+'">'+icon('pulse')+' Lume voices<i>'+(voices.volume?icon('check',16):'Off')+'</i></button>'+
    '<input type="range" id="voiceLevel" min="0" max="100" value="'+Math.round(voices.volume*100)+'" aria-label="Lume voice volume">'+
    '<small class="callNote">Hear light signals at ¼× or 1×. A ripple marks the caller.</small><hr>'+
    '<div class="nowPlaying"><b id="nowScore">'+escaped(sound.title)+'</b><small id="nowCredit">'+escaped(sound.credit)+'</small></div><hr>'+
    sound.choices.map(c=>'<button class="trackChoice" data-score="'+c.id+'" aria-pressed="'+(sound.mode===c.id)+'">'+icon(c.id==='auto'?'wave':'music',15)+escaped(c.label)+'</button>').join(''),'right');
  popup.onclick=e=>{const b=e.target.closest('button');if(!b)return;
    if(b.id==='voiceToggle'){voices.set(voices.volume?0:voices.level);keepAudio()}
    else if(b.dataset.score){sound.choose(b.dataset.score);keepAudio()}else toggleAudio();
    audioMenu(true)};
  $('voiceLevel').oninput=e=>{
    voices.set(+e.target.value/100);keepAudio();
    const btn=$('voiceToggle');
    btn.setAttribute('aria-pressed',String(!!voices.volume));
    btn.querySelector('i').innerHTML=voices.volume?icon('check',16):'Off';
  };
  $('volume').oninput=e=>{const v=Number(e.target.value);sound.set(v>0,v/100);keepAudio();
    popup.querySelector('button').innerHTML=icon(v?'speaker':'mute')+(v?'Mute all sound':'Turn on sound')};
}
let beforeModal=true;
function showModal(title,content){
  tour.stop();cancelInfluence();hidePopup();beforeModal=playing;play(false);
  modal.innerHTML='<button class="close" aria-label="Close">'+icon('close')+'</button><h2>'+title+'</h2>'+content;
  modal.querySelector('.close').onclick=()=>modal.close();
  modal.showModal();
}
modal.onclose=()=>{if(beforeModal)play(true)};
modal.onclick=e=>{const r=modal.getBoundingClientRect();if(e.target===modal&&(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom))modal.close()};
function createDialog(fork){
  const key=randomSeed(),name=fork?time.name.slice(0,23)+' II':worldName(key,archive);
  showModal(fork?'Branch from this moment':'Start a new world',
    '<form><p>'+(fork?'Begin at '+fmtTime(time.view.tick)+' with the same Lumes, relationships and learned connections. New random events will give this branch its own future.':'Thirty Lumes begin with different random brains. The shoreline will emerge as the water recedes.')+
    '</p><label>World name<input id="newName" maxlength="32" required></label>'+
    (fork?'':'<label>Seed<input id="seed" type="number" min="0" max="4294967295" step="1" value="'+key+'" required></label>')+
    '<p>'+(db?'Your current world will stay in recent worlds.':'Use Save first if you want to keep the current world.')+'</p>'+
    '<div class="actions"><button type="button" id="cancel">Cancel</button><button class="primary">'+(fork?'Start branch':'Create world')+'</button></div></form>');
  $('newName').value=name;$('newName').select();
  $('cancel').onclick=()=>modal.close();
  modal.querySelector('form').onsubmit=async e=>{
    e.preventDefault();
    const v=$('newName').value.trim().replace(/[^\p{L}\p{N} ._-]/gu,'')||name;
    const next=fork?time.fork(key,v):new Timeline(Number($('seed').value),v);
    beforeModal=false;modal.close();
    try{await install(next)}catch{message('Could not switch worlds. Save to a file first.')}
  };
}
function guide(){
  showModal('Field guide',`<div class="guideText">
  <div id="guideButtons"><button id="takeTour">Take the tour</button><button id="watchShore">Witness landfall</button></div>
  <p>Each living light is a <b>Lume</b>. Select one to see its family and how it learns. Choose <b>Follow</b> to travel with it, or double-click it for a closer look.</p>
  <div class="guideLines">${CLANS.map((name,i)=>'<span style="--tint:'+COLORS[i]+'"><i></i>'+name+'</span>').join('')}</div>
  <p>Each Lume has a first name and a lineage name. Colour shows which line it belongs to, and the shape of its body reflects its inherited traits.</p>
  <h3>What to watch</h3>
  <p>A pale <b>mote</b> feeds one Lume. A <b>pearl</b> is a cluster of three lights. It takes two Lumes to open one. A pink pulse marks energy taken and a mint pulse marks an exchange or a shared find. Open Layers to see signals, food growth and trust. Afterglow lingers in two colours, giving passing Lumes a trace to sense.</p>
  <p>Watch a pair meet again. Does either react differently? A green dashed line means one remembers a benefit. A red line means a loss. A single meeting cannot establish intent.</p>
  <h3>How learning works</h3>
  <p>Every Lume has 32 inputs, including one constant, and ten recurrent memory cells. It adjusts turn, thrust, energy exchange and light. Energy changes train a prediction of future rewards. When the result surprises it, a Lume adjusts the connections behind recent actions, including those that shape its memory.</p>
  <p>The Learning tab compares its inherited and current connections on exactly the same input. Used includes random exploration. Young Lumes can also copy the movements and light of nearby adults after an energy gain. Press <b>I</b> to replay recent decisions and try removing a sense in a copy of the brain.</p>
  <h3>Evolution and land</h3>
  <p>Adults with 99 energy can divide. Offspring inherit a mutated body and brain, including 52% of the parent’s learned memory changes and 68% of its learned output changes before mutation and limits. Large mutations can start a new colour branch if a colour is vacant. Each colour identifies a branch. Its members can learn different behaviours.</p>
  <p>The tide starts falling after three simulated minutes. When a Lume spends three consecutive seconds on shore, the first sustained crossing plays in 3D. Swimming appendages unfold into four, six or eight legs. Slope, body size and land affinity all affect movement. Land food is richer. If all life dies out, a new population appears three seconds later.</p>
  <p>After landfall a day lasts six simulated minutes. Night favours the growth of food in the shallows. A flash of light can reach farther in the dark.</p>
  <p>Press <kbd>C</kbd> for a roaming camera that travels from one Lume to the next. Press it again to return to the controls. Open <b>Field notes → World history</b> for illustrated records that outlast the replay.</p>
  <p>Press <kbd>D</kbd> to switch between overhead and 3D views. In 3D, select a Lume and press Follow. Drag to pan, use <kbd>Q</kbd> and <kbd>E</kbd> to orbit. Use the overhead view to examine food growth and afterglow.</p>
  <h3>Your influence</h3>
  <p>Press <kbd>G</kbd> and choose a patch to feed, shelter or blight. You have three charges. One returns every 28 simulated seconds. You can only change a live world, or branch from a past moment.</p>
  <h3>Replay a discovery</h3>
  <p>Open <b>Field notes</b> to find related encounters. Select an event or drag the timeline to revisit the last five simulated minutes. Live time waits during replay. Press Live to rejoin it. Save keeps the moment on screen. <b>Branch from here</b> keeps what the Lumes have learned and gives them a new future. The same seed reproduces a fresh run in this version.</p>
  <h3>Shortcuts</h3>
  <ul><li><kbd>Space</kbd> Pause or play · <kbd>←</kbd> <kbd>→</kbd> Move ten seconds</li>
  <li><kbd>1</kbd> to <kbd>5</kbd> Change speed · <kbd>0</kbd> Fit world</li>
  <li><kbd>N</kbd> Field notes · <kbd>B</kbd> Sidebar · <kbd>L</kbd> Layers · <kbd>H</kbd> Hide interface</li>
  <li><kbd>F</kbd> Full screen · <kbd>M</kbd> Sound · <kbd>Ctrl S</kbd> Save</li></ul>
  <p>The music follows the world. Satie accompanies stillness, Bach follows growth, Beethoven marks danger and Debussy accompanies landfall. The waveform menu lets you choose a piece. All four scores are electronic adaptations of historical editions.</p>
  <p>Turn on Lume voices to hear some of the visible creatures’ light signals at ¼× or 1×. Nearby calls can follow one another. Their meaning is unknown.</p></div>`);
  $('takeTour').onclick=()=>{modal.close();setTimeout(()=>tour.start(),60)};
  $('watchShore').onclick=()=>witnessLandfall();
}

function full(){
  if(window.chrome?.webview?.postMessage){window.chrome.webview.postMessage('fullscreen');return}
  if(document.fullscreenElement)document.exitFullscreen();
  else document.documentElement.requestFullscreen().catch(()=>message('Full screen is unavailable.'));
}
function fullState(on){$('full').innerHTML=icon(on?'shrink':'full');$('full').title=on?'Exit full screen':'Full screen  ·  F'}
window.addEventListener('lumenfullscreen',e=>fullState(e.detail));
document.addEventListener('fullscreenchange',()=>fullState(!!document.fullscreenElement));
let drag=null,pressed=null,pinch=null,lastTap=null,revealTimer=null;
const touches=new Map();
function hideTip(){if(!scene.hover&&$('tip').hidden)return;scene.hover=0;$('tip').hidden=true;ocean.classList.remove('over');renderNow=true}
ocean.addEventListener('pointerdown',e=>{
  if(e.button!==0)return;
  if(director.active){cinema(false);return}
  clearTimeout(revealTimer);hideTip();hidePopup();ocean.setPointerCapture(e.pointerId);
  touches.set(e.pointerId,[e.clientX,e.clientY]);
  if(touches.size>1){
    const [a,b]=touches.values();pinch={dist:Math.hypot(a[0]-b[0],a[1]-b[1]),z:scene.z};
    drag=null;pressed=null;return;
  }
  const p=scene.pick(e.clientX,e.clientY);pressed=p?p.a.id:0;
  drag={x:e.clientX,y:e.clientY,cx:scene.cx,cy:scene.cy,moved:false,
    az:scene.shore?.azimuth||0,tilt:scene.shore?.tilt||.68,rotate:e.shiftKey&&scene.in3d};
});
ocean.addEventListener('pointermove',e=>{
  const {clientX:x,clientY:y}=e;
  if(touches.has(e.pointerId))touches.set(e.pointerId,[x,y]);
  if(pinch&&touches.size>1){
    const [a,b]=touches.values();
    zoom(pinch.z*Math.hypot(a[0]-b[0],a[1]-b[1])/(pinch.dist*scene.z||1),(a[0]+b[0])/2,(a[1]+b[1])/2);
    return;
  }
  if(drag){
    if(Math.hypot(x-drag.x,y-drag.y)>4){
      drag.moved=true;scene.follow=false;hintDone();ocean.classList.add('drag');
      if(scene.in3d){
        if(drag.rotate){
          scene.shore.azimuth=drag.az+(x-drag.x)*.006;
          scene.shore.tilt=clamp(drag.tilt+(y-drag.y)*.006,.35,1.42);
          scene.z=Math.max(1.1,scene.z);renderNow=true;return;
        }
        const step=1.55/(scene.sc*scene.z**1.32),dx=(x-drag.x)*step,dy=(y-drag.y)*step*1.8;
        const nx=Math.cos(drag.az),nz=Math.sin(drag.az);
        scene.cx=drag.cx-dx*nx-dy*nz;scene.cy=drag.cy+dx*nz-dy*nx;
      }else{
        scene.cx=drag.cx-(x-drag.x)/(scene.sx*scene.z);
        scene.cy=drag.cy-(y-drag.y)/(scene.sy*scene.z);
      }scene.bound();renderNow=true;
    }
    return;
  }
  if(root.classList.contains('cinema'))return;
  if(brush){brushPoint=patchPosition(x,y);renderNow=true;hideTip();return}
  const p=scene.pick(x,y);
  if(!p||e.pointerType==='touch'){hideTip();return}
  scene.hover=p.a.id;ocean.classList.add('over');
  const tip=$('tip');tip.hidden=false;
  tip.innerHTML='<b style="color:'+p.a.colour+'">'+p.a.fullName+'</b> · Gen '+p.a.n[3]+'<br><small>Energy '+Math.ceil(p.a.f[20])+' · '+p.a.n[5]+' offspring</small>';
  tip.style.left=Math.min(x+16,innerWidth-tip.offsetWidth-10)+'px';
  tip.style.top=Math.max(10,y-tip.offsetHeight-10)+'px';renderNow=true;
});
ocean.addEventListener('pointerup',e=>{
  touches.delete(e.pointerId);
  if(!pinch&&drag&&!drag.moved){
    const now=performance.now(),x=e.clientX,y=e.clientY;
    const twice=lastTap&&now-lastTap.now<415&&Math.hypot(x-lastTap.x,y-lastTap.y)<12;
    if(brush){stampPatch(x,y);lastTap=null}
    else if(root.classList.contains('cinema')){cinema(false);lastTap=null}
    else if(twice){
      const id=lastTap.id||pressed;
      if(id&&time.view.get(id)){select(id);if(!scene.follow)follow(id)}
      else zoom(1.85,x,y);
      lastTap=null;
    }else{
      if(pressed&&root.classList.contains('closed')&&x>innerWidth-370){
        const id=pressed;
        scene.select=id;renderNow=true;
        revealTimer=setTimeout(()=>{if(scene.select===id)select(id)},405);
      }else if(pressed||scene.select)select(pressed||0);
      else if(mobile())panelVisible(false);
      lastTap={now,x,y,id:pressed};
    }
    hintDone();
  }
  drag=null;pressed=null;if(!touches.size)pinch=null;ocean.classList.remove('drag');
});
ocean.addEventListener('pointercancel',()=>{touches.clear();drag=null;pinch=null;ocean.classList.remove('drag')});
ocean.addEventListener('pointerleave',hideTip);
ocean.addEventListener('wheel',e=>{
  e.preventDefault();hideTip();
  if(director.active)cinema(false);
  zoom(Math.exp(-clamp(e.deltaY*(e.deltaMode===1?16:1),-250,250)*.0018),e.clientX,e.clientY);
},{passive:false});
function notes(){
  hidePopup();openNotes(time,{replay:e=>{beforeModal=false;modal.close();replay(e)}});
}
$('skip').onclick=endIntro;
let enablingSound=false;
$('introMusic').onpointerdown=()=>{enablingSound=sound.on&&sound.ctx?.state==='suspended'};
$('introMusic').onclick=()=>{if(!enablingSound&&!$('introMusic').textContent)toggleAudio();else{sound.set(true,sound.volume||.38);keepAudio()}opening?.soundIcon();enablingSound=false};
$('notes').onclick=notes;
$('placement').onclick=cancelInfluence;$('influence').onclick=openInfluence;
function lensFlip(){
  tour.stop();cancelInfluence();hidePopup();
  if(activateLens(!scene.in3d)&&scene.in3d){$('tilt').textContent='Lower camera';hintDone();message('3D view · Select a Lume to follow. Shift-drag to orbit.')}
  update(true);
}
function spinLens(dir){
  if(!scene.in3d)return;
  scene.shore.azimuth+=dir*.32;renderNow=true;
}
$('roam').onclick=roam;
$('lens').onclick=lensFlip;$('turnLeft').onclick=()=>spinLens(-1);$('turnRight').onclick=()=>spinLens(1);
$('tilt').onclick=()=>{
  const l=scene.shore;if(!l)return;
  if(l.tilt>.51){l.tilt=.40;scene.z=Math.max(scene.z,2);$('tilt').textContent='Raise camera'}
  else{l.tilt=1.22;$('tilt').textContent='Lower camera'}
  renderNow=true;update();
};
$('showPanel').onclick=()=>panelVisible(true);
$('cinema').onclick=()=>cinema(true);
$('exitCinema').onclick=()=>cinema(false);
$('save').onclick=exportWorld;$('photo').onclick=snapshot;
$('worldButton').onclick=worlds;
$('guide').onclick=guide;$('full').onclick=full;
$('sound').onclick=()=>audioMenu();$('layers').onclick=()=>layers();
$('back').onclick=()=>jump(-10);$('forward').onclick=()=>jump(10);
$('live').onclick=goLive;$('toggle').onclick=()=>play(!playing);
$('fit').onclick=()=>zoom(0);$('zoomOut').onclick=()=>zoom(1/1.45);$('zoomIn').onclick=()=>zoom(1.45);
document.querySelectorAll('[data-rate]').forEach(b=>b.onclick=()=>{setRate(Number(b.dataset.rate));play(true)});
$('seek').onpointerdown=()=>{if(playing)play(false)};
$('seek').oninput=e=>{if(playing)play(false);seek(Number(e.target.value))};
$('seek').onpointermove=e=>{
  const r=e.target.getBoundingClientRect(),u=clamp((e.clientX-r.left)/r.width,0,1);
  const node=$('seekTip');node.hidden=false;node.style.left=(u*100)+'%';
  node.textContent=fmtTime(lerp(time.first,time.live.tick,u));
};
$('seek').onpointerleave=()=>$('seekTip').hidden=true;
document.addEventListener('pointerdown',e=>{
  if(!e.target.closest('#popup,#layers,#sound,#worldButton,#influence'))hidePopup();
});
document.addEventListener('pointermove',e=>{if(!e.target.closest('#exitCinema'))peek()});
window.addEventListener('resize',()=>{resize();hidePopup()});
window.addEventListener('keydown',e=>{
  if(!booted||modal.open||staging||migration)return;
  let key=e.key.toLowerCase();
  if(opening){
    if(['escape',' ','enter'].includes(key)){e.preventDefault();endIntro()}
    if(key==='m'){toggleAudio();opening.soundIcon()}
    if(key==='f')full();
    return;
  }
  if(director.active&&!['c','m','h','f','1','2','3','4','5',' '].includes(key)){cinema(false);if(key==='escape')return}
  if(key==='escape'){
    if(brush)cancelInfluence();else if(tour.active)tour.stop();else if(pop)hidePopup();else if(root.classList.contains('cinema'))cinema(false);
    else if(scene.select)select(0);else if(scene.z!==1)zoom(0);else if(mobile())panelVisible(false);
    return;
  }
  if(e.ctrlKey||e.metaKey){
    if(key==='s'){e.preventDefault();exportWorld()}
    if(key==='o'){e.preventDefault();$('file').click()}
    return;
  }
  if(e.target.tagName==='SELECT'||e.target.tagName==='INPUT'&&e.target.type!=='range')return;
  if(e.target.type==='range'&&['arrowup','arrowdown','arrowright','arrowleft','home','end','pageup','pagedown'].includes(key))return;
  if(e.altKey)return;
  const keys={' ':()=>play(!playing),'arrowleft':()=>jump(-10),'arrowright':()=>jump(10),end:goLive,
    c:roam,h:()=>cinema(!root.classList.contains('cinema')),l:()=>layers(),m:toggleAudio,
    i:()=>{const a=time.view.get(scene.select)||time.view.life.reduce((best,b)=>(b.mind?.stats[0]||0)>(best?.mind?.stats[0]||0)?b:best,null);if(a)mindView(a.id);else message('Wait for a Lume to make a decision.')},n:notes,f:full,g:openInfluence,d:lensFlip,q:()=>spinLens(-1),e:()=>spinLens(1),'?':guide,'+':()=>zoom(1.4),'=':()=>zoom(1.4),'-':()=>zoom(1/1.4),'0':()=>zoom(0),
    b:()=>panelVisible(root.classList.contains('closed'))};
  if(keys[key]){e.preventDefault();keys[key]()}
  if(/^[1-5]$/.test(key)){setRate([.25,1,3,10,30][Number(key)-1]);play(true)}
});
let firstLesson=true,sampleTexture=null;
function showWelcome(hero=0){
  firstLesson=false;hintDone();
  try{localStorage.setItem('lumen-first-steps','seen')}catch{}
  const chosen=time.view.get(hero);
  const examples=CLANS.map((name,i)=>chosen&&i===chosen.clan?chosen:time.view.life.find(a=>a.clan===i));
  showModal('Meet the Lumes',`<div class="guideText">
    <div class="firstSpecimens">${CLANS.map((name,i)=>'<span style="--tint:'+COLORS[i]+'"><canvas aria-hidden="true" width="195" height="152"></canvas>'+name+'</span>').join('')}</div>
    <p>${chosen?'<b style="color:'+chosen.colour+'">'+chosen.fullName+'</b> is the Lume you just saw. ':''}Each Lume has its own <b>neural network</b>. It tries a movement and learns from the energy it gains or loses. That’s <b>reinforcement learning</b>.</p>
    <p>Lumes can turn, move, trade energy and flash signals. They learn how to use those abilities for themselves.</p>
    <p>Press <b>I</b> to look inside a Lume’s brain. Its memories change with experience, and its offspring inherit some of what it learns.</p>
    <p>The tide starts falling at <b>03:00</b>. Stay for your world’s first steps on land, or watch another world make the crossing now.</p>
    <div class="actions welcomeActions"><button id="wander">Just watch</button><button id="firstShore">Witness landfall</button><button class="primary" id="firstTour">Show me how</button></div></div>`);
  if(chosen){
    const right=chosen.x/W*scene.fieldW>scene.w-616;
    modal.querySelector('.guideText').classList.add('introGuide',right?'onLeft':'onRight');
    scene.select=hero;renderNow=true;$('firstTour').focus({preventScroll:true});
  }
  const canvases=Array.from(modal.querySelectorAll('.firstSpecimens canvas')),animate=!matchMedia('(prefers-reduced-motion: reduce)').matches;
  let drawn=-1000;
  function specimens(ms){
    if(!modal.open||!canvases[0]?.isConnected)return;
    if(ms-drawn>50){
      drawn=ms;
      canvases.forEach((cv,i)=>{
        const c=cv.getContext('2d'),a=examples[i];
        c.clearRect(0,0,cv.width,cv.height);
        if(a)drawPortrait(c,a,34+7*a.g[2],(time.view.tick/HZ+ms/1000));
        else glow(c,halos[i],cv.width*.5,cv.height*.5,71,.8);
      });
    }
    if(animate)requestAnimationFrame(specimens);
  }
  specimens(0);
  // Prepare the optional preview while its invitation is on screen.
  if(scene.seed!==306&&!sampleTexture){
    const candidate=sampleTexture=prepareTexture(306);
    setTimeout(()=>{if(candidate===sampleTexture){
      sampleTexture=null;candidate.then(image=>image?.close?.());
    }},75000);
  }
  $('wander').onclick=()=>{scene.select=0;renderNow=true;modal.close()};
  $('firstTour').onclick=()=>{modal.close();setTimeout(()=>tour.start(hero),75)};
  modal.addEventListener('close',()=>{if(scene.select===hero){scene.select=0;renderNow=true}},{once:true});
  $('firstShore').onclick=()=>witnessLandfall();
}
async function boot(){
  panelVisible(!mobile());resize();
  let restored=null,slot='';
  try{db=await dbOpen();archive=await readSlot('recent')||[]}catch{db=null;message('Local autosave unavailable. Use Save before closing.')}
  if(archive.length){
    try{slot=archive[0].id;restored=Timeline.unpack(await readSlot(slot))}
    catch{slot='';message('Could not open the previous autosave. Starting fresh.')}
  }
  try{firstLesson=!localStorage.getItem('lumen-first-steps')}catch{firstLesson=!restored}
  const world=restored||new Timeline(randomSeed(),'Aurelia');
  if(!restored)world.advance(6*HZ);
  await install(world,slot);
  sound=new Soundscape();
  try{
    const opt=JSON.parse(localStorage.getItem('lumen-listening'));
    if(sound.ctx&&opt&&typeof opt.on==='boolean'&&Number.isFinite(opt.volume)){
      sound.set(opt.on,opt.volume);
      if(Number.isFinite(opt.voices))voices.set(opt.voices);
      if(opt.mode!=='auto')sound.choose(opt.mode);
    }
  }catch{}
  booted=true;lastClock=performance.now();
  if(!restored&&!matchMedia('(prefers-reduced-motion: reduce)').matches)startIntro();
  frame();
  $('loading').hidden=true;
  if(!opening&&firstLesson)showWelcome();
  else if(restored)hintDone();else if(!opening)setTimeout(hintDone,16000);
}
boot().catch(err=>{console.error(err);$('loading').querySelector('small').textContent='Could not launch Lumenlife. '+err.message});
