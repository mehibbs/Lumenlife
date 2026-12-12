const root=$('universe'),ocean=$('ocean'),scene=new Scene(ocean);
const mobile=()=>innerWidth<=1020;
const randomSeed=()=>crypto.getRandomValues(new Uint32Array(1))[0];
let opening=null;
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
function cinema(on){
  root.classList.toggle('cinema',on);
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
  rate=x;document.querySelectorAll('[data-rate]').forEach(b=>{
    b.classList.toggle('active',Number(b.dataset.rate)===rate);
    b.setAttribute('aria-pressed',Number(b.dataset.rate)===rate?'true':'false');
  });
}
function play(on){
  playing=on;lastClock=performance.now();
  $('toggle').innerHTML=icon(on?'pause':'play');
  $('toggle').title=(on?'Pause':'Play')+'  ·  Space';
  $('toggle').setAttribute('aria-label',on?'Pause':'Play');
  update(true);
}
function seek(tick){
  fraction=0;time.seek(tick);renderNow=true;
  update(true);
}
function replay(e){
  if(e.t<time.first){message('That moment is outside the five-minute replay window.');return}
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
  if(t>time.live.tick && !time.isPast){time.advance(Math.round(dt*HZ));fraction=0;update(true);renderNow=true}
  else seek(t);
}
function goLive(){seek(time.live.tick);play(true)}
function zoom(factor,x,y){
  if(factor===0)scene.reset();else scene.zoom(scene.z*factor,x,y);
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
  $('age').textContent=fmtTime(w.tick);
  $('gen').textContent='Gen '+w.h[10];
  $('phase').textContent=w.api.level()===151&&w.h[12]?'Archipelago':w.h[12]?'First shores':w.tick>180*HZ?'Falling tide':'Open water';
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
    for(const e of time.log)if(e.t>=first&&[9,10,11,13].includes(e.type))
      dots+='<i style="left:'+((e.t-first)/(last-first||1)*100)+'%"></i>';
    $('ticks').innerHTML=dots;
  }
  if(!root.classList.contains('closed')&&!root.classList.contains('cinema'))panel.update(time,scene,force);
}
function pump(now){
  if(!booted||migration)return;
  const dt=clamp((now-lastClock)/1000,0,5);lastClock=now;
  if(playing){
    fraction+=dt*rate*HZ;
    const n=Math.floor(fraction);
    if(n>0){
      const wasReplay=time.isPast;
      time.advance(n);fraction-=n;
      if(wasReplay&&!time.isPast)message('Back to live');
    }
  }
}
function startIntro(){
  if(opening||!time.view.count)return;
  if(root.classList.contains('cinema'))cinema(false);
  opening=new Genesis(scene,time.view);renderNow=true;
}
function endIntro(){
  if(!opening)return;
  opening.finish();opening=null;
  setTimeout(hintDone,12500);
}
function frame(){
  const now=performance.now();pump(now);
  if(booted&&!document.hidden){
    if(renderNow||(playing||opening)&&now-lastPaint>13){
      if(opening&&!opening.shot((now-opening.start)/1000,time.view,playing?fraction:0))endIntro();
      scene.draw(time.view,playing?fraction:0);renderNow=false;lastPaint=now;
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
    const req=indexedDB.open('LumenlifeWorlds',1);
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
async function saveNow(always=false){
  if(!db||!time||(!always&&time.live.tick===lastSaveTick))return;
  const keep=time.live.tick;
  const pack=time.pack(time.live,true);
  const info={id:activeSlot,name:time.name,t:keep};
  const list=[info,...archive.filter(a=>a.id!==activeSlot)];
  const expired=list.splice(10);
  await new Promise((resolve,reject)=>{
    const tx=db.transaction('store','readwrite'),store=tx.objectStore('store');
    tx.oncomplete=resolve;tx.onerror=()=>reject(tx.error);tx.onabort=()=>reject(tx.error);
    store.put(pack,activeSlot);
    store.put(list,'recent');
    for(const a of expired)store.delete(a.id);
  });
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
document.addEventListener('visibilitychange',()=>{if(document.hidden)autosave();else renderNow=true});
window.addEventListener('pagehide',autosave);
async function install(next,id='',resume=true){
  if(migration)return;
  migration=true;
  try{
    if(time&&db)await saveNow(true);
    const oldName=time?.name;
    activeSlot=id||'world-'+randomSeed().toString(16)+'-'+Date.now();
    lastSaveTick=-1;time=next;namingSeed=time.seed;fraction=0;
    if(scene.bg && scene.seed!==time.seed){
      $('loading').hidden=false;await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));
    }
    scene.changeSeed(time.seed);scene.reset();scene.select=0;scene.highlight=-1;
    $('worldName').textContent=time.name;
    document.title='Lumenlife · '+time.name;
    hidePopup();panel.reset();setRate(1);play(resume);renderNow=true;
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
    if(f.size>2400000)throw Error('Not a supported save');
    await install(Timeline.unpack(JSON.parse(await f.text())),'',false);
    message('World loaded and paused');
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
  const others=archive.filter(s=>s.id!==activeSlot);
  let list=menuButton('new','plus','New world')+menuButton('fork','fork','Branch from here')+
    menuButton('load','file','Open a saved file')+menuButton('export','save','Save this moment')+'<hr>'+menuButton('notes','book','Field notes')+menuButton('sapphire','orbit','Explore Sapphire')+menuButton('opening','play','Watch opening')+'<hr>';
  if(others.length)list+='<b>Recent worlds</b>'+others.map((a,i)=>menuButton('recent'+i,'clock',a.name+' · '+shortClock(a.t))).join('');
  list+='<small>'+(db?'Autosaves locally every 15 seconds. The ten most recent worlds stay here.':'Local storage is unavailable. Use Save before closing.')+'<br>Terrain seed '+time.seed+' · Epoch '+time.live.h[3]+'</small>';
  showPopup('world',$('worldButton'),list);
  popup.onclick=async e=>{
    const task=e.target.closest('button')?.dataset.task;if(!task)return;
    hidePopup();
    if(task==='opening')startIntro();
    else if(task==='notes')notes();
    else if(task==='sapphire'){
      showModal('Explore Sapphire','<p>Visit a recorded world at 8 minutes 50 seconds. Its ocean has receded and the first Lumes have reached land. Open Field notes to follow a youngster who became a mentor.</p><p>Each visit opens a fresh copy. Your current world stays in Recent worlds when local saves are available.</p><div class="actions"><button class="primary" id="visit">Open Sapphire</button></div>');
      $('visit').onclick=async()=>{
        beforeModal=false;modal.close();
        const t=new Timeline(304,'Sapphire');t.advance(530*HZ);
        try{await install(t,'',false);notes()}catch{message('Could not open Sapphire. Save your current world first.')}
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
  ['trails','trail','Motion trails'],['bonds','bond','Social bonds'],['signals','pulse','Light signals'],
  ['afterglow','star','Signal afterglow'],['nutrients','orbit','Motes and pearls'],['rich','layers','Food growth map'],['names','text','Lume names']
];
function layers(refresh=false){
  if(pop==='layers'&&!refresh){hidePopup();return}
  showPopup('layers',$('layers'),'<b>Observation layers</b>'+fields.map(([key,ico,name])=>
    '<button data-layer="'+key+'" aria-pressed="'+scene[key]+'">'+icon(ico)+name+'<i>'+(scene[key]?icon('check',15):'')+'</i></button>').join('')+
    '<hr><small>These overlays don’t change the world.</small>','left');
  popup.onclick=e=>{
    let k=e.target.closest('button')?.dataset.layer;
    if(k){scene[k]=!scene[k];layers(true);renderNow=true}
  };
}
function audioMenu(refresh=false){
  if(pop==='sound'&&!refresh){hidePopup();return}
  showPopup('sound',$('sound'),menuButton('mute',sound.on?'speaker':'mute',sound.on?'Mute soundtrack':'Turn on soundtrack')+
    '<input type="range" id="volume" min="0" max="100" value="'+Math.round(sound.volume*100)+'" aria-label="Music volume"><hr>'+
    '<b>Gymnopédie No. 1</b><small>Erik Satie, 1888<br>Slow electronic rendering of the opening 16 bars.</small>','right');
  popup.onclick=e=>{if(e.target.closest('button')){sound.set(!sound.on,sound.volume||.38);audioMenu(true)}};
  $('volume').oninput=e=>{const v=Number(e.target.value);sound.set(v>0,v/100);
    popup.querySelector('button').innerHTML=icon(v?'speaker':'mute')+(v?'Mute soundtrack':'Turn on soundtrack')};
}
let beforeModal=true;
function showModal(title,content){
  hidePopup();beforeModal=playing;play(false);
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
  <p>Each living light is a <b>Lume</b>. Select one to see its family and how it learns. Choose <b>Follow</b> to travel with it, or double-click it for a closer look.</p>
  <div class="guideLines">${CLANS.map((name,i)=>'<span style="--tint:'+COLORS[i]+'"><i></i>'+name+'</span>').join('')}</div>
  <p>Each Lume has a first name and a lineage name. Colour shows which line it belongs to, and the shape of its body reflects its inherited traits.</p>
  <h3>What to watch</h3>
  <p>A pale <b>mote</b> feeds one Lume. A <b>pearl</b> is a cluster of three lights. It takes two Lumes to open one. A pink pulse marks energy taken and a mint pulse marks an exchange or a shared find. Open Layers to see signals, food growth and trust. Afterglow lingers in two colours, giving passing Lumes a trace to sense.</p>
  <p>Watch a pair meet again. Does either react differently? A green dashed line means one remembers a benefit. A red line means a loss. A single meeting cannot establish intent.</p>
  <h3>How learning works</h3>
  <p>Every brain takes 32 local measurements and keeps ten recurrent memory values. It adjusts turn, thrust, energy exchange and light. Energy changes train a prediction of future rewards. When the result surprises it, a Lume adjusts the weights behind recent movements.</p>
  <p>The Learning tab compares its inherited and current connections on exactly the same input. Used includes random exploration. Young Lumes can also copy the movements and light of nearby adults after an energy gain.</p>
  <h3>Evolution and land</h3>
  <p>Adults with 99 energy can divide. Offspring inherit a mutated body and brain, including roughly two thirds of the parent’s learned weight changes. Large mutations can start a new colour branch if a colour is vacant. Each colour identifies a branch. Its members can learn different behaviours.</p>
  <p>The tide starts falling after three simulated minutes. Land slows some bodies more than others, and its food is richer. If all life dies out, a new population appears three seconds later.</p>
  <h3>Replay a discovery</h3>
  <p>Open <b>Field notes</b> to find related encounters. Select an event or drag the timeline to revisit the last five simulated minutes. Live time waits during replay. Press Live to rejoin it. Save keeps the moment on screen. <b>Branch from here</b> keeps what the Lumes have learned and gives them a new future. The same seed reproduces a fresh run in this version.</p>
  <h3>Shortcuts</h3>
  <ul><li><kbd>Space</kbd> Pause or play · <kbd>←</kbd> <kbd>→</kbd> Move ten seconds</li>
  <li><kbd>1</kbd> to <kbd>5</kbd> Change speed · <kbd>0</kbd> Fit world</li>
  <li><kbd>N</kbd> Field notes · <kbd>B</kbd> Sidebar · <kbd>L</kbd> Layers · <kbd>H</kbd> Hide interface</li>
  <li><kbd>F</kbd> Full screen · <kbd>M</kbd> Sound · <kbd>Ctrl S</kbd> Save</li></ul>
  <p>Soundtrack adapted from Erik Satie’s Gymnopédie No. 1, 1888, bars 1–16. Rendered locally with synthesis and stereo reverb.</p></div>`);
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
  clearTimeout(revealTimer);hideTip();hidePopup();ocean.setPointerCapture(e.pointerId);
  touches.set(e.pointerId,[e.clientX,e.clientY]);
  if(touches.size>1){
    const [a,b]=touches.values();pinch={dist:Math.hypot(a[0]-b[0],a[1]-b[1]),z:scene.z};
    drag=null;pressed=null;return;
  }
  const p=scene.pick(e.clientX,e.clientY);pressed=p?p.a.id:0;
  drag={x:e.clientX,y:e.clientY,cx:scene.cx,cy:scene.cy,moved:false};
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
      scene.cx=drag.cx-(x-drag.x)/(scene.sx*scene.z);
      scene.cy=drag.cy-(y-drag.y)/(scene.sy*scene.z);scene.bound();renderNow=true;
    }
    return;
  }
  if(root.classList.contains('cinema'))return;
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
    if(root.classList.contains('cinema')){cinema(false);lastTap=null}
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
  zoom(Math.exp(-clamp(e.deltaY*(e.deltaMode===1?16:1),-250,250)*.0018),e.clientX,e.clientY);
},{passive:false});
function notes(){
  hidePopup();openNotes(time,{replay:e=>{beforeModal=false;modal.close();replay(e)}});
}
$('skip').onclick=endIntro;
let enablingSound=false;
$('introMusic').onpointerdown=()=>{enablingSound=sound.on&&sound.ctx?.state==='suspended'};
$('introMusic').onclick=()=>{if(!enablingSound&&!$('introMusic').textContent)sound.set(!sound.on,sound.volume||.38);else sound.set(true);opening?.soundIcon();enablingSound=false};
$('notes').onclick=notes;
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
  if(!e.target.closest('#popup,#layers,#sound,#worldButton'))hidePopup();
});
document.addEventListener('pointermove',e=>{if(!e.target.closest('#exitCinema'))peek()});
window.addEventListener('resize',()=>{resize();hidePopup()});
window.addEventListener('keydown',e=>{
  if(!booted||modal.open)return;
  let key=e.key.toLowerCase();
  if(opening){
    if(['escape',' ','enter'].includes(key)){e.preventDefault();endIntro()}
    if(key==='m'){sound.set(!sound.on,sound.volume||.38);opening.soundIcon()}
    if(key==='f')full();
    return;
  }
  if(key==='escape'){
    if(pop)hidePopup();else if(root.classList.contains('cinema'))cinema(false);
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
    h:()=>cinema(!root.classList.contains('cinema')),l:()=>layers(),m:()=>sound.set(!sound.on,sound.volume||.38),
    n:notes,f:full,'?':guide,'+':()=>zoom(1.4),'=':()=>zoom(1.4),'-':()=>zoom(1/1.4),'0':()=>zoom(0),
    b:()=>panelVisible(root.classList.contains('closed'))};
  if(keys[key]){e.preventDefault();keys[key]()}
  if(/^[1-5]$/.test(key)){setRate([.25,1,3,10,30][Number(key)-1]);play(true)}
});
async function boot(){
  panelVisible(!mobile());resize();
  sound=new Soundscape();
  let restored=null,slot='';
  try{db=await dbOpen();archive=await readSlot('recent')||[]}catch{db=null;message('Local autosave unavailable. Use Save before closing.')}
  if(archive.length){
    try{slot=archive[0].id;restored=Timeline.unpack(await readSlot(slot))}
    catch{slot='';message('Could not open the previous autosave. Starting fresh.')}
  }
  const world=restored||new Timeline(randomSeed(),'Aurelia');
  if(!restored)world.advance(6*HZ);
  await install(world,slot);
  booted=true;lastClock=performance.now();
  if(!matchMedia('(prefers-reduced-motion: reduce)').matches)startIntro();
  frame();
  $('loading').hidden=true;
  if(restored)hintDone();else if(!opening)setTimeout(hintDone,16000);
}
boot().catch(err=>{console.error(err);$('loading').querySelector('small').textContent='Could not launch Lumenlife. '+err.message});
