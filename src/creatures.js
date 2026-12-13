// Light microscopy. Body, inner membranes and wake are animated independently.
// All inputs are read-only. Rendering a portrait or scrubbing the timeline
// never touches a simulation random stream.
const cellOptics = (() => {
  const atlas = new Map();
  // A sparse, diffusing layer of grains in suspension. Each lineage has
  // its own texture, refracted by the contour and the internal currents.
  const grains = new Map(),grainSize=368;
  let opacityField;
  function grainField(){
    const opacity=new Uint8ClampedArray(grainSize*grainSize),rng=new Stream(91);
    let i=0;
    for(let y=0;y<grainSize;y++)for(let x=0;x<grainSize;x++){
      const a=.13*x+.09*y+1.7*Math.sin(.15*y)+3.7*Math.cos(.053*x);
      const b=.17*y-.068*x+2.3*Math.sin(.13*x+.06*y)+1.7*Math.cos(.05*y);
      const q=.38+.2*Math.sin(a)+.19*Math.cos(b)+.14*Math.sin(1.7*a-b);
      const n=rng.next();
      const n3=n*n*n,n6=n3*n3,n12=n6*n6,n24=n12*n12;
      opacity[i++]=2+q*(19+100*n6)+n24*n24*119;
    }
    return opacity;
  }
  function mist(clan){
    if(grains.has(clan))return grains.get(clan);
    if(!opacityField)opacityField=grainField();
    const cv=makeCanvas(grainSize,grainSize),c=cv.getContext('2d');
    const im=c.createImageData(grainSize,grainSize),rgb=COLORS[clan].slice(1).match(/../g).map(v=>parseInt(v,16));
    let i=0;
    for(let j=0;j<opacityField.length;j++){
      im.data[i++]=rgb[0];im.data[i++]=rgb[1];im.data[i++]=rgb[2];im.data[i++]=opacityField[j];
    }
    c.putImageData(im,0,0);
    // Branching canals at different depths, drifting past the membrane.
    const rnd=new Stream('capillaries-'+clan);
    c.translate(grainSize*.5,grainSize*.5);
    for(let j=0;j<45;j++){
      const phase=rnd.next()*TAU;
      c.strokeStyle=j%3?COLORS[clan]:'#c5eaff';c.globalAlpha=rnd.range(.07,.36);
      c.lineWidth=rnd.range(.46,1.22);c.beginPath();
      let x=0,y=0;
      for(let i=0;i<=60;i++){
        const d=2.8*i,k=phase+.51*Math.sin(d*.027+j)+.076*Math.sin(d*.083-j);
        x=Math.cos(k)*d;y=Math.sin(k)*d;
        c.lineTo(x,y);
        if(rnd.next()<.24){
          c.quadraticCurveTo(x+7*Math.sin(k),y+7*Math.cos(k),x+12*Math.cos(k+1),y+12*Math.sin(k+1));c.moveTo(x,y)
        }
      }
      c.stroke();
    }
    grains.set(clan,cv);return cv;
  }
  function inks(a){
    const h = Math.round((TINT[a.clan]+clamp(a.f[24],-24,24)*.7)*.5)*2;
    if(atlas.has(h))return atlas.get(h);
    const cold = h + (a.clan===1 || a.clan===3 ? -25 : 22);
    const ink = (h,l,t=1)=>'hsla('+h+',100%,'+l+'%,'+t+')';
    function halo(stops){
      const cv=makeCanvas(128,128),c=cv.getContext('2d'),g=c.createRadialGradient(64,64,0,64,64,64);
      for(const stop of stops)g.addColorStop(...stop);
      c.fillStyle=g;c.fillRect(0,0,128,128);return cv;
    }
    const p={h,accent:ink(h+62,68),highlight:ink(h-48,71),bright:ink(h,87),hue:ink(h,66),edge:ink(cold,66),dim:ink(cold,41),fade:ink(cold,45,0),
      front:ink(h,32,.77),back:ink(cold,18,.77),cloud:ink(cold,54,.23),
      silk:ink(h-39,71,.51),hot:ink(h+27,82,.67),
      shade:ink(cold,11,.72),gel:ink(h,46,.26),muted:ink(h,58,.13),
      light:halo([[0,ink(h,75)],[.16,ink(h,60,.63)],[.34,ink(h,54,.28)],[.68,ink(cold,49,.05)],[1,ink(cold,40,0)]]),
      spark:halo([[0,ink(h,100,.94)],[.16,ink(h,84,.72)],[.48,ink(h,60,.39)],[1,ink(cold,58,0)]]),
      pearl:halo([[0,ink(h,85,.85)],[.10,ink(h,76,.83)],[.21,ink(h,62,.77)],[.33,ink(h,56,.64)],[.47,ink(cold,54,.32)],[.72,ink(cold,49,.09)],[1,ink(cold,60,0)]]),
      vacuole:halo([[0,ink(h,62,0)],[.35,ink(cold,64,.16)],[.53,ink(h,72,.34)],[.57,ink(h,79,.71)],[.63,ink(h,60,.28)],[1,ink(h,45,0)]])};
    atlas.set(h,p);return p;
  }
  // Cached ring of membrane nodes for each level of detail.
  function ring(n){return Array.from({length:n},(_,i)=>{
    const w=TAU*i/n;return {u:Math.cos(w),v:Math.sin(w),w,x:0,y:0};
  })}
  const small=ring(36),large=ring(84);
  function skin(c,nodes){
    const a=nodes[0],b=nodes[nodes.length-1];
    c.beginPath();c.moveTo((a.x+b.x)*.5,(a.y+b.y)*.5);
    for(let i=0;i<nodes.length;i++){
      const p=nodes[i],q=nodes[(i+1)%nodes.length];
      c.quadraticCurveTo(p.x,p.y,(p.x+q.x)*.5,(p.y+q.y)*.5);
    }
    c.closePath();
  }
  function pearl(c,img,x,y,r){
    c.drawImage(img,x-r,y-r,r*2,r*2);
  }
  // A moving train of prismatic plates hugs the inner face of the skin.
  // Comb colour depends on the angle of a plate in its travelling wave.
  const spectrum=Array.from({length:96},(_,i)=>'hsl('+i*3.75+',100%,69%)');
  function combPlates(c,nodes,p,t,speed,opacity,thin){
    const len=nodes.length;
    for(let j=0;j<len;j++){
      const before=nodes[(j+len-1)%len],b=nodes[j],after=nodes[(j+1)%len];
      const dx=after.x-before.x,dy=after.y-before.y;
      const wave=j*.231+t*(1.64+.82*speed);
      const power=Math.pow(.5+.5*Math.sin(wave),3);
      const angle=Math.sin(wave*.64+2*b.w);
      const nx=dy/(Math.hypot(dx,dy)+.001),ny=-dx/(Math.hypot(dx,dy)+.001);
      const size=.032+.083*power+.023*angle;
      c.beginPath();c.moveTo(b.x,b.y);
      c.quadraticCurveTo(b.x+nx*size*.53+dx*.12,b.y+ny*size*.53+dy*.12,b.x+nx*size+dx*.38,b.y+ny*size+dy*.38);
      c.strokeStyle=spectrum[Math.floor((p.h+144*angle+360)/3.75)%96];
      c.lineWidth=thin*(.88+.82*power);c.globalAlpha=opacity*(.31+.64*power);c.stroke();
      if(power>.21){
        c.globalAlpha=opacity*.13*power;c.lineWidth=thin*5;c.stroke();
      }
      if(j%2===0){
        c.lineWidth=thin*(.4+power*.88);c.globalAlpha=opacity*(.21+.46*power);
        c.beginPath();c.moveTo(.88*b.x,.88*b.y);c.quadraticCurveTo(.86*b.x+.035*dx,.86*b.y+.035*dy,.87*after.x,.87*after.y);c.stroke();
      }
    }
  }
  function nucleus(c,p,x,y,size,t,plasticity,opacity){
    c.save();c.translate(x,y);c.scale(size*(1+.093*Math.sin(t*.64)),size*(.96+.086*Math.cos(t*.9)));c.rotate(.29*t);
    c.globalCompositeOperation='source-over';
    const gradient=c.createRadialGradient(-.03,.02,.015,0,0,.35);
    gradient.addColorStop(0,'#fffcc7');gradient.addColorStop(.18,p.highlight);
    gradient.addColorStop(.44,'#120732c8');gradient.addColorStop(.81,'#0a1641bb');
    gradient.addColorStop(.94,p.accent);gradient.addColorStop(1,p.fade);
    c.globalAlpha=opacity*.89;c.fillStyle=gradient;circle(c,0,0,.35);
    c.globalCompositeOperation='lighter';c.lineWidth=.009;
    // Pulsing strands move independently of the enclosing jelly.
    const count=4+Math.floor(plasticity*6);
    for(let k=0;k<count;k++){
      const theta=TAU*k/count;
      c.save();c.rotate(theta);c.scale(.85+.135*Math.sin(t*1.4+k),.96);
      c.strokeStyle=k%3?p.highlight:'#fff3bd';c.globalAlpha=opacity*.52;
      c.beginPath();c.moveTo(.02,0);
      c.bezierCurveTo(.16,.07+.09*Math.sin(t+k),.12,-.14,.31,-.041);
      c.bezierCurveTo(.34,.13+.055*Math.sin(t*.66+k),.26,.075,.06,.06);
      c.stroke();c.globalAlpha=opacity*.16;c.lineWidth=.067;c.stroke();
      const u=.158+.047*Math.sin(k+t),v=.047*Math.cos(t*.79+k);
      c.globalAlpha=opacity*.69;pearl(c,p.vacuole,u,v,.077);pearl(c,p.spark,u,v,.037);
      c.restore();
    }
    c.globalAlpha=opacity*.8;pearl(c,p.spark,0,0,.22);c.fillStyle='#ffdcad';circle(c,0,0,.04);
    c.strokeStyle=p.bright;c.lineWidth=.011;c.beginPath();c.ellipse(0,0,.33,.316,.11*t,1.82,3.59);c.stroke();
    c.globalAlpha=opacity*.48;c.lineWidth=.006;c.beginPath();c.ellipse(0,0,.39,.372,-.13*t,0,TAU);c.stroke();
    c.restore();
  }
  // A directional light skims the deforming surface. The trailing veil is on
  // the shadow side. Only a few backlit folds catch a tight specular streak.
  function mantle(c,p,nodes,theta,t,opacity,macro){
    const dx=Math.cos(theta+.89),dy=-Math.sin(theta+.89);
    const wash=c.createLinearGradient(-dx,-dy,dx,dy);
    wash.addColorStop(0,p.hot);wash.addColorStop(.19,p.muted);
    wash.addColorStop(.51,'#01061569');wash.addColorStop(.84,p.cloud);
    wash.addColorStop(1,p.bright);
    c.save();skin(c,nodes);c.clip();
    c.globalCompositeOperation='source-over';c.globalAlpha=.54*opacity;
    c.fillStyle=wash;c.fill();
    c.globalCompositeOperation='lighter';c.strokeStyle=wash;
    c.globalAlpha=.16*opacity;c.lineWidth=.26;c.stroke();
    c.globalAlpha=.21*opacity;c.lineWidth=.088;c.stroke();
    if(macro){
      const len=nodes.length;
      let nearest=0,max=-Infinity;
      for(let i=0;i<len;i++){
        const b=nodes[i],d=b.x*dx+b.y*dy;
        if(d>max){max=d;nearest=i}
      }
      const q=nodes[nearest];
      c.globalAlpha=.32*opacity;pearl(c,p.pearl,.83*q.x,.83*q.y,.46);
      c.globalAlpha=.53*opacity;pearl(c,p.spark,.92*q.x,.92*q.y,.17);
      c.globalAlpha=.36*opacity;c.strokeStyle=p.hot;c.lineWidth=.016;
      c.beginPath();
      for(let j=0;j<6;j++){
        const k=(nearest+Math.floor(len*(j/6+.022*Math.sin(t*.89+j))))%len+len;
        const a=nodes[(k-2)%len],b=nodes[k%len],d=nodes[(k+3)%len];
        c.moveTo(a.x*.897,a.y*.897);
        c.quadraticCurveTo(b.x*.974,b.y*.974,d.x*.932,d.y*.932);
      }
      c.stroke();
    }
    c.restore();
  }
  function render(c,a,x,y,r,tm,opacity=1,detail=false){
    const g=a.g,speed=g[0],senses=g[1],mass=g[2],plasticity=g[3],sym=g[4],land=g[5];
    const p=inks(a),t=tm*(1.22+.9*plasticity)+a.id*13.863;
    const lit=a.f[23],power=clamp(a.f[20]/100,0,1),signal=a.calls[3];
    const breath=Math.sin(t*1.35),pump=Math.cos(t),rad=r*1.25*(1+.04*breath+.064*lit);
    const macro=r>=41,fine=macro||r>=23||detail&&r>=18, nodes=fine?large:small, cnt=nodes.length;
    const lobes=3+Math.floor(7.5*senses),arms=Math.max(0,1.95*sym-.38);
    const aspect=.61+.91*speed, flares=.017+.255*arms, sweep=land*.58;
    const phase=(tm*HZ)%1;
    const theta=a.f[21]+.085*a.motor[0]*phase;
    c.save();c.translate(x,y);c.scale(rad,rad);c.rotate(theta);
    c.globalCompositeOperation='lighter';
    c.globalAlpha=opacity*(fine?.20+.15*power+.17*lit+.024*breath:.30+.19*power+.19*lit+.04*breath);
    pearl(c,p.light,0,0,4.45+.28*pump);
    // A common contour spans smooth drops, threadlike gliders and fluted cells.
    for(let i=0;i<cnt;i++){
      const n=nodes[i],{w,u,v}=n;
      const l=.5+.5*Math.sin(w*lobes+.55*Math.sin(t*.78)+land*15);
      const d=.97-flares*.65+flares*l*l*(1.75+.63*Math.sin(2*w+t*.82))+.072*Math.cos(3*w-t)+.047*Math.cos(2*w+t*.73);
      n.x=d*aspect*u-sweep*v*v-.05*breath+.21*(mass-.5)*Math.cos(2*w);
      n.y=d*(1.19-.46*speed)*v*(.92+.43*u*speed+.083*breath)+.067*pump*u;
    }
    // The lit and shaded halves of the membrane have different refractive colours.
    c.globalCompositeOperation='source-over';
    c.globalAlpha=opacity;
    skin(c,nodes);
    const tissue=c.createRadialGradient(.26,-.21,.05,-.1,.12,1.33);
    tissue.addColorStop(0,p.back);tissue.addColorStop(.43,fine?"#020617de":p.shade);
    tissue.addColorStop(.73,p.back);tissue.addColorStop(.84,p.front);
    tissue.addColorStop(1,p.shade);
    c.fillStyle=tissue;c.fill();
    c.globalCompositeOperation='lighter';c.lineJoin='round';c.lineCap='round';
    const rim=c.createLinearGradient(-1,-1,.8,.85);
    rim.addColorStop(0,p.hue);rim.addColorStop(.32,p.edge);rim.addColorStop(.68,p.bright);rim.addColorStop(1,p.hue);
    const thin=Math.max(.007,.82/rad);
    c.save();c.clip();
    c.globalAlpha=opacity*(fine ? .115 : .25);pearl(c,p.light,-.21-.16*pump,.32,1.6);
    c.globalAlpha=opacity*(fine ? .115 : .3);pearl(c,p.light,.43,-.24*breath,1.35);
    if(fine){
      c.globalAlpha=opacity*.55;c.rotate(.16*Math.sin(t*.63)+a.clan*1.435);c.translate(.07*breath,.06*pump);
      c.drawImage(mist(a.clan),-1.67,-1.67,3.34,3.34);
    }
    c.restore();
    c.strokeStyle=p.hue;
    if(fine){
      // Pools of refracted light gather unevenly at bends in the membrane.
      for(let i=0;i<cnt;i+=2){
        const b=nodes[i],caustic=.5+.5*Math.sin(b.w*lobes+.49*t);
        c.globalAlpha=opacity*(.072+.14*caustic);
        pearl(c,p.light,b.x,b.y,.28+.15*caustic);
      }
      c.globalAlpha=opacity*.052;c.lineWidth=.069;c.stroke();
    }else{
      c.globalAlpha=opacity*.11;c.lineWidth=thin*2.8;c.stroke();
    }
    c.globalAlpha=opacity*.14;c.lineWidth=thin*2.2;c.stroke();
    c.globalAlpha=opacity*(fine ? .54 : .75);c.strokeStyle=rim;c.lineWidth=thin;c.stroke();
    c.save();c.scale(.88+.03*breath,.87-.04*breath);skin(c,nodes);
    c.fillStyle=rim;c.globalAlpha=opacity*.036;c.fill();
    c.strokeStyle=p.hue;c.lineWidth=thin*.82;c.globalAlpha=opacity*.29;c.stroke();
    c.restore();
    if(macro)combPlates(c,nodes,p,t,speed,opacity,thin);
    // Cilia are rooted in the actual deformed membrane. Their stroke travels
    // from the front to the back and changes as the organism turns.
    const cilia=5+Math.floor(13*senses), length=.14+.65*senses*senses;
    c.beginPath();
    for(let i=0;i<cilia;i++){
      const b=nodes[Math.floor((i+.3)*cnt/cilia)],u=b.u,v=b.v;
      const beat=t*1.35+2.8*u+sym*4+.6*Math.sin(i*2.99);
      const len=length*(.88-.36*u+.26*Math.sin(3*i+mass));
      const bend=-.36-.59*speed+.42*Math.cos(beat);
      const dx=len*(.74*u+bend),dy=len*(v*.76+.28*Math.sin(beat));
      c.moveTo(b.x,b.y);
      c.quadraticCurveTo(b.x+len*.67*u,b.y+len*.67*v,b.x+dx,b.y+dy);
    }
    c.lineWidth=thin*.71;c.strokeStyle=p.hue;c.globalAlpha=opacity*.62;c.stroke();
    if(fine){c.lineWidth=thin*2.8;c.globalAlpha=opacity*.135;c.stroke()}
    // Contractile ribs run from an off-centre nucleus into each outer lobe.
    const cx=.09*aspect+.14*Math.sin(t*.66+land),cy=.11*Math.cos(.8*t);
    const ribs=fine?lobes*3:lobes;
    c.beginPath();
    for(let i=0;i<ribs;i++){
      const b=nodes[Math.floor((i+.31)*cnt/ribs)];
      const twist=.34*Math.sin(t*.79+i*.71);
      c.moveTo(cx+.13*b.u,cy+.13*b.v);
      c.bezierCurveTo(.38*b.x+twist*b.v,.33*b.y-twist*b.u,
        .79*b.x-.33*twist*b.v,.71*b.y+.33*twist*b.u,b.x,b.y);
    }
    c.lineWidth=thin*.65;c.strokeStyle=p.bright;c.globalAlpha=opacity*(fine ? .20 : .24);c.stroke();
    if(fine){c.lineWidth=thin*2.7;c.globalAlpha=opacity*.07;c.stroke()}
    // Multiple luminous organelles with a slow current and a fast pulse.
    const seeds=1+Math.floor(3.95*plasticity);
    for(let j=0;j<seeds;j++){
      const w=TAU*j/seeds+.37*t+sym*7+.47*Math.sin(t*.63+j);
      const d=j===0 ? .11 : .29+.107*Math.cos(t+j);
      const u=cx+aspect*d*Math.cos(w),v=cy+d*Math.sin(w);
      const sz=(j===0?(fine?.81:1):.45+.15*Math.cos(land*9+j))*(1.16-.08*seeds)*(.91+.08*Math.sin(t*1.9+j));
      c.globalAlpha=opacity*(fine ? .37+.11*power : .69+.18*power);pearl(c,p.pearl,u,v,sz);
      c.globalAlpha=opacity*(j===0 ? .84 : .46);pearl(c,p.spark,u+.06*sz,v-.05*sz,sz*(fine ? .34 : .48));
      if(macro&&j===0){
        nucleus(c,p,u,v,sz,t,plasticity,opacity);
      }else if(fine){
        c.globalAlpha=opacity*.53;pearl(c,p.vacuole,u,v,sz*.52);
        c.strokeStyle=p.bright;c.lineWidth=.013;c.globalAlpha=opacity*.45;
        c.beginPath();c.ellipse(u,v,sz*.31,sz*.29,w,1.9,4.4);c.stroke();
        if(j===0){
          for(let k=0;k<12;k++){
            const ang=k*2.44+t*.41,dist=sz*(.125+.151*Math.sin(k*7.41+t*.35));
            const qx=u+Math.cos(ang)*dist,qy=v+Math.sin(ang)*dist;
            c.globalAlpha=opacity*.55;
            pearl(c,p.vacuole,qx,qy,sz*.073);
          }
        }
      }
    }
    c.fillStyle=p.bright;c.globalAlpha=opacity*.9;
    const beads=3+Math.floor(senses*7);
    c.beginPath();
    for(let i=0;i<beads;i++){
      const b=nodes[Math.floor((i+.89)*cnt/beads)],r0=(macro?.019:.027)+.012*Math.cos(i*4+t);
      if(fine){c.globalAlpha=.56*opacity;pearl(c,p.spark,.94*b.x,.94*b.y,r0*4.7)}
      c.moveTo(.94*b.x+r0,.94*b.y);c.arc(.94*b.x,.94*b.y,r0,0,TAU);
    }
    c.globalAlpha=opacity*.82;c.fill();
    if(fine){
      // Floating chambers reveal the motion of the fluid inside the cell.
      for(let i=0;i<8+17*mass;i++){
        const w=i*2.34+t*(.074+.012*(i%3)),d=.46+.25*Math.abs(Math.sin(i*1.56+plasticity*6));
        const k=w/TAU*cnt,j=Math.floor(k);
        const b=nodes[j%cnt],m=nodes[(j+1)%cnt];
        const sx=d*lerp(b.x,m.x,k-j),sy=d*lerp(b.y,m.y,k-j);
        const q=.045+.122*Math.pow(.5+.5*Math.sin(i*2.7+speed),2);
        c.globalAlpha=opacity*(.4+.26*Math.cos(t+i));
        pearl(c,p.vacuole,sx,sy,q);
        pearl(c,p.spark,sx-.22*q,sy-.3*q,.38*q);
      }
      c.globalAlpha=.64*opacity;c.fillStyle=rim;c.beginPath();
      for(let i=0;i<(macro?52:25);i++){
        const w=i*2.4+t*(.09+.032*(i%6)),d=.37+.41*Math.abs(Math.sin(i*23.15+sym*32));
        const k=w/TAU*cnt,j=Math.floor(k);
        const b=nodes[j%cnt],m=nodes[(j+1)%cnt],q=.003+.007*(i%8)/8;
        const sx=d*lerp(b.x,m.x,k-j),sy=d*lerp(b.y,m.y,k-j);
        c.moveTo(sx+q,sy);c.arc(sx,sy,q,0,TAU);
      }
      c.fill();
      // Paired arcs track inner fluid displacement. Varying offset exposes
      // a narrow, folded membrane on the side facing into the turn.
      c.strokeStyle=rim;c.lineWidth=thin*.67;c.globalAlpha=opacity*.23;
      for(let j=0;j<3;j++){
        c.beginPath();
        for(let i=0;i<cnt;i++){
          const b=nodes[i],d=.61+.06*j+.13*Math.sin(t*.81+3*b.w+.25*j);
          c.lineTo(b.x*d+.07,b.y*d);
        }
        c.closePath();c.stroke();
      }
    }
    if(fine)mantle(c,p,nodes,theta,t,opacity,macro);
    // The two dark lenses seen from above carry the same highlight and
    // family colour as the eyes in the walking view and the favourite card.
    if(a.groundBlend>.1&&r>10){
      c.save();
      c.globalCompositeOperation='source-over';
      c.globalAlpha=opacity*a.groundBlend;
      const aperture=.086+.021*senses;
      for(const side of [-1,1]){
        const x=.585*aspect,y=side*.278;
        c.fillStyle=p.hue;circle(c,x,y,aperture*1.11);
        c.fillStyle='#131630';circle(c,x,y,aperture);
        c.fillStyle='#040a1e';circle(c,x+.018,y-.012,aperture*.79);
        c.fillStyle='#ecfaff';circle(c,x+.041,y-.041,aperture*.236);
        circle(c,x-.026,y+.022,aperture*.086);
      }
      c.restore();
    }
    if(Math.abs(signal)>.3){
      c.globalAlpha=opacity*(Math.abs(signal)-.3)*(macro?.21:.41);
      pearl(c,p.light,.45,0,1.7);
      if(macro){
        c.strokeStyle=signal>0?'#86e7ff':'#f992fc';
        c.lineWidth=.025;c.globalAlpha=opacity*(Math.abs(signal)-.3)*.86;
        c.beginPath();c.arc(cx,cy,.35+.035*pump,0,TAU);c.stroke();
      }
    }
    c.restore();
  }
  return {render,inks,mist};
})();
function organism(c,a,x,y,r,tm,opacity=1,detail=false){
  appendages(c,a,x,y,r,tm,opacity,detail);
  cellOptics.render(c,a,x,y,r*(1-.115*a.groundBlend),tm,opacity,detail);
}

// Derive a moving frame along the measured path. Fading ribbons are tapered
// in local time, so the wake still fades after a reversal or a tight loop.
const cellSpine=Array.from({length:33},()=>({x:0,y:0,nx:0,ny:0,along:0,across:0,u:0}));
function trail(c,a,x,y,r,tm,opacity=1,screenR=0){
  const count=a.n[15],n=Math.min(count-1,31),f=a.f;
  if(n<2)return;
  const path=cellSpine,p=cellOptics.inks(a);
  const wave=tm*(2+a.g[3]*1.4)+a.id*1.71;
  path[0].x=x;path[0].y=y;
  const frac=(tm*(HZ/2))%1;
  for(let i=1;i<=n;i++){
    const j=72+2*((count-1-i)&31),k=72+2*((count-i)&31);
    path[i].x=lerp(f[j],f[k],frac);path[i].y=lerp(f[j+1],f[k+1],frac);
  }
  for(let i=0;i<=n;i++){
    const b=path[i],prev=path[Math.max(0,i-2)],next=path[Math.min(n,i+2)];
    const dx=prev.x-next.x,dy=prev.y-next.y,scale=r/(Math.sqrt(dx*dx+dy*dy)+.01);
    b.nx=-dy*scale;b.ny=dx*scale;
    b.u=i/n;
    const w=i*.41-wave;
    b.along=Math.sin(w)*.15+.14*Math.cos(w*.6+a.id);
    b.across=(.39+.28*a.g[4]+.19*Math.cos(w*.74))*(1-.73*b.u);
  }
  c.save();c.globalCompositeOperation='lighter';
  c.lineJoin='round';c.lineCap='round';
  // At close range the wake resolves into wisps of directed light.
  // All strand positions here follow the same history, even on rewind.
  if(screenR>36){
    c.lineWidth=r*.0048;
    for(let l=-4;l<=4;l++){
      c.beginPath();
      c.strokeStyle=l%2===0?p.hue:p.edge;
      c.globalAlpha=opacity*(.16+.07*Math.sin(l*2.6+wave*.41));
      let x0=0,y0=0;
      for(let i=0;i<=n;i++){
        const b=path[i],lateral=b.along+(.196*l+.08*Math.cos(.39*i-.437*wave+l*.73))*b.across;
        const x1=b.x+b.nx*lateral,y1=b.y+b.ny*lateral;
        if(i===0)c.moveTo(x1,y1);
        else c.quadraticCurveTo(x0,y0,(x0+x1)*.5,(y0+y1)*.5);
        x0=x1;y0=y1;
      }
      c.stroke();
    }
  }
  // Ribbon widths fade along time, independent of their orientation.
  for(let l=0;l<5;l++){
    const side=l<2?0:l===2?-1:l===3?1:.19;
    const end=l<2?n:Math.max(2,Math.round(n*(.51+.115*l)));
    const width=(screenR>36?[.48,.26,.011,.009,.011]:[.51,.28,.036,.027,.022])[l];
    c.fillStyle=l<2?p.dim:l===4?p.bright:p.hue;
    c.globalAlpha=opacity*(screenR>36?[.037,.025,.42,.36,.36]:[.08,.12,.56,.49,.41])[l];
    c.beginPath();
    let oldX=0,oldY=0;
    for(let j=0;j<2;j++){
      for(let i=0;i<=end;i++){
        const k=j?end-i:i,b=path[k];
        const dr=(j?1:-1)*width*(1-k/end)**1.35;
        const lateral=side*b.across+b.along+dr;
        const px=b.x+b.nx*lateral,py=b.y+b.ny*lateral;
        if(!j&&!i)c.moveTo(px,py);
        else c.quadraticCurveTo(oldX,oldY,(oldX+px)*.5,(oldY+py)*.5);
        oldX=px;oldY=py;
      }
    }
    c.closePath();c.fill();
  }
  for(let i=2;i<n;i+=2){
    const b=path[i],offset=b.along+b.across*Math.sin(a.id+i*13);
    const px=b.x+b.nx*offset,py=b.y+b.ny*offset;
    const size=r*(.1+.18*(1-b.u))*(.83+.28*Math.sin(i*15+wave));
    c.globalAlpha=opacity*(1-b.u)*(screenR>36?.49:.78);
    c.drawImage(p.spark,px-size,py-size,size*2,size*2);
  }
  c.restore();
}

// The microscope and the side view read the same water/ground transition,
// genotypes and stride phase. This remains available without WebGL.
function appendages(c,a,x,y,r,t,opacity,detail){
  const b=a.groundBlend,u=a.g,number=a.pairs,ink=a.colour;
  const phase=(a.walkCycle+(a.onLand?(t*HZ%1)*Math.hypot(a.f[18],a.f[19])/(HZ*r*1.12):0))*TAU;
  c.save();c.translate(x,y);c.rotate(a.f[21]);c.scale(r,r);
  c.lineCap=c.lineJoin='round';
  for(let sign of [-1,1])for(let i=0;i<number;i++){
    const s=i/(number-1)-.5,hx=s*1.32,hy=sign*.57,step=phase+Math.PI*(i+(sign===1?1:0)),
      leg=.8+.4*u[5],lift=Math.max(0,Math.sin(step));
    if(b<.97){
      c.save();c.translate(hx,hy);
      c.rotate(sign*(-.25+.38*Math.sin(t*3+i)));
      const size=.53+u[4]*.95;
      const ripple=.14*Math.sin(i*3+t*2),tip=-.91*size-.13*ripple;
      const depth=.62+.35*u[5]+ripple,macro=r>34,alpha=opacity*(1-b);
      c.scale(1,sign);c.lineWidth=macro?.011:.051;c.fillStyle=ink;c.strokeStyle=ink;
      if(macro){
        const p=cellOptics.inks(a),gel=c.createLinearGradient(.25,0,tip,depth);
        gel.addColorStop(0,ink+'14');gel.addColorStop(.32,p.cloud);
        gel.addColorStop(.53,p.silk);gel.addColorStop(.67,p.back);
        gel.addColorStop(.88,p.hot);gel.addColorStop(1,p.bright);
        c.fillStyle=gel;
      }
      c.globalAlpha=alpha*(macro?.71:.32);
      c.beginPath();c.moveTo(.4,-.1);
      c.bezierCurveTo(.31,.96+ripple,tip+.17,depth-.14,tip,depth);
      c.bezierCurveTo(tip+.33,depth-.33,-.41,.19,-.43,-.13);c.closePath();c.fill();c.stroke();
      if(macro){
        c.save();c.clip();c.globalCompositeOperation='lighter';
        c.strokeStyle=ink;c.lineWidth=.008;c.globalAlpha=alpha*.29;c.beginPath();
        for(let k=0;k<=12;k++){
          const j=k/12+.014*Math.sin(2.77*k+.84*i);
          c.moveTo(.4-.81*j,-.11);
          c.bezierCurveTo(.35-j,.91+ripple-.62*j,tip+.18+j*.51,depth-.07-.55*j,tip,depth);
        }
        c.stroke();
        // Folded tissue is bright where it overlaps. Texture is pinned to
        // the fluke so the veins and the stroma turn and billow together.
        c.globalAlpha=alpha*.39;
        c.drawImage(cellOptics.mist(a.clan),tip,-.13,.43-tip,depth+.36);
        const p=cellOptics.inks(a);
        c.globalAlpha=alpha*.49;
        c.drawImage(p.pearl,tip*.63-.24,depth*.78-.24,.48,.48);
        c.drawImage(p.light,tip*.39-.38,depth*.57-.38,.76,.76);
        c.globalAlpha=alpha*.58;
        c.strokeStyle=p.bright;c.lineWidth=.013;c.beginPath();
        c.moveTo(.05,-.08);c.bezierCurveTo(-.08,.58+ripple,tip+.35,depth-.25,tip,depth);
        c.stroke();
        c.strokeStyle='#beefff';c.lineWidth=.006;c.globalAlpha=alpha*.23;
        c.beginPath();
        for(let k=1;k<=5;k++){
          const j=k/5;
          c.moveTo(.4-.74*j,-.11);
          c.bezierCurveTo(.32-j,.67+ripple-.56*j,tip+.34+j*.34,depth-.54*j,tip-.2,depth+.32);
        }
        c.stroke();c.restore();
      }
      c.restore();
    }
    if(b>.02){
      const kneeX=hx+s*.37-.12+.13*Math.cos(step),kneeY=sign*(.82+lift*.10)*leg;
      const footX=hx+s*.63+.24*Math.cos(step),footY=sign*(1.17-.12*lift)*leg;
      c.globalAlpha=opacity*b;
      const widths=[.298,.196,.022];
      const colors=['#071527',ink,'#edffff'];
      for(let k=0;k<3;k++){
        c.beginPath();c.moveTo(hx,hy);c.quadraticCurveTo(kneeX,kneeY,footX,footY);
        c.lineWidth=widths[k];c.strokeStyle=colors[k];c.stroke();
      }
      if(r>28){
        const p=cellOptics.inks(a);
        c.globalCompositeOperation='lighter';
        c.globalAlpha=opacity*b*.42;
        c.drawImage(p.light,kneeX-.24,kneeY-.24,.48,.48);
        c.drawImage(p.light,footX-.24,footY-.24,.48,.48);
        c.globalCompositeOperation='source-over';c.globalAlpha=opacity*b;
      }
      c.fillStyle=ink;circle(c,footX,footY,.098);
      if(r>10)for(let j=-1;j<=1;j++)circle(c,footX+j*.066,footY+sign*(.085-.03*Math.abs(j)),.056);
    }
  }
  if(detail||r>11){
    const l=.47+u[1]*.86;
    const macro=r>34,p=cellOptics.inks(a);
    c.globalAlpha=opacity*.72;c.lineWidth=macro?.012:.039;c.strokeStyle=ink;c.fillStyle='#d7ffff';
    for(let sign of [-1,1]){
      const end=1+l*.74-b*(.48+l*.55),off=sign*(.4+.28*Math.sin(t*1.7+sign)+.45*u[1]+b*.43);
      c.beginPath();c.moveTo(.58,sign*.33);c.quadraticCurveTo(1.11,.48*sign,end,off);c.stroke();
      if(macro){
        c.save();c.translate(end,off);c.globalCompositeOperation='lighter';
        c.drawImage(p.light,-.25,-.25,.5,.5);c.drawImage(p.vacuole,-.115,-.115,.23,.23);
        c.fillStyle='#ffcf93';circle(c,0,0,.03);c.restore();
      }else circle(c,end,off,.07);
    }
  }
  c.restore();
}
function drawPortrait(ctx,a,r,tm){
  if(!a)return;
  const frame=Object.create(a);
  Object.defineProperty(frame,'f',{value:a.f.slice(0,136)});
  frame.f[21]=-.37;frame.f[18]=frame.f[19]=0;frame.f[23]=0;frame.f[20]=80;
  frame.f[24]=a.f[24];
  organism(ctx,frame,ctx.canvas.width*.5,ctx.canvas.height*.5,r*(a.onLand?.85:1),tm,1,true);
}
