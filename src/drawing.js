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
    let u=x/322+.16*Math.sin(y*.004),v=y/270;
    const a=field(u*1.4,v*1.4),b=field(u+.74,v+10);
    let m=fb(u+.86*a,v+.9*b),t=fb(2.8*u+m*2,2.8*v+m*2);
    let fil=1-Math.abs(t*2-1);
    let ink=Math.max(0,m-.33),cloud=(ink*ink*1.7+.019)*(.45+fil*fil+2*t*t);
    let g=field(u*.92+1,v+4),swirl=field(u*4+t,v*4+t);
    let d=Math.min(1,Math.max(0,1.23-1.9*((x/1300-.5)**2+(y/900-.5)**2)));
    const violet=Math.max(0,g-.48)*cloud*4;
    // Violet is concentrated in the deep pockets. Sunlight filters
    // towards blue-green in the upper layers, brightest in suspended silt.
    const dust=rand.normal()*.71;
    const shaft=(x/1300-.34+.024*(t-.5))/(.37+y/900);
    const rays=.36*field(shaft*6,1)+.2*field(shaft*23,4)+.14*field(shaft*69,7);
    const down=Math.max(0,1.18-y/712);
    const water=down*down*Math.max(0,rays-.18)*(.67+.73*t)*Math.max(.0,1-.68*shaft*shaft);
    const glimmer=.0016/(.009+Math.abs(t-.54));
    pixels.data[i++]=2.4+((5+6*swirl)*cloud+15*violet)*d+3*water+dust;
    pixels.data[i++]=7+((34+8*swirl)*cloud+3*m-4*violet+glimmer*15)*d+49*water+dust;
    pixels.data[i++]=17+((59+12*swirl)*cloud+9*m+8*violet+glimmer*25)*d+61*water+dust;
    pixels.data[i++]=255;
  }
  c.putImageData(pixels,0,0);
  c.globalCompositeOperation='lighter';
  for(let k=0;k<2300;k++){
    const x=rand.range(0,1300),y=rand.range(0,900),size=rand.next()**4;
    c.globalAlpha=rand.range(.03,.22)*(.48+size);c.fillStyle=rand.pick(['#58b3da','#788ddd','#6babda','#a0dbff']);
    circle(c,x,y,.23+size*.56);
    if(rand.next()<.04)fade(c,x,y,rand.range(2,6),'#518ae9',rand.range(.05,.22));
  }
  c.globalAlpha=1;
  return cv;
}
// Build the large, seed-specific background outside the animation thread.
// The worker is self-contained even in the single-file offline release.
// A browser without OffscreenCanvas uses the same algorithm synchronously.
function prepareTexture(seed){
  if(typeof Worker!=='function'||typeof OffscreenCanvas!=='function')return Promise.resolve(null);
  return new Promise(resolve=>{
    let worker,url,timeout;
    const finish=result=>{
      clearTimeout(timeout);worker?.terminate();if(url)URL.revokeObjectURL(url);resolve(result);
    };
    try{
      const code=['const TAU=Math.PI*2,makeCanvas=(w,h)=>new OffscreenCanvas(w,h),lerp=(a,b,t)=>a+(b-a)*t;',
        hashSeed,Stream,circle,fade,texture,
        'onmessage=e=>{const image=texture(e.data).transferToImageBitmap();postMessage(image,[image])}'].join('\n');
      url=URL.createObjectURL(new Blob([code],{type:'text/javascript'}));
      worker=new Worker(url);
      timeout=setTimeout(()=>finish(null),5500);
      worker.onmessage=e=>finish(e.data);worker.onerror=e=>{e.preventDefault();finish(null)};
      worker.postMessage(seed);
    }catch{finish(null)}
  });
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
// Project sunlight through a periodic, sloping surface. Ray density on the
// plane below produces fine, folded caustics without tracing on every frame.
class WaterLight {
  constructor(ctx,seed){
    const n=560,rnd=new Stream('refraction '+seed);
    const nx=new Float32Array(n*n),ny=new Float32Array(n*n);
    const flux=new Float32Array(n*n),phase=new Float32Array(n);
    for(let i=0;i<n;i++)phase[i]=Math.sin(TAU*i/n);
    for(let j=0;j<21;j++){
      const angle=rnd.range(0,TAU),freq=rnd.range(3,18),a=Math.round(freq*Math.cos(angle));
      const b=Math.round(freq*Math.sin(angle)),p=rnd.int(n),power=42/(freq*freq);
      for(let y=0;y<n;y++){
        let k=(n*20+p+y*b)%n;
        for(let i=y*n,last=i+n;i<last;i++){
          const d=phase[k]*power;
          nx[i]+=a*d;ny[i]+=b*d;
          k+=a;if(k<0)k+=n;else if(k>=n)k-=n;
        }
      }
    }
    for(let j=0;j<n*n;j++){
      const x=(n+(j%n)+nx[j])%n,y=(n+Math.floor(j/n)+ny[j])%n;
      const i=Math.floor(x),u=x-i,k=Math.floor(y),v=y-k;
      const r=(i+1)%n,p=k*n,q=(k+1)%n*n;
      flux[p+i]+=(1-u)*(1-v);flux[p+r]+=u*(1-v);
      flux[q+i]+=(1-u)*v;flux[q+r]+=u*v;
    }
    const tile=makeCanvas(n,n),pen=tile.getContext('2d'),im=pen.createImageData(n,n);
    for(let j=0;j<n*n;j++){
      const l=j%n,row=j-l;
      const smooth=flux[j]*.62+.095*(flux[(j+n)%(n*n)]+flux[(j+n*n-n)%(n*n)]+flux[row+(l+1)%n]+flux[row+(l+n-1)%n]);
      const bright=Math.min(1,Math.max(0,(smooth-.75)*.28));
      im.data[4*j]=43;im.data[4*j+1]=176;im.data[4*j+2]=236;
      im.data[4*j+3]=255*bright;
    }
    pen.putImageData(im,0,0);
    this.fluxTile=tile;
    this.folds=ctx.createPattern(tile,'repeat');
    this.edge=makeCanvas(702,513);this.ctx=this.edge.getContext('2d');
    this.surf=this.ctx.createImageData(702,513);
    this.matrix=new DOMMatrix();
  }
  scatter(sc,tm){
    const c=sc.c,f=this.folds,m=this.matrix;
    const k=1+.21*Math.log(sc.z),drift=tm*.19;
    const x=(W/2-sc.cx)*sc.sx*k,y=(H/2-sc.cy)*sc.sy*k;
    c.save();c.globalCompositeOperation='lighter';c.fillStyle=f;
    for(let i=0;i<2;i++){
      const size=(i?.97:1.68)*k;
      const h=(i?-1.78:.43)+.036*Math.sin(drift+i*3);
      m.a=size*Math.cos(h);m.c=-size*Math.sin(h);
      m.b=-m.c*.71;m.d=m.a*.71;
      m.e=x+11*Math.cos(drift)+tm*(i?3:-6);m.f=y+tm*(i?6:2);
      f.setTransform(m);
      c.globalAlpha=((i?.039:.061)+.014*Math.sin(drift+i*3))*(.72+.28*ease(sc.z,1,5));
      c.fillRect(0,0,sc.w,sc.h);
    }
    c.restore();
  }
  shore(c,relief,level,tm){
    const f=Math.floor(tm*14),a=this.surf.data;
    if(level!==this.level){
      this.level=level;this.frame=-1;
      const shoals=this.shoals=[];a.fill(0);
      const stride=relief.w,src=relief.elev;
      for(let row=0,i=0;row<this.edge.height;row++)for(let x=0;x<this.edge.width;x++,i++){
        const v=(row*2+1)*stride+x*2+1;
        const h=(src[v]+src[v-1]+src[v-stride]+src[v-stride-1])/32-level;
        if(h>1||h< -12)continue;
        a[4*i]=94;a[4*i+1]=229;a[4*i+2]=255;
        shoals.push(4*i+3,h,.079*x+.043*row+.64*Math.sin(x*.33+row*.21)+relief.shade[v]*.043,1+h/12);
      }
    }
    if(f!==this.frame){
      this.frame=f;
      const data=this.shoals,t=f/14;
      for(let i=0;i<data.length;i+=4){
        const h=data[i+1],s=data[i+2];
        const crest=.5+.5*Math.cos(h*.87-2.06*t+.82*Math.sin(s-.68*t));
        const pulse=.56+.44*Math.cos(.87*t+s);
        const energy=crest*crest*crest;
        a[data[i]]=data[i+3]*(6+energy*energy*(19+55*pulse));
      }
      this.ctx.putImageData(this.surf,0,0);
    }
    c.save();c.globalCompositeOperation='lighter';
    c.drawImage(this.edge,-270,-270,W+540,H+540);c.restore();
  }
  // A bow wave spreads along the velocity vector. Each fin sheds a curved
  // crest whose bend comes from the measured change of direction.
  wake(c,a,x,y,r,tm,opacity,pixels){
    const f=a.f,vx=f[18],vy=f[19],speed=Math.hypot(vx,vy);
    if(speed<5||pixels<5||a.groundBlend>.8)return;
    const power=opacity*(1-a.groundBlend)*Math.min(.95,speed/64);
    const phase=tm*(2.6+.014*speed)+a.id*13.35;
    const turn=clamp((Math.cos(f[21])*vy-Math.sin(f[21])*vx)/(speed+1),-.4,.4);
    const detail=pixels>26;
    c.save();c.translate(x,y);c.rotate(Math.atan2(vy,vx));c.scale(r,r);
    c.globalCompositeOperation='lighter';c.lineCap='round';
    const sheen=c.createLinearGradient(-3.25,0,1.42,0);
    sheen.addColorStop(0,'#23679e00');sheen.addColorStop(.44,'#61d2f9a8');
    sheen.addColorStop(.70,'#85deffbd');sheen.addColorStop(1,'#64f1ff00');
    c.strokeStyle=sheen;
    for(let side=-1;side<=1;side+=2){
      c.scale(1,side);
      const p=phase+.43*side;
      for(let j=0;j<(detail?4:2);j++){
        const fold=(p/TAU+j/(detail?4:2))%1;
        const u=fold*fold*(3-2*fold),crest=1.02+.62*u+turn*side*.7;
        const offset=.28*u+.05*Math.sin(p);
        const curl=.31+.27*Math.sin(2*p+.3*j);
        c.beginPath();
        c.moveTo(1+offset,.10+offset);
        c.bezierCurveTo(1.01+offset,.77,.52+.06*Math.sin(p),crest,-.40-u*.98,crest+.14);
        c.bezierCurveTo(-1.36-u,crest+.19,-1.38-u,crest+curl,-2.98-u*.56,crest+curl+.39);
        const a0=power*Math.sin(fold*Math.PI);
        c.lineWidth=detail?.064:.16;c.globalAlpha=a0*.12;c.stroke();
        c.lineWidth=detail?.012:.053;c.globalAlpha=a0*.41;c.stroke();
      }
      if(detail){
        // Two staggered, counter-rotating vortices tumble off the lobes.
        const u=(p/TAU+.23*side+1)%1;
        const centerX=-.5-2.54*u,centerY=1+.48*u+turn*side*.58;
        c.globalAlpha=.23*power*Math.sin(u*Math.PI);c.lineWidth=.009;
        c.beginPath();
        for(let j=0;j<=21;j++){
          const a=j*.28+.9*u,v=(1-j/24)*(.22+.34*u);
          c.lineTo(centerX+Math.cos(a)*v*1.45,centerY+Math.sin(a)*v*.72);
        }
        c.stroke();
        // Fine spray follows each fin and vanishes after one eddy turnover.
        c.fillStyle='#bdfbff';
        for(let j=0;j<14;j++){
          const age=(.103*p+.618*j)%1;
          const d=1.02+.49*age+.18*Math.sin(j*3.74+p*.45)+turn*side*.66;
          const px=.2-age*(2.1+speed*.013)+.19*Math.cos(j*1.38);
          c.globalAlpha=power*Math.sin(age*Math.PI)*(.28+.17*Math.cos(j));
          circle(c,px,d,.003+.006*(.5+.5*Math.sin(j*3.68)));
        }
      }
      c.scale(1,side);
    }
    c.restore();
  }
}
class Scene {
  constructor(canvas){
    this.canvas=canvas;this.c=canvas.getContext('2d',{alpha:false});
    this.z=1;this.cx=W/2;this.cy=H/2;this.trails=true;this.bonds=false;
    this.oceanLight=true;this.nutrients=true;this.signals=false;this.rich=false;this.names=false;this.afterglow=false;this.echo=makeCanvas(60,39);
    this.points=[];this.dots=[];this.relief=null;this.fert=makeCanvas(12,8);
    this.select=0;this.hover=0;this.highlight=-1;this.follow=false;
    this.seed=null;
  }
  changeSeed(seed,background=null){
    if(this.bg && this.seed===seed)return;
    this.seed=seed;
    this.bg?.close?.();this.bg=background||texture(seed);this.lastLevel=-1;this.relief=null;
    this.surface=new WaterLight(this.c,seed);
    // Soft suspended plankton sit above and below the focal plane.
    const fleck=this.fleck=makeCanvas(96,96),c=fleck.getContext('2d');
    const blur=c.createRadialGradient(48,48,1,48,48,48);
    for(const [d,a] of [[0,'73'],[.29,'64'],[.42,'9b'],[.47,'99'],[.58,'29'],[.78,'10'],[1,'00']])blur.addColorStop(d,'#77cfef'+a);
    c.fillStyle=blur;c.fillRect(0,0,96,96);
    const random=new Stream(seed);
    this.dots=Array.from({length:118},()=>[random.range(-150,W+150),random.range(-120,H+120),random.range(.35,1.6),random.range(0,TAU)]);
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
      if(r<Math.max(17,(p.screenR||p.r*this.z*this.sc)*1.44+6) && r<d){best=p;d=r}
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
  terrain(w,tm){
    const lv=w.api.level(),c=this.c;
    if(lv<256){
      if(!this.relief){this.relief=new Relief();this.relief.sample(w.topo,w.seed)}
      if(this.lastLevel!==lv){this.lastLevel=lv;this.relief.paint(lv)}
      this.relief.draw(c);
      if(!this.rich&&!this.afterglow)this.surface.shore(c,this.relief,lv,tm);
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
      if(o.elapsed<7.85){o.space(c);return}
      o.backdrop(c);
      organism(c,o.a,o.x,o.y,o.r*o.birth,tm,1,true);
      o.onTop(c);o.space(c);return;
    }
    // A modest parallax shift makes zooming feel like moving through water.
    const driftX=width*.024*(1+Math.sin(tm*.15))+(this.cx/W-.5)*.06*width;
    const driftY=height*.018*(1+Math.cos(tm*.135))+(this.cy/H-.5)*.04*height;
    const target=w.get(this.select);
    if(target && this.follow){this.cx=target.x+target.f[18]*fraction/HZ;this.cy=target.y+target.f[19]*fraction/HZ}
    if(!deepSea(this,w,tm)){
      c.drawImage(this.bg,-.04*width-driftX,-.03*height-driftY,width*1.13,height*1.10);
      if(!this.rich&&!this.afterglow)this.surface.scatter(this,tm);
    }
    c.globalCompositeOperation='lighter';
    for(let i=0;i<42;i++){
      const [x,y,d,ph]=this.dots[i],depth=i%4===0?1.9:.8;
      const radius=(.65+d*d*5)*(1+.042*z)*depth;
      const px=x/W*width+Math.cos(tm*.073+ph)*34-driftX*depth;
      const py=y/H*height+Math.sin(tm*.11+ph)*22-driftY*depth;
      glow(c,this.fleck,px,py,radius,(.088+.065*Math.sin(tm*.42+ph))*(1-.42*depth));
    }
    c.globalCompositeOperation='source-over';
    const tx=ox-this.cx*z*sx,ty=oy-this.cy*z*sy;
    c.save();c.translate(tx,ty);c.scale(sx*z,sy*z);
    this.terrain(w,tm);
    const left=-tx/(sx*z),right=(width-tx)/(sx*z),top=-ty/(sy*z),bottom=(height-ty)/(sy*z);
    if(w.h[12]&&!this.rich&&!this.afterglow){
      const dark=1-(w.api.daylight?.()??1);
      c.save();c.fillStyle='rgba(0,5,34,'+(.47*dark)+')';
      c.fillRect(-tx/(sx*z),-ty/(sy*z),width/(sx*z),height/(sy*z));c.restore();
    }
    c.globalCompositeOperation='lighter';
    c.fillStyle='#78d8fb';
    for(let [x,y,d,ph] of this.dots){
      if(x<left-30||x>right+30||y<top-18||y>bottom+18)continue;
      c.globalAlpha=.115+.087*Math.sin(tm*.63+ph);circle(c,x+Math.sin(tm*.09+ph)*26,y+Math.cos(tm*.18+ph)*12,d/Math.sqrt(z));
    }
    c.globalAlpha=1;
    if(this.nutrients)for(let k=0;k<1280;k+=4){
      let type=w.lightI[k+2];if(!type)continue;
      const x=w.lightF[k],y=w.lightF[k+1];
      if(x<left-26||x>right+26||y<top-26||y>bottom+26)continue;
      const q=.83+.17*Math.sin(tm*2+k);
      if(type==1){
        const nearby=sc*z>1.5;
        glow(c,nutrient,x,y,11,q*.44);
        glow(c,this.fleck,x,y,7.2*q,q*.55);
        glow(c,nutrient,x-.48,y-.29,3.7*q,.93);
        if(nearby){
          glow(c,spark,x-.92,y-.79,1.18,q);
        }else{c.globalAlpha=q*.68;c.fillStyle='#abe6d4';circle(c,x,y,1.86*q);c.globalAlpha=1}
      }else{
        const magnified=sc*z>1.4;
        glow(c,spark,x,y,24,q*(magnified?.35:.6));
        glow(c,this.fleck,x,y,22+q,.47);
        if(magnified){
          c.save();c.beginPath();c.ellipse(x,y,10+q,8+q*2,tm*.42,0,TAU);c.clip();
          c.globalAlpha=.18;c.drawImage(cellOptics.mist(0),x-11,y-11,22,22);c.restore();
          c.lineWidth=.12;c.strokeStyle='#a5dbff6b';
          c.beginPath();c.ellipse(x,y,10+q,8+q*2,tm*.42,1.6,4.8);c.stroke();
        }
        for(let i=0;i<3;i++){
          let a=tm*.7+i*TAU/3,mx=x+4.5*Math.cos(a),my=y+4.5*Math.sin(a);
          if(magnified){
            glow(c,this.fleck,mx,my,6,.65);
            glow(c,nutrient,mx-.43,my-.24,4.8,.78);
            glow(c,nutrient,mx-1.04,my-.56,1.82,.88);
          }
          else{c.fillStyle='#b4edf5e8';circle(c,mx,my,1.64)}
        }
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
      // Include recent paths crossing the viewport even if the head is outside.
      if(x<left-245||x>right+245||y<top-245||y>bottom+245)continue;
      if(this.trails&&!this.afterglow&&!this.rich&&Math.abs(x-this.cx)<this.w/(sx*z)+4*r&&Math.abs(y-this.cy)<this.h/(sy*z)+4*r)
        this.surface.wake(c,a,x,y,r,tm,alpha,r*sc*z);
      if(this.trails&&a.groundBlend<.5)trail(c,a,x,y,r,tm,alpha*(1-2*a.groundBlend),r*sc*z);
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
      c.globalAlpha=.77*(1-age/1.3);c.strokeStyle=col;c.lineWidth=1.8/Math.max(1,sc*z*.72);
      if(q&&p && e.type!==2){c.beginPath();c.moveTo(p.x,p.y);c.lineTo(q.x,q.y);c.stroke()}
      c.beginPath();c.arc(e.x,e.y,8+age*32,0,TAU);c.stroke();c.globalAlpha=1;
    }
    c.restore();
    if(this.opening)this.opening.backdrop(c);
    for(const {a,px,py,r,alpha} of this.points){
      const padding=Math.max(74,r*sc*z*3.2);
      if(px< -padding||py< -padding||px>width+padding||py>height+padding)continue;
      const hero=this.opening?.id===a.id;
      const amount=this.opening&&!hero?this.opening.toWorld:1;
      if(!amount)continue;
      organism(c,a,px,py,r*sc*z*(hero?this.opening.birth:1),tm,alpha*amount,z>1.8);
      if(!this.quiet&&(a.id===this.select||a.id===this.hover)){
        c.strokeStyle=a.id===this.select?'#f3faff':'#c4d3eaad';c.lineWidth=1.35;
        const d=r*sc*z*1.52+9;
        for(let i=0;i<4;i++){c.beginPath();c.arc(px,py,d,i*1.571+.25,(i+1)*1.571-.25);c.stroke()}
      }
      if(!this.quiet&&!this.opening && (a.id===this.select||this.names)){
        c.font='500 12px "Segoe UI", sans-serif';c.fillStyle='#edf9ff';c.textAlign='center';c.shadowBlur=6;c.shadowColor='#000';
        c.fillText(a.name,px,py-r*sc*z*1.52-15);c.shadowBlur=0;
      }
    }
    if(this.opening)this.opening.onTop(c);
  }
}
