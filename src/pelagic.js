// The overhead camera looks into a column of moving seawater. Read only.
// Share the shore renderer and the elevation texture. A loss of GL, the
// software path, or a scientific overlay immediately falls back to Canvas.
class PelagicLight {
  constructor(sc){
    const T=THREE,shore=sc.shore;
    this.room=new T.Scene();this.camera=new T.OrthographicCamera(-1,1,1,-1,0,1);
    const u=this.u={bed:{value:shore.map},mist:{value:null},folds:{value:null},view:{value:new T.Vector4()},
      sea:{value:256},tm:{value:0},axis:{value:0},};
    const mat=new T.ShaderMaterial({uniforms:u,depthTest:false,depthWrite:false,
      vertexShader:`varying vec2 xy;
        void main(){xy=vec2(uv.x,1.-uv.y);gl_Position=vec4(position.xy,0.,1.);}`,
      fragmentShader:`
      varying vec2 xy;
      uniform sampler2D bed,mist,folds;uniform vec4 view;
      uniform float sea,tm,axis;
      float shoal(vec2 p){
        vec2 ext=vec2(1800.,1170.);
        vec2 q=ext-abs(mod(p,2.*ext)-ext);
        return texture2D(bed,(q+5.)/vec2(1810.,1180.)).r;
      }
      float slice(vec2 p){return texture2D(folds,p).a;}
      void main(){
        vec2 p=view.xy+xy*view.zw;
        float t=tm*.049;
        // Warped refraction, from gravity waves to short, wind-driven ripples.
        vec2 flow=vec2(sin(.023*p.y+.98*t)+.46*cos(p.x*.008-2.43*t),
          cos(.019*p.x-.54*t)+.41*sin(p.y*.012+t*1.2));
        vec2 q=p+.58*flow;
        vec2 g=(q*.00027+.39*xy+.05)+vec2(.022*cos(.39*t),.017*sin(.27*t));
        vec3 bio=texture2D(mist,g).rgb;
        vec2 v=vec2(.013,-.021)*t;
        vec2 a=mat2(.84,.54,-.54,.84)*q*.00112+.014*flow;
        float thin=slice(a+v),broad=slice(q*.00076+vec2(-v.y,v.x)-flow*.009);
        vec2 b=q*.00321+flow*.012;
        float fine=slice(b-.53*v);
        float h=shoal(q),d=max(0.,sea-255.*h);
        vec2 tilt=vec2(shoal(q-vec2(14,0))-shoal(q+vec2(14,0)),
                       shoal(q-vec2(0,14))-shoal(q+vec2(0,14)));
        vec3 n=normalize(vec3(tilt*4.9,1.));
        float slope=dot(n,normalize(vec3(-.46,-.63,.51)));
        float shelf=exp(-.012*d);
        float gravel=texture2D(mist,fract(q*.0015+.05*flow)).g;
        float reef=.18+.65*smoothstep(.02,.83,slope)+gravel;
        float radiance=thin*(.16+1.17*broad)+broad*.19+.14*fine;
        // Use separate falloff lengths for light from the bottom and for
        // scattering along the view ray. Ridge lines appear before lowlands.
        vec3 through=exp(-vec3(.027,.011,.009)*d);
        vec3 pigment=mix(vec3(.025,.11,.235),vec3(.075,.39,.39),smoothstep(.47,.84,h));
        vec3 bottom=pigment*through*reef*(.74+.51*radiance);
        vec3 col=vec3(.003,.013,.046)+bio*vec3(.6,.57,.49)+bottom;
        col+=vec3(.012,.084,.124)*radiance*(.38+1.05*shelf);
        // A moving fan of light. Sample the same surface along diverging
        // rays rather than scrolling luminous stripes over the screen.
        float x=(xy.x-axis+.00012*(p.x-900.))/(.6+xy.y);
        float da=.047*t+.0016*flow.x;
        float shafts=.69*slice(vec2(.68*x+da,.13+.19*da))
                     +.23*slice(vec2(1.58*x-.54*da,.4+.27*da))
                     +.08*slice(vec2(5.51*x+.7*da,.65-.13*da));
        float beam=exp(-x*x*2.4-2.9*xy.y);
        col+=vec3(.042,.235,.293)*beam*(.35+1.89*shafts)*(.54+bio.b*1.65);
        vec2 edge=xy-.5;
        col*=1.-.44*smoothstep(.117,.58,dot(edge,edge));
        col+=.006*(fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))))-.5);
        gl_FragColor=vec4(col,1.);
      }`});
    this.room.add(new T.Mesh(new T.PlaneGeometry(2,2),mat));
  }
  render(sc,w,tm){
    const s=sc.shore,r=s.renderer,u=this.u;
    s.setWorld(w);
    if(this.source!==sc.bg){
      this.source=sc.bg;
      for(const [slot,image] of [[u.mist,sc.bg],[u.folds,sc.surface.fluxTile]]){
        slot.value?.dispose();
        const tex=slot.value=new THREE.CanvasTexture(image);
        tex.flipY=false;
        if(slot===u.folds)tex.wrapS=tex.wrapT=THREE.RepeatWrapping;
      }
      u.axis.value=.23+(w.seed%1000)/4300;
    }
    const dx=1/(sc.sx*sc.z),dy=1/(sc.sy*sc.z);
    u.view.value.set(sc.cx-sc.ox*dx,sc.cy-sc.oy*dy,sc.w*dx,sc.h*dy);
    u.sea.value=w.api.level();u.tm.value=tm;
    const s1=Math.min(sc.dpr,Math.sqrt((sc.fullDetail?3600000:1750000)/(sc.w*sc.h)));
    const x=Math.round(sc.w*s1),y=Math.round(sc.h*s1);
    if(r.domElement.width!==x||r.domElement.height!==y)r.setSize(x,y,false);
    r.setRenderTarget(null);r.render(this.room,this.camera);
    sc.c.drawImage(r.domElement,0,0,sc.w,sc.h);
    return true;
  }
}
function deepSea(sc,w,tm){
  if(!sc.shore||sc.shore.software||sc.shore.error||!sc.oceanLight||sc.rich||sc.afterglow||sc.lightError)return false;
  try{return (sc.subsea??=new PelagicLight(sc)).render(sc,w,tm)}
  catch(e){console.warn('Using the canvas illumination path',e);sc.lightError=true;return false}
}
