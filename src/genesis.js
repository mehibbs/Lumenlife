// Cinematic microscope. A single lens move joins the title and live canvas.
// Camera motion and particles never write to a world, or consume its PRNG.
const ease=(x,lo,hi)=>{const v=clamp((x-lo)/(hi-lo),0,1);return v*v*(3-2*v)};
class Genesis {
  constructor(scene,w){
    this.scene=scene;this.title=new FirstTide();
    this.orbit=new OrbitalPrelude();
    this.orbit.draw(scene.c,scene,0);
    const after=new Engine(w.seed);after.load(w.copy());after.advance(25*HZ);
    const survivors=w.life.filter(a=>after.get(a.id));
    const list=survivors.length?survivors:w.life;
    // Scout the end framing on a disposable copy. A central, separated
    // silhouette makes it possible to follow one life out of the title.
    const rank=a=>{
      const end=after.get(a.id)||a;
      let nearest=180;
      for(const b of after.life)if(end.id!==b.id)nearest=Math.min(nearest,Math.sqrt(dist2(end,b)));
      const centre=dist2(end,{x:W*.46,y:H*.46});
      return a.f[20]*.11+a.g[4]*9+(a.clan===0?32:a.clan===1?20:0)
        +nearest*.18-.00011*centre-.000018*dist2(a,{x:W*.5,y:H*.5});
    };
    this.id=list.sort((a,b)=>rank(b)-rank(a))[0]?.id;
    const r=new Stream('lumenlife '+this.id);
    this.sparks=Array.from({length:1450},(_,i)=>({
      a:r.next()*TAU,b:r.next()**1.75,u:r.next(),z:r.range(-1,1),
      speed:r.range(.045,.16),h:r.next(),p:r.range(0,TAU),s:r.next()**4,arm:i%3
    }));
    this.t=0;this.span=24;this.elapsed=0;
    const warm=makeCanvas(470,336).getContext('2d');
    const subject=w.get(this.id);
    if(subject){
      for(const r of [10,26,72,183])organism(warm,subject,239,164,r,w.tick/HZ,1,true);
      this.title.draw(warm,{w:470,h:336},4);
    }
    // The first use of several GPU paint pipelines can cost an entire cut.
    // Exercise the actual canvases once behind the startup screen, before
    // either presentation clock starts. Keep the live orbit out of the probe.
    if(!$('loading').hidden&&subject&&this.orbit.gl&&!this.orbit.soft&&scene.canvas.width&&scene.canvas.height){
      const probe=Object.assign(Object.create(Genesis.prototype),this,{orbit:null});
      try{
        const sync=makeCanvas(1,1).getContext('2d',{willReadFrequently:true});
        for(const t of [9.64,11.45,14.6,18.84,19.11,20.54,22.83]){
          const view=t>17&&after.get(this.id)?after:w;
          probe.shot(t,view,0);scene.draw(view,0);
          // Read the 1px copy only. Repeated readbacks from the main canvas
          // can cause the browser to switch to software rasterisation.
          sync.drawImage(scene.canvas,0,0,1,1,0,0,1,1);
          sync.getImageData(0,0,1,1);
        }
      }catch(e){console.warn('Skipping optional canvas preparation',e)}
      finally{
        scene.opening=null;scene.reset();scene.points.length=0;
        root.style.setProperty('--show','0');
        this.orbit.draw(scene.c,scene,0);
      }
    }
    this.start=performance.now();
    sound.beginIntro?.();
    root.classList.add('opening');root.style.setProperty('--show','0');
    $('skip').hidden=false;$('introMusic').hidden=false;this.soundIcon();
    $('tip').hidden=true;hidePopup();
    scene.reset();scene.select=scene.hover=0;scene.highlight=-1;panel.inspect(0);
    setRate(1);
  }
  soundIcon(){
    const locked=sound.ctx?.state==='suspended'&&sound.on;
    $('introMusic').innerHTML=icon(sound.on?'speaker':'mute',17)+(locked?'Enable sound':'');
    $('introMusic').title=locked?'Start sound':sound.on?'Mute':'Turn sound on';
  }
  finish(){
    sound.endIntro?.();this.orbit?.dispose();this.orbit=null;
    this.scene.opening=null;this.scene.reset();
    root.classList.remove('opening');root.style.removeProperty('--show');
    $('skip').hidden=true;$('introMusic').hidden=true;renderNow=true;
    lastClock=performance.now();update(true);
  }
  shot(t,w,frac){
    const sc=this.scene,a=w.get(this.id);
    if(!a||t>=this.span)return false;
    this.elapsed=t;t=this.t=Math.max(0,t-8.18);
    const macro=1-ease(t,1.42,4.62);
    const dolly=.11*ease(t,6.3,10.64)+.89*ease(t,10.48,15.55),drift=ease(t,0,9),toWorld=ease(t,10.59,14.18);
    this.toWorld=toWorld;
    const r=(11.25+13.5*a.g[2])*(.65+.35*Math.min(1,(w.tick-a.n[4])/(HZ*(23+13*a.g[2]))));
    const target=Math.min(sc.h*.109,sc.w*.161)*(1+3.39*macro);
    const intake=ease(t,7.5,10.65)*(1-ease(t,10.73,11.48));
    let mag=target/(r*sc.sc)*(.96+.11*drift+.13*intake);
    sc.z=Math.exp(Math.log(mag)*(1-dolly));
    let tx=lerp(sc.w*(.5+.009*Math.sin(t*.74)-.039*macro),sc.ox+(a.x-W/2)*sc.sx,dolly);
    let ty=lerp(sc.h*(.337+.008*Math.sin(t*.85)+.166*macro),sc.oy+(a.y-H/2)*sc.sy,dolly);
    sc.cx=a.x+a.f[18]*(1-dolly)*frac/HZ-(tx-sc.ox)/(sc.sx*sc.z);
    sc.cy=a.y+a.f[19]*(1-dolly)*frac/HZ-(ty-sc.oy)/(sc.sy*sc.z);
    this.x=tx;this.y=ty;this.r=r*sc.z*sc.sc;
    this.clan=a.clan;this.birth=.002+.998*ease(t,.38,1.61);
    this.a=a;sc.opening=this;
    const ui=ease(t,14.04,15.75);
    root.style.setProperty('--show',String(ui));
    if(sound.ctx?.state==='running'&&$('introMusic').textContent)this.soundIcon();
    return true;
  }
  space(c){
    if(!this.orbit)return;
    if(this.elapsed>9.65){this.orbit.dispose();this.orbit=null;return}
    c.save();c.globalAlpha=1-ease(this.elapsed,7.86,9.46);
    this.orbit.draw(c,this.scene,this.elapsed);c.restore();
  }
  backdrop(c){
    const {scene:sc,x,y,r,t,toWorld:q}=this,alpha=1-q;
    if(q>=1)return;
    c.save();
    c.globalAlpha=alpha;c.drawImage(sc.bg,0,0,sc.w,sc.h);
    c.fillStyle='#02040b';c.globalAlpha=alpha*.57;c.fillRect(0,0,sc.w,sc.h);
    const size=Math.min(sc.w*.27,sc.h*.26),v=.14+ease(t,0,4)*.86;
    this.title.water(c,sc,t,q);
    c.translate(x,y);
    c.globalCompositeOperation='lighter';
    glow(c,halos[this.clan],0,0,size*2.6,alpha*.26*v);
    glow(c,halos[1],size*.78,-size*.45,size*3.4,alpha*.18*v);
    c.save();c.scale(1,.038+.011*Math.sin(.7*t));
    glow(c,halos[this.clan],0,0,sc.w*.98,alpha*(.13+.21*(1-v)));
    c.restore();
    c.rotate(-.18+.08*Math.cos(t/4));
    const center=size*(.53+.12*ease(t,0,4)),fade=alpha*ease(t,.05,3.4);
    // Delicate folded sheets of light. Small phase offsets expose the space
    // between each pair of flow lines as they wind around the nucleus.
    for(let k=0;k<3;k++){
      let angle=k*TAU/3+.035*t;
      c.save();c.rotate(angle);
      const grad=c.createLinearGradient(0,0,size*2.7,0);
      const hue=k===1?'#9c8bff':k===2?'#36c3ec':COLORS[this.clan];
      grad.addColorStop(0,hue+'1a');grad.addColorStop(.25,hue+'e0');
      grad.addColorStop(.64,hue+'54');grad.addColorStop(1,hue+'00');
      c.strokeStyle=grad;
      for(let j=0;j<40;j++){
        let u=j/39,ph=t*.41+u*.7;
        c.globalAlpha=fade*(.05+.17*(.5+.5*Math.sin(j*2.32)))*(.52+.48*Math.cos((u-.5)*5));
        c.lineWidth=j%12===0?1.3:.68;
        c.beginPath();
        const d=center*(.87+u*.57)*(1-.31*ease(t,6.2,10.56)+2.28*ease(t,10.62,13.55));
        c.moveTo(-.98*d,.16*d);
        c.bezierCurveTo(-.89*d,1.44*d,.78*d,1.23*d,1.03*d,.1*d);
        c.bezierCurveTo(1.26*d,-1.16*d,d*(1.54+.5*Math.sin(ph))+size*.65,-size*(.9+.53*Math.cos(ph+u*3)),size*2.1,size*(.57*Math.cos(ph)+.2));
        c.bezierCurveTo(size*2.85,size*(.68+.6*Math.cos(ph)),size*3,-size*1.6,size*4,-size);
        c.stroke();
      }
      c.restore();
    }
    const speed=t*.43;
    for(let i=0;i<this.sparks.length;i++){
      let p=this.sparks[i],sample=i%5===0;
      let z=p.z*.28+.95,scatter=1-ease(t,-.25,2.5+p.u*1.6);
      let a0=p.arm*TAU/3+2.1+p.b*4.3+p.z*.26+t*.09;
      let radial=(.55+p.b*2.55+scatter*(p.u-.2)*2.2);
      let theta=(sample?p.a:a0)+p.speed*t+.085*Math.sin(p.p+speed);
      let d=size*(radial+.08*Math.cos(p.p+speed))*(1-.43*q);
      const X=d*Math.cos(theta)*z,Y=d*Math.sin(theta)*(.73+.23*z);
      let tone=p.h>.87?halos[1]:p.h<.3?spark:halos[this.clan];
      const intensity=(.28+.72*(.5+.5*Math.cos(p.a+t*.88)))*(1-p.b*.77)*alpha;
      if(p.s>.8)glow(c,tone,X,Y,3+(p.s-.8)*21,intensity*(sample?.67:.49));
      c.globalAlpha=intensity*(sample?.88:.6)*v;
      c.fillStyle=p.h>.87?'#d0b6ff':p.h<.3?'#89e9ff':'#dbfff6';
      const w=(.24+p.s*.95)*z;
      c.fillRect(X-w/2,Y-w/2,w,w);
    }
    c.restore();
  }
  onTop(c){
    let {scene:sc,x,y,t}=this;
    if(t<4.85){
      const v=1-ease(t,1.95,4.85);
      const rim=c.createRadialGradient(x,y,.11*sc.h,x,y,.8*sc.h);
      rim.addColorStop(0,'#01061100');rim.addColorStop(.48,'#010b1947');rim.addColorStop(1,'#020416f3');
      c.save();c.globalAlpha=v;c.fillStyle=rim;c.fillRect(0,0,sc.w,sc.h);c.restore();
    }
    let a=ease(t,0,.5)*(1-ease(t,1.2,3.2));
    if(a){
      c.save();c.globalCompositeOperation='lighter';glow(c,halos[this.clan],x,y,145,a);
      c.translate(x,y);c.scale(1,.016);glow(c,spark,0,0,sc.w*.7,.94*a);c.restore();
    }
    const ripple=ease(t,7.32,10.75),wave=Math.sin(Math.PI*ripple);
    if(wave>0){
      c.save();c.globalCompositeOperation='lighter';
      const stage=.11+1.62*ripple,rad=stage*this.r;
      const grad=c.createRadialGradient(x,y,.53*rad,x,y,rad*1.33);
      const hue=COLORS[this.clan];
      grad.addColorStop(0,hue+'00');grad.addColorStop(.46,hue+'27');grad.addColorStop(.61,'#d4fcff4b');grad.addColorStop(.77,hue+'1a');grad.addColorStop(1,hue+'00');
      c.globalAlpha=wave*.89;c.fillStyle=grad;c.fillRect(x-1.33*rad,y-1.33*rad,2.66*rad,2.66*rad);c.restore();
    }
    for(const [start,weight] of [[1.31,.57],[10.70,1]]){
      const elapsed=t-start;
      if(elapsed<0||elapsed>3.35)continue;
      const power=weight*ease(elapsed,0,.19)*(1-ease(elapsed,.24,3.35));
      const f=1-(1-elapsed/3.35)**2;
      const radius=.24*this.r+Math.min(sc.w*.72,sc.h*1.24)*f;
      c.save();c.translate(x,y);c.globalCompositeOperation='lighter';
      const edge=c.createRadialGradient(0,0,radius*.4,0,0,radius*1.18);
      for(const [i,v] of [[0,'00'],[.6,'09'],[.73,'10'],[.77,'25'],[.80,'08'],[1,'00']])edge.addColorStop(i,COLORS[this.clan]+v);
      c.fillStyle=edge;c.globalAlpha=power;
      c.fillRect(-radius*1.2,-radius*1.2,radius*2.4,radius*2.4);
      for(let j=0;j<352;j++){
        const p=this.sparks[j],u=p.a+.13*f*(p.h-.5);
        const d=radius*(.29+.77*p.b),X=d*Math.cos(u),Y=d*Math.sin(u);
        const length=1+(.009+.036*p.s)*(1-f);
        c.globalAlpha=power*(.25+p.s*.55);
        c.strokeStyle=j%4===0?'#d2fff9':COLORS[this.clan];c.lineWidth=.4+p.u*.93;
        c.beginPath();c.moveTo(X,Y);c.lineTo(X*length,Y*length);c.stroke();
      }
      c.scale(1,.032+.07*f);glow(c,spark,0,0,sc.w*.71,(1-f)*power*.8);c.restore();
    }
    this.title.draw(c,sc,t);
    this.title.identify(c,sc,this);

  }
}
