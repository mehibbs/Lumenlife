// Translate a sparse selection of the Lumes' existing light pulses to
// nonverbal calls. No new inputs, rewards, messages or random draws enter
// the simulation. Proximity and timing cannot establish intent.
class LumeCalls {
  constructor(){
    this.volume=0;this.level=.52;this.armed=new Map();this.highlights=[];
    this.reset();
  }
  reset(){
    this.world=null;this.tick=-1;this.next=0;this.first=null;
    this.armed.clear();this.highlights.length=0;
    if(this.bus){
      const bus=this.bus,now=bus.context.currentTime;
      bus.gain.setTargetAtTime(0,now,.009);
      this.bus=null;
    }
  }
  set(value){
    this.volume=clamp(value,0,1);
    if(!this.volume){this.reset();return}
    this.level=this.volume;
    if(this.bus)this.bus.gain.setTargetAtTime(this.volume*.7,this.bus.context.currentTime,.02);
  }
  // A call begins at a new crossing, not every frame a bright signal persists.
  // Close pairs get one extra turn inside the global quiet period.
  pick(w,points,now,focus){
    if(this.world!==w||this.tick>w.tick||w.tick-this.tick>4){
      this.reset();this.world=w;
    }
    if(w.tick===this.tick)return;
    const init=this.tick<0;
    this.tick=w.tick;
    if(this.first&&now>this.first.until)this.first=null;
    const prev=this.first,source=prev&&w.get(prev.id);
    const night=clamp((1-w.api.daylight())/.885,0,1);
    let best=null,rank=-Infinity;
    const seen=new Set();
    for(const p of points){
      const a=p.a,id=a.id,band=a.calls[3],power=Math.abs(band);
      seen.add(id);
      const old=this.armed.get(id)||0,side=band<0?-1:1;
      if(power<.135){this.armed.set(id,0);continue}
      if(power<.3||old===side)continue;
      this.armed.set(id,side);
      if(init||!this.visibleBefore?.has(id))continue;
      const range=(120+66*a.g[1])*(1+.24*night);
      const nearby=source&&source.id!==id&&dist2(source,a)<range*range;
      const second=nearby&&now>=prev.after;
      if(!second&&now<this.next)continue;
      const score=(second?4:0)+(id===focus?2:0)+power;
      if(score>rank){best={p,band,from:second?prev.id:0};rank=score}
    }
    this.visibleBefore=seen;
    if(this.armed.size>512)for(const key of this.armed.keys())if(!seen.has(key))this.armed.delete(key);
    return best;
  }
  mark(pick,now,duration){
    const a=pick.p.a;
    if(pick.from)this.first=null;
    else{
      this.first={id:a.id,after:now+duration+.07,until:now+duration+1.21};
      this.next=now+9+4.5*a.g[3];
    }
  }
  project(sc,points){
    return points.filter(q=>q.px>8&&q.px<sc.fieldW-8&&q.py>45&&q.py<sc.h-62&&q.alpha>.4&&(sc.highlight<0||q.a.clan===sc.highlight||q.a.id===sc.select));
  }
  observe(sc,w,now,engine){
    if(!this.volume)return;
    const ctx=engine.ctx;
    if(!ctx||ctx.state!=='running')return;
    const match=this.tick!==w.tick||this.world!==w?
      this.pick(w,this.project(sc,sc.points),now,sc.select):null;
    if(match){
      const q=match.p,a=q.a;
      // Keep the on-screen cue accessible under master mute, without
      // spending time synthesising an inaudible buffer.
      const buffer=engine.on&&engine.volume>0?lumeVoice(ctx,a,match.band):null;
      const span=buffer?.duration??.44;
      this.mark(match,now,span);
      if(buffer){
        if(!this.bus){
          this.bus=ctx.createGain();this.bus.gain.value=this.volume*.7;
          this.bus.connect(engine.mix);
        }
        const source=ctx.createBufferSource(),pan=ctx.createStereoPanner();
        source.buffer=buffer;pan.pan.value=clamp(q.px/sc.fieldW*1.36-.68,-.68,.68);
        source.connect(pan).connect(this.bus);source.start();
      }
      // The visible shimmer follows the envelope of that particular voice.
      const data=buffer?.getChannelData(0),env=new Float32Array(36);
      if(!data)env.fill(.34);
      else for(let i=0;i<data.length;i+=8){
        const k=Math.floor(36*i/data.length);env[k]=Math.max(env[k],Math.abs(data[i]));
      }
      this.highlights.push({id:a.id,band:match.band,now,span,env});
    }
    if(!this.highlights.length)return;
    this.highlights=this.highlights.filter(h=>now<h.now+h.span+.39);
    const c=sc.c;
    c.save();c.setTransform(sc.dpr,0,0,sc.dpr,0,0);
    for(const h of this.highlights){
      const p=sc.points.find(q=>q.a.id===h.id);
      if(!p)continue;
      const r=p.screenR??p.r*sc.z*sc.sc;
      const elapsed=now-h.now,t=elapsed/(h.span+.39);
      const energy=h.env[Math.floor(elapsed/h.span*h.env.length)]||0;
      const alpha=ease(elapsed,0,.06)*(1-ease(elapsed,h.span-.02,h.span+.39));
      const tint=h.band>0?'#adf6ff':'#e4c3ff';
      const scale=clamp(sc.h*.0012,.83,1.6)*clamp(.84+r/123,.85,1.4);
      const flip=p.px>sc.fieldW-60*scale?-1:1;
      const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches;
      const x=p.px+flip*Math.max(13,.86*r),y=p.py-Math.max(12,r*.97);
      // A pearl at the leading edge of the sound wave brightens on each
      // syllable. The sound position and the visual refer to the same Lume.
      c.save();c.translate(x,Math.max(45,y));c.scale(scale*flip,scale);c.lineCap='round';
      c.strokeStyle=tint;c.fillStyle=tint;c.shadowColor=tint;c.shadowBlur=6;
      c.globalAlpha=alpha*.92;
      c.beginPath();c.arc(0,0,2.8+(reduced?0:3.5*energy),0,TAU);c.fill();
      for(let j=0;j<3;j++){
        const s=reduced?.36:t-j*.073;if(s<0)continue;
        c.globalAlpha=alpha*(.9-.147*j);c.lineWidth=2.14-.32*j+(reduced?0:energy);
        c.beginPath();c.arc(0,0,6.4+5.4*j+10*s+(reduced?0:3*energy),-1.48,-.087);c.stroke();
      }
      c.restore();
    }
    c.restore();
  }
}
