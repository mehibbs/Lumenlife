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
      const foam=line(d,.83),shelf=line(d+1.8,6.4),beach=line(d-2.25,2.9);
      const ridges=14*(line(d+3.7,.35)+line(d+8.4,.62)+line(d-23,.71)+line(d-38,.66)+line(d-64,.78));
      const inner=ease(d,8,53),belt=line(d-12,9);
      const opacity=86*ease(d,-24,-3)+73*ease(d,-4,2);
      this.ramp.set([9+inner*50+66*beach+99*foam+8*belt+ridges,
        57+44*belt+20*inner+13*beach+64*shelf+97*foam+ridges,
        85+21*belt+36*inner+3*beach+59*shelf+67*foam+ridges,
        opacity+75*foam+36*shelf+ridges],i*4);
    }
  }
  sample(topo,seed){
    const mirror=(i,n)=>i<0?-i:i>n?n*2-i:i;
    const h=(x,y)=>topo[mirror(x,180)+181*mirror(y,117)];
    const rand=new Stream(seed);
    let j=0;
    for(let y=0;y<this.h;y++){
      let v=(y+.5)/this.px-this.pad,iy=Math.floor(v);v-=iy;
      for(let x=0;x<this.w;x++,j++){
        let u=(x+.5)/this.px-this.pad,ix=Math.floor(u);u-=ix;
        let a=h(ix,iy),b=h(ix+1,iy),d=h(ix,iy+1),e=h(ix+1,iy+1);
        const noise=rand.next()-.5;
        const fall=Math.max(0,Math.abs(x/this.px-this.pad-90)-91,Math.abs(y/this.px-this.pad-58.5)-59.5);
        const height=lerp(lerp(a,b,u),lerp(d,e,u),v)-fall*fall*.45;
        this.elev[j]=Math.round(8*(height+.46*noise));
        const rough=2.8*Math.sin(x*.31+y*.59+height*.88)+3.1*Math.cos(y*.17-height*.36);
        this.shade[j]=Math.round(noise*17+rough);
      }
    }
    // Sample the normal across more than one height interval. Central
    // differences within a single bilinear patch expose its square edges.
    const row=this.w,r=this.px,start=row*r+r,stop=this.elev.length-start;
    for(let i=start;i<stop;i++){
      const dx=this.elev[i+r]-this.elev[i-r],dy=this.elev[i+row*r]-this.elev[i-row*r];
      this.shade[i]+=Math.round(clamp((dx+dy*.76)*.175,-29,34));
    }
  }
  paint(level){
    let rgba=this.frame.data;
    const water=level*8;
    for(let k=0;k<this.elev.length;k++){
      const i=k*4,d=this.elev[k]-water;
      if(d< -190){rgba[i+3]=0;continue}
      const n=4*(d+256),sh=this.shade[k];
      rgba[i]=this.ramp[n]+sh*.78;rgba[i+1]=this.ramp[n+1]+sh;
      rgba[i+2]=this.ramp[n+2]+sh;rgba[i+3]=this.ramp[n+3];
    }
    this.ctx.putImageData(this.frame,0,0);
  }
  draw(c){
    const pad=this.pad*10;
    c.drawImage(this.cv,-pad,-pad,W+2*pad,H+2*pad);
  }
}
