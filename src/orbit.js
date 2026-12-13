// One optical scene, from the outer limb of a planet through its cloud layer.
// The horizon is the tangent of a ray against the same globe as the ocean.
// World coordinates are independent of the simulation's random stream.
class OrbitalPrelude {
  constructor(){
    this.cv=makeCanvas(1,1);
    try{
      const g=this.gl=this.cv.getContext('webgl2',{alpha:false,antialias:false,depth:false,stencil:false});
      if(!g)return;
      const shader=(kind,source)=>{
        const s=g.createShader(kind);g.shaderSource(s,source);g.compileShader(s);
        if(!g.getShaderParameter(s,g.COMPILE_STATUS))throw Error(g.getShaderInfoLog(s));
        return s;
      };
      const p=this.program=g.createProgram();
      const vert=shader(g.VERTEX_SHADER,`#version 300 es
      void main(){
        gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.);
      }`);
      const frag=shader(g.FRAGMENT_SHADER,OrbitalPrelude.fragment);
      g.attachShader(p,vert);g.attachShader(p,frag);g.linkProgram(p);
      g.deleteShader(vert);g.deleteShader(frag);
      if(!g.getProgramParameter(p,g.LINK_STATUS))throw Error(g.getProgramInfoLog(p));
      g.useProgram(p);
      this.clock=g.getUniformLocation(p,'t');
      this.size=g.getUniformLocation(p,'size');
      this.noise=g.createTexture();
      g.bindTexture(g.TEXTURE_2D,this.noise);
      g.texImage2D(g.TEXTURE_2D,0,g.RGBA8,512,512,0,g.RGBA,g.UNSIGNED_BYTE,this.field());
      g.generateMipmap(g.TEXTURE_2D);
      g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MIN_FILTER,g.LINEAR_MIPMAP_LINEAR);
      g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MAG_FILTER,g.LINEAR);
      g.uniform1i(g.getUniformLocation(p,'field'),0);
      const ext=g.getExtension('WEBGL_debug_renderer_info');
      OrbitalPrelude.soft=this.soft=!!(ext&&/swiftshader|llvmpipe|basic render/i.test(g.getParameter(ext.UNMASKED_RENDERER_WEBGL)));
    }catch(err){console.warn('Celestial scene using Canvas fallback',err);this.dispose()}
  }
  field(){
    if(OrbitalPrelude.map)return OrbitalPrelude.map;
    const r=new Stream('pelagic-night'),noise=Float32Array.from({length:65536},()=>r.next());
    const map=new Uint8ClampedArray(512*512*4);
    for(let y=0,k=0;y<512;y++)for(let x=0;x<512;x++){
      let density=0,curl=0,weight=.405;
      for(let m=8;m<=256;m*=2){
        let u=x*m/512,v=y*m/512,i=u|0,j=v|0;
        u-=i;v-=j;u*=u*(3-2*u);v*=v*(3-2*v);
        const ii=(i+1)%m,a=(j<<8),b=(((j+1)%m)<<8);
        const val=lerp(lerp(noise[a+i],noise[a+ii],u),lerp(noise[b+i],noise[b+ii],u),v);
        density+=weight*(val-.5);
        curl+=weight*(.5-Math.abs(val-.5)*2);
        weight*=.643;
      }
      map[k++]=129+density*419;map[k++]=138+curl*376;
      map[k++]=r.next()*255;map[k++]=r.next()*255;
    }
    return OrbitalPrelude.map=map;
  }
  draw(c,sc,t){
    if(sc.w<=0||sc.h<=0)return;
    const g=this.gl;
    if(!g||g.isContextLost()){this.fallback(c,sc,t);return}
    const ratio=Math.min(sc.dpr||1,Math.sqrt((this.soft?660000:sc.fullDetail||sc.filmCapture?3840*2160:2400000)/(sc.w*sc.h)));
    const w=Math.ceil(sc.w*ratio),h=Math.ceil(sc.h*ratio);
    if(this.cv.width!==w||this.cv.height!==h){this.cv.width=w;this.cv.height=h;g.viewport(0,0,w,h)}
    g.uniform2f(this.size,w,h);g.uniform1f(this.clock,t);
    g.drawArrays(g.TRIANGLES,0,3);
    c.drawImage(this.cv,0,0,sc.w,sc.h);
  }
  // Hardware acceleration is optional. Preserve the moving eclipse on Canvas 2D.
  fallback(c,sc,t){
    if(!this.sea){
      this.sea=makeCanvas(512,512);
      const ctx=this.sea.getContext('2d'),data=ctx.createImageData(512,512),m=this.field();
      for(let i=0;i<m.length;i+=4){
        const n=(m[i]*.7+m[i+1]*.3)/255,b=.05+n**3;
        data.data[i]=b*90;data.data[i+1]=b*193;data.data[i+2]=b*255;data.data[i+3]=255;
      }
      ctx.putImageData(data,0,0);
    }
    const w=sc.w,h=sc.h,x=w*.5,a=c.globalAlpha;
    c.save();c.drawImage(sc.bg,0,0,w,h);
    const drop=ease(t,5.1,6.94),rise=ease(t,3.91,5.36);
    const r=h*(.27+.12*t+.047*t*t+drop*5),y=h*(.2+.25*ease(t,0,4.65)-drop*.76);
    const sx=x+Math.min(w*.058,h*.09),sy=y+h*(.086-.197*rise);
    const pulse=Math.exp(-4*Math.abs(t-4.82))+.49*Math.exp(-9*Math.abs(t-.27));
    c.globalAlpha=a*(1-drop);
    c.shadowColor='#ffb585';c.shadowBlur=60;
    c.fillStyle='#fff1c7';circle(c,sx,sy,h*.053);
    c.shadowColor='#6995ff';c.shadowBlur=48;
    c.beginPath();c.arc(x,y+r,r,0,TAU);
    const g=c.createRadialGradient(x,y+r,r*.57,x,y+r,r);
    g.addColorStop(0,'#030715');g.addColorStop(.91,'#102342');g.addColorStop(.99,'#23548c');g.addColorStop(1,'#84ddff');
    c.fillStyle=g;c.fill();c.shadowBlur=0;
    c.save();c.clip();c.globalCompositeOperation='lighter';c.globalAlpha=a*(.39+.43*rise);
    const span=Math.min(w*1.4,2*r),height=Math.min(1.74*h,r*2)*(1-drop*.52);
    c.drawImage(this.sea,x-span*.5,y,span,height);c.restore();
    c.save();c.globalCompositeOperation='lighter';c.globalAlpha=a*Math.min(1,.15+.7*rise+.5*pulse)*(1-drop);
    const light=c.createRadialGradient(sx,sy,0,sx,sy,h*.63);
    light.addColorStop(0,'#fff9ed');light.addColorStop(.15,'#fdb645c3');light.addColorStop(1,'#9f345000');
    c.fillStyle=light;c.fillRect(0,0,w,h);
    c.translate(sx,sy-h*.04);c.rotate(.1-.24*rise);c.scale(1.9,.014);
    c.globalAlpha=a*pulse*(1-drop);fade(c,0,0,h*.68,'#ffcc77',c.globalAlpha);c.restore();
    const dive=ease(t,5.4,6.49),under=ease(t,6.82,7.61);
    c.globalAlpha=a*dive;
    const d=c.createLinearGradient(0,0,0,h);
    d.addColorStop(0,'#105364');d.addColorStop(1,'#03081a');
    c.fillStyle=d;c.fillRect(0,0,w,h);
    c.globalCompositeOperation='lighter';
    const zoom=1+1.4*ease(t,6.21,7.53);
    c.globalAlpha=a*dive*(1-under);
    c.drawImage(this.sea,x-x*zoom,-h*.38*(zoom-1),w*zoom,h*zoom);
    fade(c,x,h*.073,h*.76,'#ffe5af',a*dive*(1-under));
    c.globalCompositeOperation='source-over';c.globalAlpha=a*under*(.78-.58*Math.exp(-2.5*Math.abs(t-7.3)));
    c.fillStyle='#051125';c.fillRect(0,0,w,h);
    c.globalCompositeOperation='lighter';
    fade(c,w*.461,h*.503,h*.065,'#73e5ff',a*ease(t,7.86,8.7));
    c.restore();
  }
  dispose(){
    if(this.gl){
      this.gl.deleteTexture(this.noise);this.gl.deleteProgram(this.program);
      this.gl.getExtension('WEBGL_lose_context')?.loseContext();
    }
    this.gl=null;this.sea=null;this.cv.width=1;this.cv.height=1;
  }
}
OrbitalPrelude.fragment=`#version 300 es
precision highp float;
out vec4 result;
uniform vec2 size;
uniform sampler2D field;
uniform float t;
float sat(float x){return clamp(x,0.,1.);}
float pulse(float x,float rate){return exp(-rate*abs(x));}
vec2 cloud(vec2 p){return texture(field,p).rg;}
float stars(vec2 p,float v){
  vec2 flash=textureLod(field,(floor(p)+.5)/512.,0.).ba;
  vec2 coord=(fract(p)-.5)/v;
  return smoothstep(.927,1.,flash.x)*exp(-dot(coord,coord)*34.)*(.4+.64*flash.y);
}
vec3 universe(vec2 p){
  vec2 q=mat2(.9,-.436,.436,.9)*p;
  q.y+=.05*sin(q.x*4.)-.035;
  vec2 haz=cloud(q*.265);vec2 small=cloud(q*1.3+.085*haz);
  float veil=exp(-abs(q.y+haz.y*.32-.30)*7.1);
  float m=pow(sat(haz.x*.49+small.x*.35+small.y*.37-.07),2.);
  vec3 rgb=vec3(.008,.016,.051)+vec3(.092,.071,.22)*haz.x*haz.y;
  rgb+=mix(vec3(.14,.47,.68),vec3(.6,.19,.52),haz.x)*m*(veil+.17);
  rgb+=vec3(.77,.86,1.)*(.65*stars(p*280.,.62)+.95*stars(p*106.+.5,.72)+.14*stars(p*57.,1.7));
  // A sibling world. The two halves of its ring cross in front of and behind it.
  vec2 v=p-vec2(-.43,.258);
  v=mat2(.974,-.226,.226,.974)*v;
  float r=length(v),k=length(v*vec2(1.,5.3));
  float rings=(smoothstep(.108,.113,k)-smoothstep(.203,.207,k))*(.43+.11*cos(344.*k)+.092*sin(862.*k)-.24*pulse(k-.166,492.))+
    .29*pulse(k-.218,430.)+.21*pulse(k-.103,640.);
  if(r<.088){
    vec2 mid=v/.088;
    float f=sqrt(max(.0,1.-dot(mid,mid)));
    vec3 normal=vec3(mid,f);
    float lum=sat(dot(normal,normalize(vec3(.86,-.48,-.62))));
    float w=mid.y+.048*f+.022*cloud(mid*vec2(.23,.87)+t*.004).x;
    vec3 bands=mix(vec3(.41,.55,.92),vec3(1.,.64,.42),.53+.18*sin(w*17.)+.13*cos(w*80.));
    rgb=vec3(.016,.022,.070)+bands*(.83*sqrt(lum)+.27*pow(1.-f,3.));
    rgb+=bands*vec3(.07,.038,.11)*(.65+.35*mid.x);
    if(v.y>0.)rings=0.;
  }
  rgb+=rings*vec3(.78,.59,.71)*smoothstep(-.1,.09,v.x);
  rgb+=vec3(.09,.21,.38)*pulse(.088-r,138.)*(.65+v.x*3.);
  return rgb;
}
// Refracted air, from the rim of a large bubble to out-of-focus backscatter.
vec3 froth(vec2 p,float j,float climb){
  float angle=.334+j*1.95;
  p=mat2(cos(angle),sin(angle),-sin(angle),cos(angle))*p;
  vec2 id=floor(p);
  vec2 noise=textureLod(field,(id+vec2(1.5+51.*j,171.5+7.*j))/512.,0.).ba;
  vec2 q=fract(p)-.5+.47*(noise-.5);
  q.x+=.029*sin(11.6*climb+noise.x*28.);
  q.y*=1.+.138*cos(18.*climb+noise.y*13.);
  q=mat2(cos(angle),-sin(angle),sin(angle),cos(angle))*q;
  float r=.027+.113*pow(noise.x,2.5);
  float d=length(q)/r;
  float soft=.093+.29*abs(j-2.)+.095*sin(climb*4.+noise.x);
  float shell=pulse(d-1.,5.6/(.55+soft*3.));
  float lit=sat(.45+.51*dot(normalize(q+1e-7),vec2(-.42,.91)));
  float hot=pulse(length(q/r-vec2(-.36,.68)),5./(.7+soft));
  float body=pulse(d,1.41);
  float mask=1.-smoothstep(.14,.19,length(q));
  return (vec3(.36,.82,.97)*(.042*body+.40*shell*lit+.116*shell*(1.-lit))+
    vec3(.93,1.,1.)*hot)*smoothstep(.25,.94,noise.y)*mask;
}
vec3 depth(vec2 p){
  float v=clamp(t-7.11,0.,3.);
  float plunge=1.-exp(-2.4*v);
  // Track the actual first cell position during the camera handover.
  float birth=max(0.,t-8.18);
  vec2 seed=vec2((-.039+.009*sin(.74*birth))*size.x/size.y,-.003-.008*sin(.85*birth));
  vec2 q=p-seed;
  float upper=.5-p.y;
  // Surface undulations split the sun into caustic shafts at several scales.
  vec2 ray=vec2((p.x-.07)/(1.0-p.y),.043*v);
  vec2 jitter=cloud(ray*vec2(.54,1.)+vec2(.17,.19));
  float beam=.57*cloud(ray*1.2+.03*jitter).x+.27*cloud(ray*vec2(4.2,.6)).x+
             .16*cloud(ray*vec2(8.4,.35)+.17).y;
  float trans=exp(-upper*2.63);
  vec2 surface=vec2(p.x,upper*2.45)*exp(-.96*v);
  vec2 warp=cloud(surface*.62+vec2(.523,t*.024));
  vec2 light=cloud(surface*vec2(1.76,6.23)+warp*.16-.016*t);
  float caustic=pow(sat(1.-abs(warp.x+light.y-.98)),7.);
  float fade=exp(-1.76*v);
  float scatter=(.083+.72*beam*beam+.29*sqrt(beam))*trans*(1.78*fade+.29);
  vec3 h=mix(vec3(.005,.014,.043),vec3(.019,.142,.248),fade);
  h+=vec3(.085,.85,1.)*scatter;
  h+=vec3(.37,.91,.94)*fade*(caustic+.63*light.x)*exp(-upper*(3.4+v*8.));
  h+=vec3(.84,.79,.62)*exp(-length(vec2(p.x-.1,upper))*(4.2+3.*v))*fade;
  float focal=smoothstep(.52,1.6,v);
  h+=vec3(.21,.89,1.)*(pulse(length(q),19.)*.59+pulse(length(q),148.)*.84)*focal;
  h+=vec3(.62,.9,1.)*pulse(length(q),410.)*focal;
  for(int i=0;i<5;i++){
    float j=float(i);
    float growth=exp(-(.54+.32*j)*plunge);
    vec2 pos=q*(4.4+9.7*j)*growth+vec2(j*.38,-v*(.84+j*.36)-plunge*2.8);
    pos+=sin(q.yx*vec2(3.3,4.2)+vec2(1.8,-1.3)*v+j*2.3)*(.063+.053*j);
    float school=.34+.82*cloud(q*.47+vec2(j,v*.2)).x;
    h+=froth(pos,j,plunge)*(.67+.29*j)*(1.-smoothstep(.22,1.27,v))*school;
    h+=vec3(.3,.75,1.)*stars(pos*4.1,.48+.26*j)*(.22-.025*j);
  }
  return h;
}
// The reflective waterline sweeps up past the lens on the pressure cue.
vec3 submerge(vec2 p,vec3 sea){
  vec2 curl=cloud(p*.43+vec2(.1,t*.18));
  vec2 swell=cloud(p*1.8+.18*curl-vec2(.04,.32)*t);
  float edge=p.y-4.35*(t-7.23)+.095*(curl.x-.5)+.051*(swell.y-.5)+.022*cos(p.x*10.);
  float lip=pulse(edge,44.);
  vec3 below=depth(p+lip*.06*(swell-.5));
  vec3 col=mix(below,sea,smoothstep(-.025,.034,edge));
  col+=vec3(.51,.95,1.)*lip*(.21+.85*swell.x);
  float splash=cloud(p*.51+.088*curl+t*.073).x;
  col+=vec3(.36,.69,.75)*pulse(t-7.23,8.)*splash*splash;
  return col;
}
void main(){
  vec2 p=(gl_FragCoord.xy-size*.5)/size.y;
  p*=1.+max(0.,.88*size.y/size.x-1.)*(1.-smoothstep(.5,4.,t));
  float fall=smoothstep(4.81,7.63,t);
  float above=exp(.89-t*(.25+t*(.053+t*.0117)));
  float horizon=acos(1./(1.+above));
  float pitch=horizon+.215-.195*smoothstep(.42,4.9,t)+.91*fall;
  float roll=.11-.26*smoothstep(0.,6.16,t)+.155*fall;
  vec2 uv=mat2(cos(roll),sin(roll),-sin(roll),cos(roll))*p;
  vec3 dir=normalize(vec3(uv.x,uv.y*cos(pitch)-sin(pitch),cos(pitch)+uv.y*sin(pitch)));
  float r=1.+above,disc=1.-r*r*(1.-dir.y*dir.y);
  vec3 origin=vec3(0.,r,0.);
  float dawn=smoothstep(3.91,5.53,t),flash=smoothstep(4.3,4.83,t);
  float sunDown=horizon+.024-.125*dawn;
  vec3 sun=vec3(.162*cos(sunDown),-sin(sunDown),.98679*cos(sunDown));
  float sd=length(sun-dir),ray=-dir.y*r;
  float edge=dir.y+sin(horizon);
  float limbScale=.0042+.014*smoothstep(1.,5.7,t);
  float close=exp(-sd*6.);
  float warm=clamp(close*1.5+.17*dawn,0.,1.);
  vec3 rim=mix(vec3(.037,.34,.86),vec3(1.,.31,.055),warm);
  vec3 col=vec3(0.);
  if(disc<0.||ray<0.){
    col=universe(p+vec2(.007*t,.014*t-.94*fall));
    col*=1.-.77*fall;
    col+=rim*(.42*exp(-abs(edge)/(limbScale*4.3))+.71*exp(-abs(edge)/limbScale));
    col+=vec3(.22,.64,1.)*.63*pulse(edge,540.);
    col+=vec3(.58,.25,.17)*exp(-sd*3.5)*(.81+.28*dawn);
    col+=vec3(1.,.87,.61)*(1.-smoothstep(.024,.025,sd));
  }else{
    float len=ray-sqrt(max(0.,disc));
    vec3 normal=normalize(origin+dir*len);
    float light=dot(normal,sun);
    float lam=sat(light*2.+.22);
    float fres=1.-sat(dot(-dir,normal));
    vec2 tex=vec2(atan(normal.x,normal.y),asin(normal.z));
    tex+=vec2(.017*t,-.057*t+.42*fall);
    vec2 v0=cloud(tex*.55+vec2(.34,.11));
    vec2 v1=cloud(tex*2.28+.13*v0);
    vec2 v2=cloud(tex*14.1+.083*v1);
    float soundings=v0.x*.46+v1.x*.36+v2.x*.18;
    float surf=smoothstep(.42,.61,soundings);
    vec3 sea=mix(vec3(.009,.036,.097),vec3(.027,.165,.223),surf);
    float glitter=v1.y*.27+v2.y*.27+cloud(tex*123.).x*.24+cloud(tex*650.).x*.22;
    sea*=.39+lam*.87+.19*glitter;
    // Luminous shores beneath the cloud deck foreshadow the living ocean.
    float bankLight=exp(-abs(soundings-.49)*26.)*(.37+.63*v1.y);
    float coarse=cloud(tex*8.1+v1*.046).x;
    vec3 lagoon=mix(vec3(.017,.39,.58),vec3(.15,.90,.73),coarse);
    sea+=lagoon*(.09+.72*glitter*glitter)*bankLight*(1.-.77*dawn);
    sea+=vec3(.055,.16,.28)*surf*(.25+.37*v2.y);
    // Solar glitter follows the reflection vector, modulated by surface roughness.
    vec3 reflectDir=reflect(dir,normal);
    float spec=length(sun-reflectDir);
    sea+=vec3(1.,.63,.27)*exp(-spec*4.8)*(.43+glitter)*(dawn+.11);
    sea+=vec3(1.,.88,.58)*exp(-spec*15.)*dawn*smoothstep(.43,.68,glitter)*3.;
    col=sea;
    // Independent cloud sphere. Its parallax grows quickly through descent.
    float cloudHeight=1.002;
    float fogDisc=disc+(cloudHeight*cloudHeight-1.);
    float fogLength=ray-sqrt(max(0.,fogDisc));
    vec3 fogPoint=normalize(origin+dir*fogLength);
    vec2 f=vec2(atan(fogPoint.x,fogPoint.y),asin(fogPoint.z));
    f+=vec2(.022*t+.45,.24-.071*t+.46*fall);
    vec2 curl=cloud(f*.93),q=cloud(f*2.65+curl*.15);
    vec2 detail=cloud(f*11.1+q*.098);
    float wool=cloud(f*47.+detail*.13).x;
    float cover=curl.x*.31+q.x*.26+detail.x*.18+wool*.13+q.y*.12;
    float layer=smoothstep(.459,.719,cover)*(1.-smoothstep(6.36,6.66,t));
    vec3 clouds=mix(vec3(.065,.143,.27),vec3(.72,.73,.86),lam);
    clouds+=vec3(1.,.50,.18)*close*(.5+dawn)*.72;
    float shadow=smoothstep(.42,.68,cloud(f*2.65+curl*.15+vec2(-.007,.016)).x);
    col*=1.-shadow*.53*smoothstep(.29,.66,cover);
    col=mix(col,clouds*(.50+detail.y*.41+wool*.41),layer*.83);
    col+=rim*pow(fres,5.)*.88;
    col+=rim*exp(-abs(edge)/(limbScale*1.4))*.52;
    col+=vec3(.46,.79,1.)*exp(-abs(edge)/.0028)*.47;
    // The view now resolves into individual cloud banks and whitecaps.
    if(t>5.25){
      vec2 seaAt=normal.xz*86.+vec2(-.002,.002)*t;
      vec2 ripple=cloud(seaAt*.81),ridge=cloud(seaAt*1.54+ripple*.103);
      vec2 breaker=cloud(seaAt*4.05+.056*ridge+.005*t);
      vec2 flakes=cloud(seaAt*12.1+.072*breaker);
      float crest=.34*ripple.y+.29*ridge.y+.24*breaker.y+.13*flakes.y;
      float foam=smoothstep(.72,.94,crest)*smoothstep(.35,.94,flakes.y+breaker.x*.21);
      float sharp=pulse(.725-crest,56.)*flakes.x*.84;
      vec2 lines=cloud(seaAt*vec2(1.81,9.2)+.035*t+.125*ripple.x);
      vec2 waves=cloud(seaAt*vec2(4.7,31.6)+.064*lines-.027*t);
      float rough=.52*lines.x+.26*waves.x+.22*breaker.y;
      float shoal=smoothstep(.37,.87,crest);
      float sp=exp(-abs(p.x-.104+.16*(rough-.5))*(4.1+1.8*p.y));
      float glints=pow(smoothstep(.47,.91,rough),2.);
      vec3 currents=mix(vec3(.014,.051,.127),vec3(.014,.421,.485),shoal);
      currents*=.59+.61*rough+.29*waves.y;
      currents+=vec3(.34,.86,.88)*(.26*foam+.19*sharp+.085*glints);
      vec3 rose=mix(vec3(.254,.139,.32),vec3(.985,.516,.25),sp);
      float sheen=smoothstep(-.31,.59,p.y+(rough-.52)*.6);
      currents=mix(currents,rose,sheen*(.11+.74*glints+.13*rough));
      currents+=vec3(1.,.78,.43)*sp*sheen*(.16+2.7*glints+.1*waves.y);
      col=mix(col,currents,smoothstep(5.26,6.43,t));
      vec2 f2=fogPoint.xz*31.+vec2(.216,.12);
      vec2 wisps=cloud(f2*.56);
      float detailCloud=cloud(f2*2.41+.13*wisps).y;
      float mist=pulse(t-6.41,7.)*mix(.22,.65,wisps.y);
      float bank=smoothstep(.43,.71,.7*wisps.x+.3*detailCloud);
      float below=1.-smoothstep(6.31,6.68,t);
      vec3 snow=mix(vec3(.35,.48,.77),vec3(.91,.85,.87),sat(wisps.x+.38*p.y));
      col=mix(col,snow,smoothstep(5.25,6.2,t)*bank*below*.83);
      col+=vec3(.65,.81,.96)*mist*.49;
    }
  }
  float sunY=tan(pitch-sunDown);
  vec2 sep=uv-vec2(sun.x/cos(pitch-sunDown),sunY);
  float needle=pulse(sep.y,620.)*.65+pulse(sep.y,103.)*.33+pulse(sep.y,22.)*.105;
  float force=pulse(t-4.82,3.9)+pulse(t-.27,8.)*.38;
  col+=vec3(1.,.50,.12)*(.12+.62*flash)*pulse(sd,7.4);
  col+=vec3(1.,.65,.28)*(force+.1*dawn)*needle*pulse(sep.x,2.35)*3.15;
  col+=vec3(1.,.86,.61)*(force+.11*dawn)*pulse(sd,13.)*1.27;
  col+=vec3(1.,.78,.39)*dawn*pulse(sd,33.)*1.45;
  col*=.24+.76*smoothstep(.02,.27,t);
  if(t>7.04)col=submerge(p,col);
  // A continuous highlight shoulder preserves the warm reflection in the
  // cream of the cloud banks while retaining a white core on the eclipse.
  vec3 over=max(vec3(0.),col-.72);
  vec3 film=min(col,vec3(.72))+.28*(1.-exp(-over/.28));
  col=mix(col,film,.44+.56*smoothstep(5.15,5.9,t));
  float grain=textureLod(field,gl_FragCoord.xy/512.,0.).b-.5;
  col*=1.-.52*smoothstep(.18,1.25,length(p));
  result=vec4(col+.014*grain,1.);
}
`;
