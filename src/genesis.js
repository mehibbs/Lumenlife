// Cinematic microscope. A single lens move joins the title and live canvas.
// Camera motion and particles never write to a world, or consume its PRNG.
const ease=(x,lo,hi)=>{const v=clamp((x-lo)/(hi-lo),0,1);return v*v*(3-2*v)};
class Genesis {
  constructor(scene,w){
    sound.beginIntro?.();
    this.start=performance.now();this.scene=scene;
    const list=w.life;
    const rank=a=>a.f[20]*.4+a.g[4]*20+(a.clan===0?50:a.clan===1?18:0)+
      Math.min(25,(a.f[30]+a.n[4]-w.tick)/HZ)-.00004*dist2(a,{x:W*.5,y:H*.5});
    this.id=list.sort((a,b)=>rank(b)-rank(a))[0]?.id;
    const r=new Stream('lumenlife '+this.id);
    this.sparks=Array.from({length:1450},(_,i)=>({
      a:r.next()*TAU,b:r.next()**1.75,u:r.next(),z:r.range(-1,1),
      speed:r.range(.045,.16),h:r.next(),p:r.range(0,TAU),s:r.next()**4,arm:i%3
    }));
    this.t=0;this.span=15.5;
    // Prepare the title's font before its first visible frame.
    const warm=makeCanvas(96,64).getContext('2d');
    warm.font='300 42px "Segoe UI Light","Segoe UI",sans-serif';warm.fillText('LUMENLIFE',0,40);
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
    sound.endIntro?.();
    this.scene.opening=null;this.scene.reset();
    root.classList.remove('opening');root.style.removeProperty('--show');
    $('skip').hidden=true;$('introMusic').hidden=true;renderNow=true;
    lastClock=performance.now();update(true);
  }
  shot(t,w,frac){
    const sc=this.scene,a=w.get(this.id);
    if(!a||t>=this.span)return false;
    this.t=t;
    const dolly=.18*ease(t,6.3,9.6)+.82*ease(t,9.16,15.35),drift=ease(t,0,9),toWorld=ease(t,7.8,12.65);
    this.toWorld=toWorld;
    const r=(11.25+13.5*a.g[2])*(.65+.35*Math.min(1,(w.tick-a.n[4])/(HZ*(23+13*a.g[2]))));
    const target=Math.min(sc.h*.114,sc.w*.15);
    const intake=ease(t,7.2,9.42)*(1-ease(t,9.45,10.38));
    let mag=target/(r*sc.sc)*(.96+.11*drift+.13*intake);
    sc.z=Math.exp(Math.log(mag)*(1-dolly));
    let tx=lerp(sc.w*(.5+.009*Math.sin(t*.74)),sc.ox+(a.x-W/2)*sc.sx,dolly);
    let ty=lerp(sc.h*(.363+.008*Math.sin(t*.85)),sc.oy+(a.y-H/2)*sc.sy,dolly);
    sc.cx=a.x+a.f[18]*(1-dolly)*frac/HZ-(tx-sc.ox)/(sc.sx*sc.z);
    sc.cy=a.y+a.f[19]*(1-dolly)*frac/HZ-(ty-sc.oy)/(sc.sy*sc.z);
    this.x=tx;this.y=ty;this.r=r*sc.z*sc.sc;
    this.clan=a.clan;this.birth=.018+.982*ease(t,.12,3.6);
    this.a=a;sc.opening=this;
    const ui=ease(t,12.65,15.35);
    root.style.setProperty('--show',String(ui));
    if(sound.ctx?.state==='running'&&$('introMusic').textContent)this.soundIcon();
    return true;
  }
  backdrop(c){
    const {scene:sc,x,y,r,t,toWorld:q}=this,alpha=1-q;
    if(q>=1)return;
    c.save();
    c.globalAlpha=alpha;c.drawImage(sc.bg,0,0,sc.w,sc.h);
    c.fillStyle='#02040b';c.globalAlpha=alpha*.57;c.fillRect(0,0,sc.w,sc.h);
    const size=Math.min(sc.w*.27,sc.h*.26),v=.14+ease(t,0,4)*.86;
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
        const d=center*(.87+u*.57)*(1-.29*ease(t,6.71,9.39)+1.96*ease(t,9.42,12.6));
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
    let a=ease(t,0,.5)*(1-ease(t,1.2,3.2));
    if(a){
      c.save();c.globalCompositeOperation='lighter';glow(c,halos[this.clan],x,y,145,a);
      c.translate(x,y);c.scale(1,.016);glow(c,spark,0,0,sc.w*.7,.94*a);c.restore();
    }
    for(const [start,weight] of [[1.57,.38],[9.43,1]]){
      const elapsed=t-start;
      if(elapsed<0||elapsed>3.35)continue;
      const power=weight*ease(elapsed,0,.19)*(1-ease(elapsed,.24,3.35));
      const f=1-(1-elapsed/3.35)**2;
      const radius=.41*this.r+sc.w*.66*f;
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
    const alpha=ease(t,1.55,3.95)*(1-ease(t,6.9,9.22));
    if(alpha<=0)return;
    c.save();
    const size=Math.min(sc.w*.094,sc.h*.084),h=sc.h*(.706+.008*ease(t,0,10));
    const spacing=size*(.22+.16*ease(t,1.7,9.5));
    c.font='300 '+size+'px "Segoe UI Light","Segoe UI",sans-serif';
    const letters='LUMENLIFE'.split(''),widths=letters.map(l=>c.measureText(l).width);
    const len=widths.reduce((a,b)=>a+b,0)+8*spacing;
    const grad=c.createLinearGradient(sc.w/2-len*.5,h,sc.w/2+len*.5,h);
    grad.addColorStop(0,'#fbfdff');grad.addColorStop(.45,'#e7f7ff');
    grad.addColorStop(.68,'#bbfff8');grad.addColorStop(1,'#8aebe0');
    c.fillStyle=grad;c.textBaseline='middle';c.textAlign='center';
    c.shadowColor='#85d9ff80';c.shadowBlur=30;
    let pos=sc.w*.5-len*.5;
    for(let k=0;k<letters.length;k++){
      const enter=ease(t,1.1+k*.11,2.95+k*.16);
      c.globalAlpha=alpha*enter;
      c.fillText(letters[k],pos+widths[k]*.5,h+(1-enter)*8);
      pos+=widths[k]+spacing;
    }
    c.shadowBlur=0;
    c.globalAlpha=alpha*.54;
    const line=c.createLinearGradient(sc.w*.5-len*.38,0,sc.w*.5+len*.38,0);
    line.addColorStop(0,'#78edff00');line.addColorStop(.47,'#9cf6fc91');line.addColorStop(.50,'#effffa');line.addColorStop(.53,'#9cf6fc91');line.addColorStop(1,'#78edff00');
    c.fillStyle=line;c.fillRect(sc.w*.5-len*.38,h+size*.85,len*.76,1);
    const subtitle='THE FIRST TIDE',s=Math.max(10,size*.173);
    c.font='500 '+s+'px "Segoe UI",sans-serif';
    c.fillStyle='#d3f6fa';c.globalAlpha=.8*alpha*ease(t,3.05,5.15);
    const pad=s*.53,total=c.measureText(subtitle).width+(subtitle.length-1)*pad;
    let left=(sc.w-total)/2;
    for(const l of subtitle){
      const n=c.measureText(l).width;
      c.fillText(l,left+n*.5,h+size*1.28);left+=n+pad;
    }
    c.restore();
  }
}
