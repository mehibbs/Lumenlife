// Optional live nature photography. The camera clock is independent of the
// world clock. Keep IDs only, since a death can immediately recycle a slot.
class HabitatDirector {
  constructor(){this.active=false;this.roving=true;this.id=0}
  start(){
    if(this.active)return true;
    if(!scene.in3d||!scene.shore||scene.shore.error||opening||!time)return false;
    const s=scene.shore,w=time.view,a=w.get(scene.select);
    const prior=this.prior={follow:scene.follow,highlight:scene.highlight};
    this.active=true;this.session=time;this.last=performance.now();
    this.recent=[];this.round=0;this.t=0;this.dt=0;
    this.fast=this.zoomSpeed=this.speed();
    // Begin on the current lens, even when the observer was following a Lume.
    const follower=prior.follow&&a;
    const r=follower?bodyRadius(a,w.tick/HZ):0;
    const dist=Math.max(W/(scene.fieldW/scene.fieldH),H)*1.51/Math.pow(scene.z,1.32);
    this.pose={
      x:follower?a.x:scene.cx,z:follower?a.y:scene.cy,
      height:null,lift:0,az:s.azimuth,fov:49,
      offset:r*(.36+.47*(a?.groundBlend||0)),
      tilt:Math.max(scene.z===1?1.16:.14,clamp(s.tilt-.34*Math.log10(scene.z),.14,1.45)),
      distance:Math.max(54,dist,r*Math.max(3,7.45*6.35/scene.z))
    };
    scene.follow=false;scene.highlight=-1;
    this.choose(w,a);
    renderNow=true;
    return true;
  }
  stop(){
    if(!this.active)return;
    this.active=false;this.id=0;
    if(this.session===time){
      scene.follow=this.prior.follow&&!!time.view.get(scene.select);
      scene.highlight=this.prior.highlight;
    }
    this.session=null;renderNow=true;
  }
  speed(){
    return playing?ease(Math.log2(Math.max(1,rate)),.65,4.55):0;
  }
  choose(w,preferred){
    const from=this.from={...this.pose},fast=this.fast;
    const life=w.life;
    let pick=preferred,best=-Infinity;
    if(!pick)for(const a of life){
      // Prefer sustained activity, encounters, and new territory. This is a
      // ranking of observations only. It sends no signal back to the Lumes.
      const speed=Math.hypot(a.f[18],a.f[19]);
      const remaining=(a.f[30]+a.n[4]-w.tick)/HZ;
      const separation=Math.hypot(a.x-from.x,a.y-from.z);
      const familiar=this.recent.indexOf(a.id);
      let score=(a.onLand?2.8:0)+Math.min(speed*.041,1.2)+a.f[20]*.022+
        Math.min(remaining*.045,1.25)-separation*.0033;
      if(familiar>=0)score-=Math.max(.9,8-1.55*familiar);
      if(remaining<14)score-=2.5;
      if(a.landBorn)score+=.27;
      if(a.clan!==this.lastClan)score+=.8;
      if(Math.abs(a.calls[3])>.42)score+=.4;
      if(life.some(b=>b.id!==a.id&&dist2(a,b)<140*140))score+=1;
      if(score>best){best=score;pick=a}
    }
    this.id=pick?.id||0;
    if(pick){
      this.recent.unshift(pick.id);this.recent.length=Math.min(5,this.recent.length);
      this.lastClan=pick.clan;
    }
    this.t=0;
    this.x=pick?.x??W/2;this.z=pick?.y??H/2;
    this.height=null;this.radius=pick?bodyRadius(pick,w.tick/HZ):17;
    const gap=Math.hypot(this.x-from.x,this.z-from.z);
    this.travel=(this.round?5:3.5)+Math.min(5,gap*.004);
    this.duration=this.travel+13+((this.id+this.round)%8)+fast*6;
    this.crest=Math.min(1720,gap*1.2);
    this.side=this.round%2===0?1:-1;
    this.wide=this.round%3===2;
    // The sun lies on the far side of the bay. Let its reflection travel
    // across the frame. Pick the closest turn so the camera never spins.
    const base=this.wide?.86:-.09;
    const dest=base-.32*this.side-from.az;
    this.turn=clamp(Math.atan2(Math.sin(dest),Math.cos(dest)),-1.65,1.65);
    this.round++;
  }
  update(now){
    if(!this.active)return;
    if(this.session!==time||!scene.in3d||scene.shore?.error||opening){this.stop();return}
    this.dt=clamp((now-this.last)*.001,0,.095);this.last=now;
    this.t+=this.dt;
    const step=1-Math.exp(-this.dt*1.45);
    this.zoomSpeed=lerp(this.zoomSpeed,this.speed(),step);
    this.fast=lerp(this.fast,this.zoomSpeed,step);
    const w=time.view;
    if((this.id&&this.t>=this.duration)||(!this.id&&w.count)){this.choose(w);return}
    if(this.id&&!w.get(this.id)){
      if(!w.count||this.fast<.38){this.choose(w);return}
      // At fast-forward a whole generation might pass within one take.
      // Follow the area if there is a nearby successor, keeping the arc.
      let near=Infinity;
      for(const a of w.life){
        const gap=(a.x-this.x)**2+(a.y-this.z)**2;
        if(gap<near){near=gap;this.id=a.id}
      }
    }
  }
  camera(s,cam,a,tm,frac){
    const dt=this.dt,t=this.t,p=this.pose,from=this.from;
    const speed=this.fast;
    const blend=ease(t,0,this.travel),hold=clamp((t-this.travel)/(this.duration-this.travel),0,1);
    const cloud=4*blend*(1-blend);
    // The faster the simulation runs, the wider the shot and the longer
    // the camera takes to follow. This avoids rapid chases at 10x and 30x.
    const lag=1-Math.exp(-dt/(.115+speed*1.32));
    if(a){
      this.x=lerp(this.x,a.x+a.f[18]*frac/HZ,lag);
      this.z=lerp(this.z,a.y+a.f[19]*frac/HZ,lag);
      this.radius=lerp(this.radius,bodyRadius(a,tm),lag);
    }
    const r=this.radius;
    const rise=s.heightAt(this.x,this.z)+r*(.54+.49*(a?.groundBlend||0));
    this.height=lerp(this.height??rise,rise,1-Math.exp(-dt/.23));
    const widen=(this.wide?3.9:.0)+speed*23;
    const range=a?Math.max(95,r*(7.65+widen+1.84*Math.cos(hold*3.14))):
      Math.max(W/(scene.fieldW/scene.fieldH),H)*1.27;
    const tilt=a ? .215+.51*speed+.12*(1-hold)+.055*Math.sin(t*.29) : 1.12;
    const aspect=clamp(.79/cam.aspect,1,2.3);
    p.x=lerp(from.x,this.x,blend);p.z=lerp(from.z,this.z,blend);
    if(from.height===null)from.height=s.heightAt(from.x,from.z)+from.offset;
    p.height=lerp(from.height,this.height,blend);
    p.az=from.az+this.turn*blend+this.side*(.79*hold+.09*blend);
    p.fov=lerp(from.fov,53+speed*6,blend)+4*cloud;
    p.distance=Math.hypot(lerp(from.distance,range*aspect,blend),this.crest*cloud);
    p.tilt=lerp(lerp(from.tilt,tilt,blend),.97,cloud*ease(this.crest,55,460));
    const reach=p.distance*Math.cos(p.tilt);
    const ex=p.x+Math.sin(p.az)*reach,ez=p.z+Math.cos(p.az)*reach;
    const ey=p.height+Math.sin(p.tilt)*p.distance;
    const floor=Math.max(p.height-r*.44,s.heightAt(p.x,p.z)+r*.22);
    let lift=Math.max(0,s.heightAt(ex,ez)+13-ey);
    // Terrain clearance is immediate in the path of a rising dune and
    // decays slowly when the obstruction is behind the lens.
    for(let i=1;i<21;i++){
      const f=i/21,h=s.heightAt(lerp(p.x,ex,f),lerp(p.z,ez,f));
      lift=Math.max(lift,floor+(h+1.45-floor)/f-ey);
    }
    const cushion=lerp(p.lift,lift,1-Math.exp(-dt*6.5));
    p.lift=Math.max(cushion,p.lift*Math.exp(-dt*1.32),s.heightAt(ex,ez)+11-ey);
    cam.position.set(ex,ey+p.lift,ez);
    cam.fov=p.fov;
    cam.lookAt(p.x,p.height+blend*.047*reach,p.z);
  }
}
