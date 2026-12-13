// Landfall. World units and water level are shared with the fixed-step engine.
// Y is the up axis. The simulation plane is X,Z. All camera work is read-only.
const coastLib=`
float hash12(vec2 p){
 vec3 v=fract(p.xyx*vec3(.1031,.1030,.0973));
 v+=dot(v,v.yzx+33.33);return fract((v.x+v.y)*v.z);
}
float valueNoise(vec2 p){
 vec2 a=floor(p),b=fract(p);b=b*b*(3.-2.*b);
 return mix(mix(hash12(a),hash12(a+vec2(1.,0.)),b.x),
  mix(hash12(a+vec2(0.,1.)),hash12(a+1.),b.x),b.y);
}
float cloud(vec2 p){
 #ifdef LOW_POWER
 return .68*valueNoise(p)+.32*valueNoise(p*2.27+20.);
 #else
 return valueNoise(p)*.53+valueNoise(p*2.17+20.)*.28+valueNoise(p*4.85+36.)*.14+valueNoise(p*10.25)*.05;
 #endif
}
uniform float t,level,dawn;
uniform vec3 sun,planet;
uniform sampler2D terrainMap;
uniform vec3 zone[4];
float altitude(vec2 p){
 vec2 ext=vec2(1800.,1170.);
 vec2 over=max(abs(p-ext*.5)-ext*.5,vec2(0.));
 vec2 q=ext-abs(mod(p,2.*ext)-ext);
 return texture2D(terrainMap,(q+.5*vec2(10.))/vec2(1810.,1180.)).r*255.-level-.0024*dot(over,over);
}
vec3 atmospheric(vec3 d){
 float h=max(0.,d.y);
 float s=max(0.,dot(d,sun));
 float warm=.32+.68*pow(s,3.);
 vec3 sunset=mix(vec3(.56,.42,.65),vec3(1.,.602,.34),warm);
 vec3 sky=mix(vec3(.125,.245,.432),sunset,dawn);
 vec3 above=mix(vec3(.016,.052,.16),vec3(.257,.187,.425),dawn);
 sky=mix(sky,above,smoothstep(.008,.405,h));
 sky=mix(sky,vec3(.007,.011,.068),smoothstep(.12,.79,h));
 // Angular forward scattering, plus a cool veil rising from the waterline.
 float halo=.016/pow(max(.026,1.82-1.78*s),1.34);
 sky+=vec3(1.,.65,.365)*dawn*(halo*.55+.146*pow(s,10.));
 sky+=vec3(.14,.17,.205)*exp(-23.*h);
 return sky;
}
vec3 giant(vec3 d,vec3 sky,float ripple){
 vec3 p=d-planet;
 float r=length(p),rad=.145;
 if(r>.315||d.y<.0)return sky;
 vec3 axis=normalize(cross(vec3(0,1,0),planet)),up=normalize(cross(planet,axis));
 vec2 v=vec2(dot(p,axis),dot(p,up));
 vec2 ring=mat2(.942,.336,-.336,.942)*v;
 float k=length(ring*vec2(1.,4.35));
 float dust=.39+.28*valueNoise(vec2(k*180.,2.))+.11*sin(k*493.)+.09*sin(k*1174.);
 float bands=(smoothstep(.175,.183,k)-smoothstep(.271,.278,k))*(dust-.41*exp(-abs(k-.236)*521.))
  +.29*exp(-420.*abs(k-.282))+.16*exp(-470.*abs(k-.288))+.37*exp(-460.*abs(k-.168));
 float rings=bands*smoothstep(.0,.16,d.y);
 vec3 glint=mix(vec3(.32,.68,1.),vec3(1.,.833,.68),dawn);
 float cr=sqrt(max(0.,1.-dot(p,p)/(rad*rad)));
 float edge=1.-smoothstep(rad-.00085-ripple,rad+.00055+ripple,r);
 vec2 q=ring/rad;
 if(edge>.0){
   vec2 flow=q*vec2(4.,17.)+vec2(-.005*t,0.);
   float veil=valueNoise(flow)+.4*valueNoise(flow*2.46);
   float lat=q.y+.11*cr+.014*veil;
   float belts=.063*sin(lat*60.+2.*sin(lat*14.)+veil)+.04*sin(lat*154.+veil*2.);
   #ifndef LOW_POWER
   // A curl in the upper storm belt and narrower jets catch the low sun.
   vec2 eddy=(q-vec2(-.29,.143))*vec2(1.,2.24);
   float arc=length(eddy),jet=exp(-arc*arc*17.);
   float curl=jet*3.9;
   vec2 turn=mat2(cos(curl),sin(curl),-sin(curl),cos(curl))*eddy;
   float detail=cloud(vec2(8.*q.x+.77*turn.x,105.*lat+turn.y*16.));
   belts+=.096*(detail-.5)+.054*jet*cos(96.*arc+detail*6.);
   #endif
   float halfDay=clamp(.47*cr-.74*q.x+.23*lat+.10*veil+belts,0.,1.);
   vec3 face=mix(vec3(.031,.046,.165),mix(vec3(.34,.62,.94),vec3(.96,.55,.41),dawn),halfDay);
   face+=vec3(.34,.62,.9)*pow(1.-cr,3.)*.75;
   face*=1.-.22*smoothstep(.0,.045,lat+.19)*(1.-smoothstep(-.075,-.046,lat));
   sky=mix(sky,face,edge*.94*smoothstep(-.06,.17,d.y));
 }
 sky+=glint*rings*(ring.y<0.?.69:.60*(1.-edge));
 return sky+vec3(.165,.36,.65)*exp(-44.*abs(r-rad))*.62;
}
// Match water and air at the vanishing point. Thin strands of low fog
// interrupt the silhouettes rather than filling a uniform horizontal band.
vec3 coastalMist(vec3 d){
 vec2 bearing=normalize(d.xz+.000001);
 float hot=pow(max(0.,dot(d,sun)),8.);
 float breeze=cloud(6.*bearing+t*.002);
 float clump=cloud(37.*bearing+vec2(0.,65.)*d.y-t*.009);
 float gild=clamp(.21+.67*hot+.29*(breeze+clump-1.),0.,1.);
 vec3 ray=mix(vec3(.302,.235,.415),vec3(.835,.493,.421),gild);
 return mix(vec3(.083,.162,.298),ray,dawn)+vec3(.101,.098,.103)*(clump*.64+.36*breeze);
}
vec3 influenceInk(vec3 base,vec2 p){
 for(int i=0;i<4;i++){
   float k=zone[i].z;
   if(k>0.){
     float d=length(p-zone[i].xy);
     vec3 ink=k<1.5?vec3(.36,1.,.51):k<2.5?vec3(.23,.77,1.):vec3(1.,.16,.35);
     base+=ink*(.34*exp(-abs(d-159.)*.58)+.12*(1.-smoothstep(130.,159.,d)));
   }
 }
 return base;
}
`;
const shoreSky=`
varying vec3 ray;
void main(){
 vec3 d=normalize(ray);float y=max(0.,d.y);
 vec3 sky=atmospheric(d);
 float s=max(0.,dot(sun,d));
 // A high, oblique dust lane. Each stratum has its own angular scale.
 vec2 uv=d.xz/max(.045,y+.042);
 vec2 dome=vec2(atan(d.z,d.x),asin(clamp(d.y,-1.,1.)));
 float stars=smoothstep(.06,.33,y)*(1.-dawn*.75);
 float dust=cloud(dome*vec2(4.,10.));
 float band=exp(-abs(.42*d.x+d.y-.43+.17*(dust-.5))*8.);
 sky+=vec3(.115,.128,.289)*band*stars*(dust*1.7);
 for(int j=0;j<2;j++){
   vec2 st=dome*(246.+278.*float(j));float hot=hash12(floor(st));
   sky+=vec3(.76,.94,1.)*stars*step(.994,hot)*exp(-23.*dot(fract(st)-.5,fract(st)-.5));
 }
 sky=giant(d,sky,0.);
 // Phosphorescent folds brighten on the night side.
 if(dawn<.62&&y>.03){
   vec2 ang=normalize(d.xz+1e-6);
   float wave=.19+.28*cloud(ang*3.+t*.006);
   float beam=valueNoise(ang*151.+t*.019)*.37+.63*valueNoise(ang*32.-t*.036);
   float arc=smoothstep(wave-.154,wave-.069,y)*exp(-abs(y-wave+.069)*8.)*beam*max(0.,.62-dawn);
   sky+=mix(vec3(.1,1.,.75),vec3(.53,.29,1.),smoothstep(wave-.093,wave+.14,y))*arc;
 }
 float haze=cloud(uv*vec2(.64,1.25)+t*.004+3.);
 float silk=cloud(uv*vec2(2.2,4.8)-t*.009+haze*.8);
 float cover=smoothstep(.43,.835,haze+.22*(silk-.50))*smoothstep(.0,.11,y)*(1.-smoothstep(.41,.67,y));
 vec3 cloudColour=mix(vec3(.123,.119,.286),vec3(.695,.394,.50),dawn*.57+.38*silk);
 cloudColour+=dawn*pow(s,7.)*vec3(.716,.50,.339)*(.9+.46*silk-.6*cover);
 sky=mix(sky,cloudColour,.65*cover);
 float disc=1.-smoothstep(.027,.029,length(d-sun));
 sky+=dawn*dawn*vec3(1.,.764,.458)*(disc+.20*pow(s,540.));
 // Four overlapping silhouettes, with a differently eroded sun-facing wall
 // and mist in the valleys. Use cylindrical azimuth to hold the ridge line.
 if(d.y<.25){
  vec2 az=normalize(d.xz+1e-6);
  float farLight=pow(s,6.);
  #ifdef LOW_POWER
  for(int j=0;j<2;j++){
   float z=float(j)*2.;
  #else
  for(int j=0;j<4;j++){
   float z=float(j);
  #endif
   float f=cloud(az*vec2(7.4,8.8)+z*13.);
   float jag=cloud(az*vec2(65.,85.)+z*9.);
   float fine=valueNoise(az*387.+z*3.);
   float ridge=.024+.206*f*f-.020*z+.056*(jag-.48)+.009*(fine-.44);
   ridge*=1.-.34*pow(s,135.);
   float depth=max(0.,ridge-y);
   vec2 cuts=vec2(dot(az,vec2(.74,.67))*163.+f*4.+depth*(jag-.47)*252.,y*109.+18.*z);
   float stone=cloud(cuts*.66+.6*valueNoise(cuts));
   float facets=smoothstep(.31,.705,stone+.05*jag-.1*depth);
   float snow=smoothstep(.102,.161,y+.045*(stone-.5)+.041*(fine-.55))*facets;
   vec3 rock=mix(vec3(.203,.223,.404),vec3(.022,.055,.145),z*.304);
   rock*=.65+.43*dawn+.30*facets;
   rock+=dawn*vec3(1.,.46,.31)*(facets*(.16+.37*farLight)*exp(-34.*depth)+.66*snow);
   rock+=vec3(.135,.18,.35)*snow;
   float valley=exp(-max(.0,y-.009)*29.);
   float fade=clamp(.25-.086*z+.53*valley+.19*farLight,.0,.94);
   vec3 fog=mix(vec3(.108,.268,.416),mix(vec3(.46,.329,.57),vec3(1.,.579,.394),farLight),dawn);
   sky=mix(sky,mix(rock,fog,fade),1.-smoothstep(ridge-.00097,ridge+.00092,d.y));
  }
  float shelf=cloud(az*18.+t*.003);
  float wisp=valueNoise(az*43.+vec2(0.,d.y*108.)-t*.013);
  float veil=exp(-abs(d.y)*mix(61.,198.,shelf));
  float ribbon=exp(-abs(y-.027*shelf-.011*wisp)*163.)*.39*smoothstep(.14,.75,wisp);
  sky=mix(sky,coastalMist(d),clamp(veil+(1.-smoothstep(-.018,.0,d.y))*.89+ribbon,0.,1.));
 }
 sky+=dawn*smoothstep(.0,.081,y)*(vec3(.18,.075,.018)*pow(s,53.)+vec3(.36,.211,.085)*pow(s,389.));
 gl_FragColor=vec4(sky,1.);
}
`;
const shoreRock=swellGL+`
varying vec3 wp;
varying vec3 nm;
uniform sampler2D waveData;
uniform vec4 landWake;
void main(){
 vec3 view=normalize(cameraPosition-wp);
 float distanceToEye=length(wp-cameraPosition);
 float g=wp.y;
 if(cameraPosition.y<0.&&g<0.)discard;
 vec2 p=wp.xz;
 vec3 n=normalize(nm);
 float strata=cloud(p*.018);
 float fleck=valueNoise(p*1.3);
 float line=sin(g*1.9+strata*11.);
 vec3 stone=mix(vec3(.084,.091,.19),vec3(.33,.30,.47),strata);
 vec3 c=mix(stone,vec3(.26,.178,.44),.22+.20*line);
 float meadow=smoothstep(.55,.94,n.y)*smoothstep(1.1,9.,g)*(.52+.48*strata);
 c=mix(c,mix(vec3(.08,.244,.30),vec3(.17,.54,.43),smoothstep(.23,.8,strata)),meadow);
 float sand=1.-smoothstep(1.,8.,g+strata*1.86);
 c=mix(c,mix(vec3(.43,.33,.42),vec3(.72,.52,.38),strata),sand);
 float illumination=max(0.,dot(n,normalize(sun+vec3(-.3,.75,.22))));
 c*=.65+illumination*.56+fleck*.15;
 c+=vec3(.14,.07,.02)*illumination;
 float tide=g-swell(p,t).x;
 float grit=cloud(.114*p+vec2(strata,g*.07));
 float wet=1.-smoothstep(.24,3.78,tide+(grit-.48)*3.);
 float froth=exp(-abs(tide+.7*(grit-.51))*(2.9+1.6*fleck));
 float reflected=max(0.,dot(reflect(-view,normalize(n+vec3(.24*(grit-.5),.0,.16*(fleck-.46)))),sun));
 c*=1.-.36*wet;
 c=mix(c,vec3(.144,.285,.33),wet*.21);
 c+=dawn*vec3(1.,.633,.333)*wet*(.49*pow(reflected,42.)+.70*pow(reflected,211.));
 c+=vec3(.54,.94,.93)*froth*(.24+.65*smoothstep(.36,.59,grit));
 c+=vec3(.14,.048,.19)*pow(1.-max(0.,dot(n,view)),4.);
 // Local ridges damp the skylight. Grazing sunlight picks out tiny veins.
 float ao=altitude(p+vec2(14.,0.))+altitude(p-vec2(14.,0.))+altitude(p+vec2(0.,14.))+altitude(p-vec2(0.,14.))-4.*g/.87;
 float cover=1.-.38*smoothstep(3.,32.,ao);
 float pores=cloud(p*vec2(.22,.29)+g*.035);
 float vein=1.-smoothstep(.023,.11,abs(pores-.42));
 c*=cover*(.76+pores*.44+.067*vein);
 #ifndef LOW_POWER
 // Close to the water, a thin draining film catches the sky on the ridges.
 // Mip filtering the grain keeps it still when the camera climbs.
 float close=1.-smoothstep(176.,480.,distanceToEye);
 if(close>.001){
   vec2 bed=p+vec2(strata*5.1+g*.42,1.2*pores+.22*g);
   vec4 gritA=texture2D(waveData,bed*.0279);
   vec4 gritB=texture2D(waveData,mat2(.78,.626,-.626,.78)*bed*.135);
   vec2 lo=gritA.xy-.5,hi=gritB.xy-.5;
   float tooth=.54*(gritB.z-.5)+.36*(gritA.z-.5)+.42*(gritA.w-.5);
   float silt=sin(3.4*g+6.*pores+2.*gritA.z);
   float pool=wet;
   if(landWake.w>=0.){
     float reach=length(p-landWake.xy)/landWake.z;
     // The centre of the wet patch stays at the waterline after departure.
     pool=max(pool,(1.-smoothstep(.59,1.43,reach+.14*tooth))*
         smoothstep(.0,.14,landWake.w)*(1.-smoothstep(.64,1.84,landWake.w)));
   }
   pool=clamp((pool+.36*(1.-smoothstep(.0,7.6,tide)))*(1.-tooth),0.,1.);
   vec3 normal=normalize(n+vec3(.22*lo.x+.14*hi.x,0.,.22*lo.y+.14*hi.y));
   vec3 ray=reflect(-view,normal);
   float glint=max(0.,dot(ray,sun));
   float film=pow(1.-clamp(dot(view,normal),0.,1.),3.);
   vec3 rock=c*(1.+.25*tooth+.055*silt+.11*dot(lo+hi,sun.xz)-.084*pool);
   rock=mix(rock,atmospheric(ray),pool*(.028+.38*film));
   rock+=vec3(1.,.69,.44)*(.027+.35*pool)*dawn*pow(glint,190.);
   c=mix(c,rock,close);
 }
 #endif
 c*=mix(vec3(.28,.39,.65),vec3(1.),dawn);
 c+=vec3(.051,.226,.307)*vein*meadow*(1.-dawn);
 c=influenceInk(c,p);
 float fog=1.-exp(-pow(distanceToEye*.00066,1.35));
 gl_FragColor=vec4(mix(c,atmospheric(-view)*.85,fog),1.);
}
`;

// Scene assets are generated once. Changes of level displace the same mesh.
class Shore {
  constructor(){
    const T=THREE;
    this.renderer=new T.WebGLRenderer({antialias:false,alpha:false,powerPreference:'high-performance',preserveDrawingBuffer:false});
    // Custom shaders already produce display RGB. Match the canvas to
    // our render targets so Three can reuse the same GPU programs.
    this.renderer.outputColorSpace=T.LinearSRGBColorSpace;
    const gl=this.renderer.getContext(),ext=gl.getExtension('WEBGL_debug_renderer_info');
    this.software=!!(ext&&/swiftshader|llvmpipe|basic render/i.test(gl.getParameter(ext.UNMASKED_RENDERER_WEBGL)));
    this.stage=new T.Scene();this.camera=new T.PerspectiveCamera(50,1,.8,14000);
    // Materials use their own daylight and sun uniforms.
    this.group=new T.Group();this.stage.add(this.group);
    this.actors=new LumeBodies(this.group);
    // Match the authored display colours on both the direct and offscreen path.
    for(const mesh of this.actors.root.children)mesh.material.fragmentShader=mesh.material.fragmentShader.replace('#include <colorspace_fragment>','gl_FragColor=sRGBTransferOETF(gl_FragColor);');
    if(!this.software&&this.renderer.capabilities.isWebGL2){
      this.optics=new CoastLens();
      // Preserve the depth of translucent bodies and crests. The membrane is
      // drawn last so its interior is still visible through the outer skin.
      for(const m of this.actors.root.children)if(m.renderOrder===4||m.renderOrder===5)m.material.depthWrite=true;
    }
    this.garden=typeof Biosphere==='function'?new Biosphere(this.group):null;
    if(this.garden)this.garden.soft=this.software;
    this.map=new T.DataTexture(new Uint8Array(181*118),181,118,T.RedFormat);
    this.map.minFilter=this.map.magFilter=T.LinearFilter;this.map.generateMipmaps=false;
    this.uniforms={t:{value:0},level:{value:256},dawn:{value:1},terrainMap:{value:this.map},
      sun:{value:new T.Vector3(.32,.14,-.945).normalize()},planet:{value:new T.Vector3(-.30,.223,-.91).normalize()},
      zone:{value:Array.from({length:4},()=>new T.Vector3())}};
    const material=(vertexShader,fragment)=>new T.ShaderMaterial({defines:this.software?{LOW_POWER:1}:{},uniforms:this.uniforms,vertexShader,fragmentShader:coastLib+fragment});
    this.sky=new T.Mesh(new T.SphereGeometry(12400,48,20),material(`
      varying vec3 ray;
      void main(){ray=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,shoreSky));
    this.sky.material.side=T.BackSide;this.sky.material.depthWrite=false;this.sky.renderOrder=99;
    this.stage.add(this.sky);
    const base=new T.PlaneGeometry(W+640,H+640,this.software?156:244,this.software?116:181);base.rotateX(-Math.PI/2);base.translate(W/2,0,H/2);
    this.rock=new T.Mesh(base,material(`
      varying vec3 wp;varying vec3 nm;uniform float level;
      void main(){wp=position;wp.y=.87*(position.y-level);nm=normal;gl_Position=projectionMatrix*viewMatrix*vec4(wp,1.);}`,shoreRock));
    this.rock.frustumCulled=false;
    // Place legs on the rendered triangle, even on the coarse software mesh.
    // Camera and ecosystem sampling still use the continuous height field.
    const grid=base.attributes.position.array,cols=base.parameters.widthSegments,rows=base.parameters.heightSegments;
    this.surfaceAt=(x,z)=>{
      const gx=clamp((x+320)*cols/(W+640),0,cols-1e-5);
      const gz=clamp((z+320)*rows/(H+640),0,rows-1e-5);
      const i=gx|0,j=gz|0,u=gx-i,v=gz-j,k=3*(i+j*(cols+1))+1,q=k+3*(cols+1);
      const height=u+v<=1?grid[k]*(1-u-v)+u*grid[k+3]+v*grid[q]
        :grid[q+3]*(u+v-1)+(1-u)*grid[q]+(1-v)*grid[k+3];
      return Math.max(0,(height-this.uniforms.level.value)*.87);
    };
    this.sea=new TidalSurface(this);
    this.water=new T.Mesh(this.sea.geometry,material(seaVertex,shoreOcean));
    this.water.frustumCulled=false;
    this.stage.add(this.rock,this.water);
    this.ray=new T.Raycaster();this.vec=new T.Vector3();this.up=new T.Vector3(0,1,0);
    this.center=new T.Vector3();this.azimuth=0;this.tilt=.65;this.dragging=false;
    this.heightAt=(x,z)=>Math.max(0,(this.altitude(x,z)-this.uniforms.level.value)*.87);
    this.trailInk=COLORS.map(c=>new T.Color(c));this.placeLights();
    this.error=false;this.renderer.domElement.addEventListener('webglcontextlost',()=>{this.error=true});
  }
  warm(w){
    this.setWorld(w);
    const g=this.renderer,lens=this.optics;
    if(!g.compileAsync||this.software)return;
    // Link the terrain, fauna and optical passes before the first 3D shot.
    // Nothing is drawn to the observer's canvas during this preparation.
    const ready=[g.compileAsync(this.stage,this.camera)];
    if(lens){
      for(const m of [lens.diffuse,lens.grade]){
        lens.quad.material=m;
        ready.push(g.compileAsync(lens.room,lens.view));
      }
      lens.quad.material=lens.diffuse;
    }
    return Promise.all(ready).catch(()=>{});
  }
  setWorld(w){
    if(this.seed===w.seed)return;
    this.seed=w.seed;
    this.map.image.data.set(w.topo);this.map.needsUpdate=true;
    const mesh=this.rock.geometry,pos=mesh.attributes.position;
    for(let i=0;i<pos.count;i++)pos.setY(i,this.altitude(pos.getX(i),pos.getZ(i)));
    pos.needsUpdate=true;mesh.computeVertexNormals();
  }
  altitude(x,z){
    let o=Math.max(-x,-z,x-W,z-H,0);
    x=clamp(W-Math.abs(Math.abs(x)-W),0,W-1e-4)*.1;
    z=clamp(H-Math.abs(Math.abs(z)-H),0,H-1e-4)*.1;
    const i=Math.floor(x),j=Math.floor(z),p=i+j*181,m=this.map.image.data;
    return lerp(lerp(m[p],m[p+1],x-i),lerp(m[p+181],m[p+182],x-i),z-j)-.0024*o*o;
  }
  placeLights(){
    const T=THREE,geo=new T.BufferGeometry(),p=new T.BufferAttribute(new Float32Array(1680*3),3),
      colors=new T.BufferAttribute(new Float32Array(1680*3),3),r=new T.BufferAttribute(new Float32Array(1680),1);
    geo.setAttribute('position',p);geo.setAttribute('shade',colors);geo.setAttribute('radius',r);
    this.food=new T.Points(geo,new T.ShaderMaterial({transparent:true,blending:T.AdditiveBlending,depthWrite:false,
      uniforms:{focal:{value:700}},
      vertexShader:`attribute vec3 shade;attribute float radius; varying vec3 tint;uniform float focal;
        void main(){tint=shade;vec4 p=modelViewMatrix*vec4(position,1.);
        gl_PointSize=clamp(focal*radius/max(1.,-p.z),1.,140.);gl_Position=projectionMatrix*p;}`,
      fragmentShader:`varying vec3 tint;void main(){float r=length(gl_PointCoord-.5)*2.;
      float a=.45*pow(max(0.,1.-r),3.)+smoothstep(.28,.04,r);gl_FragColor=vec4(tint,a);}`.replace('smoothstep(.28,.04,r)','(1.-smoothstep(.04,.28,r))')
    }));
    this.food.frustumCulled=false;this.stage.add(this.food);
  }
  updateLights(w,tm,scene){
    const g=this.food.geometry,p=g.attributes.position,col=g.attributes.shade,r=g.attributes.radius;
    let n=0;
    function dot(x,h,z,s,red,green,blue){
      if(n>=p.count)return;
      p.setXYZ(n,x,h,z);col.setXYZ(n,red,green,blue);r.setX(n,s);n++;
    }
    if(scene.nutrients)for(let i=0;i<1280;i+=4){
      const type=w.lightI[i+2];if(!type)continue;
      const x=w.lightF[i],z=w.lightF[i+1],y=this.heightAt(x,z)+5.4+1.8*Math.sin(tm*.94+i);
      if(type===1)dot(x,y,z,17,.66,1.,.75);
      else for(let j=0;j<3;j++){
        const ang=j*2.0944+tm;
        dot(x+4*Math.cos(ang),y+3*Math.sin(ang),z+4*Math.sin(ang),19,.57,.81,1);
      }
    }
    for(const a of w.life){
      const s=a.id*.41;
      if(scene.trails)for(let i=1;i<=Math.min(a.n[15],18);i++){
        const j=72+((a.n[15]-i)&31)*2,x=a.f[j],z=a.f[j+1],h=this.heightAt(x,z);
        const c=this.trailInk[a.clan];
        if(h>0){
          if(i%2===0)dot(x+Math.sin(s+i)*4,h+.68,z,5.8,c.r*.48,c.g*.48,c.b*.48);
        }else dot(x,1+Math.sin(tm+s+i*.26),z,12*(1-i/19),c.r*.38,c.g*.38,c.b*.38);
      }
      if(scene.signals&&Math.abs(a.calls[3])>.21){
        const radius=150*((tm*.7+s)%1);
        for(let k=0;k<34;k++){
          const x=a.x+Math.cos(k*TAU/34)*radius,z=a.y+Math.sin(k*TAU/34)*radius;
          dot(x,this.heightAt(x,z)+1,z,6,a.calls[3]<0?.96:.35,.55,.87);
        }
      }
    }
    this.food.material.uniforms.focal.value=this.renderer.domElement.height*.84;
    p.needsUpdate=col.needsUpdate=r.needsUpdate=true;g.setDrawRange(0,n);
  }
  worldPoint(px,py,sc){
    this.ray.setFromCamera({x:px/sc.w*2-1,y:1-py/sc.h*2},this.camera);
    const r=this.ray.ray;
    if(r.direction.y>=-.001)return null;
    // Intersect the first piece of terrain along this viewing ray.
    let a=0,b=Math.min(6000,-r.origin.y/r.direction.y);
    if(b<=0)return null;
    let delta=Math.max(.65,b/230);
    for(let i=delta;i<b;i+=delta){
      let v=r.at(i,this.vec);
      if(v.y<=this.heightAt(v.x,v.z)){b=i;break}
      a=i;
    }
    for(let j=0;j<12;j++){
      const k=(a+b)/2,v=r.at(k,this.vec);
      if(v.y>this.heightAt(v.x,v.z))a=k;else b=k;
    }
    const v=r.at(b,this.vec);return [v.x,v.z];
  }

  setCamera(sc,focus,tm,frac,show){
    const cam=this.camera,az=this.azimuth;
    cam.aspect=sc.w/sc.h;
    cam.clearViewOffset();
    cam.fov=49;
    if(focus&&sc.follow){
      sc.cx=focus.x+focus.f[18]*frac/HZ;sc.cy=focus.y+focus.f[19]*frac/HZ;
    }
    let x=sc.cx,z=sc.cy;
    const h=this.heightAt(x,z);
    let distance=Math.max(W/(sc.fieldW/sc.fieldH),H)*1.51/Math.pow(sc.z,1.32);
    let angle=clamp(this.tilt-.34*Math.log(sc.z)/Math.log(10),.14,1.45);
    if(sc.z===1)angle=Math.max(1.16,angle);
    const target=h+(focus&&sc.follow?(.36+.47*focus.groundBlend)*bodyRadius(focus,tm):0);
    this.center.set(x,target,z);
    if(show){
      show.camera(this,cam,focus,tm,frac);
    }else{
      const desired=Math.max(54,distance,focus&&sc.follow?bodyRadius(focus,tm)*Math.max(3,7.45*(6.35/sc.z)):0);
      const ex=x+Math.sin(az)*desired*Math.cos(angle),ez=z+Math.cos(az)*desired*Math.cos(angle);
      cam.position.set(ex,Math.max(target+desired*Math.sin(angle),this.heightAt(ex,ez)+16),ez);
      cam.lookAt(this.center);
      if(sc.w>sc.fieldW)cam.setViewOffset(sc.w,sc.h,(sc.w-sc.fieldW)/2,0,sc.w,sc.h);
    }
    cam.updateProjectionMatrix();cam.updateMatrixWorld();this.sky.position.copy(cam.position);
  }
  point(x,y,z,sc){
    const v=this.vec.set(x,y,z).project(this.camera);
    return {px:(1+v.x)*sc.w*.5,py:(1-v.y)*sc.h*.5,inView:v.z<1&&v.z>0&&Math.abs(v.x)<1.19&&Math.abs(v.y)<1.19};
  }
  draw(sc,w,frac,show){
    const tm=(w.tick+frac)/HZ,cam=this.camera,ctx=sc.c,renderer=this.renderer;
    const sceneId=show?show.id:sc.select,focus=w.get(sceneId);
    const basePixels=sc.w*sc.h;
    // The desktop edition can render at the monitor's physical resolution
    // through UHD. Keep the cheaper path for integrated and software GPUs.
    this.detail=!!(sc.fullDetail||sc.filmCapture)&&!this.software;
    const budget=this.software?198000:this.detail?3840*2160:2350000;
    const scale=Math.min(sc.dpr,Math.sqrt(budget/basePixels));
    const width=Math.round(sc.w*scale),height=Math.round(sc.h*scale);
    if(renderer.domElement.width!==width||renderer.domElement.height!==height)renderer.setSize(width,height,false);
    this.setWorld(w);
    this.uniforms.level.value=w.api.level();this.uniforms.t.value=tm;
    const zones=w.zones;
    for(let k=0;k<4;k++){
      const z=zones[k];this.uniforms.zone.value[k].set(z?.x||0,z?.y||0,z?.kind||0);
    }
    if(!show||show.roving){
      // A visual day lasts six simulated minutes and begins at the first shore.
      const phase=Math.max(0,tm-(w.h[12]/HZ||tm)-12)*TAU/360;
      this.uniforms.dawn.value=w.api.daylight?.()??(.115+.885*(.5+.5*Math.cos(phase)));
    }
    this.setCamera(sc,focus,tm,frac,show);

    this.updateLights(w,tm,sc);
    if(this.garden){
      this.garden.uniforms.daylight.value=this.uniforms.dawn.value;
      const tracked=focus&&(sc.follow||show);
      this.garden.uniforms.subject.value.set(tracked?focus.x+focus.f[18]*frac/HZ:0,tracked?focus.y+focus.f[19]*frac/HZ:0,tracked?bodyRadius(focus,tm):0,tracked?this.heightAt(focus.x,focus.y)+bodyRadius(focus,tm)*.86:0);
      this.garden.update(w,tm,this.heightAt,cam,this.uniforms.level.value);
    }
    this.actors.update(w,frac,sceneId,this.surfaceAt,cam,sc.highlight,show?.isCrossing?show.pose:undefined);
    this.sea.update(this,w,frac,focus,show);
    if(this.optics&&sc.film!==false){
      try{this.optics.paint(this,sc,focus,frac,tm,show?.roving)}
      catch(err){console.warn('Lens bypassed',err);renderer.setRenderTarget(null);this.optics=null;renderer.render(this.stage,cam)}
    }else renderer.render(this.stage,cam);
    ctx.setTransform(sc.dpr,0,0,sc.dpr,0,0);ctx.globalAlpha=1;
    ctx.drawImage(renderer.domElement,0,0,sc.w,sc.h);
    sc.points.length=0;
    if(show)return true;
    for(const a of w.life){
      const x=a.x+a.f[18]*frac/HZ,y=a.y+a.f[19]*frac/HZ;
      const r=bodyRadius(a,tm),h=this.heightAt(x,y)+r*(.32+.67*a.groundBlend);
      const proj=this.point(x,h,y,sc);if(!proj.inView)continue;
      const distance=Math.hypot(x-cam.position.x,h-cam.position.y,y-cam.position.z);
      const screenR=r*sc.h/Math.max(1,distance)*.5*cam.projectionMatrix.elements[5];
      sc.points.push({...proj,x,y,a,r,screenR,alpha:1});
    }
    if(!show&&!sc.quiet){
      ctx.save();
      const points=sc.points;
      if(sc.bonds){
        for(let a of points){
          if(sc.select&&sc.select!==a.a.id)continue;
          for(let j=62;j<72;j+=2){
            let b=points.find(q=>q.a.id===a.a.n[j]),aff=a.a.f[j+1];
            if(!b||Math.abs(aff)<.26)continue;
            ctx.setLineDash([3,6]);ctx.strokeStyle=aff>0?'#a2ffda':'#ff74a3';
            ctx.globalAlpha=.66*Math.abs(aff);ctx.lineWidth=1.65;
            ctx.beginPath();ctx.moveTo(a.px,a.py);ctx.lineTo(b.px,b.py);ctx.stroke();
          }
        }
        ctx.globalAlpha=1;ctx.setLineDash([]);
      }
      for(let p of points){
        const {a,px,py,screenR:r}=p;
        const close=sc.follow&&sc.select===a.id&&r>46;
        const hot=!close&&(sc.select===a.id||sc.hover===a.id);
        if(hot||sc.names){
          const label=a.fullName,ly=clamp(py-r*1.52-15,68,sc.h-65);
          ctx.font='600 12px "Segoe UI",sans-serif';ctx.textAlign='center';
          const width=ctx.measureText(label).width+22;
          ctx.fillStyle='#07121ddd';ctx.beginPath();ctx.roundRect(px-width/2,ly-13,width,20,9);ctx.fill();
          ctx.fillStyle=a.colour;ctx.fillText(label,px,ly+1);
          if(hot){ctx.strokeStyle='#ffffffcc';ctx.lineWidth=1.3;
            const d=r*1.56+8;
            for(let i=0;i<4;i++){ctx.beginPath();ctx.arc(px,py,d,1.57*i+.5,1.57*i+1.06);ctx.stroke()}
          }
        }
      }
      ctx.restore();
    }
    return true;
  }
}
function bodyRadius(a,tm){return (11.25+13.5*a.g[2])*(.65+.35*clamp((tm-a.n[4]/HZ)/(23+13*a.g[2]),0,1))}
function ensureShore(sc){
  if(sc.shore?.error||sc.noGL)return false;
  if(!sc.shore){
    try{sc.shore=new Shore()}catch(err){sc.noGL=true;console.warn('3D unavailable',err);return false}
  }
  return true;
}
function scenicSupportMissing(){return !scene.shore?.optics}
function activateLens(enable,keepCamera=false){
  if(enable&&!ensureShore(scene)){message('3D needs WebGL 2. Walking remains visible in the overhead view.');return false}
  if(enable&&scenicSupportMissing())scene.film=false;
  if(!keepCamera){
    if(enable){
      scene.shore.tilt=.74;
      if(scene.select&&time.view.get(scene.select)){scene.follow=true;scene.z=Math.max(scene.z,5.1)}
      else if(scene.z<1.4)scene.z=1;
    }else{
      scene.follow=false;scene.bound();
    }
  }
  scene.in3d=enable;root.classList.toggle('perspective',enable);
  const lens=$('lens');lens.setAttribute('aria-pressed',String(enable));
  lens.title=enable?'Return to overhead view · 3D off (D)':'Explore in 3D (D)';
  lens.textContent=enable?'2D':'3D';
  renderNow=true;return true;
}
