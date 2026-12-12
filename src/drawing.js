const makeCanvas=(w,h)=>Object.assign(document.createElement('canvas'),{width:w,height:h});
function circle(c,x,y,r){c.beginPath();c.arc(x,y,r,0,TAU);c.fill()}
function fade(c,x,y,r,col,alpha=1){
  const g=c.createRadialGradient(x,y,0,x,y,r);
  g.addColorStop(0,col);g.addColorStop(1,col+'00');
  c.globalAlpha=alpha;c.fillStyle=g;c.fillRect(x-r,y-r,r*2,r*2);c.globalAlpha=1;
}
function texture(seed){
  // A warped multiscale density field. Only the backdrop uses it, once per seed.
  const rand=new Stream(seed), values=Float32Array.from({length:65536},()=>rand.next());
  function field(x,y){
    const u=Math.floor(x),v=Math.floor(y);x-=u;y-=v;
    x=x*x*(3-2*x);y=y*y*(3-2*y);
    const k=(u+v*256)&65535;
    return lerp(lerp(values[k],values[(k+1)&65535],x),lerp(values[(k+256)&65535],values[(k+257)&65535],x),y);
  }
  function fb(x,y){
    let t=0,amp=.52;
    for(let i=0;i<6;i++){
      t+=amp*field(x,y);amp*=.52;
      const nx=x*1.81+y*.94+5;y=y*1.81-x*.94+51;x=nx;
    }
    return t;
  }
  let cv=makeCanvas(1300,900),c=cv.getContext('2d'),pixels=c.createImageData(cv.width,cv.height);
  let i=0;
  for(let y=0;y<cv.height;y++)for(let x=0;x<cv.width;x++){
    let u=x/290,v=y/290;
    const a=field(u*1.4,v*1.4),b=field(u+.74,v+10);
    let m=fb(u+.86*a,v+.9*b),t=fb(2.8*u+m*2,2.8*v+m*2);
    let fil=1-Math.abs(t*2-1);
    let ink=Math.max(0,m-.33),cloud=(ink*ink*1.7+.019)*(.45+fil*fil+2*t*t);
    let g=field(u*.92+1,v+4),swirl=field(u*4+t,v*4+t);
    let d=Math.min(1,Math.max(0,1.23-1.9*((x/1300-.5)**2+(y/900-.5)**2)));
    const violet=Math.max(0,g-.48)*cloud*4;
    const dust=rand.normal()*.95;
    pixels.data[i++]=4+((8+7*swirl)*cloud+22*violet)*d+dust;
    pixels.data[i++]=9+((32+12*swirl)*cloud+1.8*m-9*violet)*d+dust;
    pixels.data[i++]=21+((63+15*swirl)*cloud+6*m+11*violet)*d+dust;
    pixels.data[i++]=255;
  }
  c.putImageData(pixels,0,0);
  c.globalCompositeOperation='lighter';
  for(let k=0;k<5400;k++){
    const x=rand.range(0,1300),y=rand.range(0,900),size=rand.next()**4;
    c.globalAlpha=rand.range(.03,.29)*(.48+size);c.fillStyle=rand.pick(['#58b3da','#788ddd','#6babda','#a0dbff']);
    circle(c,x,y,.23+size*.56);
    if(rand.next()<.04)fade(c,x,y,rand.range(2,6),'#518ae9',rand.range(.05,.22));
  }
  c.globalAlpha=1;
  return cv;
}
function glowSprite(col){
  const cv=makeCanvas(192,192),c=cv.getContext('2d');
  const g=c.createRadialGradient(96,96,0,96,96,96);
  for(const [p,a] of [[0,'ff'],[.13,'be'],[.25,'66'],[.42,'29'],[.68,'0b'],[1,'00']])g.addColorStop(p,col+a);
  c.fillStyle=g;c.fillRect(0,0,192,192);
  return cv;
}
const halos=COLORS.map(glowSprite),spark=glowSprite('#74dcff'),nutrient=glowSprite('#91f8dd');
function glow(c,img,x,y,r,alpha){
  c.globalAlpha=alpha;c.drawImage(img,x-r,y-r,r*2,r*2);c.globalAlpha=1;
}
class Scene {
  constructor(canvas){
    this.canvas=canvas;this.c=canvas.getContext('2d',{alpha:false});
    this.z=1;this.cx=W/2;this.cy=H/2;this.trails=true;this.bonds=false;
    this.nutrients=true;this.signals=false;this.rich=false;this.names=false;this.afterglow=false;this.echo=makeCanvas(60,39);
    this.points=[];this.dots=[];this.relief=null;this.fert=makeCanvas(12,8);
    this.select=0;this.hover=0;this.highlight=-1;this.follow=false;
    this.seed=null;
  }
  changeSeed(seed){
    if(this.bg && this.seed===seed)return;
    this.seed=seed;
    this.bg=texture(seed);this.lastLevel=-1;this.relief=null;
    const random=new Stream(seed);
    this.dots=Array.from({length:190},()=>[random.range(-150,W+150),random.range(-120,H+120),random.range(.35,1.6),random.range(0,TAU)]);
  }
  reset(){this.z=1;this.cx=W/2;this.cy=H/2;this.follow=false}
  resize(right=0){
    const cv=this.canvas,rect=cv.getBoundingClientRect(),dpr=this.dpr=Math.min(2,window.devicePixelRatio||1);
    this.w=rect.width;this.h=rect.height;cv.width=Math.round(rect.width*dpr);cv.height=Math.round(rect.height*dpr);
    this.fieldW=rect.width-right;this.fieldH=rect.height-(this.w<600?200:163);
    this.ox=this.fieldW*.5;this.oy=this.fieldH*.5+(this.w<600?82:68);
    this.sx=this.fieldW/W;this.sy=this.fieldH/H;
    if(this.sx>this.sy*1.42)this.sx=this.sy*1.42;
    if(this.sy>this.sx*1.7)this.sy=this.sx*1.7;
    this.sc=Math.sqrt(this.sx*this.sy);
  }
  toWorld(x,y){return [(x-this.ox)/(this.z*this.sx)+this.cx,(y-this.oy)/(this.z*this.sy)+this.cy]}
  pick(x,y){
    let best=null,d=Infinity;
    for(let p of this.points){
      const r=Math.hypot(x-p.px,y-p.py);
      if(r<Math.max(17,p.r*this.z*this.sc*1.44+6) && r<d){best=p;d=r}
    }
    return best;
  }
  zoom(value,x=this.ox,y=this.oy){
    const [u,v]=this.toWorld(x,y);this.z=clamp(value,1,12);
    if(!this.follow){
      this.cx=u-(x-this.ox)/(this.z*this.sx);
      this.cy=v-(y-this.oy)/(this.z*this.sy);
      this.bound();
    }
  }
  bound(){this.cx=clamp(this.cx,W/2/this.z,W-W/2/this.z);this.cy=clamp(this.cy,H/2/this.z,H-H/2/this.z)}
  terrain(w){
    const lv=w.api.level(),c=this.c;
    if(lv<256){
      if(!this.relief){this.relief=new Relief();this.relief.sample(w.topo,w.seed)}
      if(this.lastLevel!==lv){this.lastLevel=lv;this.relief.paint(lv)}
      this.relief.draw(c);
    }
    if(this.afterglow){
      const pen=this.echo.getContext('2d'),pixels=pen.createImageData(60,39);
      for(let i=0;i<2340;i++){
        const u=w.traces[i],v=w.traces[2340+i],a=u/(.06+u),b=v/(.06+v),s=a+b+.00001;
        pixels.data.set([(48*a+245*b)/s,(192*a+68*b)/s,(246*a+201*b)/s,Math.min(112,120*s)],i*4);
      }
      pen.putImageData(pixels,0,0);c.drawImage(this.echo,0,0,W,H);
    }
    if(this.rich){
      const ctx=this.fert.getContext('2d');const img=ctx.createImageData(12,8);
      for(let i=0;i<96;i++)img.data.set([38,228,170,160*w.field[i]],i*4);
      ctx.putImageData(img,0,0);c.drawImage(this.fert,0,0,W,H);
    }
  }
  draw(w,fraction=0){
    const {c,w:width,h:height,sx,sy,sc,dpr,z,ox,oy}=this;
    const tm=(w.tick+fraction)/HZ;
    c.setTransform(dpr,0,0,dpr,0,0);c.fillStyle='#050b1a';c.fillRect(0,0,width,height);
    if(this.opening&&!this.opening.toWorld){
      const o=this.opening;
      this.points.length=0;
      o.backdrop(c);
      organism(c,o.a,o.x,o.y,o.r*o.birth,tm,1,true);
      o.onTop(c);return;
    }
    c.drawImage(this.bg,0,0,width,height);
    let target=w.get(this.select);
    if(target && this.follow){this.cx=target.x+target.f[18]*fraction/HZ;this.cy=target.y+target.f[19]*fraction/HZ}
    const tx=ox-this.cx*z*sx,ty=oy-this.cy*z*sy;
    c.save();c.translate(tx,ty);c.scale(sx*z,sy*z);
    this.terrain(w);
    c.globalCompositeOperation='lighter';
    c.fillStyle='#78d8fb';
    for(let [x,y,d,ph] of this.dots){
      c.globalAlpha=.16+.12*Math.sin(tm*.78+ph);circle(c,x+Math.sin(tm*.09+ph)*26,y+Math.cos(tm*.18+ph)*12,d/Math.sqrt(z));
    }
    c.globalAlpha=1;
    if(this.nutrients)for(let k=0;k<1280;k+=4){
      let type=w.lightI[k+2];if(!type)continue;
      const x=w.lightF[k],y=w.lightF[k+1],q=.83+.17*Math.sin(tm*2+k);
      if(type==1){
        glow(c,nutrient,x,y,13,q*.54);
        c.globalAlpha=q*.74;c.fillStyle='#abe6d4';circle(c,x,y,2.45*q);c.globalAlpha=1;
      }else{
        glow(c,spark,x,y,24,q*.6);
        c.strokeStyle='#9aefff80';c.lineWidth=.91;
        c.beginPath();c.ellipse(x,y,10+q,8+q*2,tm*.42,0,TAU);c.stroke();
        c.strokeStyle='#76a8d063';c.beginPath();c.ellipse(x,y,7+q*2,12+q,-tm*.3,0,TAU);c.stroke();
        for(let k=0;k<3;k++){let a=tm*.7+k*TAU/3;c.fillStyle='#a1e6f1c9';circle(c,x+4.5*Math.cos(a),y+4.5*Math.sin(a),1.6)}
      }
    }
    c.globalCompositeOperation='source-over';
    this.points.length=0;
    for(let i=0;i<w.count;i++){
      const a=w.slots[i],x=a.x+a.f[18]*fraction/HZ,y=a.y+a.f[19]*fraction/HZ;
      const age=(w.tick-a.n[4])/HZ;
      const r=(11.25+13.5*a.g[2])*(.65+.35*Math.min(1,age/(23+13*a.g[2])));
      const alpha=this.highlight===-1||this.highlight===a.clan||this.select===a.id?1:.17;
      this.points.push({a,x,y,px:x*sx*z+tx,py:y*sy*z+ty,r,alpha});
      if(this.trails)trail(c,a,x,y,r,tm,alpha);
      if(this.signals && Math.abs(a.calls[3])>.12){
        const sign=a.calls[3]>0,phase=(tm*.73+i)%1;
        c.lineWidth=2.1;c.strokeStyle=sign?'#86e7ff':'#f992fc';
        c.globalAlpha=Math.abs(a.calls[3])*(1-phase)*.88;c.beginPath();c.arc(x,y,14+phase*(100+a.g[1]*56),0,TAU);c.stroke();c.globalAlpha=1;
      }
    }
    if(this.bonds)for(const {a,x,y} of this.points){
      if(target && a!==target)continue;
      for(let k=62;k<72;k+=2){
        const trust=a.f[k+1];
        if(Math.abs(trust)<.26)continue;
        const b=w.get(a.n[k]);if(!b)continue;
        c.globalAlpha=Math.abs(trust)*.62;c.strokeStyle=trust>0?'#65ffc0':'#ff6a93';c.lineWidth=a===target?1.9:1.15;
        c.setLineDash([4,6]);c.beginPath();c.moveTo(x,y);c.lineTo(b.x,b.y);c.stroke();
      }
      c.setLineDash([]);c.globalAlpha=1;
    }
    for(const e of w.events(w.h[11]-25)){
      const age=(w.tick-e.t+fraction)/HZ;
      if(age>=1.3||![2,4,5,7,8,10,12,13].includes(e.type))continue;
      const p=w.get(e.a),q=w.get(e.b);
      let col=e.type===5||e.type===12?'#fb7195':e.type===2?COLORS[e.ca]:'#81f9ce';
      c.globalAlpha=.77*(1-age/1.3);c.strokeStyle=col;c.lineWidth=1.8;
      if(q&&p && e.type!==2){c.beginPath();c.moveTo(p.x,p.y);c.lineTo(q.x,q.y);c.stroke()}
      c.beginPath();c.arc(e.x,e.y,8+age*32,0,TAU);c.stroke();c.globalAlpha=1;
    }
    c.restore();
    if(this.opening)this.opening.backdrop(c);
    for(const {a,px,py,r,alpha} of this.points){
      if(px< -80||py< -80||px>width+80||py>height+80)continue;
      const hero=this.opening?.id===a.id;
      const amount=this.opening&&!hero?this.opening.toWorld:1;
      if(!amount)continue;
      organism(c,a,px,py,r*sc*z*(hero?this.opening.birth:1),tm,alpha*amount,z>1.8);
      if(a.id===this.select||a.id===this.hover){
        c.strokeStyle=a.id===this.select?'#f3faff':'#c4d3eaad';c.lineWidth=1.35;
        const d=r*sc*z*1.52+9;
        for(let i=0;i<4;i++){c.beginPath();c.arc(px,py,d,i*1.571+.25,(i+1)*1.571-.25);c.stroke()}
      }
      if(!this.opening && (a.id===this.select||this.names)){
        c.font='500 12px "Segoe UI", sans-serif';c.fillStyle='#edf9ff';c.textAlign='center';c.shadowBlur=6;c.shadowColor='#000';
        c.fillText(a.name,px,py-r*sc*z*1.52-15);c.shadowBlur=0;
      }
    }
    if(this.opening)this.opening.onTop(c);
  }
}
