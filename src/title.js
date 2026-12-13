// Draw the title from a small set of bespoke engraved letterforms. The
// silhouette is cached at high resolution. During the reveal a narrow strip
// of reflected light moves through the strokes.
class FirstTide {
  constructor(){
    const letters={
      L:[63,'M0 0H16L12 4V96H51Q58 96 63 88L60 100H0L4 96V4Z'],
      U:[74,'M0 0H16L12 4V63C12 85 21 96 39 96C58 96 67 84 67 62V4L63 0H74L71 4V62C71 87 60 101 37 101C16 101 4 88 4 64V4Z'],
      M:[99,'M0 100L4 95L8 -1L51 83L91 -1L95 95L99 100H83L87 95L84 22L49 101L12 20L9 95L13 100Z'],
      E:[62,'M0 0H59L61 11Q57 4 49 4H12V96H51Q59 96 62 88L59 100H0L4 96V4ZM21 48H52L46 53H21Z'],
      N:[80,'M0 100L4 96V-1L72 85V4L68 0H80L76 4V101L8 15V96L12 100Z'],
      I:[16,'M0 0H16L12 4V40L4 46V4ZM4 60L12 54V96L16 100H0L4 96Z'],
      F:[62,'M0 0H60L62 11Q58 4 49 4H12V96L16 100H0L4 96V4ZM21 48H55L49 53H21Z']
    };
    this.tiles=[];this.width=0;
    for(const key of 'LUMENLIFE'){
      const [w,path]=letters[key],scale=3;
      const cv=makeCanvas((w+24)*scale,128*scale),c=cv.getContext('2d');
      c.scale(scale,scale);c.translate(12,14);
      const p=new Path2D(path),ink=c.createLinearGradient(0,0,0,100);
      for(const [stop,col] of [[0,'#8cbbcd'],[.15,'#fafffc'],[.43,'#fcf7e3'],[.57,'#bedce6'],[.83,'#eaffff'],[1,'#70c6cf']])ink.addColorStop(stop,col);
      c.fillStyle=ink;c.fill(p);
      c.strokeStyle='#efffff';c.lineWidth=.53;c.stroke(p);
      if(key==='I'){
        c.fillStyle='#fff8dd';circle(c,8,50,3.55);
        c.lineWidth=.92;c.beginPath();c.ellipse(8,50,14,6.9,-.43,0,TAU);c.stroke();
      }
      this.tiles.push({w,cv,key});this.width+=w;
    }
    const cv=this.mist=makeCanvas(128,128),g=cv.getContext('2d');
    const a=g.createRadialGradient(64,64,0,64,64,63);
    for(const [u,v] of [[0,'5c'],[.28,'2f'],[.72,'16'],[.83,'35'],[.88,'47'],[.98,'02'],[1,'00']])a.addColorStop(u,'#83e6ff'+v);
    g.fillStyle=a;g.fillRect(0,0,128,128);
    const noise=new Stream(442);
    this.floaters=Array.from({length:69},()=>({x:noise.range(-1.2,1.2),y:noise.range(-1.3,1.2),q:noise.next()**3,phase:noise.range(0,6.28)}));
  }
  water(c,sc,t,q){
    const weight=(1-q)*ease(t,-.35,1.35);
    if(weight<.01)return;
    const tumble=1-ease(t,.99,4.05),launch=ease(t,9.98,12.68);
    const w=sc.w,h=sc.h;
    c.save();c.globalCompositeOperation='lighter';
    const fov=1+.71*tumble-.46*launch;
    for(const p of this.floaters){
      const dx=p.x*fov+.052*Math.sin(t*.3+p.phase);
      const dy=(p.y-t*.014*(.3+p.q))*fov;
      const px=w*(.49+.53*dx),py=h*(.48+.52*dy);
      const rad=h*(.0028+.063*p.q*p.q)*fov;
      if(px < -rad||py< -rad||px>w+rad||py>h+rad)continue;
      const away=ease(Math.hypot(dx,dy),.23,.82);
      const alpha=(.13+.4*tumble)*weight*away*(.4+.6*(.5+.5*Math.sin(p.phase+t)));
      glow(c,p.q>.4?this.mist:spark,px,py,rad,alpha);
    }
    c.restore();
  }
  draw(c,sc,t){
    const alpha=ease(t,2.32,4.03)*(1-ease(t,7.35,9.16));
    if(alpha<.002)return;
    const move=ease(t,2.11,8.8),rise=ease(t,2.34,4.2);
    const tracking=22+move*11;
    const width=this.width+8*tracking;
    const scale=Math.min(sc.w*.78/width,sc.h*.094/100);
    const total=width*scale,W=sc.w,H=sc.h,mid=H*(.713+.01*move);
    const flare=ease(t,2.62,6.02);
    c.save();c.translate(W*.5,mid);c.scale(scale,scale);
    const sx=width*(flare-.5)*1.21;
    let x=-width*.5;
    for(let k=0;k<this.tiles.length;k++){
      const tile=this.tiles[k],dx=sx-(x+tile.w*.5);
      const enter=ease(t,2.18+k*.088,3.27+k*.096);
      const shine=Math.exp(-dx*dx/4600);
      c.globalAlpha=alpha*enter;
      const lift=-64+(1-enter)*15;
      c.drawImage(tile.cv,x-12,lift,tile.w+24,128);
      c.globalCompositeOperation='lighter';
      c.globalAlpha=alpha*enter*shine*.69;c.drawImage(tile.cv,x-12,lift,tile.w+24,128);
      if(tile.key==='I'&&enter>.9){
        const amount=alpha*(.35+.65*shine);
        glow(c,spark,x+8,0,72,amount*.72);
        c.save();c.translate(x+8,0);c.scale(1,.031);
        glow(c,spark,0,0,216,amount);c.restore();
      }
      c.globalCompositeOperation='source-over';x+=tile.w+tracking;
    }
    c.restore();
    // Subtitle is set independently to retain legibility at smaller widths.
    const s=clamp(Math.min(H*.016,W*.021),9,20);
    c.save();c.translate(W*.5,mid+Math.min(H*.092,total*.139));
    c.font='500 '+s+'px "Segoe UI",sans-serif';
    c.letterSpacing=(s*(.42+.18*move))+'px';
    c.textAlign='center';c.textBaseline='middle';c.fillStyle='#d0fbff';
    c.globalAlpha=alpha*ease(t,3.42,4.95)*.91;
    c.fillText('THE FIRST TIDE',0,0);
    const a=c.measureText('THE FIRST TIDE').width*.5+18;
    for(const sign of [-1,1]){
      const grad=c.createLinearGradient(sign*a,0,sign*(a+total*.105),0);
      grad.addColorStop(0,'#85d8e3a6');grad.addColorStop(1,'#80dff400');
      c.fillStyle=grad;c.fillRect(sign*a,0,sign*total*.105*rise,1);
    }
    c.restore();
    const credit=ease(t,4.65,5.63)*(1-ease(t,7.82,8.84));
    if(credit>0){
      const size=Math.max(14,Math.min(H*.023,W*.044));
      c.save();c.globalAlpha=.93*credit;
      c.translate(W*.5,H*.897);c.textBaseline='middle';c.textAlign='center';
      c.fillStyle='#9bb9c7';c.font='500 '+(size*.515)+'px "Segoe UI",sans-serif';
      c.letterSpacing=(size*.14)+'px';c.fillText('IMAGINED BY',0,-size*.78);
      c.font='normal '+size+'px Georgia,serif';c.fillStyle='#e8f5f5';
      c.letterSpacing=(size*.076)+'px';c.fillText('Matt Hibbs',0,size*.39);
      c.restore();
    }
  }
  identify(c,sc,frame){
    const {a,t}=frame;
    const alpha=ease(t,11.38,12.95)*(1-ease(t,14.95,15.78));
    if(!a||alpha<.01)return;
    const point=sc.points.find(p=>p.a.id===a.id);
    if(!point)return;
    const x=point.px,y=point.py,size=point.r*sc.sc*sc.z;
    const caption=a.fullName;
    c.save();
    c.textAlign='center';c.font='500 15px "Segoe UI",sans-serif';c.textBaseline='middle';
    c.letterSpacing='.5px';
    const w=c.measureText(caption).width+32;
    const tx=clamp(x,w*.5+6,sc.fieldW-w*.5-6);
    const dir=y>sc.h*.68?-1:1,ty=y+dir*(size*1.69+40);
    c.globalAlpha=alpha;c.globalCompositeOperation='lighter';
    glow(c,halos[a.clan],x,y,Math.max(54,size*2.4),.24*alpha);
    c.globalCompositeOperation='source-over';c.globalAlpha=alpha;
    c.strokeStyle=a.colour+'ad';c.lineWidth=1;c.beginPath();c.moveTo(x,y+dir*(size*1.52+4));c.lineTo(tx,ty-dir*16);c.stroke();
    c.fillStyle='#031226cd';c.beginPath();c.roundRect(tx-w*.5,ty-16,w,32,16);c.fill();
    c.fillStyle='#edfffd';c.fillText(caption,tx,ty);
    c.restore();
  }
}
