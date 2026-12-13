// Gravity waves displace the mesh. Their derivatives and a finer wave
// spectrum control reflections. All phases derive from simulation time.
const swellGL=`
vec3 swell(vec2 p,float sec){
 vec4 x=vec4(.027,.057,-.049,.093),z=vec4(.056,-.028,.087,.033);
 vec4 phase=p.x*x+p.y*z+vec4(.917,1.13,1.41,1.57)*sec;
 vec4 amp=vec4(.405,.236,.167,.118);
 vec4 slope=cos(phase)*amp;
 return vec3(dot(sin(phase),amp),dot(slope,x),dot(slope,z));
}`;
const seaVertex=swellGL+`
 varying vec3 wp;uniform float t;
 void main(){
   wp=position+vec3(900.,0.,585.);
   wp.y=swell(wp.xz,t).x*(1.-smoothstep(500.,1450.,length(cameraPosition.xz-wp.xz)));
   gl_Position=projectionMatrix*viewMatrix*vec4(wp,1.);
 }`;
const shoreOcean=swellGL+`
 varying vec3 wp;
 uniform mat4 mirrorMatrix;
 uniform sampler2D mirrorMap,waveData;
 uniform float mirrorOn;
 uniform vec4 rippler[10];
 uniform vec4 emission[10];
 uniform vec4 landWake;
 void main(){
   vec3 view=normalize(cameraPosition-wp);
   float dist=length(wp-cameraPosition);
   vec2 p=wp.xz;
   vec3 sw=swell(p,t);
   float levelHere=.87*altitude(p)-wp.y;
   float c=1.-smoothstep(270.,1900.,dist);
   float mid=1.-smoothstep(135.,840.,dist);
   float shallow=exp(min(.0,.053*levelHere));
   // Incommensurate scales and opposing directions prevent a tiled pattern.
   vec2 current=vec2(t*.021,-t*.038);
   vec4 m=texture2D(waveData,p*.00364+current*.47);
   vec4 n=texture2D(waveData,mat2(.819,.574,-.574,.819)*p*.0087-current*.91+m.rg*.008);
   vec4 a=texture2D(waveData,p*.0229+current*1.58+n.xy*.036);
   vec4 grain=texture2D(waveData,mat2(.34,-.94,.94,.34)*p*.0644-current*2.16);
   vec2 chop=(m.xy-.5)*.166+(n.xy-.5)*.128+(a.xy-.5)*.089*mid+(grain.xy-.5)*.043*mid;
   vec2 gradient=-sw.yz*(.17+.78*c)+chop*(.43+.90*c);
   float backwash=0.; vec3 gleam=vec3(0.);
   // Directional ripples start at the body. The widening wake fades astern.
   if(dist<940.){
    #ifdef LOW_POWER
    for(int i=0;i<3;i++){
    #else
    for(int i=0;i<10;i++){
    #endif
      vec4 data=rippler[i];
      if(data.z==0.)break;
      vec2 offset=p-data.xy;
      float d2=dot(offset,offset);
      if(d2>24500.)continue;
      vec2 axis=vec2(cos(data.w),sin(data.w));
      float d=sqrt(d2)+.001;
      float u=-dot(axis,offset),side=dot(vec2(-axis.y,axis.x),offset);
      float size=data.z;
      float behind=smoothstep(size*.21,size*1.6,u)*(1.-smoothstep(size*2.3,size*6.4,u));
      float front=abs(side)-size*.7-.365*u+4.7*(n.z-.5)+8.*(m.z-.5);
      float v=exp(-abs(front)*.134)*behind*emission[i].w*(.42+.61*n.z);
      float outward=exp(-abs(d-size*.76)*.083);
      float bow=.56*(d-size*.87)-t*3.16+m.z*1.23;
      float wake=front*.46-t*2.65+n.z*1.8;
      gradient+=offset/d*(outward*cos(bow)*.112)+vec2(-axis.y,axis.x)*sign(side)*v*.086*cos(wake);
      float sparkle=.34*v*(.65+.46*sin(wake))+.4*outward*(.6+.4*sin(bow));
      backwash+=sparkle;
      gleam+=emission[i].rgb*(.105*outward+.127*v+.208*sparkle)*(.42+.66*m.z);
    }
   }
   #ifndef LOW_POWER
   // The wave front outlives the original bow wave as the swimmer lifts.
   if(landWake.w>=0.){
     vec2 delta=p-landWake.xy;
     float radius=landWake.z,age=landWake.w;
     float d=length(delta),drift=d/radius-.71-1.88*age+.135*(n.z-.5);
     float ring=exp(-abs(drift)*3.6)*smoothstep(0.,.07,age)*(1.-smoothstep(.18,1.62,age));
     gradient+=delta/(d+.001)*ring*cos(13.*drift)*.17;
     backwash+=ring*(.57+.37*sin(15.*drift));
   }
   #endif
   vec3 normal=normalize(vec3(gradient.x,1.,gradient.y));
   vec3 reflected=reflect(-view,normal);
   float grazing=1.-clamp(dot(view,normal),0.,1.);
   float fres=.024+.976*pow(grazing,4.56);
   vec3 night=mix(vec3(.226,.39,.654),vec3(1.),dawn);
   vec3 deep=mix(vec3(.009,.045,.116),vec3(.008,.135,.218),m.z*.29+.65*valueNoise(p*.004));
   vec3 sea=mix(deep,vec3(.018,.399,.414),shallow);
   vec3 caustic=texture2D(waveData,p*.012+chop*.071+current*.187).rgb;
   float caustics=pow(max(0.,1.-abs(caustic.z+n.z-1.)*1.63),11.);
   float sand=exp(min(.0,(levelHere+1.7*(n.z-.5))*.118));
   sea=mix(sea,vec3(.188,.585,.551),sand*.63);
   sea+=vec3(.17,.31,.264)*caustics*shallow*mid*.61;
   sea=sea*night+.21*gleam+vec3(.029,.15,.255)*(1.-dawn)*shallow;
   sea+=vec3(.073,.137,.167)*(.53*m.z+.34*n.z+.25*a.z-.56)*(.36+shallow);
   #ifndef LOW_POWER
   float disc=sunlit(wp);
   float caster=transientShade(wp);
   float daylight=disc*(1.-.86*caster);
   // Follow the refracted eye ray into the shallow shelf. A second sample
   // of the same physical heightfield corrects for slopes. The wet stone
   // seen above the water continues below it through a coloured water column.
   if(levelHere>-47.&&dist<1200.){
     vec3 ray=refract(-view,normal,1./1.333);
     float path=clamp(-levelHere/max(.55,-ray.y),0.,62.);
     vec2 guess=p+ray.xz*path;
     float second=(wp.y-.87*altitude(guess))/max(.55,-ray.y);
     path=mix(path,clamp(second,.0,60.),.68);
     vec2 bedUV=p+ray.xz*path;
     vec4 pebbles=texture2D(shingle,bedUV*.0394);
     vec4 rock=texture2D(shingle,mat2(.88,.475,-.475,.88)*bedUV*.0147);
     vec4 deposits=texture2D(weather,bedUV*.0035);
     vec3 sandTint=mix(vec3(.19,.183,.25),vec3(.674,.482,.379),deposits.g);
     sandTint*=.59+.34*pebbles.w+.36*pebbles.z+.29*rock.z+.2*deposits.b;
     vec3 bottomNormal=normalize(vec3(rock.x+pebbles.x-1.,1.12,rock.y+pebbles.y-1.));
     // Project a moving caustic lattice back towards the low sun. Short
     // paths have little focusing, deep paths lose the sharp detail.
     vec2 lightUV=bedUV+sun.xz*path*.88;
     vec4 lens=texture2D(waveData,lightUV*.009+current*.324);
     vec4 lines=texture2D(waveData,lightUV*.022-current*.45+.052*lens.xy);
     float arc=abs(lines.z+lens.z*.72-.82);
     float net=exp(-22.*arc)*(1.-exp(-path*.72))*exp(-path*.072);
     float flash=max(0.,dot(bottomNormal,normalize(sun+vec3(0.,.69,0.))));
     vec3 tint=sandTint*(.52+.64*flash*daylight+.17*rock.g);
     tint+=vec3(.36,.77,.606)*net*(.37+.79*flash)*daylight;
     vec3 transmission=exp(-path*vec3(.195,.073,.056));
     vec3 scatter=mix(vec3(.009,.412,.47),vec3(.004,.058,.171),smoothstep(3.,49.,path));
     vec3 through=tint*transmission+scatter*(1.-transmission);
     through=through*night+vec3(.014,.102,.173)*(1.-dawn)*shallow+.23*gleam;
     through+=vec3(.063,.18,.144)*net;
     float balance=(1.-smoothstep(460.,1200.,dist))*smoothstep(-47.,-23.,levelHere);
     sea=mix(sea,through,.92*balance);
   }
   sea*=.67+.33*daylight;
   #endif
   vec3 reflection=atmospheric(reflected);
   if(mirrorOn>.001){
     vec4 q=mirrorMatrix*vec4(p.x,0.,p.y,1.);
     vec2 uv=q.xy/q.w*.5+.5;
     // Local refraction of the reflected camera. Fast fading at the edge
     // avoids reading past the camera gate on rough water near the horizon.
     vec2 jitter=vec2(dot(gradient,vec2(view.z,-view.x)),dot(gradient,view.xz));
     uv+=clamp(jitter,vec2(-.067),vec2(.067))*vec2(.32,.84)*(.48+.52*c);
     float fade=smoothstep(.0,.016,min(min(uv.x,uv.y),min(1.-uv.x,1.-uv.y)));
     #ifdef LOW_POWER
     reflection=mix(reflection,texture2D(mirrorMap,uv).rgb,fade*.94*mirrorOn);
     #else
     // Cap the blur on rough water. Implicit anisotropic footprints can
     // span a complete tree reflection when a crest crosses the pixel.
     vec2 qpx=uv*vec2(textureSize(mirrorMap,0));
     vec2 du=dFdx(qpx),dv=dFdy(qpx);
     float footprint=max(dot(du,du),dot(dv,dv));
     float lod=clamp(.5*log2(max(1.,footprint))-.85,.0,2.4);
     reflection=mix(reflection,textureLod(mirrorMap,uv,lod).rgb,fade*.94*mirrorOn);
     #endif
   }else if(reflected.y>.035)reflection=giant(reflected,reflection,.009);
   float sp=max(0.,dot(reflected,sun));
   vec3 sunGold=vec3(1.,.678,.326)*dawn;
   #ifndef LOW_POWER
   sunGold*=daylight;
   #endif
   sea=mix(sea,reflection,clamp(.088+.89*fres,0.,.98));
   sea+=sunGold*(.23*pow(sp,64.)+.64*pow(sp,610.+c*840.)+2.04*c*pow(sp,5310.));
   float flecks=clamp((.49*a.w+.36*grain.z+.15*n.z),0.,1.);
   // Foam breaks into small islands, then drains back down the slope.
   float depth=max(.0,-levelHere);
   float retreat=.4*sw.x+.44*sin(t*1.58+m.z*6.)+n.z*1.52+.57*a.z;
   float crest=exp(-abs(depth-retreat-.62)*1.2);
   float lace=smoothstep(.64,.95,.5+.5*cos(depth*1.3-retreat*2.5-t))*exp(-depth*.175);
   float foam=clamp(.56*crest+.42*lace+.56*exp(-depth*1.252)+backwash,0.,1.);
   float aerosol=smoothstep(.27,.62,flecks+.1*sw.x);
   vec3 white=mix(vec3(.094,.815,.91),vec3(.777,.989,.957),dawn);
   #ifndef LOW_POWER
   // On the last few centimetres the rock shows through the water. Distort
   // the optical boundary with grit, letting isolated pools read as shallow.
   float wash=(1.-smoothstep(.16,2.7,depth))*mid;
   vec3 bed=mix(vec3(.16,.14,.21),vec3(.46,.31,.29),m.z);
   float shine=.12+.62*fres;
   bed=mix(bed*night,reflection,shine)+sunGold*.77*pow(sp,280.);
   float froth=.6+.4*sin(9.*depth-4.*retreat+3.75*grain.z);
   sea=mix(sea,bed,clamp(wash*(.52-.21*a.z),0.,1.));
   foam*=1.-wash*(.44+.37*froth);
   foam+=.19*wash*smoothstep(.41,.78,grain.z)*froth;
   // Lace along the front of each shoaling wave. Distance to the shelf
   // controls the direction, so the break travels up the local shore.
   float breakLine=depth*.98+retreat*.79+1.5*grain.z;
   float surf=pow(.5+.5*cos(1.65*breakLine+t*2.83),8.)*exp(-depth*.257);
   float bubble=texture2D(shingle,p*.019+current*.18+.028*chop).z;
   foam+=.74*surf*smoothstep(.17,.78,bubble+.29*grain.w+.43*a.z);
   white*=mix(vec3(.56,.65,.8),vec3(1.),daylight);
   #endif
   sea=mix(sea,white,min(1.,foam*(.17+.76*aerosol)));
   sea+=gleam*.7;
   #ifndef LOW_POWER
   sea+=.56*bouncedLight(wp,normal);
   #endif
   sea=influenceInk(sea,p);
   float mist=smoothstep(2780.,9100.,dist)*(1.-smoothstep(.30,.68,view.y));
   if(mist>.001)sea=mix(sea,coastalMist(-view),mist);
   gl_FragColor=vec4(sea,1.);
 }`;

// A small, fixed batch. Reconstruct the launch positions from the real path
// so the spray has the same trajectory after scrubbing or dropping frames.
class TideSpray{
  constructor(stage){
    const T=THREE,rng=new Stream('First drips');
    const count=252,geo=new T.BufferGeometry();
    this.drops=Array.from({length:count},(_,i)=>{
      const angle=rng.next()*TAU,shed=i>=115;
      return {shed,dx:Math.cos(angle),dz:Math.sin(angle),
        born:shed?rng.range(.28,.95):rng.range(0,.28),
        radius:shed?rng.range(.54,.92):rng.range(.79,1.01),
        up:shed?rng.range(-.06,.99):rng.range(.82,3.25),
        out:shed?rng.range(.06,.8):rng.range(.45,1.83),
        size:.012+.046*rng.next()**2,shine:rng.range(.54,1)};
    });
    const stream=()=>new T.BufferAttribute(new Float32Array(3*count),3).setUsage(T.DynamicDrawUsage);
    geo.setAttribute('position',this.coords=stream());geo.setAttribute('bead',this.beads=stream());
    const material=new T.ShaderMaterial({transparent:true,depthWrite:false,
      uniforms:{scale:{value:1}},
      vertexShader:`
        attribute vec3 bead;
        uniform float scale;varying vec2 ink;
        void main(){
          vec4 p=modelViewMatrix*vec4(position,1.);
          gl_Position=projectionMatrix*p;
          gl_PointSize=clamp(scale*bead.x/max(1.,-p.z),1.,16.);
          ink=bead.yz;
        }`,
      fragmentShader:`
        varying vec2 ink;
        void main(){
          vec2 p=gl_PointCoord*2.-1.;
          float r=length(p);
          float rim=smoothstep(.44,.83,r);
          float glint=1.-smoothstep(.09,.58,length(p-vec2(.26,-.38)));
          vec3 color=mix(vec3(.34,.72,.84),vec3(1.,.97,.83),glint+.31*rim);
          float a=(1.-smoothstep(.69,1.,r))*(.22+.5*rim+.93*glint);
          gl_FragColor=vec4(color,ink.x*ink.y*a);
        }`
    });
    const points=this.points=new T.Points(geo,material);
    points.frustumCulled=false;points.visible=false;points.renderOrder=8;
    stage.add(points);
  }
  update(s,w,frac,a,show){
    const obj=this.points;
    obj.visible=false;
    if(!show?.isCrossing||!a||a.landBorn)return;
    const start=show.event.t-3*HZ,age=(w.tick+frac-start)/HZ;
    if(age<=0||age>=1.84||!show.frames)return;
    // Each point is sampled once at its launch tick on the crossing's
    // recorded path. Subsequent motion of the swimmer cannot drag it along.
    const k=start-show.startTick,edge=show.frames[k];
    if(!edge||edge.groundBlend>.86)return;
    const r=edge.r,u=s.uniforms.landWake.value;
    u.set(edge.x,edge.z,r,age);
    if(age>1.64)return;
    const sea=s.uniforms.level.value;
    let n=0;
    for(const drop of this.drops){
      const t=age-drop.born;
      if(t<=0||t>.72)continue;
      const launch=drop.shed?show.frames[k+Math.floor(drop.born*HZ)]:edge;
      const reach=(drop.radius+drop.out*t)*r;
      const x=launch.x+drop.dx*reach,z=launch.z+drop.dz*reach;
      // Use the tide height at launch for ballistics, not the changing
      // elevation underneath the drop. Stop a bead where the slope catches it.
      const launchLevel=launch.level;
      const h=drop.shed?Math.max(0,(s.altitude(launch.x,launch.z)-launchLevel)*.87):0;
      const lift=drop.shed?.27+.39*ease(drop.born,.28,.85):.045;
      const y=h+(launchLevel-sea)*.87+r*(lift+drop.up*t-5.1*t*t);
      const clearance=y-s.surfaceAt(x,z);
      if(clearance<0)continue;
      const fade=ease(t,0,.032)*ease(clearance,0,r*.09)*(1-ease(t,.51,.72));
      this.coords.setXYZ(n,x,y,z);this.beads.setXYZ(n,r*drop.size,fade,drop.shine);n++;
    }
    obj.material.uniforms.scale.value=s.renderer.domElement.height*s.camera.projectionMatrix.elements[5]*.5;
    this.coords.needsUpdate=this.beads.needsUpdate=true;
    obj.geometry.setDrawRange(0,n);obj.visible=n>0;
  }
}

class TidalSurface{
  constructor(s){
    const T=THREE;
    // One periodic wave field. Wave directions are quantised to preserve
    // the seam, then mip filtered to keep close ripples out of the horizon.
    const N=256,n=N*N,data=new Uint8Array(4*n);
    const phase=new Stream('Aurelia surf'),sin=new Float32Array(N),h=new Float32Array(n);
    for(let i=0;i<N;i++)sin[i]=Math.sin(i*TAU/N);
    for(let k=0;k<56;k++){
      const r=phase.range(2,35),a=phase.range(0,TAU);
      const ax=Math.round(r*Math.sin(a)),az=Math.round(r*Math.cos(a)),o=phase.int(N);
      const gain=1/Math.pow(r,.73);
      for(let z=0;z<N;z++)for(let x=0;x<N;x++)h[z*N+x]+=gain*sin[(x*ax+z*az+o)&255];
    }
    for(let i=0;i<n;i++){
      const u=i&255,v=i>>8,k=i*4;
      data[k]=clamp(128+96*(h[256*v+((u+1)&255)]-h[256*v+((u-1)&255)]),1,255);
      data[k+1]=clamp(128+96*(h[(i+256)&65535]-h[(i-256)&65535]),1,255);
      data[k+2]=clamp(128+57*h[i],1,255);data[k+3]=phase.int(256);
    }
    const tex=new T.DataTexture(data,N,N,T.RGBAFormat);
    tex.magFilter=T.LinearFilter;tex.minFilter=T.LinearMipmapLinearFilter;tex.wrapS=tex.wrapT=T.RepeatWrapping;
    tex.generateMipmaps=true;tex.needsUpdate=true;
    const u=s.uniforms;
    u.waveData={value:tex};u.landWake={value:new T.Vector4(0,0,1,-1)};
    u.rippler={value:Array.from({length:10},()=>new T.Vector4())};
    u.emission={value:Array.from({length:10},()=>new T.Vector4())};
    u.mirrorMatrix={value:new T.Matrix4()};
    u.mirrorOn={value:0};u.mirrorMap={value:null};
    if(!s.software){
      this.spray=new TideSpray(s.stage);
      this.reflect=new T.WebGLRenderTarget(2,2);
      this.reflect.texture.generateMipmaps=true;
      this.reflect.texture.minFilter=T.LinearMipmapLinearFilter;
      this.cam=new T.PerspectiveCamera();this.cam.matrixAutoUpdate=false;
      this.cam.matrixWorldAutoUpdate=false;
      this.mirror=new T.Matrix4().makeScale(1,-1,1);
      this.handed=new T.Matrix4().makeScale(-1,1,1);
    }
    const nseg=s.software?48:230;
    const g=this.geometry=new T.PlaneGeometry(1,1,nseg,nseg).rotateX(-Math.PI/2);
    const stretch=v=>v*3150+Math.sign(v)*8400*(Math.abs(v)*2)**11;
    const pos=g.attributes.position;
    for(let k=0;k<pos.count;k++)pos.setXYZ(k,stretch(pos.getX(k)),0,stretch(pos.getZ(k)));
  }
  update(s,w,frac,focus,show){
    s.uniforms.landWake.value.w=-1;
    if(this.spray)this.spray.update(s,w,frac,focus,show);
    const u=s.uniforms,g=s.renderer,cam=s.camera;
    const distance=a=>(a.x-cam.position.x)**2+(a.y-cam.position.z)**2;
    const swim=this.nearby||(this.nearby=[]);swim.length=0;
    if(cam.position.y<940){
      for(let i=0;i<w.count;i++){
        const a=w.slots[i];
        if(a.groundBlend<.9&&distance(a)<1100*1100)swim.push(a);
      }
      if(swim.length>10)swim.sort((a,b)=>distance(a)-distance(b));
    }
    if(focus&&swim.includes(focus))swim.unshift(...swim.splice(swim.indexOf(focus),1));
    for(let i=0;i<10;i++){
      const p=u.rippler.value[i],a=swim[i];
      if(!a){p.z=0;continue}
      const tint=s.trailInk[a.clan];
      const speed=Math.hypot(a.f[18],a.f[19]);
      u.emission.value[i].set(tint.r,tint.g,tint.b,ease(speed,1,23));
      p.set(a.x+a.f[18]*frac/HZ,a.y+a.f[19]*frac/HZ,bodyRadius(a,w.tick/HZ),speed>1?Math.atan2(a.f[19],a.f[18]):a.f[21]);
    }
    u.mirrorOn.value=0;u.mirrorMap.value=null;
    if(!this.reflect||cam.position.y>960)return;
    const mirror=this.cam;
    // Reflect in world Y. Reverse local X as well to preserve winding.
    mirror.matrixWorld.copy(this.mirror).multiply(cam.matrixWorld).multiply(this.handed);
    mirror.matrixWorldInverse.copy(mirror.matrixWorld).invert();
    mirror.projectionMatrix.copy(cam.projectionMatrix);
    mirror.projectionMatrix.elements[8]*=-1;
    mirror.projectionMatrixInverse.copy(mirror.projectionMatrix).invert();
    mirror.position.setFromMatrixPosition(mirror.matrixWorld);
    u.mirrorMatrix.value.copy(mirror.projectionMatrix).multiply(mirror.matrixWorldInverse);
    const mirrorScale=s.detail?.57:.42;
    this.reflect.setSize(Math.ceil(g.domElement.width*mirrorScale),Math.ceil(g.domElement.height*mirrorScale));
    s.sky.position.copy(mirror.position);s.water.visible=false;
    try{
      g.setRenderTarget(this.reflect);g.render(s.stage,mirror);
      u.mirrorMap.value=this.reflect.texture;
      u.mirrorOn.value=1.-ease(cam.position.y,710,960);
    }finally{
      g.setRenderTarget(null);s.sky.position.copy(cam.position);s.water.visible=true;
    }
  }
}
