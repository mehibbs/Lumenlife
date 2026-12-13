// The observer can change a place, never assign an individual a command.
const blessings=[
 {name:'Bloom',text:'Scatter food now and for 25 seconds.',ink:'#93fbb2',symbol:'star'},
 {name:'Sanctuary',text:'Prevent siphoning and ease energy costs for 25 seconds.',ink:'#82deff',symbol:'orbit'},
 {name:'Blight',text:'Strip away loose food and drain energy for 18 seconds.',ink:'#ff8dad',symbol:'pulse'}
];
let brush=0,brushPoint=null;
function cancelInfluence(){
  brush=0;brushPoint=null;
  $('placement').hidden=true;root.classList.remove('placing');renderNow=true;
}
function openInfluence(){
  if(brush){cancelInfluence();return}
  if(pop==='influence'){hidePopup();return}
  tour.stop();
  const w=time.view,[stock,clock]=w.energyStock;
  const badge='●'.repeat(stock)+'○'.repeat(3-stock);
  const hint=time.isPast?'Replay is read-only. Branch from here to change the future.':stock===3?'One charge per nudge. Charges return over time.':('Next charge in '+Math.ceil(28-clock/HZ)+' simulated seconds.');
  const buttons=blessings.map((v,i)=>'<button style="--ink-zone:'+v.ink+'" data-kind="'+(i+1)+'" '+(stock<1||time.isPast?'disabled':'')+'>'+icon(v.symbol)+'<span><strong>'+v.name+'</strong><em>'+v.text+'</em></span></button>').join('');
  showPopup('influence',$('influence'),'<div class="influenceList"><div><b>Nudge the world</b><span>'+badge+'</span></div>'+buttons+'<small>'+hint+'</small>'+(time.isPast?menuButton('fork','fork','Branch from here'):'')+'</div>','left');
  popup.onclick=e=>{
    const key=e.target.closest('button');
    if(!key)return;
    hidePopup();
    if(key.dataset.task==='fork'){createDialog(true);return}
    brush=Number(key.dataset.kind);if(!brush)return;
    const v=blessings[brush-1];
    $('placement').innerHTML='<i style="color:'+v.ink+'">'+icon(v.symbol)+'</i>'+v.name+' · Choose a patch '+icon('close',15);
    $('placement').hidden=false;root.classList.add('placing');renderNow=true;hintDone();
  };
}
function patchPosition(px,py){
  const point=scene.in3d?scene.shore.worldPoint(px,py,scene):scene.toWorld(px,py);
  if(!point||point[0]<0||point[0]>W||point[1]<0||point[1]>H)return null;
  return point;
}
function stampPatch(x,y){
  const p=patchPosition(x,y);
  if(!p){message('Choose a point inside the habitat.');return}
  if(time.cast(brush,...p)){
    const v=blessings[brush-1];cancelInfluence();
    message(v.name+' · '+v.text);update(true);
    lastSaveTick=-1;autosave();
  }else{cancelInfluence();message('No charge available. Wait for a charge in live time.')}
}
function patchOverlay(sc,w){
  const c=sc.c,list=w.zones;
  if(brush&&brushPoint)list.push({x:brushPoint[0],y:brushPoint[1],kind:brush,preview:true});
  c.save();c.setTransform(sc.dpr,0,0,sc.dpr,0,0);
  for(const patch of list){
    const v=blessings[patch.kind-1];
    const px=(x,y)=>sc.in3d?sc.shore.point(x,sc.shore.heightAt(x,y)+2,y,sc):{px:sc.ox+(x-sc.cx)*sc.sx*sc.z,py:sc.oy+(y-sc.cy)*sc.sy*sc.z,inView:true};
    const center=px(patch.x,patch.y);
    if(!center.inView)continue;
    const x=center.px,y=center.py;
    const r=159*sc.sc*sc.z;
    if(!sc.in3d||patch.preview){
      c.beginPath();
      if(sc.in3d){
        let all=true;
        for(let k=0;k<=42;k++){
          const angle=TAU*k/42,p=px(patch.x+159*Math.cos(angle),patch.y+159*Math.sin(angle));
          if(!p.inView)all=false;
          if(!k)c.moveTo(p.px,p.py);else c.lineTo(p.px,p.py);
        }
        if(!all)c.beginPath();
      }else c.ellipse(x,y,159*sc.sx*sc.z,159*sc.sy*sc.z,0,0,TAU);
      c.lineWidth=1.3;c.strokeStyle=v.ink+(patch.preview?'ed':'8a');c.fillStyle=v.ink+(patch.preview?'1e':'0f');
      c.setLineDash(patch.preview?[7,6]:[]);c.stroke();c.fill();
    }
    const label=patch.preview?v.name:v.name+' · '+Math.ceil((patch.end-w.tick)/HZ)+'s';
    c.font='600 12px "Segoe UI",sans-serif';c.textAlign='center';
    const wd=c.measureText(label).width+24,yy=clamp(y-Math.min(84,r*.7),65,sc.h-64);
    c.fillStyle='#041526db';c.beginPath();c.roundRect(x-wd/2,yy-16,wd,23,10);c.fill();
    c.fillStyle=v.ink;c.fillText(label,x,yy);
  }
  c.restore();
}
