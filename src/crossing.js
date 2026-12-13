// A first sustained crossing rewinds the actual approach. A short replay
// bends presentation time only, never the engine's timestep or decisions.
let staging=false,resumeRoaming=false;
class Landfall {
  constructor(evt){
    this.event=evt;this.id=evt.a;this.span=21.6;
    this.isCrossing=true;this.t=0;
    this.lastFrame=makeCanvas(scene.canvas.width,scene.canvas.height);
    this.lastFrame.getContext('2d').drawImage(scene.canvas,0,0);
    this.three=activateLens(true,true);
    this.startTick=Math.max(time.first,evt.t-6*HZ);
    this.previously=time.live.tick;
    this.showedPanel=!root.classList.contains('closed');
    this.wasCinema=root.classList.contains('cinema');
    this.priorRate=rate;this.priorPlay=playing;
    time.seek(this.startTick);fraction=0;
    scene.reset();scene.select=this.id;scene.hover=0;scene.highlight=-1;
    scene.follow=true;scene.z=5.7;
    scene.cx=evt.x;scene.cy=evt.y;
    this.finalTilt=.65;
    this.azimuth=.16;
    this.name=nameOf(this.id);this.generation=time.live.get(this.id)?.n[3]||0;
    if(this.three){
      const v=scene.shore;v.setWorld(time.view);v.uniforms.level.value=time.view.api.level();
      v.uniforms.dawn.value=.38;this.scout(v);
      // Ensure native driver shader preparation happens before the musical cue.
      v.draw(scene,time.view,0,this);
    }
    this.start=performance.now();this.last=this.start;
    $('toast').hidden=true;
    sound.landfall();
    root.classList.add('opening','crossing');root.style.setProperty('--show','0');
    $('skip').hidden=false;$('skip').innerHTML='Skip scene <kbd>Space</kbd>';
    $('introMusic').hidden=false;this.soundIcon();$('tip').hidden=true;
    hintDone();panel.inspect(this.id);renderNow=true;
  }
  soundIcon(){Genesis.prototype.soundIcon.call(this)}
  at(t){
    // Three seconds underfoot qualifies as landfall. Reach the actual waterline
    // six seconds into the shot. Use slow motion while the feet unfold.
    const end=this.event.t;
    if(t<5.8)return lerp(this.startTick,end-3*HZ,t/5.8);
    // End on the verified landing. Some pioneers wade back into the water
    // immediately afterwards, so never project forward beyond this event.
    const u=clamp((t-5.8)/(this.span-5.8),0,1);
    return lerp(end-3*HZ,end,u*(1.62-.62*u));
  }
  shot(t){
    this.t=t;
    if(sound.ctx?.state==='running'&&$('introMusic').textContent)this.soundIcon();
    const pos=clamp(this.at(t),this.startTick,this.event.t+6*HZ);
    const tick=Math.floor(pos);
    if(time.view.tick>tick)time.seek(tick);
    if(time.view.tick<tick)time.advance(tick-time.view.tick);
    fraction=pos-tick;
    if(!this.three){
      scene.z=1+6*ease(t,0,5)-4*ease(t,11,18);scene.follow=true;
    }
    root.style.setProperty('--show',String(ease(t,19.45,21.6)));
    return t<this.span;
  }
  // A six-second scout gives the camera a view of the ridges ahead. Replay
  // the same user interventions on a disposable engine. Neither the live
  // world nor the observer's replay cursor moves during this pass.
  scout(shore){
    const reel=Object.create(time);
    reel.past=new Engine(time.seed);
    reel.past.load(time.view.data);
    const frames=this.frames=[];
    let first=-1;
    for(let tick=this.startTick;tick<=this.event.t;tick++){
      reel.replayTo(tick);
      const w=reel.past,a=w.get(this.id);
      if(a&&first<0)first=frames.length;
      frames.push({x:a?.x??this.event.x,z:a?.y??this.event.y,theta:a?.f[21]||0,
        groundBlend:a?.groundBlend||0,walkCycle:a?.walkCycle||0,
        level:w.api.level(),r:a?bodyRadius(a,tick/HZ):19});
    }
    // A pioneer can be born within these six seconds. Frame the birthplace
    // until then. The renderer only draws individuals that actually exist.
    for(let i=0;i<first;i++)frames[i]={...frames[first],level:frames[i].level};
    // Prefer a three-quarter profile with open ground in front of the feet.
    // Only the approach and return can turn. Keep the planet in the wide.
    const choose=(t,nominal,range)=>{
      const p=this.poseAt(t);
      let best=Infinity,turn=0;
      for(let j=-8;j<=8;j++){
        const delta=range*j/8,yaw=nominal+delta;
        const facing=Math.sin(p.theta+yaw);
        const slope=this.clearance(shore,p,yaw,p.r*7,0);
        const cost=.31*Math.abs(facing-.53)+2.05*Math.max(0,.13-facing)
          +1.77*Math.max(0,slope-.36)+.20*Math.abs(delta);
        if(cost<best){best=cost;turn=delta}
      }
      return turn;
    };
    this.approach=choose(8,.17,1.68);
    this.returning=choose(21.6,.45,.78);
    const rail=this.rail=[];
    for(let i=0;i<=this.span*10;i++){
      const t=i/10,p=this.poseAt(t),v=this.framing(t,p);
      const slope=this.clearance(shore,p,v.orbit,v.reach,v.wide);
      rail.push(Math.max(0,Math.atan(slope-v.lift/v.reach)-v.angle));
    }
    // Begin a gentle climb before each ridge rather than reacting to the
    // highest sample under the camera on every frame.
    for(let i=1;i<rail.length;i++)rail[i]=Math.max(rail[i],rail[i-1]-.013);
    for(let i=rail.length-1;i>0;i--)rail[i-1]=Math.max(rail[i-1],rail[i]-.013);
    this.finalTilt=.65+rail.at(-1);
  }
  poseAt(t){
    const u=clamp(this.at(t)-this.startTick,0,this.frames.length-1);
    const a=this.frames[Math.floor(u)],b=this.frames[Math.ceil(u)],f=u-Math.floor(u);
    let turn=b.theta-a.theta;
    if(turn>Math.PI)turn-=TAU;
    if(turn< -Math.PI)turn+=TAU;
    return {id:this.id,x:lerp(a.x,b.x,f),z:lerp(a.z,b.z,f),theta:a.theta+turn*f,
      walkCycle:lerp(a.walkCycle,b.walkCycle,f),groundBlend:lerp(a.groundBlend,b.groundBlend,f),
      level:lerp(a.level,b.level,f),r:lerp(a.r,b.r,f)};
  }
  clearance(shore,p,orbit,reach,wide){
    const {x,z,r,level}=p,dx=Math.sin(orbit),dz=Math.cos(orbit);
    const h=(a,b)=>Math.max(0,(shore.altitude(a,b)-level)*.87);
    const y=h(x,z);
    let slope=(h(x+dx*reach,z+dz*reach)+.7*r-y)/reach;
    // Check the centre and both sides of the landing. A narrow ridge can
    // hide one foot while leaving the head and central ray fully visible.
    for(let j=-1;j<=1;j++){
      const side=j*r*.84,fx=x+dz*side,fz=z-dx*side;
      const foot=h(fx,fz)+r*(.025+.36*wide);
      const step=Math.max(4,reach/42);
      for(let d=.56*r;d<reach;d+=step){
        const u=d/reach;
        const ridge=h(x+dx*d+dz*side*(1-u),z+dz*d-dx*side*(1-u));
        slope=Math.max(slope,(ridge-foot)/d+(foot-y)/reach);
      }
    }
    return Math.min(.95,slope);
  }
  framing(t,p){
    const plunge=ease(t,0,5.4),close=ease(t,3.66,7.82),glide=ease(t,9.45,14.9),settle=ease(t,15.5,21.6);
    const wide=glide-settle;
    const dist=p.r*(9.25-3.23*close+11.83*glide-10.4*settle)+930*Math.pow(1-plunge,3);
    const angle=1.36*(1-plunge)+.153*plunge+.033*close-.045*glide+.24*settle+.11*close*(1-glide)+.095*ease(t,15.33,18.7)*(1-ease(t,18.85,21.6));
    const orbit=-.89+.78*plunge+.28*close-.16*glide+.44*settle
      +this.approach*plunge*(1-ease(t,9.05,13.6))+this.returning*settle;
    const lift=p.r*(.38+p.groundBlend*.59+.61*glide-.85*settle);
    return {orbit,angle,lift,wide,dist,reach:dist*Math.cos(angle),fov:49+4*plunge-3*close+18*glide-16*settle};
  }
  camera(shore,cam,a){
    const t=this.t,p=this.poseAt(t),{x,z,r,groundBlend:ground}=p;
    if(a)this.generation=a.n[3];
    this.pose=p;
    shore.uniforms.level.value=p.level;
    const {orbit,angle,lift,wide,dist,fov}=this.framing(t,p);
    this.azimuth=orbit;
    const y=shore.heightAt(x,z),ty=y+lift;
    const rail=this.rail,u=10*t;
    let extra=0,weight=0;
    for(let i=Math.floor(u)-7;i<=Math.ceil(u)+7;i++){
      const w=1-ease(Math.abs(u-i),0,8);
      extra+=w*rail[clamp(i,0,rail.length-1)];weight+=w;
    }
    const pitch=angle+extra/weight;
    const ex=x+Math.sin(orbit)*dist*Math.cos(pitch),ez=z+Math.cos(orbit)*dist*Math.cos(pitch);
    const ey=ty+dist*Math.sin(pitch);
    cam.position.set(ex,ey,ez);
    // As the dolly clears steep terrain, keep the top of the planet
    // inside the letterbox. Use the pitch of the actual line of sight.
    const horizon=Math.atan2(ey-ty-wide*dist*.16,dist*Math.cos(pitch));
    const rise=horizon-.052;
    cam.fov=fov+wide*Math.min(34,53*(rise+Math.hypot(rise,.03)));
    const aim=ty+wide*dist*(.16+.093*ease(horizon,.14,.38));
    cam.lookAt(x,aim,z);
    // Ease into the exact live camera, including room for the inspector.
    const handover=ease(t,17.95,21.6);
    if(handover>0){
      const d=Math.max(54,Math.max(W/(scene.fieldW/scene.fieldH),H)*1.51/Math.pow(6.35,1.32),a?r*7.45:0);
      const down=this.finalTilt-.34*Math.log10(6.35);
      const fy=a?y+(.36+.47*ground)*r:y;
      const nx=x+Math.sin(orbit)*d*Math.cos(down),nz=z+Math.cos(orbit)*d*Math.cos(down);
      const ny=Math.max(fy+d*Math.sin(down),shore.heightAt(nx,nz)+16);
      cam.position.set(lerp(ex,nx,handover),lerp(ey,ny,handover),lerp(ez,nz,handover));
      cam.lookAt(x,lerp(aim,fy,handover),z);
      cam.fov=lerp(cam.fov,49,handover);
      if(scene.w>scene.fieldW)cam.setViewOffset(scene.w,scene.h,(scene.w-scene.fieldW)*.5*handover,0,scene.w,scene.h);
    }
    shore.uniforms.dawn.value=.36+.64*ease(t,4.5,13.55);
  }
  overlay(ctx,sc){
    const t=this.t,w=sc.w,h=sc.h;
    // Read the supporting toe after articulation. If the player skips, or
    // the sound is muted during contact, there is no late or duplicate hit.
    if(!this.contact&&t>=5.8&&t<10.6){
      const v=sc.shore,a=time.view.get(this.id);
      const foot=this.three&&sc.in3d?v?.actors.plant:null;
      const dryView=!this.three||!sc.in3d;
      if(a&&((foot&&foot.id===this.id)||(dryView&&a.onLand&&a.groundBlend>=.5))){
        const pan=foot?clamp(2*v.point(foot.x,foot.y,foot.z,sc).px/w-1,-1,1):0;
        this.contact={time:t,pan,wet:foot?.wet??true,size:a.g[2]};
        sound.touchdown(pan,this.contact.wet,this.contact.size);
      }
    }
    ctx.save();ctx.setTransform(sc.dpr,0,0,sc.dpr,0,0);
    const k=1-ease(t,18,21.5);
    const bar=Math.min(h*.07,55)*k;
    ctx.fillStyle='#020713';ctx.fillRect(0,0,w,bar);ctx.fillRect(0,h-bar,w,bar);
    const glowAlpha=1-ease(t,0,1.42);
    if(glowAlpha>0&&this.lastFrame){ctx.globalAlpha=glowAlpha;ctx.drawImage(this.lastFrame,0,0,w,h)}
    else this.lastFrame=null;
    const text=(label,size,y,spacing,opacity,color='#f5fdff')=>{
      if(opacity<=0)return;
      ctx.font='400 '+size+'px "Segoe UI",sans-serif';ctx.letterSpacing=spacing+'px';
      ctx.fillStyle=color;ctx.textAlign='center';ctx.globalAlpha=opacity;
      ctx.shadowColor='#081023';ctx.shadowBlur=9;ctx.fillText(label,w*.5,y);
      ctx.shadowBlur=0;
    };
    const first=ease(t,.7,2)*(1-ease(t,3.25,4.9));
    text(this.name+' approaches the shore',Math.min(19,w/23),h*.815,1,first);
    const reveal=ease(t,11.7,13.6)*(1-ease(t,17.4,19.4));
    ctx.globalAlpha=.76*reveal;
    const shade=ctx.createLinearGradient(0,h*.60,0,h*.97);
    shade.addColorStop(0,'#03112200');shade.addColorStop(.47,'#030a1fc9');shade.addColorStop(1,'#031020');
    ctx.fillStyle=shade;ctx.fillRect(0,h*.6,w,h*.37);
    if(reveal>0){
      // A soft pool of shade leaves the surrounding vegetation visible.
      const unit=Math.min(14,w/29,h*.019);
      const ink=ctx.createRadialGradient(0,0,0,0,0,1);
      ink.addColorStop(0,'#010819');ink.addColorStop(.39,'#010819c9');ink.addColorStop(1,'#01081900');
      ctx.save();ctx.globalAlpha=.9*reveal;
      ctx.translate(w*.5,h*.773);ctx.scale(Math.min(w*.46,h*.59),h*.126);
      ctx.fillStyle=ink;ctx.fillRect(-1,-1,2,2);ctx.restore();
      const cy=h*.727-unit*.36;
      for(const dir of [-1,1]){
        const a=w*.5+dir*unit*4.6,b=a+dir*unit*4.2;
        const line=ctx.createLinearGradient(a,0,b,0);
        line.addColorStop(0,'#adfff7c0');line.addColorStop(1,'#adfff700');
        ctx.fillStyle=line;ctx.fillRect(a,cy,b-a,1);
      }
      text('PHASE II',unit,h*.727,unit*.44,reveal,'#bcfff6');
    }
    text('LANDFALL',Math.min(59,w*.09,h*.075),h*.81,Math.min(15,w*.02),reveal);
    text(this.name+(this.generation?'  ·  Generation '+this.generation:'')+'  ·  '+this.event.extra*2+' legs',Math.min(14,w/28),h*.858,.75,reveal);
    ctx.restore();
  }
  finish(){
    sound.endLandfall?.();
    if(time.view.tick<this.event.t)time.seek(Math.min(this.event.t,time.live.tick));
    root.classList.remove('opening','crossing');root.style.removeProperty('--show');
    $('skip').hidden=$('introMusic').hidden=true;$('skip').innerHTML='Skip intro <kbd>Space</kbd>';
    if(scene.shore){
      // A skip lands on the same view as a complete play-through.
      scene.shore.azimuth=this.frames?this.framing(this.span,this.poseAt(this.span)).orbit:this.azimuth;
      scene.shore.tilt=this.finalTilt;scene.shore.uniforms.dawn.value=1;
    }
    scene.select=this.id;scene.z=6.35;scene.follow=!!time.view.get(this.id);scene.bound();
    panel.inspect(this.id);lastClock=performance.now();fraction=0;
    setRate(1);play(true);renderNow=true;
    if(!this.wasCinema&&scene.follow){
      const hint=$('hint');
      hint.style.bottom='auto';hint.style.top=scene.in3d?'118px':'82px';
      hint.style.textShadow='0 1px 3px #020818, 0 0 8px #020818';
      hint.textContent=(scene.in3d?'Q / E to orbit':'Following '+this.name)+'   ·   0 for the whole world';
      hint.style.opacity='1';
      setTimeout(hintDone,6200);
    }
  }
}
function startCrossing(event){
  if(opening||!event||event.t<time.first)return;
  if(typeof peakStop!=='undefined')peakStop=null;
  tour.stop();cancelInfluence();hidePopup();hideTip();
  resumeRoaming=director.active;
  if(resumeRoaming)director.stop();
  opening=new Landfall(event);
}
async function witnessLandfall(){
  if(opening||migration||staging)return;
  hidePopup();tour.stop();cancelInfluence();
  if(modal.open){beforeModal=false;modal.close()}
  staging=true;
  const loading=$('loading'),label=loading.querySelector('small'),old=label.textContent;
  label.textContent='Approaching the shore…';loading.hidden=false;
  await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));
  try{
    let id=archive.find(a=>isOpal(a.id))?.id||'preview-opal';
    let visit=await previewWorld(null,id);
    let event=visit?.log.find(e=>e.type===10);
    // If the crossing has left the replay buffer, give the fresh example
    // its own autosave. Never replace the previous timeline on a restart.
    if(!event||visit.first>event.t-6*HZ){
      if(visit)id='preview-opal-'+Date.now();
      visit=new Timeline(91,'Opal Deep');
      visit.advance(HZ*225);
      event=visit.log.find(e=>e.type===10);
    }
    if(!event){message('The landing replay could not be found.');return}
    await install(visit,id,false);startCrossing(event);
  }catch(err){console.error(err);message('Could not open Opal Deep. Save the current world and try again.')}finally{loading.hidden=true;label.textContent=old;staging=false}
}
