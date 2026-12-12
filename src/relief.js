// A cached, continuous rendering of the simulation height samples. The smooth
// fringe extends past the camera gate so the edge of the grid is never a coast.
class Relief {
  constructor(){
    this.pad=27;this.px=6;
    this.w=(180+2*this.pad)*this.px;this.h=(117+2*this.pad)*this.px;
    this.cv=makeCanvas(this.w,this.h);this.ctx=this.cv.getContext('2d');
    this.frame=this.ctx.createImageData(this.w,this.h);
    this.elev=new Int16Array(this.w*this.h);this.shade=new Int16Array(this.w*this.h);
    this.ramp=new Uint8ClampedArray(2048*4);
    const line=(x,w)=>Math.exp(-x*x/(w*w));
    for(let i=0;i<2048;i++){
      const d=i/8-32;
      const foam=line(d,.86),shelf=line(d,4.4),beach=line(d-3,5.5);
      const ridges=18*(line(d-9,.46)+line(d-19,.46)+line(d-31,.46)+line(d-45,.46)+line(d-64,.46));
      const inner=ease(d,0,55);
      this.ramp.set([20+inner*32+47*beach+107*foam+ridges,62+29*inner+38*beach+46*shelf+93*foam+ridges,
         75+30*inner+20*beach+62*shelf+68*foam+ridges,6+106*ease(d,-3,2)+91*foam+36*shelf+ridges],i*4);
    }
  }
  sample(topo,seed){
    const mirror=(i,n)=>i<0?-i:i>n?n*2-i:i;
    const h=(x,y)=>topo[mirror(x,180)+181*mirror(y,117)];
    const rand=new Stream(seed);
    let j=0;
    for(let y=0;y<this.h;y++){
      let v=y/this.px-this.pad-.5,iy=Math.floor(v);v-=iy;
      for(let x=0;x<this.w;x++,j++){
        let u=x/this.px-this.pad-.5,ix=Math.floor(u);u-=ix;
        let a=h(ix,iy),b=h(ix+1,iy),d=h(ix,iy+1),e=h(ix+1,iy+1);
        const dx=lerp(b-a,e-d,v),dy=lerp(d-a,e-b,u),noise=rand.next()-.5;
        const fall=Math.max(0,Math.abs(x/this.px-this.pad-90)-91,Math.abs(y/this.px-this.pad-58.5)-59.5);
        const height=lerp(lerp(a,b,u),lerp(d,e,u),v)-fall*fall*.45;
        this.elev[j]=Math.round(8*(height+.46*noise));
        this.shade[j]=Math.round(clamp((dx+dy)*1.35,-19,23)+noise*22);
      }
    }
  }
  paint(level){
    let rgba=this.frame.data;
    const water=level*8;
    for(let k=0;k<this.elev.length;k++){
      const i=k*4,d=this.elev[k]-water;
      if(d< -102){rgba[i+3]=0;continue}
      const n=4*(d+256),sh=this.shade[k];
      rgba[i]=this.ramp[n]+sh;rgba[i+1]=this.ramp[n+1]+sh;
      rgba[i+2]=this.ramp[n+2]+sh;rgba[i+3]=this.ramp[n+3];
    }
    this.ctx.putImageData(this.frame,0,0);
  }
  draw(c){
    const pad=this.pad*10;
    c.drawImage(this.cv,-pad,-pad,W+2*pad,H+2*pad);
  }
}
