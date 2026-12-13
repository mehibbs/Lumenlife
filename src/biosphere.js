// A read-only canopy, keyed to the same heights and food field as the Lumes.
// Instances have stable world-space roots. A tide or replay advances growth
// from habitat data, never from a private simulation or an animation timer.
class Biosphere {
  constructor(parentGroup){
    const T=THREE;
    this.root=new T.Group();this.root.name='Intertidal gardens';parentGroup.add(this.root);
    this.uniforms={clock:{value:0},sea:{value:256},daylight:{value:1},subject:{value:new THREE.Vector4()}};
    this.frustum=new T.Frustum();this.mat=new T.Matrix4();this.bound=new T.Sphere();
    this.groves=[];this.field=new Float32Array(96);
    const species=['hollow','veil','corolla','spire','basalt'];
    this.layers=species.map((kind,i)=>this.layer(kind,i));
    // Distant silhouettes share the same five shader programs. Reduce
    // tessellation at the point where individual folds become subpixel.
    for(let i=0;i<species.length;i++)this.layers.push(this.layer(species[i],i,true));
    this.contact=this.footprints();
    this.motes=this.pollen();
  }
  // Build a prototype from tapered stems, folded blades and revolved bells.
  // Vertex data encodes height, vein pattern and emissive edge separately.
  prototype(kind,far){
    const T=THREE,p=[],ix=[],c=[],tau=Math.PI*2;
    const sin=Math.sin,cos=Math.cos;
    function net(u,v,fn){
      let start=p.length/3;
      for(let i=0;i<=u;i++)for(let j=0;j<=v;j++){
        const [x,y,z,light,vein,edge]=fn(i/u,j/v,i,j);
        p.push(x,y,z);c.push(light,vein,edge);
        if(i===u||j===v)continue;
        const a=start+(v+1)*i+j,b=a+v+1;
        ix.push(a,b,a+1,a+1,b,b+1);
      }
    }
    function stalk(at,r1,r2,light=.08,facets=5,rows=5){
      net(rows,facets,(t,u)=>{
        const [x,y,z]=at(t),r=r1*(1-t)+r2*t,b=tau*u;
        return [x+r*cos(b),y,z+r*sin(b),light*(.15+t*.85),u,.03];
      });
    }
    function blade(b,at,h,reach,width,curve,twist,rows,cols,base=.05,peak=.85){
      const [x,y,z]=at;
      net(rows,cols,(t,v)=>{
        const side=v*2-1;
        const flare=sin(t*Math.PI)**.81;
        const a=b+twist*t+.076*sin(t*4.+b)*flare;
        const elbow=Math.sin(t*1.57);
        const d=reach*elbow**1.24-(side*side)*width*.31*flare;
        const s=width*flare*side*(.51+.73*t);
        const lift=h*t+curve*flare+side*width*.39*sin(t*5+b)*flare;
        return [x+d*cos(a)-s*sin(a),y+lift+width*.26*side*side*flare,
          z+d*sin(a)+s*cos(a),base+(peak-base)*t,t,side];
      });
    }
    if(kind==='hollow'){
      for(let i=0;i<(far?4:7);i++){
        const h=.52+sin(i*4)*.28,r=.35+.34*(i%3)/3;
        blade(i*2.4,[0,-.07,0],h,r,.072,.14,.44,far?2:4,far?1:2,.02,.56);
      }
    }else if(kind==='veil'){
      // A spiral rosette. Its leaves fold along glowing central veins.
      for(let i=0;i<(far?6:9);i++){
        const ring=i%3,a=i*2.3999;
        blade(a,[0,-.06,0],.33+.33*ring+.1*cos(a),.69-.21*ring,
          .13-.012*ring,.22,.73,far?2:6,far?1:3,.03,.62+.11*ring);
      }
    }else if(kind==='corolla'){
      const center=t=>[.116*sin(t*3.14),.785*t-.08,.066*t*t];
      stalk(center,.032,.015,.27,far?3:5,far?1:5);
      const [x,y,z]=center(1);
      // Two offset whorls make a lantern. Each tongue curls outward and
      // then over its own margin. Distant lanterns keep a single bell.
      if(far){
        net(2,10,(t,v,i)=>{
          const a=tau*v+.5*t,r=[.018,.151,.209][i];
          return [x+r*cos(a),y+.222*t+.027*t*cos(5*tau*v),z+r*sin(a),.17+t*.79,t,v];
        });
      }else{
        for(let j=0;j<10;j++){
          const inner=j>=5,b=tau*.2*j+(inner?.56:0);
          const length=(inner?.258:.205)+.032*sin(j*4.8);
          net(inner?4:5,inner?3:4,(t,v)=>{
            const u=v*2-1,curve=sin(t*Math.PI);
            const half=(inner?.084:.108)*curve**.64;
            const a=b+.5*t-.18*curve;
            const reach=(inner?.155:.247)*t+.044*curve-.022*u*u*curve;
            const rise=length*(1.38*t-.38*t*t)+.031*u*u*curve-.028*curve;
            return [x+reach*cos(a)-half*u*sin(a),y+rise,z+reach*sin(a)+half*u*cos(a),
              .2+.76*t+.088*u*u*curve+(inner?.16:0),t,u];
          });
        }
        for(let j=0;j<4;j++)blade(j*2.4,center(.17+j*.09),.29,.21,.062,.04,.5,3,2,.02,.26);
        stalk(t=>[x,y+.235*t,z],.032,.013,.69,5,2);
        net(4,6,(t,v)=>{
          const r=.036*sin(Math.PI*t);
          return [x+r*cos(tau*v),y+.238-.053*cos(Math.PI*t),z+r*sin(tau*v),1.31,t,v];
        });
      }
    }else if(kind==='spire'){
      // The split crown catches grazing light even in silhouette.
      const stem=t=>[.16*t-.16*sin(3.6*t),.88*t-.075,.09*sin(t*3.7)];
      stalk(stem,.067,.019,.32,far?4:7,far?3:8);
      if(!far)for(let i=0;i<3;i++){
        const a=i*tau/3;
        stalk(t=>[.37*(1-t)**2*cos(a)+stem(t*.44)[0],.38*t-.085,.37*(1-t)**2*sin(a)+stem(t*.44)[2]],.027,.044,.09,4,4);
      }
      for(let j=0;j<12;j++){
        const a=j*2.3999;
        const high=j%2;
        blade(a,stem(.7+high*.16),.126+.18*high+.08*cos(a),.54-.21*high,
          .151-.045*high,.19,.69,far?3:10,far?1:5,.09,.88+.13*high);
      }
      if(!far)for(let i=0;i<5;i++){
        let a=i*2.4,h=.18+.19*(i%3)/3;
        const b=stem(1),tip=t=>[b[0]+.144*t*t*cos(a),b[1]+t*h,b[2]+.144*t*t*sin(a)];
        stalk(tip,.01,.004,.99,4,4);
        const [x,y,z]=tip(1);
        net(3,5,(t,u)=>{
          const rr=.019*sin(t*Math.PI);
          return [x+rr*cos(u*tau),y-.026*cos(t*Math.PI),z+rr*sin(u*tau),1.35,t,u];
        });
      }
    }else{
      // Uneven, split spires with beveled shoulders and a broken edge.
      for(let i=0;i<(far?2:4);i++){
        const b=i*2.4,x=i?.27*cos(b):0,z=i?.27*sin(b):0,h=i?.44+.23*sin(i*5):.97;
        net(far?2:6,far?4:7,(t,u,k)=>{
          if(far)k=[0,3,6][k];
          const a=tau*u+i*.43,facet=sin(3*a+b);
          const r=(i?.15:.244)*[1.5,1.21,.87,.79,.64,.45,0][k]*(1+.16*facet+.072*cos(2*a));
          const rise=[-.34,.04,.41,.63,.71,.79,.817][k];
          return [x+cos(a)*r+.19*t+.13*x*t,
            h*rise+r*(.52*cos(a)+.22*facet),z+r*sin(a)+.53*z*t,
            [.02,.08,.16,.23,.41,.48,.45][k],rise,u];
        });
      }
    }
    const g=new T.InstancedBufferGeometry();
    g.setAttribute('position',new T.Float32BufferAttribute(p,3));
    g.setAttribute('veins',new T.Float32BufferAttribute(c,3));
    g.setIndex(ix);g.computeVertexNormals();return g;
  }
  layer(kind,type,far=false){
    const T=THREE,g=this.prototype(kind,far),capacity=[5800,2100,1800,280,1300][type];
    const attr=()=>new T.InstancedBufferAttribute(new Float32Array(4*capacity),4).setUsage(T.DynamicDrawUsage);
    const root=attr(),tint=attr();g.setAttribute('rootPlant',root);g.setAttribute('seedPlant',tint);g.instanceCount=0;
    const mat=new T.ShaderMaterial({
      uniforms:this.uniforms,side:T.DoubleSide,alphaToCoverage:type===1||type===3,
      defines:{GARDEN_KIND:type},
      vertexShader:`
        attribute vec4 rootPlant,seedPlant;
        uniform vec4 subject;
        attribute vec3 veins;
        uniform float clock;
        varying vec3 shade,eye,bladeN,colorKey;
        varying vec4 bloom;
        void main(){
          vec3 anchor=rootPlant.xyz;
          float a=seedPlant.x,seed=seedPlant.y,fertile=seedPlant.z;
          mat2 turn=mat2(cos(a),sin(a),-sin(a),cos(a));
          vec3 q=position;
          q.xz=turn*q.xz;
          vec3 n=normal;n.xz=turn*n.xz;
          float top=max(q.y,0.);
          #if GARDEN_KIND < 4
            // A travelling gust passes across the whole bed. Adjacent roots
            // share the wave, with a small individual delay in the tips.
            float wave=.89*clock+dot(anchor.xz,vec2(.032,.018))-top*.52;
            float bend=.077*sin(wave)+.028*sin(1.91*wave+seed*2.6)+.022;
            float flutter=.019*sin(2.46*clock+seed*5.6+position.x*3.1+anchor.z*.041-top*1.9);
            q.xz+=vec2(bend,.43*bend+flutter)*top*top;
            n.y-=top*bend*dot(n.xz,vec2(2.,.86));
            #if GARDEN_KIND == 2
              float cup=smoothstep(.688,.97,top);
              q.xz+=turn*(position.xz-vec2(.00019,.066))*cup*(.54*seed-.24+.065*sin(wave));
              q.xz+=top*top*.23*vec2(cos(seed*20.),sin(seed*20.));
              q.y*=.8+seed*.33;
              q.y+=cup*(.083-.137*seed);
            #else
              q.xz*=.86+.28*seed;
              q.y*=1.16-.29*seed;
              q.y+=dot(q.xz,vec2(.22,.31))*flutter*7.;
            #endif
          #else
            q.xz*=vec2(.8+.57*seed,1.15-.42*seed);
            q.y*=1.22-.54*seed;
            q.xz+=turn*vec2(-.36+.37*seed,.35*sin(seed*12.))*top;
          #endif
          vec3 ground=(viewMatrix*vec4(anchor,1.)).xyz;
          float distanceFromEye=length(ground);
          vec2 gap=max(vec2(0.),abs(ground.xy)-rootPlant.w*vec2(.52,.88));
          float offaxis=length(gap)/max(1.,distanceFromEye);
          // Pull back the nearest fronds on the centre sight line.
          float safe=mix(.12,1.,max(smoothstep(.19,.51,offaxis),smoothstep(92.,186.,distanceFromEye)));
          float closeUp=1.-smoothstep(160.,590.,distanceFromEye);
          safe=min(safe,mix(1.,.31+.69*smoothstep(.01,.088,offaxis),closeUp*smoothstep(21.,34.,rootPlant.w)));
          // The closest foliage bends under the animal being followed.
          float part=1.;
          if(subject.z>0.){
            part=.13+.87*smoothstep(1.04,2.22,length(anchor.xz-subject.xy)/subject.z);
            vec3 goal=(viewMatrix*vec4(subject.x,subject.w,subject.y,1.)).xyz;
            float scaleZ=ground.z/min(-.1,goal.z);
            vec2 offset=ground.xy-scaleZ*goal.xy;
            float clear=length(vec2(offset.x,offset.y+.47*rootPlant.w));
            float nearLine=1.-smoothstep(.8,1.08,scaleZ);
            float radius=max(1.,.57*rootPlant.w+scaleZ*subject.z);
            part*=1.-.88*nearLine*(1.-smoothstep(.81,1.65,clear/radius));
          }
          float scale=rootPlant.w*part*safe*smoothstep(13.,49.,distanceFromEye);
          vec3 wp=anchor+q*scale;
          bladeN=n;shade=veins;eye=cameraPosition-wp;colorKey=vec3(seed,fertile,seedPlant.w);
          bloom=vec4(top,anchor.y,distanceFromEye,scale);
          gl_Position=projectionMatrix*viewMatrix*vec4(wp,1.);
        }`,
      fragmentShader:`
        varying vec3 shade,eye,bladeN,colorKey;
        varying vec4 bloom;
        uniform float clock,daylight;
        void main(){
          vec3 N=normalize(bladeN+vec3(.00001)),V=normalize(eye);
          vec3 L=normalize(vec3(-.46,.81,-.32));
          float s=colorKey.x,rain=colorKey.y,pigment=colorKey.z;
          float rim=pow(max(0.,1.-abs(dot(N,V))),2.);
          float directional=.39+.61*abs(dot(N,L));
          vec3 sun=normalize(vec3(.32,.14,-.945));
          float glint=pow(max(.0,dot(reflect(-V,N),sun)),21.);
          float scatter=pow(max(.0,dot(-V,sun)),4.);
          float t=shade.x;
          vec3 cool=mix(vec3(.045,.36,.42),vec3(.27,.91,.72),rain*.64+s*.26);
          vec3 dusk=mix(vec3(.229,.167,.51),vec3(.85,.48,.85),rain*.6+s*.25);
          vec3 color;
          #if GARDEN_KIND == 4
            vec3 mica=mix(vec3(.25,.28,.41),vec3(.57,.41,.51),s);
            float cut=shade.y+.11*sin(shade.z*6.283+s*31.)+.029*cos(18.85*shade.z);
            float striation=.5+.5*cos(49.*cut);
            color=mix(vec3(.052,.070,.13),mica,t)*(.52+.76*directional);
            color+=vec3(.145,.165,.22)*(rim+.16*striation);
            color+=vec3(.24,.28,.36)*(.35+.65*daylight)*max(0.,N.y)*t;
            color+=vec3(.99,.68,.44)*daylight*(.35*glint+.15*max(.0,dot(N,sun)));
            color+=vec3(.19,.29,.32)*smoothstep(.45,.94,s)*exp(-65.*abs(cut-.68));
          #elif GARDEN_KIND == 2
            float petal=smoothstep(.25,.62,t);
            float lip=max(smoothstep(.80,1.08,t),smoothstep(.71,.97,abs(shade.z))*.69)*petal;
            float ribs=(1.-smoothstep(.0,.16+fwidth(shade.z),abs(sin(9.*shade.z+shade.y*1.5))))*petal;
            vec3 hot=mix(vec3(.94,.157,.272),vec3(.97,.647,.232),smoothstep(.3,1.,.69*s+.31*pigment));
            color=mix(vec3(.024,.146,.19),hot,t)*(.62+.46*directional);
            color+=vec3(1.,.644,.29)*lip*(.47+.13*sin(clock+s*11.));
            color+=vec3(.37,.25,.13)*(rim*.69+ribs*.44+scatter*.41*daylight)*petal;
            color+=vec3(1.,.856,.64)*(.32*glint*daylight+.38*smoothstep(1.08,1.3,t));
          #else
            vec3 pigmentRGB=mix(cool,dusk,pigment);
            float pulse=.76+.24*sin(s*15.+.97*clock-4.*t);
            float vane=1.-smoothstep(.0,.049+fwidth(shade.z)*.21,abs(shade.z));
            float edge=smoothstep(.8,.99,abs(shade.z));
            color=mix(vec3(.029,.071,.15),pigmentRGB,t*.97)*directional;
            #if GARDEN_KIND == 0
              color+=pigmentRGB*t*(.31+.51*s+.23*edge+.22*vane);
            #else
              float filigree=sin(shade.z*26.+5.*shade.y)*.5+.5;
              color+=pigmentRGB*(.092*filigree+.17*edge+.24*vane+.41*rim)*t;
              vec3 phosphor=mix(vec3(.33,.94,1.),vec3(1.,.49,.98),pigment);
              color+=phosphor*(smoothstep(.42,1.,t)*pulse*.61+t*(.31*vane+.21*edge));
              float ribs=1.-smoothstep(.01,.12+fwidth(shade.y)*.5,abs(sin(shade.y*22.+abs(shade.z)*5.)));
              color+=phosphor*.17*ribs*t*max(.0,1.-fwidth(shade.y)*9.);
              color+=vec3(.7,.74,.64)*smoothstep(1.,1.35,t);
              color+=vec3(.71,.85,1.)*pow(max(0.,dot(reflect(-V,N),L)),24.)*.27;
            #endif
            color+=vec3(.9,.6,.52)*daylight*(.27*glint+.28*scatter*rim)*t;
          #endif
          color*=.71+.29*smoothstep(-.035,.47,bloom.x);
          float fog=1.-exp(-pow(bloom.z*.00083,1.25));
          float light=clamp(pow(max(0.,t),4.),0.,1.);
          color*=mix(mix(vec3(.22,.38,.53),vec3(1.06,1.19,1.14),light),vec3(1.),daylight);
          color=mix(color,mix(vec3(.092,.134,.247),vec3(.295,.347,.473),daylight),fog);
          float opacity=1.;
          #if GARDEN_KIND == 1 || GARDEN_KIND == 3
            opacity=.70+.30*max(rim,max(edge,smoothstep(.73,1.,t)));
          #endif
          gl_FragColor=vec4(color,opacity);
        }`
    });
    const mesh=new T.Mesh(g,mat);mesh.frustumCulled=false;this.root.add(mesh);
    return {kind,type,g,root,tint,mesh,count:0,capacity};
  }
  footprints(){
    // Project soft contact shadows onto the actual two triangles of each
    // height cell. A planar decal would float off the steep island shelves.
    const T=THREE,g=new T.InstancedBufferGeometry(),count=3200;
    const shadeMap=new T.DataTexture(new Uint8Array(181*118),181,118,T.RedFormat);
    shadeMap.magFilter=shadeMap.minFilter=T.NearestFilter;shadeMap.generateMipmaps=false;
    this.uniforms.rootMap={value:shadeMap};
    const pos=[0,0,0],tri=[];
    for(let ring=1;ring<=2;ring++)for(let j=0;j<8;j++){
      const a=j*Math.PI/4;
      pos.push(Math.cos(a)*ring*.5,0,Math.sin(a)*ring*.5);
      const n=j+1,m=(j+1)%8+1;
      if(ring===1)tri.push(0,m,n);
      else tri.push(n,m,m+8,n,m+8,n+8);
    }
    const rect=new T.InstancedBufferAttribute(new Float32Array(4*count),4).setUsage(T.DynamicDrawUsage);
    g.setAttribute('position',new T.Float32BufferAttribute(pos,3));
    g.setIndex(tri);g.setAttribute('plot',rect);g.instanceCount=0;
    const mat=new T.ShaderMaterial({
      transparent:true,depthWrite:false,polygonOffset:true,polygonOffsetFactor:-1.6,polygonOffsetUnits:-2,
      side:T.DoubleSide,uniforms:this.uniforms,
      vertexShader:`
        attribute vec4 plot;uniform sampler2D rootMap;uniform float sea;
        varying vec2 vSpot;varying float ground;
        float heightAt(vec2 uv){
          return texture2D(rootMap,(uv+.5)/vec2(181.,118.)).r*255.;
        }
        void main(){
          vec2 base=plot.xy;
          vec3 world=vec3(base.x,plot.z,base.y);
          vec3 anchor=(viewMatrix*vec4(world,1.)).xyz;
          float dist=length(anchor);
          vec2 gap=max(vec2(0.),abs(anchor.xy)-plot.w*vec2(.52,.88));
          float angle=length(gap)/max(dist,1.);
          float sight=mix(.12,1.,max(smoothstep(.19,.51,angle),smoothstep(92.,186.,dist)));
          float radius=min(plot.w*.79*sight,15.)*smoothstep(13.,49.,dist);
          vSpot=position.xz;
          vec2 point=base+(vSpot+vec2(-.13,.39))*radius;
          vec2 uv=.1*point,key=floor(uv),q=fract(uv);
          float a=heightAt(key),b=heightAt(key+vec2(1.,0.)),c=heightAt(key+vec2(0.,1.)),d=heightAt(key+1.);
          float floorY=q.x+q.y<1.?a+(b-a)*q.x+(c-a)*q.y:d+(c-d)*(1.-q.x)+(b-d)*(1.-q.y);
          ground=(floorY-sea)*.87;
          gl_Position=projectionMatrix*viewMatrix*vec4(point.x,ground+.083,point.y,1.);
        }`,
      fragmentShader:`
        varying vec2 vSpot;varying float ground;
        void main(){
          float m=max(0.,1.-dot(vSpot,vSpot));
          vec2 centre=vSpot+vec2(-.13,.39);
          float penumbra=.32*m*m+.31*exp(-14.*dot(centre,centre))*m;
          gl_FragColor=vec4(.008,.014,.067,penumbra*smoothstep(.6,3.,ground));
        }`
    });
    mat.forceSinglePass=true;
    const mesh=new T.Mesh(g,mat);mesh.frustumCulled=false;mesh.renderOrder=-2;this.root.add(mesh);
    return {g,rect,shadeMap};
  }
  pollen(){
    const T=THREE,g=new T.BufferGeometry(),p=new T.BufferAttribute(new Float32Array(640*3),3).setUsage(T.DynamicDrawUsage);
    g.setAttribute('position',p);g.setDrawRange(0,0);
    const mat=new T.ShaderMaterial({
      uniforms:this.uniforms,transparent:true,depthWrite:false,blending:T.AdditiveBlending,
      vertexShader:`uniform float clock;varying float spark;
      void main(){
        vec3 p=position;
        float phase=p.x*.758+p.z*.46;
        float loop=fract(clock*.123+phase);
        p.y+=loop*21.;
        p.x+=sin(phase+clock*.72)*4.;p.z+=cos(clock+phase*.7)*4.;
        vec4 q=modelViewMatrix*vec4(p,1.);
        spark=.72*sin(3.14159*loop)*(.49+.5*sin(phase+clock*2.3));
        gl_PointSize=clamp(1220./max(1.,-q.z),2.,11.);
        gl_Position=projectionMatrix*q;
      }`,
      fragmentShader:`varying float spark;void main(){
        float d=length(gl_PointCoord-.5);
        float p=max(0.,1.-2.*d);
        gl_FragColor=vec4(1.,.62,.26,spark*p*p);
      }`
    });
    const mesh=new T.Points(g,mat);mesh.frustumCulled=false;this.root.add(mesh);
    return {g,p};
  }
  // A single seeded survey assigns each rocky shelf a habitat. All the
  // later scatter comes from these candidate roots, not from frame number.
  seedWorld(w){
    const rng=new Stream('shore gardens '+w.seed);
    this.contact.shadeMap.image.data.set(w.topo);this.contact.shadeMap.needsUpdate=true;
    this.seed=w.seed;this.oldLevel=-1;this.groves.length=0;
    const v=rng.range(0,6),u=rng.range(0,6);
    const at=(x,z)=>w.topo[clamp(Math.floor(x/10),0,180)+clamp(Math.floor(z/10),0,117)*181];
    const add=(x,z,k,size,tint)=>{
      if(x<1||z<1||x>=1799||z>=1169)return;
      const i=Math.floor(x/10)+Math.floor(z/10)*181,T=w.topo;
      if(Math.max(T[i],T[i+1],T[i+181],T[i+182])<138)return;
      // Shore.heightAt uses bilinear sampling. Subtract its cross term
      // so tiny stems meet the triangles rendered between the samples.
      const u=x/10%1,v=z/10%1;
      const lift=-.87*(T[i]+T[i+182]-T[i+1]-T[i+181])*(u+v<=1?u*v:(1-u)*(1-v));
      const a=clamp(x*(12/1800)-.5,0,11),b=clamp(z*(8/1170)-.5,0,7);
      const ax=Math.min(Math.floor(a),10),bz=Math.min(Math.floor(b),6),j=ax+bz*12;
      this.groves.push({x,z,size,k,tint,j,lift,fx:a-ax,fz:b-bz,angle:rng.next()*6.283,
        seed:rng.next(),y:0,water:.17});
    };
    for(let j=0;j<65;j++)for(let i=0;i<100;i++){
      const x=(i+rng.next())*18,z=(j+rng.next())*18;
      if(at(x,z)<126)continue;
      const patch=.53*Math.sin(.018*x+v+Math.sin(.047*z))+.33*Math.sin(.034*z+u)+.14*Math.cos(x*.10+z*.08);
      const color=clamp(.47+.4*Math.sin(.009*z+.014*x+v)+rng.range(-.12,.12),0,1);
      const scar=Math.abs(at(x+10,z)-at(x-10,z))+Math.abs(at(x,z+10)-at(x,z-10));
      if(scar>17 || patch<-.31){
        if(rng.next()<.26)add(x,z,4,4+rng.next()**2*(scar>17?32:14),color);
        if(scar>17||rng.next()<.76)continue;
      }
      if(patch<-.025 && rng.next()<.56)continue;
      const warmth=.5+.5*Math.cos(z*.035+.01*x+u);
      const k=rng.next();
      if(k<.073 && patch>.12){
        add(x,z,3,rng.range(36,66),color);
        if(rng.next()<.47)add(x+rng.range(-24,24),z+rng.range(-16,16),3,rng.range(21,45),color);
      }else if(k<.29 && warmth>.34){
        const count=2+rng.int(5);
        for(let a=0;a<count;a++)add(x+9*rng.normal(),z+9*rng.normal(),2,rng.range(6,19),warmth);
      }else if(k<.65){
        add(x,z,1,rng.range(8,24),color);
        if(rng.next()<.55)add(x+9*rng.normal(),z+9*rng.normal(),1,rng.range(5,13),color);
      }
      const n=1+rng.int(patch>.23?5:3);
      for(let a=0;a<n;a++)add(x+rng.range(-11,11),z+rng.range(-11,11),0,rng.range(4,13),color*.84);
    }
  }
  grow(w,heightAt,level,zones){
    const shift=this.oldLevel!==level;
    const f=w.field;
    for(const g of this.groves){
      if(shift)g.y=heightAt(g.x,g.z);
      if(g.y<=2||g.y+g.lift<=2){g.h=0;continue}
      const i=g.j;
      const bottom=lerp(f[i],f[i+1],g.fx),top=lerp(f[i+12],f[i+13],g.fx);
      g.water=lerp(bottom,top,g.fz);
      let richness=0;
      if(g.k!==4)for(const zone of zones){
        let r=Math.hypot(zone.x-g.x,zone.y-g.z);
        if(r<159)richness+=(zone.kind===3?-.86:.66)*(1-ease(r,95,159));
      }
      g.water=clamp(g.water+richness,0,1);
      const water=g.water,alt=g.y+Math.min(g.lift,0);
      let size=g.size;
      if(g.k!==4){
        // Low fans flourish on the wet strand. Taller crowns and warm
        // nectar lanterns mark the more fertile upland and mid-shore.
        if(g.k===3)size*=.68+.39*water+.17*ease(alt,7,32);
        if(g.k===1)size*=(.92+.33*water)*(1-.48*ease(alt,14,48));
        if(g.k===2)size*=.61+.46*water+.22*ease(alt,3,23);
        if(g.k===0)size*=.81+.43*water;
      }
      const opening=[5,8,11,22,9][g.k];
      g.h=size*ease(alt,2,opening)*(1+.55*clamp(richness,-1,1));
    }
    this.oldLevel=level;this.field.set(f);
  }
  update(w,tm,heightAt,camera,level=w.api.level()){
    this.uniforms.clock.value=tm;this.uniforms.sea.value=level;
    this.root.visible=level<253;
    if(!this.root.visible)return;
    if(this.seed!==w.seed)this.seedWorld(w);
    // Recompute only on habitat changes, including edits at a paused tick.
    const zones=w.zones||[];
    const key=zones.map(z=>[z.x,z.y,z.kind].join(',')).join('|');
    if(this.oldLevel!==level||key!==this.zoneKey||this.field.some((v,i)=>v!==w.field[i])){
      this.grow(w,heightAt,level,zones);
      this.zoneKey=key;
    }
    this.mat.multiplyMatrices(camera.projectionMatrix,camera.matrixWorldInverse);
    this.frustum.setFromProjectionMatrix(this.mat);
    for(const l of this.layers)l.count=0;
    let moteCount=0,shadeCount=0;
    const pos=camera.position;
    const focal=Math.abs(camera.projectionMatrix.elements[5])*(this.soft?186:355);
    for(const g of this.groves){
      if(!g.h)continue;
      const dist=Math.sqrt((pos.x-g.x)**2+(pos.y-g.y)**2+(pos.z-g.z)**2);
      const px=focal*g.h/Math.max(1,dist);
      if(px<1.2||(g.k===0&&px<2.6))continue;
      this.bound.center.set(g.x,g.y+.45*g.h,g.z);this.bound.radius=.94*g.h;
      if(!this.frustum.intersectsSphere(this.bound))continue;
      const far=px<(g.k===3?42:g.k===0?16:23)*(this.soft?1.68:1);
      const layer=this.layers[g.k+(far?5:0)];if(layer.count>=layer.capacity)continue;
      const n=layer.count++;
      const size=g.h*ease(px,g.k===0?2.6:1.2,g.k===0?5:2.6);
      const ground=g.y+g.lift;
      layer.root.setXYZW(n,g.x,ground,g.z,size);
      layer.tint.setXYZW(n,g.angle,g.seed,g.water,g.tint);
      if(px>6&&shadeCount<3200)this.contact.rect.setXYZW(shadeCount++,g.x,g.z,ground,size);
      if((g.k===2||g.k===3)&&moteCount<640&&dist<840&&g.h>7){
        this.motes.p.setXYZ(moteCount++,g.x,ground+1.04*size,g.z);
      }
    }
    for(const layer of this.layers){
      layer.mesh.visible=layer.count>0;
      layer.g.instanceCount=layer.count;
      if(!layer.count)continue;
      for(const a of [layer.root,layer.tint]){
        a.clearUpdateRanges();a.addUpdateRange(0,4*layer.count);a.needsUpdate=true;
      }
    }
    this.motes.g.setDrawRange(0,moteCount);
    if(moteCount>0)this.motes.p.needsUpdate=true;
    this.contact.g.instanceCount=shadeCount;
    if(shadeCount>0){
      this.contact.rect.clearUpdateRanges();this.contact.rect.addUpdateRange(0,4*shadeCount);
      this.contact.rect.needsUpdate=true;
    }
  }
  dispose(){
    this.contact.shadeMap.dispose();
    for(const mesh of this.root.children){mesh.geometry.dispose();mesh.material.dispose()}
    this.root.removeFromParent();
  }
}
