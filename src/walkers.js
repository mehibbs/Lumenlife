// Living shore fauna. All articulation is a projection of current engine state,
// including the path history needed to plant feet while turning. Drawing never
// stores per-creature state, so scrubbing and switching cameras are reversible.
class LumeBodies {
  // A periodic microrelief map, generated once for the whole population. Each
  // texel stores a slope, intercellular space and a pigment concentration.
  // Filtering the slopes before the specular evaluation avoids a field of
  // crawling white pixels as the camera pulls away from a single organism.
  cuticle(){
    const T=THREE,n=192,cells=18,data=new Uint8Array(n*n*4);
    const s=new Stream('shell-facets');
    const sites=Array.from({length:cells*cells},()=>[.14+.72*s.next(),.14+.72*s.next(),s.next()]);
    for(let y=0,k=0;y<n;y++)for(let x=0;x<n;x++){
      const u=x*cells/n,v=y*cells/n;
      let first=16,second=16,dx=0,dy=0,pigment=0;
      const i=Math.floor(u),j=Math.floor(v);
      for(let oy=j-1;oy<=j+1;oy++)for(let ox=i-1;ox<=i+1;ox++){
        const site=sites[(oy+cells)%cells*cells+(ox+cells)%cells];
        const a=u-ox-site[0],b=v-oy-site[1],d=a*a+b*b;
        if(d<first){second=first;first=d;dx=a;dy=b;pigment=site[2]}
        else if(d<second)second=d;
      }
      const cleft=Math.max(0,1-6*(second-first));
      const slope=(1-cleft)*(.46+.54*pigment);
      data[k++]=128+122*dx*slope+27*(s.next()-.5);
      data[k++]=128+122*dy*slope+27*(s.next()-.5);
      data[k++]=255*cleft;
      data[k++]=255*(.68*pigment+.32*s.next());
    }
    const texture=new T.DataTexture(data,n,n);
    texture.wrapS=texture.wrapT=T.RepeatWrapping;
    texture.minFilter=T.LinearMipmapLinearFilter;texture.magFilter=T.LinearFilter;
    texture.generateMipmaps=true;texture.needsUpdate=true;
    return texture;
  }
  // The shoreline owns the sun direction and day/night cycle. Share the
  // uniform objects so camera cuts, previews and rewinds see the same light.
  climate(u,software){
    this.light.sunRay=u.sun;this.light.dayAmount=u.dawn;
    if(software)for(const group of [this.large,this.small,this.plume,this.bones]){
      group.obj.material.defines.SOFT_DEVICE=1;
    }
  }
  constructor(parentGroup){
    const T=THREE;
    this.root=new T.Group();this.root.name='Lumes';parentGroup.add(this.root);
    this.frustum=new T.Frustum();this.product=new T.Matrix4();
    this.sphere=new T.Sphere();this.tint=new T.Color();
    this.pool={};
    this.light={sunRay:{value:new T.Vector3(.32,.14,-.945).normalize()},dayAmount:{value:1},tissue:{value:this.cuticle()}};
    const part=(geometry,params,order)=>{
      const material=new T.ShaderMaterial(params);
      const mesh=new T.Mesh(geometry,material);
      mesh.frustumCulled=false;mesh.renderOrder=order;this.root.add(mesh);
      return mesh;
    };
    // Instead of issuing a separate draw for each joint, all limbs, feelers
    // and antennae use a common stream of tapered, curved rings.
    this.bones=this.stream(part);
    this.terrain=new T.DataTexture(new Uint8Array(181*118),181,118,T.RedFormat);
    this.terrain.magFilter=this.terrain.minFilter=T.NearestFilter;
    this.contacts=this.cards(part,true);
    this.halos=this.cards(part,false);
    this.large=this.shell(part,56,56);
    this.small=this.shell(part,12,20);
    this.plume=this.sails(part,this.large.g);
    this.trailX=new Float32Array(32);this.trailZ=new Float32Array(32);
    this.dist=new Float32Array(32);
    this.plant=null;
  }
  attribute(array,width,instanced=false){
    const ctor=instanced?THREE.InstancedBufferAttribute:THREE.BufferAttribute;
    return new ctor(array,width).setUsage(THREE.DynamicDrawUsage);
  }
  upload(g,k,n){
    const a=g.getAttribute(k);a.clearUpdateRanges();a.addUpdateRange(0,n*a.itemSize);a.needsUpdate=true;
  }
  shell(part,rows,cols){
    // Parameterised glass bell. In water its lateral skirt ripples to propel
    // the animal. On shore this skirt lifts away from the deploying limbs.
    const T=THREE,g=new T.InstancedBufferGeometry(),p=[],ix=[];
    for(let i=0;i<=rows;i++)for(let j=0;j<=cols;j++){
      p.push(Math.PI*i/rows,2*Math.PI*j/cols,0);
      if(i<rows&&j<cols){
        let a=i*(cols+1)+j,b=a+cols+1;
        ix.push(a,b,a+1,a+1,b,b+1);
      }
    }
    g.setAttribute('position',new T.Float32BufferAttribute(p,3));g.setIndex(ix);
    for(const key of ['origin','pose','genes','state','dye','expression']){
      g.setAttribute(key,this.attribute(new Float32Array(4*256),4,true));
    }
    g.setAttribute('emissionBand',this.attribute(new Float32Array(256),1,true));
    const obj=part(g,{
      transparent:true,depthWrite:false,uniforms:this.light,
      defines:rows>30?{MACRO_SHELL:1}:{},
      vertexShader:`
      attribute vec4 origin,pose,genes,state,dye,expression;
      attribute float emissionBand;
      varying float beacon;
      varying vec3 c,n,v,place,view;
      varying vec4 body,mark,gaze;
      varying vec2 uvp;
      vec3 bell(float a,float b){
        float x=cos(a),h=sin(a),y=h*cos(b),z=h*sin(b);
        float speed=genes.x,senses=genes.y,size=genes.z,fold=genes.w;
        float legs=state.x,t=state.y;
        float lobes=3.+floor(senses*6.);
        float edge=pow(abs(z),1.7);
        float rib=.5+.5*cos(a*lobes*2.+.38*sin(3.*b+t)+.26*sin(2.*t+x));
        float curl=sin(6.*x+t*1.87);
        float flare=fold*(1.-.58*legs);
        float pump=1.+.035*sin(t*2.+2.*x);
        float wide=(1.08-.49*speed+.14*size)*(1.+x*.19);
        float longAxis=.903+speed*.56;
        float dome=.44+.32*size+.155*legs;
        // A soft, domed forward lobe. Young bells are rounder at the brow.
        dome*=1.+(.16+.064*expression.w)*smoothstep(.12,.9,x);
        float mantle=edge*(.31+.69*flare)*(.088+(.24+.27*fold)*rib);
        vec3 P;
        P.x=longAxis*x-.19*edge*fold-.065*h*h+.06*pump*y;
        P.y=y*dome*(1.+.1*x+.08*rib)*(y<0.?.72:1.)
            +edge*(.21*curl*(1.-legs)+.11*legs-.085)+.055*x+(.02+.09*size)*max(0.,y*y*y)*rib;
        P.z=z*wide*(1.+mantle+flare*.07*curl+.04*rib);
        
        float lobe=smoothstep(-.27,.85,x);
        vec3 strand=vec3(x*(1.226+.48*speed)-.147*(1.-x*x)-.068*z*z,
          y*(.57+.24*size)*(1.+.17*lobe)*(y<0.?.74:1.)+.12*x+.084*lobe+.024*rib*y,
          z*(.86-.27*speed+.16*size)*(.91+.11*lobe+.06*rib));
        // A steering decision shifts the leading lobe, with the rear still
        // carrying the previous stride. Keep the shell and feet independent.
        strand.z+=.26*expression.x*lobe;
        strand.y+=.18*expression.y*lobe;
        vec3 shape=mix(P,strand,.91*legs);
        #ifdef MACRO_SHELL
        // A cornea lifts clear of its socket and follows the closing lid.
        vec2 orbit=vec2((a-(.525+.036*fold))*4.57,(cos(b)-.263)*2.24);
        orbit.y=orbit.y*1.21+.055*orbit.x;
        float width=.725+.097*senses+.059*expression.w;
        float lift=1.-smoothstep(.04,1.36,dot(orbit,orbit)/(width*width));
        shape+=vec3(.032,.008,.057*sign(z))*lift*(.38+.62*expression.z);
        #endif
        return shape*pump;
      }
      void main(){
        float a=position.x,b=position.y;
        vec3 P=bell(a,b);
        float u=clamp(a,.005,3.13659);
        vec3 N=normalize(cross(bell(u+.003,b)-bell(u-.003,b),bell(u,b+.003)-bell(u,b-.003)));
        mat3 frame=mat3(pose.x,0.,pose.y,0.,1.,0.,-pose.y,0.,pose.x);
        mat3 tilt=mat3(1.,pose.z,0.,-pose.z,1.,-pose.w,0.,pose.w,1.);
        vec3 q=origin.xyz+origin.w*frame*tilt*P;
        n=frame*tilt*N;v=cameraPosition-q;place=P;view=v*frame*tilt;
        c=dye.rgb;body=vec4(genes.y,genes.w,state.z,dye.w);gaze=expression;
        mark=vec4(state.y,state.x,state.w,genes.z);
        beacon=emissionBand;
        uvp=vec2(a,b);
        gl_Position=projectionMatrix*viewMatrix*vec4(q,1.);
      }`,
      fragmentShader:`
      uniform vec3 sunRay;
      uniform float dayAmount;
      uniform sampler2D tissue;
      varying float beacon;
      varying vec3 c,n,v,place,view;
      varying vec4 body,mark,gaze;
      varying vec2 uvp;
      float randomCell(vec2 p){
        vec3 q=fract(vec3(p.xyx)*vec3(.1031,.103,.0973));
        q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);
      }
      float trace(float d,float w){
        float fw=max(.0008,fwidth(d)*.6);
        return (1.-smoothstep(w,w+fw,abs(d)))*min(1.,1.7*w/fw);
      }
      // Distance to the nearest point of the camera ray in the ellipsoid's
      // local frame. Each small chamber stays fixed beneath the live membrane
      // as the camera moves. This avoids per-sample volume marching.
      float chamber(vec3 ro,vec3 dir,vec3 centre,vec3 scale){
        vec3 d=normalize(dir*scale);
        vec3 p=(ro-centre)*scale;
        return length(p-max(0.,dot(d,p))*d);
      }
      // An approximation to single-bounce thin-film interference. Use three
      // representative wavelengths, not a full spectral color integral.
      vec3 lustre(float cosine,float thickness){
        float path=2.*thickness*sqrt(1.39*1.39-1.+cosine*cosine);
        return .5+.5*cos(path*vec3(.01013,.01142,.01366));
      }
      void main(){
        vec3 N=normalize(n),V=normalize(v);
        float a=uvp.x,b=uvp.y,t=mark.x;
        float eyeCos=clamp(dot(N,V),0.,1.);
        float rim=pow(1.-eyeCos,2.)*(.48+.52*smoothstep(-.76,.12,place.y));
        vec3 L=normalize(sunRay+vec3(0.,.19,0.));
        float day=dayAmount;
        vec3 keyLight=mix(vec3(.26,.59,1.),vec3(1.,.645,.367),day);
        vec3 fill=vec3(.29,.74,.98);
        float grazing=dot(N,L)*.48+.52;
        vec3 alt=c.gbr;
        vec3 opal=mix(c*c,c,.45+.37*sin(a*3.+t*.5)*cos(b*2.));
        float sweep=.28*sin(a*2.-t*.35+body.y*4.)+.22*cos(a*5.+b);
        float axial=b*float(4+int(body.x*5.))+sweep;
        float u=sin(axial);
        float seams=trace(u,.024)*smoothstep(.04,.48,sin(a));
        float lobes=3.+floor(body.x*6.);
        float flow=a*lobes+.21*cos(b*3.+t*.4)+.41*sin(b);
        float rings=trace(sin(flow),.019);
        float band=.54+.46*cos(2.*flow);
        float crest=trace(sin(axial+1.25*sin(flow)),.031);
        float flash=.5+.5*cos(6.*a+sin(b*2.)+t*2.);
        vec2 cells=vec2(a*12.+sweep,b*6.366+.46*sin(a*4.+t*.4));
        float key=randomCell(floor(cells));
        vec2 local=fract(cells)-.5;
        float spots=length(local)-(.055+.17*key);
        float ring=trace(spots,.022)*smoothstep(.62,.89,key);
        float grain=randomCell(floor(cells*7.));
        float speck=smoothstep(.95,.99,grain)*(1.-smoothstep(.04,.23,length(fract(cells*7.)-.5)));
        float power=body.z;
        vec3 lit=mix(c,vec3(.87,.98,1.),.51);
        // Use the angular chart of the bell for both tissue layers. Integral
        // wraps in longitude close the seam on the dorsal surface.
        vec4 grainMap=vec4(.5,.5,.21,.5);
        vec3 polish=N;
        float micro=0.;
        #if defined(MACRO_SHELL) && !defined(SOFT_DEVICE)
        vec2 chart=vec2(a*.98+.022*cos(5.*b+2.*a),b*.79577472+.08*sin(a*3.));
        grainMap=texture2D(tissue,chart);
        vec4 grain2=texture2D(tissue,chart*2.+.15*vec2(sin(b),cos(a*5.)));
        micro=smoothstep(.18,.54,sin(a))*smoothstep(.01,.15,eyeCos);
        vec3 axis=normalize(cross(vec3(.01,1.,.01),N)+vec3(.0002));
        vec2 slopes=(grainMap.rg-.5)*.24+(grain2.rg-.5)*.12;
        polish=normalize(N+micro*(slopes.x*axis+slopes.y*cross(N,axis)));
        #endif
        vec3 R=reflect(-V,polish);
        float alignment=clamp(dot(R,L),0.,1.);
        float spark=pow(alignment,152.);
        vec3 iridescence=lustre(eyeCos,368.+102.*cos(2.*flow)+61.*sin(axial-t*.64)+27.*grainMap.a);
        iridescence*=iridescence;
        float train=1.-smoothstep(.09,.255,abs(u));
        float riblets=trace(sin(67.*a+.92*cos(8.*u)+1.4*sin(7.*a-t)),.36);
        float comb=train*riblets*smoothstep(.1,.56,sin(a));
        float edge=trace(abs(u)-.205,.017)*smoothstep(.18,.57,sin(a));
        float heartbeat=.5+.5*cos(3.*t);
        // Wrapped direct light, thin tissue transillumination and dark veins
        // remain separate from the wet, reflecting outer film.
        float dorsal=smoothstep(-.53,.59,place.y);
        float thick=eyeCos*(1.3+.54*band+.92*mark.w);
        float scatter=exp(-1.65*thick)*(.28+.72*grazing);
        float pigment=grainMap.a-.50;
        float lace=grainMap.b-.21;
        float dusk=.54+.46*day;
        float transmitted=pow(max(0.,dot(V,-L)),3.)*exp(-1.12*thick);
        vec3 gel=mix(opal,c,.44)*(.038+.124*grazing*grazing+.081*dorsal)*dusk;
        gel*=.68+.32*band+micro*(.39*pigment-.18*lace);
        vec3 color=vec3(.003,.007,.023)+gel+alt*.018
          +mix(c,lit,.28)*scatter*(1.1+.72*power)
          +transmitted*keyLight*(.29+.93*day)
          +opal*(.024*power+.15*mark.z)*(.8+.2*cos(3.*b-4.*a+t));
        float brow=smoothstep(.36,.98,a);
        float surge=.5+.5*cos(7.*a-t*2.7+1.4*sin(b*3.));
        color+=lit*brow*(.132*seams+.022*rings+.056*crest)*(.14+.95*flash)
          +lit*(.12*ring+.48*speck)*sin(a);
        color+=iridescence*(.149*rim+.025*dorsal)
          +brow*((.057+.52*surge)*comb*(iridescence+.24*c)+lit*edge*.058);
        vec3 sky=mix(vec3(.017,.068,.149),mix(vec3(.085,.174,.36),vec3(.39,.32,.52),day),smoothstep(-.13,.38,R.y));
        sky+=mix(fill,keyLight,grazing)*(.24+.62*day)*exp(-9.*abs(R.y-.07));
        float fresnel=.036+.79*rim*rim;
        color+=sky*fresnel+lit*rim*.39+keyLight*day*(1.95*spark+.46*pow(alignment,19.));
        color+=vec3(.72,.89,1.)*(.34*pow(max(0.,dot(R,vec3(-.41,.86,-.302))),50.));
        color+=micro*lit*(.245*smoothstep(.81,.96,grainMap.a)*(.25+.75*surge)+.043*max(0.,lace)*grazing);
        float alpha=clamp(.704+.097*band+.23*rim+.14*comb+.09*ring+.33*spark,.48,.996);
        // A warm, pulsing core, ringed in cooler lobes with their own
        // membranes. These use a bent ray to approximate a soft gel lens.
        vec3 ray=normalize(view);
        vec3 centre=vec3(.13,.13,0.);
        ray=normalize(ray+.162*(place-centre));
        float r=chamber(place,ray,centre,vec3(1.92,3.05,2.55)*(1.+.106*heartbeat));
        float sheath=exp(-8.*abs(r-1.));
        float nucleus=exp(-3.*r*r);
        vec3 nucleusInk=opal*(.34+power)+vec3(1.,.65,.34)*.17;
        color+=nucleusInk*(nucleus*.52+.098*sheath)+lit*trace(r-.913,.009)*.17;
        color+=mix(lit,vec3(1.,.76,.46),.54)*1.08*exp(-33.*r*r);
        #if defined(MACRO_SHELL) && !defined(SOFT_DEVICE)
        // Project the visible half of the inner vesicle into the bent ray.
        // The paired flow folds stay locked to the organ as the camera moves.
        vec3 sc=vec3(1.92,3.05,2.55)*(1.+.106*heartbeat);
        vec3 q0=(place-centre)*sc,qr=normalize(ray*sc);
        vec3 pearl=q0-qr*(dot(q0,qr)-sqrt(max(0.,.97-r*r)));
        float pulse=sin(6.*pearl.x+t*1.25)+.6*sin(7.*pearl.z-.84*t)+.27*sin(12.*pearl.y+t);
        float f=sin(11.*pearl.y+2.5*pulse);
        float mantle=1.-smoothstep(.83,1.,r);
        float veins=trace(f,.057);
        vec3 heart=mix(vec3(1.,.65,.32),lit,.41);
        color+=mantle*(lit*(.048+.21*veins)+.23*heart*pow(max(0.,f),4.)*(.52+.48*band));
        color+=heart*.31*exp(-12.*abs(r-.52-.076*pulse));
        #endif
        float nodes=0.;
        for(int j=0;j<6;j++){
          float k=float(j),ang=k*1.047+sin(t*.76+k)*.086;
          vec3 q=vec3(.024+.61*cos(ang),.135+.15*sin(2.*ang+.25*t),.46*sin(ang));
          float radial=chamber(place,ray,q,vec3(7.,8.,9.));
          nodes+=(.66+.34*cos(t*1.6+k))*(.38*exp(-10.*abs(radial-.87))+.95*exp(-14.*radial*radial));
        }
        color+=nodes*(lit*.27+alt*.74);
        color+=.058*opal*exp(-.67*r*r);
        // The sign and strength here come from the two bands that neighbours
        // actually sense. No invented answer or extra signalling event.
        float strength=smoothstep(.17,.83,abs(beacon));
        vec3 pulseTint=beacon>0.?vec3(.24,.80,1.):vec3(.95,.28,.97);
        color+=strength*pulseTint*(.54*nodes+.32*sheath+
          brow*(.34*comb+.16*train)*(.35+.65*surge));
        alpha=min(1.,alpha+.26*nucleus+.15*nodes);
        // A pool of dark pigment lies under each wet cornea. Its aperture
        // and the reflection move separately. Both eyes share a gaze.
        if(a<1.32){
          float size=.725+.097*body.x+.059*gaze.w;
          vec2 eye=vec2((a-(.525+.036*body.y))*4.57,(cos(b)-.263)*2.24)/size;
          float side=sign(sin(b));
          eye.y=eye.y*1.21+.055*eye.x;float radius=length(eye);
          vec3 look=normalize(view);
          vec2 shift=vec2(look.z*side*.5-look.x*.72,look.y);
          vec2 pupil=eye-vec2(side*gaze.x-.033,gaze.y)
            +.112*shift*(1.-smoothstep(.4,1.,radius));
          float glass=length(pupil);
          float pupilSize=.597+.036*sin(t*.77)+.039*power+.086*(1.-day);
          float skin=1.-smoothstep(1.,1.46,radius);
          float wet=1.-smoothstep(.944,1.06,radius);
          float border=trace(radius-.996,.035);
          float lid=1.-smoothstep(.96,1.06,abs(eye.y+.092*eye.x*eye.x)/max(.037,gaze.z));
          float az=atan(pupil.y,pupil.x+.0001);
          float ink=.39+.105*cos(27.*az+glass*8.)+.087*cos(46.*az-3.*glass);
          vec3 sheen=mix(c,vec3(.14,.61,.77),.16);
          vec3 iris=mix(vec3(.006,.013,.026),sheen*ink,clamp(.66-.73*eye.y,0.,1.));
          iris*=1.-.82*smoothstep(.78,1.,radius);
          iris+=mix(lit,keyLight,.43)*.29*trace(glass-pupilSize-.052,.022)*max(.0,-eye.y);
          vec3 deep=mix(vec3(.0007,.001,.007),vec3(.013,.036,.074),smoothstep(-.15,.71,eye.y));
          vec3 lens=mix(deep,iris,smoothstep(pupilSize-.04,pupilSize+.064,glass));
          vec2 reflected=eye-vec2(-.23*side+.35*gaze.x,.32+.24*gaze.y)+.22*shift;
          float glint=length(reflected*vec2(.88,1.26));
          float pin=length(reflected+vec2(.19*side,-.028));
          float arch=eye.y+.31*eye.x*eye.x-.31+.19*shift.y;
          lens+=vec3(.96,.985,1.)*(1.6*(1.-smoothstep(.032,.154,glint))+.68*(1.-smoothstep(.008,.059,pin)));
          lens+=mix(fill,keyLight,.43)*.078*exp(-9.*abs(arch))*(1.-smoothstep(.61,.97,radius));
          lens+=lit*(.18*trace(radius-.864,.019)*max(0.,-eye.y)+.13*exp(-10.*glint));
          lens+=(.14*keyLight*day+.04*fill)*pow(max(.0,dot(R,L)),7.);
          color=mix(color,.115*color+.044*c+.006,skin*.92);
          color=mix(color,lens,wet*lid);
          color+=border*(.068+.058*eye.y)*lit+lit*trace(radius-1.118,.019)*max(.0,-eye.y)*.098;
          alpha=mix(alpha,.997,wet);

          // Thin rows of sensory pores track the curvature of the mantle.
          float pores=0.;
          for(int j=0;j<5;j++){
            float i=float(j),ds=length(eye-vec2(1.29+.419*i,-.61-.068*i+.027*i*i+.085*sin(5.*body.x+i)));
            pores+=(1.-smoothstep(.025,.193-.023*i,ds))*step(i,2.+2.9*body.y);
          }
          color+=lit*pores*(.43+.18*flash);
        }
        float value=dot(color,vec3(.275,.605,.12));
        color=mix(color,vec3(value)*vec3(.90,.94,.98),.138)*.86;
        gl_FragColor=vec4(color,alpha*body.w);
        #include <colorspace_fragment>
      }`
    },5);
    return {g,obj,n:0};
  }
  // Dorsolateral vanes are the same ciliated tissue as the mantle. Their
  // spread, tip shape and sweep follow the inherited swimming body. On land
  // their tips turn towards the sky as the limb joints rotate downwards.
  sails(part,shell){
    const T=THREE,g=new T.InstancedBufferGeometry(),p=[],index=[];
    const rows=22,cols=9;
    for(let j=0;j<4;j++)for(const side of [-1,1]){
      for(let u=0;u<=rows;u++)for(let v=0;v<=cols;v++){
        const i=p.length/3,k=i+cols+1;
        p.push(u/rows,v/cols*2-1,side*(1+j));
        if(u<rows&&v<cols)index.push(i,k,i+1,k,k+1,i+1);
      }
    }
    g.setAttribute('position',new T.Float32BufferAttribute(p,3));g.setIndex(index);
    for(const key of ['origin','pose','genes','state','dye','expression'])g.setAttribute(key,shell.attributes[key]);
    const obj=part(g,{
      transparent:true,depthWrite:false,side:T.DoubleSide,forceSinglePass:true,uniforms:this.light,
      vertexShader:`
      attribute vec4 origin,pose,genes,state,dye,expression;
      varying vec4 tint,pulse;
      varying vec3 toEye;
      varying vec2 coords;
      void main(){
        float u=position.x,v=position.y,j=abs(position.z)-1.,side=sign(position.z);
        float t=state.y,b=state.x,m=genes.w,swim=genes.x;
        float span=.74+.42*m+.32*genes.y+.31*swim;
        float crest=sin(u*3.14159265);
        float taper=pow(max(.0,crest),.48+.39*swim)*(.66+.56*genes.z);
        float split=(.11+.32*genes.y)*smoothstep(.57,.96,u);
        float vane=sin(1.57*j+7.*m+1.9*genes.y);
        taper*=1.+split*vane;
        float tail=.13*sin(12.*u-1.3*t+side)-.042*cos(v*11.-.7*t);
        float curl=u*(.077+.16*(1.-b))*sin(3.4*u-t*1.6+j*.76+side*.21);
        float height=.86+.62*m-.34*swim+.19*genes.z;
        float bloom=(1.-.14*j)*(1.+.16*genes.y*vane);
        vec3 q;
        q.x=.028-.188*j-span*(.22+.24*j+.20*swim)*u*u-v*.174*taper+.11*curl;
        q.y=(.24+.19*genes.z)+height*(.59+.25*b)*bloom*(u+.165*taper)
              +curl+.19*v*taper+.083*tail*u-.04*j;
        q.z=side*(.20+.096*j+(span-.23*b)*(.22+.125*j)*u
               +(.112+.045*j)*taper*(1.-v*v)+v*.20*taper+tail*u*.16);
        mat3 frame=mat3(pose.x,0.,pose.y,0.,1.,0.,-pose.y,0.,pose.x);
        mat3 tilt=mat3(1.,pose.z,0.,-pose.z,1.,-pose.w,0.,pose.w,1.);

        // A small paired gill, in the same material as the long swimming vanes.
        float curlBack=sin(1.9*t+side*.71)*.052;
        vec3 fin=vec3(.36-.72*u*u-.084*v*taper,
          .26+.59*u+.08*genes.y+v*.23*taper+curlBack*u,
          side*(.54+.52*u+.14*taper*(1.-v*v)+v*.127*taper));
        q.x-=b*u*u*.45;
        q.y-=b*u*(.155+.075*j);
        q=mix(q,fin,b*(1.-step(.5,j)));
        // The wet membrane hangs close, then catches air after support.
        // A turn loads one side more than the other.
        float release=smoothstep(.21,.82,b);
        float settle=smoothstep(.8,1.,b);
        float fold=.52*(1.-release)+.105*settle+side*.43*expression.x;
        q.y-=u*fold*.74;
        q.x-=u*u*fold*.7;
        q.z+=side*u*(.04+.075*sin(t*1.34+.41*j))*(.51+.49*release);
        // Successive pleats trail the shoulder's motion like a flexible fin.
        float pleat=sin(8.*v+5.*u+side*.45+1.65*t+j*.83);
        q.y+=.014*pleat*taper*u;
        q.z+=side*.047*u*u*taper*sin(5.71*t-6.5*u+j*1.28);
        vec3 w=origin.xyz+origin.w*frame*tilt*q;
        toEye=cameraPosition-w;
        tint=dye;coords=position.xy;pulse=vec4(t,j,genes.y,state.z);
        float px=360.*origin.w*projectionMatrix[1][1]/max(1.,length(cameraPosition-origin.xyz));
        tint.a*=smoothstep(30.,42.,px);
        gl_Position=projectionMatrix*viewMatrix*vec4(w,1.);
      }`,
      fragmentShader:`
      uniform vec3 sunRay;
      uniform float dayAmount;
      uniform sampler2D tissue;
      varying vec4 tint,pulse;
      varying vec3 toEye;
      varying vec2 coords;
      float stroke(float d,float width){
        float fw=max(.0008,fwidth(d)*.69);
        return (1.-smoothstep(width,width+fw,abs(d)))*min(1.,1.68*width/fw);
      }
      void main(){
        float u=coords.x,v=coords.y,j=pulse.y,t=pulse.x;
        float rim=abs(v);
        float wave=sin(10.*u-j*.67-2.*t)+.24*cos(t+j);
        float bands=(u-.11*rim+.022*cos(4.*v)+.012*wave)*(61.+34.*pulse.z);
        float veins=stroke(sin(bands),.104);
        float stem=stroke(v,.035),edge=stroke(1.-rim,.03);
        float flute=stroke(v+.049*wave,.061)+.5*stroke(rim-.147,.03);
        float scale=.5+.5*sin(v*18.+wave);
        vec3 prism=.5+.5*cos(vec3(0.,2.09,4.18)+3.*u+.87*j+.46*v+.47*cos(t*.81));
        vec3 ink=tint.rgb,hue=ink*ink;
        vec3 white=mix(ink,vec3(.89,.97,1.),.45);
        float energy=.8+.16*wave;
        float lens=length(vec2((u-.749)*10.6,v*2.16));
        float dotRing=stroke(lens-1.,.067);
        float spot=exp(-lens*lens*7.1);
        // A thin, two-sided fin backlights differently from the body. Use
        // world-space surface derivatives so the glints follow actual bends.
        vec3 V=normalize(toEye);
        vec3 shellN=normalize(cross(dFdx(toEye),dFdy(toEye))+vec3(.000001));
        float back=pow(max(.0,dot(-V,sunRay)),2.);
        float face=abs(dot(shellN,V));
        float glint=pow(max(.0,dot(reflect(-V,shellN),sunRay)),8.);
        float rib=pow(.5+.5*cos(2.*bands-.74*wave),3.);
        vec3 key=mix(vec3(.26,.59,1.),vec3(1.,.645,.367),dayAmount);
        vec3 film=.5+.5*cos(vec3(12.55,14.49,17.68)*(.69+.14*face+.18*u+.056*scale));
        vec3 col=vec3(.005,.011,.042)+ink*(.076*scale+.025)
          +(.14*prism*prism+.054*hue)*u+white*(.13*stem+.42*edge)
          +(.54*ink+.16*prism)*flute*energy+prism*(.23+.16*wave)*veins;
        col+=white*spot*.84+(prism+ink)*.159*dotRing;
        col+=key*(.27*glint+.58*back*(.22+.51*rim+.23*rib))*dayAmount;
        col+=film*film*(.06+.22*rim+.15*rib+.14*veins)*(.36+.64*u);
        #ifndef SOFT_DEVICE
        vec4 membrane=texture2D(tissue,vec2(u*.97,v*.31+.056*wave));
        col+=.065*white*membrane.b*(.42+rim)+.22*white*smoothstep(.76,.93,membrane.a)*u;
        #endif
        col+=vec3(.9,.97,1.)*smoothstep(.92,.999,u);
        float opacity=(.40+.21*rim+.31*flute+.47*edge+.19*veins+spot+.17*dotRing+.17*glint);
        gl_FragColor=vec4(col*.84,clamp(opacity,0.,1.)*tint.a*smoothstep(.07,.34,u));
        #include <colorspace_fragment>
      }`
    },4);
    return {g,obj};
  }
  cards(part,ground){
    const T=THREE,g=new T.InstancedBufferGeometry();
    const n=ground?9:1;
    const points=[],faces=[];
    for(let u=0;u<=n;u++)for(let v=0;v<=n;v++){
      const i=points.length/3,k=i+n+1;
      points.push(2*u/n-1,2*v/n-1,0);
      if(u<n&&v<n)faces.push(i,k,i+1,k,k+1,i+1);
    }
    g.setAttribute('position',new T.Float32BufferAttribute(points,3));g.setIndex(faces);
    const cap=ground?2400:4800;
    for(let key of (ground?['rect','rgba','grounding']:['rect','rgba']))g.setAttribute(key,this.attribute(new Float32Array(cap*(key==='grounding'?2:4)),key==='grounding'?2:4,true));
    const obj=part(g,{
      transparent:true,depthWrite:false,side:T.DoubleSide,forceSinglePass:true,
      blending:ground?T.NormalBlending:T.AdditiveBlending,
      uniforms:ground?{elevation:{value:this.terrain},coast:{value:256}}:{},
      vertexShader:`
      attribute vec4 rect,rgba;
      ${ground?`
      attribute vec2 grounding;varying vec2 wave;
      uniform sampler2D elevation;
      uniform float coast;
      float atGrid(vec2 p){
        vec2 extent=vec2(180.,117.);
        vec2 o=max(abs(p-extent*.5)-extent*.5,vec2(0.));
        vec2 q=extent-abs(mod(p,2.*extent)-extent);
        return texture2D(elevation,(q+.5)/(extent+1.)).r*255.-coast-.24*dot(o,o);
      }
      // Match the actual coastal triangles. A single tangent plane leaves
      // a sharp-edged hole in a shadow where the dune bends away from it.
      float sand(vec2 point){
        vec2 q=point*.1,corner=floor(q),d=fract(q);float dir=1.;
        if(d.x+d.y>1.){corner+=1.;d=1.-d;dir=-1.;}
        return max(0.,.87*(atGrid(corner)*(1.-d.x-d.y)+d.x*atGrid(corner+vec2(dir,0.))+d.y*atGrid(corner+vec2(0.,dir))));
      }`:''}
      varying vec2 point;
      varying vec4 tone;
      void main(){
        point=position.xy;tone=rgba;
        vec4 p=viewMatrix*vec4(rect.xyz,1.);
        ${ground?`
          wave=grounding;
          vec2 xz=rect.xz+rect.w*point;
          float y=wave.x>0.?rect.y:sand(xz)+(wave.x<0.?.046+rect.w*.01:.19+rect.w*.022);
          p=viewMatrix*vec4(xz.x,y,xz.y,1.);
        `:'p.xy+=rect.w*point;p.z+=.24*rect.w;'}
        gl_Position=projectionMatrix*p;
      }`,
      fragmentShader:`
      varying vec2 point;
      varying vec4 tone;
      ${ground?'varying vec2 wave;':''}
      void main(){
        float d=dot(point,point);
        if(d>1.)discard;
        vec3 ink=tone.rgb;
        float intensity=${ground?'pow(1.-d,2.6)':'max(0.,exp(-d*5.)*.35+exp(-d*21.)*.53+exp(-d*145.)*.56-.003)'};
        ${ground?`
        if(wave.x>0.){
          float s=sqrt(d),ang=atan(point.y,point.x);
          float radius=s+.015*sin(4.*ang+wave.x)+.007*sin(11.*ang-wave.x);
          float ring=abs(fract(3.6*radius-wave.x*.47)-.5);
          float wavefront=1.-smoothstep(.014,.044+min(.093,fwidth(radius)*3.),ring);
          float envelope=smoothstep(.19,.42,s)*(1.-smoothstep(.46,.98,s));
          float spec=.4+.5*cos(ang+wave.y)*cos(ang+wave.y)+.10*sin(23.*ang+wave.x);
          intensity=envelope*spec*(wavefront+.09);
        }else if(wave.x<0.){
          // One pressure print per loaded foot. The dark pad and three toe
          // impressions catch a sliver of light as the wet foot peels away.
          vec2 axis=vec2(cos(wave.y),sin(wave.y));
          vec2 q=vec2(dot(axis,point),abs(dot(vec2(-axis.y,axis.x),point)));
          float pad=length((q-vec2(.04,0.))*vec2(.82,1.))-.204;
          float middle=length(q-vec2(clamp(q.x,.09,.73),0.))-.082;
          vec2 ray=vec2(.55,.45);
          float outer=length(q-ray*clamp(dot(q,ray)/dot(ray,ray),.15,1.))-.078;
          float edge=min(pad,min(middle,outer));
          float aa=clamp(fwidth(edge),.024,.19);
          float rim=1.-smoothstep(.0,aa+.026,abs(edge-.012));
          ink+=vec3(.044,.123,.15)*(-wave.x)*rim*(.55+.45*point.y);
          intensity=1.-smoothstep(-aa,aa+.057,edge);
        }`:''}
        gl_FragColor=vec4(ink,intensity*tone.a);
        #include <colorspace_fragment>
      }`
    },ground?1:6);
    return {g,obj,n:0,cap};
  }
  stamp(batch,x,y,z,r,c,alpha,wave=0,yaw=0){
    if(alpha<=.005||batch.n>=batch.cap)return;
    const k=batch.n++*4,rect=batch.g.attributes.rect.array,tint=batch.g.attributes.rgba.array;
    rect[k]=x;rect[k+1]=y;rect[k+2]=z;rect[k+3]=r;
    tint[k]=c.r;tint[k+1]=c.g;tint[k+2]=c.b;tint[k+3]=alpha;
    if(batch===this.contacts){
      const ripple=batch.g.attributes.grounding.array;
      ripple[k/2]=wave;ripple[k/2+1]=yaw;
    }
  }
  stream(part){
    const T=THREE,g=new T.BufferGeometry(),count=70000;
    g.setAttribute('position',this.attribute(new Float32Array(count*3),3));
    g.setAttribute('normal',this.attribute(new Float32Array(count*3),3));
    g.setAttribute('dye',this.attribute(new Float32Array(count*4),4));
    g.setAttribute('edge',this.attribute(new Float32Array(count*4),4));
    g.setIndex(new T.BufferAttribute(new Uint32Array(count*6),1).setUsage(T.DynamicDrawUsage));
    const obj=part(g,{
      transparent:true,depthWrite:true,side:T.FrontSide,uniforms:this.light,
      vertexShader:`
       attribute vec4 dye;
       attribute vec4 edge;
       varying vec3 n,v;
       varying vec4 c;
       varying vec4 tube;
       void main(){
         n=normal;v=cameraPosition-position;c=dye;tube=edge;
         gl_Position=projectionMatrix*viewMatrix*vec4(position,1.);
       }`,
      fragmentShader:`
       varying vec3 n,v;
       varying vec4 c;
       varying vec4 tube;
       uniform vec3 sunRay;
       uniform float dayAmount;
       uniform sampler2D tissue;
       void main(){
         vec3 N=normalize(n),V=normalize(v),L=normalize(sunRay+vec3(.0,.22,.0));
         float rim=pow(max(0.,1.-abs(dot(N,V))),2.);
         float lit=.6+.4*dot(N,L);
         float spec=pow(max(0.,dot(reflect(-V,N),L)),21.);
         vec3 light=mix(c.rgb,vec3(.92,1.,1.),.29);
         vec3 iridescence=c.gbr*.20+c.rgb*.16;
         vec3 shell=mix(vec3(.003,.008,.018),c.rgb*c.rgb,.09+.31*lit*lit);
         float joint=smoothstep(.28,.83,tube.x);
         float fibre=smoothstep(.15,.76,tube.y);
         vec3 key=mix(vec3(.26,.59,1.),vec3(1.,.645,.367),dayAmount);
         vec3 col=shell*(.61+.39*lit)+light*(.31*rim+.44*joint)+
           iridescence*(.058+.74*rim+c.b*.06)+(.055*light+.14*c.rgb)*fibre;
         // Broader light under the skin, followed by a smaller surface glint.
         float m=tube.z;
         float fang=abs(dot(N,normalize(vec3(.39,.21,.65))));
         float band=abs(sin(45.*m+1.6*fang));
         float width=max(.018,fwidth(m)*14.);
         float bridge=(1.-smoothstep(.044,.044+width,band))*min(1.,.21/width);
         float detail=pow(.5+.5*cos(fang*24.-5.*m),8.);
         col+=tube.w*((.42*light+.18*c.gbr)*bridge*(.15+rim)+.23*c.rgb*detail);
         float scatter=(.31+.69*rim)*(.28+.72*lit)*(.43+.57*dayAmount);
         col+=key*(.47*spec*dayAmount+.34*scatter)+.091*c.rgb*lit;
         col+=vec3(.079,.17,.25)*max(.0,-N.y)*(.58+.42*rim);
         #ifndef SOFT_DEVICE
         vec4 skin=texture2D(tissue,vec2(m*.7+fang*.1,N.y*.3+N.z*.24));
         col+=tube.w*(.14*light*skin.b+.27*light*smoothstep(.73,.91,skin.a));
         #endif
         // Occlusion where a leg meets the bell, soft contact at the pad.
         float leg=step(.20,tube.w)*(1.-step(.54,tube.w));
         col*=mix(1.,(.66+.34*smoothstep(.03,.43,m))*(1.-.32*smoothstep(.72,1.,m)),leg);
         float transmitted=.87+.10*rim+.03*joint;
         gl_FragColor=vec4(col,c.a*transmitted);
         #include <colorspace_fragment>
       }`
    },2);
    return {obj,g,n:0,indices:0,cap:count};
  }
  // Local coordinates are measured in body radii, with the head along +x.
  // Parallel transport of each ring keeps the luminous seam continuous.
  branch(points,sides=6,cuticle=0){
    const {g,cap}=this.bones;
    if(this.bones.n+sides*points.length>cap)return;
    const {position,normal,dye,edge}=g.attributes;
    const A=position.array,N=normal.array,C=dye.array,E=edge.array,I=g.index.array;
    if(this.attached)for(const point of points){
      const u=point[0],v=point[1],w=point[2];
      point[0]-=this.lean*v;point[1]+=this.lean*u+this.roll*w;point[2]-=this.roll*v;
    }
    let k=this.bones.n,j=this.bones.indices;
    const {x,y,z,r,cs,sn,tint,opacity}=this;
    const spin=this.pool[sides]||(this.pool[sides]=Array.from({length:sides},(_,i)=>
      [Math.cos(i*2*Math.PI/sides),Math.sin(i*2*Math.PI/sides)]));
    let ux=0,uy=1,uz=0;
    for(let i=0;i<points.length;i++){
      const p=points[i],prev=points[i>0?i-1:i],next=points[i+1<points.length?i+1:i];
      let X=next[0]-prev[0],Y=next[1]-prev[1],Z=next[2]-prev[2];
      const il=1/(Math.sqrt(X*X+Y*Y+Z*Z)||1);
      X*=il;Y*=il;Z*=il;
      let vx=Y*uz-Z*uy,vy=Z*ux-X*uz,vz=X*uy-Y*ux;
      let d=Math.sqrt(vx*vx+vy*vy+vz*vz);
      if(d<1e-5){vx=1;vy=vz=0;d=1}
      vx/=d;vy/=d;vz/=d;
      ux=vy*Z-vz*Y;uy=vz*X-vx*Z;uz=vx*Y-vy*X;
      for(let l=0;l<sides;l++,k++){
        const a=spin[l][0],b=spin[l][1],w=p[3];
        const X=ux*a+vx*b,Y=uy*a+vy*b,Z=uz*a+vz*b;
        const u=p[0]+X*w,v=p[2]+Z*w;
        A[k*3]=x+r*(u*cs-v*sn);A[k*3+1]=y+r*(p[1]+Y*w);A[k*3+2]=z+r*(u*sn+v*cs);
        N[k*3]=X*cs-Z*sn;N[k*3+1]=Y;N[k*3+2]=Z*cs+X*sn;
        C[k*4]=tint.r;C[k*4+1]=tint.g;C[k*4+2]=tint.b;C[k*4+3]=opacity*(p[5]??(i===0?.18:1));
        E[k*4]=p[4];E[k*4+1]=l===0?.74:l===1?.062:0;
        E[k*4+2]=i/(points.length-1);E[k*4+3]=cuticle;
        if(i){
          const next=l===sides-1?k-sides+1:k+1;
          I[j++]=k-sides;I[j++]=next-sides;I[j++]=k;
          I[j++]=k;I[j++]=next-sides;I[j++]=next;
        }
      }
    }
    this.bones.n=k;this.bones.indices=j;
  }

  glow(u,v,w,s,alpha,oriented=false){
    if(this.attached&&!oriented){
      const oldV=v;
      v+=this.lean*u+this.roll*w;u-=this.lean*oldV;w-=this.roll*oldV;
    }
    this.stamp(this.halos,this.x+this.r*(u*this.cs-w*this.sn),this.y+v*this.r,
      this.z+this.r*(u*this.sn+w*this.cs),this.r*s,this.tint,alpha*this.opacity);
  }
  route(a){
    const count=Math.min(31,a.n[15]);
    this.trailX[0]=this.x;this.trailZ[0]=this.z;this.dist[0]=0;
    let k=0;
    for(let j=1;j<=count;j++){
      const idx=72+2*((a.n[15]-j)&31),x=a.f[idx],z=a.f[idx+1];
      const d=Math.hypot(x-this.trailX[k],z-this.trailZ[k]);
      if(d<.005)continue;
      const dist=this.dist[k]+d;
      this.trailX[++k]=x;this.trailZ[k]=z;this.dist[k]=dist;
      if(dist>this.r*1.75)break;
    }
    this.routeEnd=k;
    this.travelSide=k?this.bearing(0,1,this.x,this.z):0;
  }
  // Sample a fixed distance behind touchdown. All samples are from the
  // pre-contact path, so a later turn cannot drag a supporting leg sideways.
  bearing(distance,i,u,v){
    const {cs,sn,routeEnd}=this;
    const back=Math.min(this.dist[routeEnd],distance+.20*this.r);
    while(i<routeEnd&&this.dist[i]<back)i++;
    const k=(back-this.dist[i-1])/(this.dist[i]-this.dist[i-1]);
    const dx=u-this.trailX[i-1]-k*(this.trailX[i]-this.trailX[i-1]);
    const dz=v-this.trailZ[i-1]-k*(this.trailZ[i]-this.trailZ[i-1]);
    const inv=1/(Math.hypot(dx,dz)||1);
    return Math.max(-.36,Math.min(.36,(dz*cs-dx*sn)*inv));
  }
  // Solve for the footprint from the historical body position at touchdown,
  // compensating for turns and forward movement. A recovering foot curves
  // towards its next landing while its opposite number supports the shell.
  foot(phase,fore,lat,stride){
    const {cs,sn,x,z,r,routeEnd}=this;
    const distance=phase*stride*r;
    const startX=fore+.3*stride,endX=startX+stride*(1-phase);
    let footX=startX-stride*phase,footZ=lat;
    if(routeEnd&&distance<=this.dist[routeEnd]){
      let i=1;while(i<routeEnd&&this.dist[i]<distance)i++;
      const k=(distance-this.dist[i-1])/(this.dist[i]-this.dist[i-1]);
      let u=this.trailX[i-1]+k*(this.trailX[i]-this.trailX[i-1]);
      let v=this.trailZ[i-1]+k*(this.trailZ[i]-this.trailZ[i-1]);
      // Limit the joint excursion if the animal pivots or collides.
      const shift=this.bearing(distance,i,u,v);
      const ca=Math.sqrt(1-shift*shift);
      const plantedX=((u-x)*cs+(v-z)*sn)/r+startX*ca-lat*shift;
      const plantedZ=((v-z)*cs-(u-x)*sn)/r+startX*shift+lat*ca;
      const d=Math.hypot(plantedX-footX,plantedZ-footZ);
      const t=Math.min(1,.48/(d+.001));
      footX+=(plantedX-footX)*t;footZ+=(plantedZ-footZ)*t;
    }
    // Leave the print at the support position while this toe is in flight.
    if(phase<=.675)return [footX,footZ,0,footX,footZ];
    const step=(phase-.675)/.325;
    const mix=step*step*(3-2*step);
    const rise=Math.sin(Math.PI*step)**2;
    const turn=this.travelSide,ca=Math.sqrt(1-turn*turn);
    const dx=endX*(ca-1)-lat*turn,dz=endX*turn+lat*(ca-1);
    const limit=Math.min(1,.48/(Math.hypot(dx,dz)+.001));
    return [footX+(endX+dx*limit-footX)*mix,footZ+(lat+dz*limit-footZ)*mix+.07*rise*lat,rise,footX,footZ];
  }
  ramp(value,start,end){
    const k=Math.max(0,Math.min(1,(value-start)/(end-start)));
    return k*k*(3-2*k);
  }
  legs(a,t,cycle,level,heightAt){
    const {r,x,z,cs,sn,y,ground:b,opacity}=this;
    const pairs=Math.max(2,Math.min(4,a.pairs||3)),footing=a.g[5],size=a.g[2];
    const reach=.705+.086*footing+.063*size;
    if(b>.001)this.route(a);
    const high=level===2;
    for(let i=0;i<pairs;i++)for(let j=0;j<2;j++){
      const side=j?1:-1;
      const sidePhase=cycle+.5*j+.46*i+.087;
      const phase=sidePhase-Math.floor(sidePhase);
      const pos=1-2*i/(pairs-1);
      const shift=-.08-.075*b;
      const rootX=pos*(.49+.105*a.g[0]),rootZ=side*(.53+.07*(1-pos*pos));
      const hipX=rootX-this.lean*shift,hipZ=rootZ-this.roll*shift;
      const hipY=shift+this.lean*rootX+this.roll*rootZ;
      const wav=Math.sin(3.6*t-i*1.35+side*.57);
      let toeX=hipX-.96-.26*a.g[0]+.21*wav,toeZ=hipZ+side*(.39+.09*wav),toeY=.06+.12*wav;
      let footX=0,footY=0,footZ=0,raise=0,reachOut=0,plant=0;
      if(b>.001){
        // Unfurl from head to tail. The sole reaches the surface before the
        // bell lifts. A single lerp for both would pull every foot into the air.
        // The front pair reaches the waterline together. The rear pairs
        // still stagger. This avoids a gap when the leading leg lifts at
        // the exact instant its opposite foot should take the load.
        const spread=this.stance-(.064+.0095*j)*(1-pos);
        reachOut=this.ramp(spread,.067,.407);
        plant=this.ramp(spread,.20,.447);
        const p=this.foot(phase,(.795+.24*a.g[0])*pos,side*(reach-.078*Math.abs(pos)),1.12);
        raise=p[2];
        toeX+=reachOut*(p[0]-toeX);
        toeZ+=reachOut*(p[1]-toeZ)+side*.21*Math.sin(Math.PI*reachOut);
        footX=x+r*(cs*toeX-sn*toeZ);footZ=z+r*(sn*toeX+cs*toeZ);
        footY=heightAt(footX,footZ);
        const surface=(footY-y)/r;
        toeY=Math.max(surface+.062,toeY+plant*(surface+(.145+.061*footing)*raise+.062-toeY));
        if(level&&plant>.01){
          const contact=plant*plant;
          this.stamp(this.contacts,footX+cs*.056*r,footY+.028*r,footZ+sn*.056*r,
            r*(.252+.14*raise),this.black,(.83-.68*raise)*contact*opacity);
          if(high&&footY<=.1&&phase<.58)this.stamp(this.contacts,footX,.065,footZ,
            r*(.19+.54*phase),this.tint,.61*(1-phase/.58)*contact*opacity,1.4+phase*2,side*1.57);
          if(high&&a.id===this.focusId&&plant>.90){
            // Publish the actual loaded sole to the sound director, including
            // its world position. Prefer a dry supporting toe over a wading one.
            if(a.onLand&&plant===1&&phase<=.675&&(!this.plant||this.plant.y<=.1&&footY>.1))
              this.plant={id:a.id,leg:i*2+j,x:footX,y:footY,z:footZ,side,phase,wet:footY<3.8||this.stance<.98};
            const px=x+r*(cs*p[3]-sn*p[4]),pz=z+r*(sn*p[3]+cs*p[4]);
            const py=phase<=.675?footY:heightAt(px,pz);
            if(py>.06){
              const wet=1-this.ramp(py,.4,7.8)*this.ramp(this.stance,.62,1.);
              const load=this.ramp(plant,.90,1)*(1-this.ramp(phase,.69,.995));
              this.stamp(this.contacts,px,py,pz,.244*r,this.black,(.51+.21*wet)*load*opacity,-.1-.9*wet,Math.atan2(sn,cs));
            }
          }
        }
      }
      // A flexible, tapered limb folds into a broad three-lobed contact pad.
      const dx=toeX-hipX,dy=toeY-hipY,dz=toeZ-hipZ;
      const flexion=.55*reachOut+.45*b;

      const kneeX=hipX+dx*.415-.143*pos*flexion,kneeZ=hipZ+dz*.45+side*(.21+.06*wav)*(1.-.51*flexion);
      const kneeY=hipY+.46*dy+.094*flexion;
      const w=(.123+.037*size+.031*footing)*(1-.046*(pairs-2))*(.36+.64*flexion);
      if(!level){
        this.branch([[hipX,hipY,hipZ,w*1.45,.06],[kneeX,kneeY,kneeZ,w*1.18,.42],[toeX,toeY,toeZ,w*.49,.4]],4);
        continue;
      }
      const make=(a,b,c,r,g)=>[a,b,c,r,g];
      const bone=(a,b,t,width,glow,sweep=0)=>
        make(a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t+sweep,a[2]+(b[2]-a[2])*t,width*w,glow);

      const hip=make(hipX,hipY,hipZ,w*.82,.13),knee=make(kneeX,kneeY,kneeZ,w*.93,.23),toe=make(toeX,toeY,toeZ,w*.48,.14);
      const ankle=bone(knee,toe,.69,.58,.098,.008);
      // Lift the shoulder inside the living tissue. The root widens under
      // load so the leg seems to grow out of the body as the bell rises.
      const shoulder=make(hipX*.93,hipY+.027+.131*flexion,hipZ*(1.-.29*flexion),w*.49,.10);
      const mid=bone(hip,knee,.62,1.16,.13,.018);
      const post=bone(knee,toe,.31,.78,.11);
      const bend=(f,r)=>bone(bone(mid,knee,f,0,0),bone(knee,post,f,0,0),f,r,.13);
      this.branch([shoulder,hip,bone(hip,knee,.27,1.24,.12),mid,bend(.25,1.015),bend(.5,.93),bend(.75,.84),post,
        ankle,bone(ankle,toe,.63,.59,.11),toe,make(toeX+.042,toeY-.036,toeZ,.003,.17)],high?13:6,.26);
      if(reachOut>.08){
        // The pads rotate outward progressively from forefeet to hindfeet.
        // Sample the terrain again under each lobe, including its heel, so
        // steep terrain cannot slice the entire pad in half.
        const fan=side*(.18+.31*(1.-pos))*reachOut;
        const forward=Math.cos(fan),outward=Math.sin(fan);
        const load=1.-raise*.66;
        for(let digit=-1;digit<=1;digit++){
          const spread=digit*(.079+.028*load)*reachOut;
          const length=reachOut*(.256-.044*Math.abs(digit));
          const dot=(fraction,base,width,glow)=>{
            const along=fraction*length,lateral=fraction*spread;
            const u=forward*along-outward*lateral,v=outward*along+forward*lateral;
            const sx=footX+r*(cs*u-sn*v),sz=footZ+r*(sn*u+cs*v);
            const slope=plant*(heightAt(sx,sz)-footY)/r;
            const curl=.079*fraction*raise*raise;
            return make(toeX+u,toeY+base+slope+curl,toeZ+v,width,glow);
          };
          this.branch([make(toeX-.031,toeY+.025,toeZ,.058,.10),dot(.22,.022,.082,.05),
             dot(.63,.006,.069,.18),dot(.88,-.004,.053,.23),dot(1.,-.017,.008,.28)],high?9:5,.48);
        }
      }
    }
  }
  fins(a,t,level){
    const {ground:b}=this;
    const width=a.g[1],speed=a.g[0],mimic=a.g[4],land=a.g[5];
    const fore=.87+.39*speed,pulse=Math.cos(t*2.3);
    // Paired sensory stems and freely bending filaments. Tip size and span
    // vary with the sensory genome. The vanes stream aft when submerged.
    for(const side of [-1,1]){
      const count=level===2?14:level?6:3;
      const fil=[];
      for(let i=0;i<=count;i++){
        const k=i/count;
        const u=.79*fore+(.54+.42*width)*k-.07*k*k;
        const v=.25+k*(.45+.43*land+.15*Math.sin(t*2.13+side*.55-k*1.4))+.13*Math.sin(k*Math.PI);
        const z=side*(.17+k*(.4+.18*width)+.18*Math.sin(t+k*2+.43)*k);
        const w=i===count&&level<2?.003:i===count-1&&level<2?.046+.026*width:.031-.018*k;
        fil.push([u,v,z,w*(i?1:.23),i>=count-1?1.5:.16,i===0?.03:i===1?.46:1]);
      }
      if(level===2){
        const last=fil[count],prev=fil[count-1];
        const distance=Math.hypot(last[0]-prev[0],last[1]-prev[1],last[2]-prev[2]);
        const size=.044+.021*width;
        for(let i=1;i<=7;i++){
          const phi=Math.PI*i/7,k=size*(1-Math.cos(phi))/distance;
          fil.push([last[0]+(last[0]-prev[0])*k,last[1]+(last[1]-prev[1])*k,last[2]+(last[2]-prev[2])*k,size*Math.sin(phi),.75+.5*Math.sin(phi)]);
        }
      }
      for(const part of fil){
          const sideCut=part[0]-.86*fore;
          part[0]-=b*(.047+.82*sideCut);part[1]-=b*(.25+.36*part[1]);part[2]*=1+.53*b;
          part[3]*=1.-b*.42;
        }
        this.branch(fil,level===2?8:4,.78);
      const tip=fil[level===2?count+3:count-1];this.glow(tip[0],tip[1],tip[2],.3+.06*width,1.18*(1.-.86*b),true);
      const tail=[];
      for(let i=0;i<=count+2;i++){
        let k=i/(count+2);
        let p=2.5*t-k*5.4+side*.38;
        const u=-.59*fore-(1.25+1.22*speed)*k*(1-.45*b);
        const v=.14+Math.sin(p+.65)*.12*k+.19*k*b;
        const z=side*(.18+.29*k+Math.sin(p)*.18*k);
        tail.push([u,v,z,(i?1:.16)*(.066+.067*mimic)*(1-k)**1.6+.003,.18+.3*k,i===0?.05:i===1?.44:1]);
      }
      this.branch(tail,level===2?6:4);
      if(level&&b<.8){
        // The outer cilia have a common rooted base and an individual wave.
        let lobes=2+Math.floor(3*width);
        for(let i=0;i<lobes;i++){
          let k=i/(lobes-1),d=t*1.45-1.8*i+side;
          const U=(.30-1.02*k)*fore,Z=(.45+.27*Math.sin(k*Math.PI))*(1.13-.42*speed);
          const l=.17+.26*mimic+.13*Math.cos(d);
          const tipZ=Z+.20+.13*k;
          const tipY=.25+l+.09*Math.cos(1.5*d);
          const spines=[];
          const len=level===2?7:3;
          for(let j=0;j<=len;j++){
            const fraction=j/len;
            spines.push([U-(.38-.12*Math.sin(d))*fraction*fraction,
              .21+(tipY-.21)*Math.sin(1.46*fraction),
              side*(Z+(tipZ-Z)*fraction),.032-.026*fraction,
              .12+.52*fraction,fraction<.36?fraction*2.36:.89]);
          }
          this.branch(spines,level===2?5:3);
          if(level===2)this.glow(U-.38+.12*Math.sin(d),tipY,side*tipZ,.11,.62);
        }
        
      }
    }
    // The brightest organ lies inside the bell. Satellite chambers drift in
    // epicycles rather than moving rigidly with the skin.
    const count=1+Math.floor(3.95*a.g[3]);
    this.glow(.13,.13,0,1.11+.07*pulse,level===2?.31:.58);
    this.glow(.13,.13,0,.36+.05*pulse,level===2?.44:1.12);
    for(let i=1;i<count;i++){
      const phi=i*2*Math.PI/count+t*.47;
      this.glow(.19+.44*Math.cos(phi),.19+.15*Math.cos(phi+.6),.37*Math.sin(phi),.30+.12*Math.sin(phi),.98);
    }
  }
  update(w,fraction,focusId,heightAt,camera,highlight=-1,pose){
    const T=THREE;
    this.focusId=focusId;this.plant=null;
    const now=(w.tick+fraction)/16;
    this.black=this.black||new T.Color(0x020611);
    this.heightAt=heightAt;
    if(w.topo&&this.terrainSeed!==w.seed){
      this.terrainSeed=w.seed;
      this.terrain.image.data.set(w.topo);this.terrain.needsUpdate=true;
    }
    this.contacts.obj.material.uniforms.coast.value=pose?.level??w.api?.level?.()??256;
    camera.updateWorldMatrix(true,false);
    this.product.multiplyMatrices(camera.projectionMatrix,camera.matrixWorldInverse);
    this.frustum.setFromProjectionMatrix(this.product);
    this.large.n=this.small.n=this.contacts.n=this.halos.n=this.bones.n=this.bones.indices=0;
    const length=Math.abs(camera.projectionMatrix.elements[5])*360;
    for(const a of w.life){
      const subject=pose?.id===a.id?pose:null;
      const age=(w.tick-a.n[4]+fraction)/16;
      const r=this.r=subject?.r??(11.25+13.5*a.g[2])*(.65+.35*Math.min(1,age/(23+13*a.g[2])));
      const x=this.x=subject?.x??a.x+a.f[18]*fraction/16,z=this.z=subject?.z??a.y+a.f[19]*fraction/16;
      const floor=heightAt(x,z);
      this.sphere.center.set(x,floor+.65*r,z);this.sphere.radius=4*r;
      if(!this.frustum.intersectsSphere(this.sphere))continue;
      const estimate=length*r/(camera.isPerspectiveCamera?Math.max(1,camera.position.distanceTo(this.sphere.center)):1);
      const level=a.id===focusId||estimate>31?2:estimate>11?1:0;
      const t=(now*(1.22+.9*a.g[3])+a.id*13.863)%(2*Math.PI*1000);
      const speed=Math.hypot(a.f[18],a.f[19]);
      const cycle=subject?.walkCycle??(a.walkCycle||0)+(a.onLand?fraction*speed/(16*1.12*r):0);
      const theta=subject?.theta??a.f[21]+.085*(a.motor?.[0]||0)*fraction;
      const cs=this.cs=Math.cos(theta),sn=this.sn=Math.sin(theta);
      // Match the two stance rates in tides.h in between 16 Hz snapshots.
      const amount=this.stance=Math.max(0,Math.min(1,subject?.groundBlend??(a.groundBlend??(a.onLand?1:0))+fraction*(a.onLand?.085:-.105)));
      const b=this.ground=amount*amount*(3-2*amount);
      const load=Math.cos((cycle-.032)*4*Math.PI);
      const sway=Math.sin((cycle+.07)*2*Math.PI);
      const lift=.19+.17*a.g[5];
      const rise=.19*b+.81*this.ramp(amount,.36,.91);
      const gather=this.ramp(amount,.25,.46)*(1-this.ramp(amount,.46,.74));
      const y=this.y=floor+r*((.32+.07*Math.sin(t*2.))*(1-rise)+rise*(.72+lift*.52-.052*load)-.085*gather);
      const opacity=this.opacity=highlight<0||a.clan===highlight||a.id===focusId?1:.18;
      const h=((TINT[a.clan]??180)+a.f[24]*.75+360)%360;
      this.tint.setHSL(h/360,.94,.59,T.SRGBColorSpace);
      this.tint.r=Math.max(.015,this.tint.r);this.tint.g=Math.max(.015,this.tint.g);this.tint.b=Math.max(.015,this.tint.b);
      const batch=level===2?this.large:this.small;
      const n=batch.n++,attr=batch.g.attributes;
      let lean=0,roll=.06*Math.cos(t*1.51);
      if(b>.04){
        const step=r*.56;
        lean=b*Math.max(-.4,Math.min(.4,(heightAt(x+cs*step,z+sn*step)-heightAt(x-cs*step,z-sn*step))/(2*step)));
        lean-=rise*.045*load+.067*gather;
        roll=roll*(1-.81*b)+rise*.055*sway+b*Math.max(-.32,Math.min(.32,(heightAt(x-sn*step,z+cs*step)-heightAt(x+sn*step,z-cs*step))/(2*step)));
      }
      attr.origin.setXYZW(n,x,y,z,r);
      attr.pose.setXYZW(n,cs,sn,lean,roll);
      attr.genes.setXYZW(n,a.g[0],a.g[1],a.g[2],a.g[4]);
      attr.state.setXYZW(n,b,t,Math.max(.1,Math.min(1,a.f[20]/104)),a.f[23]);
      attr.emissionBand.setX(n,a.calls?.[3]||0);
      attr.dye.setXYZW(n,this.tint.r,this.tint.g,this.tint.b,opacity);
      // Only the close view needs to resolve a glance. Blend nearby movement
      // in the forward field with actual steering. This visual cue never
      // gives an animal a new sensory input or changes its next decision.
      let look=.139*(a.motor?.[0]||0),up=-.024+.029*Math.sin(t*.69);
      if(level===2){
        const sight=132+165*a.g[1];
        let weight=0,lateral=0,vertical=0;
        for(let j=0;j<w.count;j++){
          const other=w.slots[j];if(other.id===a.id)continue;
          const dx=other.x-x,dz=other.y-z,dist=Math.hypot(dx,dz);
          if(dist>=sight||dist<.01)continue;
          const facing=(dx*cs+dz*sn)/dist;
          const strength=this.ramp(facing,-.13,.63)*(1-dist/sight)**2;
          lateral+=strength*(dz*cs-dx*sn)/dist;
          vertical+=strength*Math.tanh((heightAt(other.x,other.y)-floor)/dist);
          weight+=strength;
        }
        look+=.23*lateral/(weight+.26);
        up+=.176*vertical/(weight+.26)-.102*this.ramp(amount,.12,.4)*(1-this.ramp(amount,.47,.86));
      }
      const cycleTime=3.12+2.6*a.g[4],span=(now+a.id*1.673)%cycleTime;
      const open=this.ramp(Math.abs(span-.084),.012,.092+.035*a.g[2]);
      attr.expression.setXYZW(n,look,up,open,1-this.ramp(age,0,22));
      this.stamp(this.contacts,x,floor+.028*r,z,r*(1.65-.16*b),this.black,(.38+.39*b)*opacity);
      if(level>0&&b>.6){
        this.stamp(this.contacts,x+.38*r,floor+.025*r,z+.22*r,1.54*r,this.black,.225*opacity);
        this.stamp(this.contacts,x-.41*r,floor+.035*r,z+.18*r,1.07*r,this.tint,.124*opacity);
      }
      if(b<1&&level>0)this.stamp(this.contacts,x-.43*r*cs,.095,z-.43*r*sn,
        r*(2.32+.18*a.g[0]),this.tint,(1.-b)*.48*opacity,1.+now*1.97+a.id,theta);
      this.glow(0,.04,0,2.86,.121+.11*a.f[23]);
      this.lean=lean;this.roll=roll;
      this.legs(a,t,cycle,level,heightAt);this.attached=true;
      this.fins(a,t,level);this.attached=false;
    }
    for(const b of [this.large,this.small,this.contacts,this.halos]){
      b.obj.visible=b.n>0;b.g.instanceCount=b.n;
      if(b.n)for(const key in b.g.attributes)if(key!=='position')this.upload(b.g,key,b.n);
    }
    this.plume.obj.visible=this.large.n>0;
    this.plume.g.instanceCount=this.large.n;
    const s=this.bones;s.obj.visible=s.n>0;
    if(s.n){
      for(const key in s.g.attributes)this.upload(s.g,key,s.n);
      s.g.index.clearUpdateRanges();s.g.index.addUpdateRange(0,s.indices);s.g.index.needsUpdate=true;
      s.g.setDrawRange(0,s.indices);
    }
  }
  dispose(){
    this.light.tissue.value.dispose();
    this.terrain.dispose();
    for(const obj of this.root.children){
      obj.geometry.dispose();obj.material.dispose();
    }
    this.root.removeFromParent();
  }
}
