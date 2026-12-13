// Three spatial scales for optical diffusion, supported by a high-headroom
// scene buffer where available. Only the final image is graded. Panel text
// and picking coordinates stay in full-resolution screen space.
class CoastLens {
  constructor(){
    const T=THREE;
    const target=(width,height)=>new T.WebGLRenderTarget(width,height,{depthBuffer:false,minFilter:T.LinearFilter,magFilter:T.LinearFilter});
    this.sharp=new T.WebGLRenderTarget(4,4,{
      depthTexture:new T.DepthTexture(4,4,T.UnsignedIntType),depthBuffer:true,samples:4
    });
    this.near=target(2,2);this.far=target(1,1);this.halo=target(1,1);
    this.room=new T.Scene();this.view=new T.OrthographicCamera(-1,1,1,-1,0,1);
    const uniforms=this.uniforms={original:{value:this.sharp.texture},depth:{value:this.sharp.depthTexture},
      blurA:{value:this.near.texture},blurB:{value:this.far.texture},blurC:{value:this.halo.texture},inputMap:{value:null},pixel:{value:new T.Vector2()},
      focal:{value:new T.Vector4()},aperture:{value:0},warmth:{value:1},nearFar:{value:new T.Vector2()}};
    const vertexShader=`varying vec2 tex;void main(){tex=uv;gl_Position=vec4(position.xy,0.,1.);}`;
    const material=fragmentShader=>new T.ShaderMaterial({uniforms,vertexShader,fragmentShader,depthTest:false,depthWrite:false});
    this.diffuse=material(`
      varying vec2 tex; uniform vec2 pixel;uniform sampler2D inputMap;
      void main(){
        vec4 sum=vec4(0.);
        // Nine bilinear taps in the previous level. The alpha channel stores
        // a soft brightness mask so tiny highlights survive the reduction.
        for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){
          float w=(i==0?2.:1.)*(j==0?2.:1.);
          vec3 c=clamp(texture2D(inputMap,tex+vec2(float(i),float(j))*pixel).rgb,0.,2.8);
          float lum=max(dot(c,vec3(.25,.6,.15)),max(c.r,c.b)*.79);
          sum+=vec4(c*c,smoothstep(.54,.96,lum))*w;
        }
        gl_FragColor=vec4(sqrt(sum.rgb/16.),sum.a*.0625);
      }`);
    this.grade=material(`
      varying vec2 tex;
      uniform sampler2D original,depth,blurA,blurB,blurC;
      uniform vec2 pixel,nearFar;
      uniform vec4 focal;
      uniform float aperture,warmth;
      void main(){
        vec4 a=texture2D(blurA,tex),b=texture2D(blurB,tex);
        vec3 src=clamp(texture2D(original,tex).rgb,0.,3.2);
        vec3 col=src;
        if(aperture>.001){
          float z=texture2D(depth,tex).x;
          float dz=nearFar.x*nearFar.y/(nearFar.y-z*(nearFar.y-nearFar.x));
          float coc=clamp(abs(1.-focal.z/dz)*1.32-.12,0.,1.);
          // Keep the optical centre crisp at the silhouette, including the
          // projected subject in focus along with the ground it is standing on.
          float r=length((tex-focal.xy)/pixel)*pixel.y/max(focal.w,.001);
          float coat=.63+.37*smoothstep(.68,2.25,r);
          coc*=aperture*coat;
          col=mix(src,a.rgb,smoothstep(.04,.56,coc));
          // In-focus surfaces never gather background colour. In far
          // defocus, a disk of prefiltered light preserves bright points.
          if(coc>.28){
            float sz=coc*min(13.,.0068/pixel.y);
            vec3 sum=b.rgb*b.rgb;
            float mass=1.;
            vec2 v=vec2(.94,.34);
            for(int i=0;i<8;i++){
              vec2 uv=tex+v*pixel*sz;
              vec3 tap=texture2D(blurB,uv).rgb;
              float zt=texture2D(depth,uv).r;
              float dt=nearFar.x*nearFar.y/(nearFar.y-zt*(nearFar.y-nearFar.x));
              float pass=dz>focal.z?smoothstep(1.02,1.26,dt/focal.z):1.;
              float amount=pass*(1.+.53*dot(tap,tap));
              sum+=amount*tap*tap;mass+=amount;
              v=mat2(.7071068,.7071068,-.7071068,.7071068)*v;
            }
            col=mix(col,sqrt(sum/mass),smoothstep(.28,.87,coc));
          }
        }
        vec4 veil=texture2D(blurC,tex);
        // Work in approximate linear light for the scattering step. The
        // custom materials entering this pass are display-encoded.
        vec3 energy=col*col;
        vec3 spread=.096*a.a*a.rgb*a.rgb+.19*b.a*b.rgb*b.rgb
          +.22*veil.a*veil.rgb*veil.rgb*vec3(1.05,.91,.86);
        energy+=spread*(1.-.75*clamp(energy,0.,1.));
        // Compress just the brightest lobe with one shared scale for
        // all channels so saturated iris and fin colours retain their hue.
        float peak=max(energy.r,max(energy.g,energy.b));
        if(peak>.68){
          float shoulder=1.-.1024/(peak-.36);
          energy*=shoulder/peak;
          energy=mix(energy,vec3(shoulder),.33*smoothstep(.96,2.9,peak));
        }
        col=sqrt(max(energy,vec3(0.)));
        vec2 p=tex-.5;
        float edge=smoothstep(.09,.65,dot(p,p));
        float l=dot(col,vec3(.23,.62,.15));
        vec3 deep=mix(vec3(.005,.018,.056),vec3(.012,.026,.051),warmth);
        vec3 tone=col*col*(3.-2.*col);
        col=mix(col,tone,.35);
        col=mix(vec3(dot(col,vec3(.23,.62,.15))),col,.965);
        col+=deep*(1.-l)*(1.-l)+vec3(.027,.004,-.017)*warmth*smoothstep(.31,1.,l);
        col*=1.-.393*edge;
        // Static sub-code-value dithering keeps the dusk gradients smooth.
        col+=(fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))))-.5)*.0052;
        gl_FragColor=vec4(col,1.);
      }`);
    this.quad=new T.Mesh(new T.PlaneGeometry(2,2),this.diffuse);
    this.quad.frustumCulled=false;this.room.add(this.quad);
  }
  paint(s,sc,focus,frac,tm,roving){
    const g=s.renderer,cam=s.camera,u=this.uniforms;
    const {width:w,height:h}=g.domElement;
    if(this.highSupported===undefined){
      const gl=g.getContext();
      this.highSupported=!!gl.getExtension('EXT_color_buffer_float')&&
        gl.getInternalformatParameter(gl.RENDERBUFFER,gl.RGBA16F,gl.SAMPLES).includes(4);
    }
    // Avoid four multisampled 64-bit targets at 4K on smaller GPUs.
    const type=this.highSupported&&w*h<=4000000?THREE.HalfFloatType:THREE.UnsignedByteType;
    if(this.sharp.texture.type!==type){this.sharp.dispose();this.sharp.texture.type=type}
    this.sharp.setSize(w,h);this.near.setSize(Math.ceil(w*.5),Math.ceil(h*.5));this.far.setSize(Math.ceil(w*.165),Math.ceil(h*.165));
    this.halo.setSize(Math.ceil(w*.056),Math.ceil(h*.056));
    g.setRenderTarget(this.sharp);
    g.render(s.stage,cam);
    this.quad.material=this.diffuse;
    u.inputMap.value=this.sharp.texture;
    u.pixel.value.set(1.52/w,1.52/h);
    g.setRenderTarget(this.near);g.render(this.room,this.view);
    u.pixel.value.set(4.21/w,4.21/h);u.inputMap.value=this.near.texture;
    g.setRenderTarget(this.far);g.render(this.room,this.view);
    u.pixel.value.set(11.7/w,11.7/h);u.inputMap.value=this.far.texture;
    g.setRenderTarget(this.halo);g.render(this.room,this.view);
    g.setRenderTarget(null);
    u.pixel.value.set(1/w,1/h);u.warmth.value=s.uniforms.dawn.value;
    u.aperture.value=0;
    if(focus&&(sc.follow||roving)){
      const r=bodyRadius(focus,tm),x=focus.x+focus.f[18]*frac/HZ,z=focus.y+focus.f[19]*frac/HZ;
      const p=s.vec.set(x,s.heightAt(x,z)+r*(.32+.67*focus.groundBlend),z).applyMatrix4(cam.matrixWorldInverse);
      const dist=-p.z; p.applyMatrix4(cam.projectionMatrix);
      const height=r*cam.projectionMatrix.elements[5]/(2*Math.max(1.,dist));
      u.focal.value.set(.5+.5*p.x,.5+.5*p.y,dist,height);
      u.nearFar.value.set(cam.near,cam.far);
      u.aperture.value=.89*ease(height,.042,.148);
    }
    this.quad.material=this.grade;g.render(this.room,this.view);
  }
}
