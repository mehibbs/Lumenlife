// A non-modal tour. Never advances or seeks a world, edits a Lume or spends
// a charge. The camera and interface are the only things it can change.
class LivingTour {
  constructor(){
    this.active=false;this.busy=false;this.index=0;this.count=6;
    this.box=document.createElement('div');
    this.box.id='living-tour';this.box.hidden=true;
    this.box.innerHTML='<div class="lt-focus"></div>'+
      '<section role="region" aria-label="Guided tour"><div class="lt-head">'+
      '<span class="lt-track"></span><span class="lt-count"></span>'+
      '<button type="button" data-tour="skip" title="Leave tour">Skip tour</button></div>'+
      '<div aria-live="polite"><h2></h2><p></p></div>'+
      '<div class="lt-controls">'+
      '<button type="button" data-tour="back" title="Previous step" aria-label="Previous step">'+panel.icon('back',15)+'</button>'+
      '<button type="button" data-tour="film">Witness landfall</button>'+
      '<button type="button" data-tour="next"></button></div></section>';
    $('universe').appendChild(this.box);
    this.card=this.box.querySelector('section');
    this.mark=this.box.querySelector('.lt-focus');
    this.next=this.card.querySelector('[data-tour="next"]');
    this.back=this.card.querySelector('[data-tour="back"]');
    this.film=this.card.querySelector('[data-tour="film"]');
    this.card.querySelector('.lt-track').innerHTML='<i></i>'.repeat(this.count);
    this.box.addEventListener('click',e=>{
      const action=e.target.closest('[data-tour]')?.dataset.tour;
      if(!action)return;
      if(action==='back')this.go(this.index-1);
      else if(action==='next'){
        if(this.index===this.count-1)this.stop();
        else this.go(this.index+1);
      }else if(action==='skip')this.stop();
      else if(action==='film'&&typeof witnessLandfall==='function'){this.stop();witnessLandfall()}
    });
    // Choosing another task dismisses the hint immediately, so it never covers
    // menus, editing tools, or the camera when switching worlds or lenses.
    document.addEventListener('pointerdown',e=>{
      if(!this.active||e.target.closest('#living-tour'))return;
      if(e.target.closest('#worldButton,#guide,#notes,#popup,#modal,#cinema,#layers,#sound,#influence,#lens,#showPanel,.ob-collapse,[data-ob="back"],[data-ob="tab"],[data-ob="replay"],[data-ob="follow"]'))this.stop();
    },true);
    window.addEventListener('resize',()=>{if(this.active)requestAnimationFrame(()=>this.update())});
  }
  start(hero=0){
    if(!time||opening)return false;
    if(this.active)this.stop();
    hidePopup();
    if(root.classList.contains('cinema'))cinema(false);
    this.firstSubject=hero;this.session=time;this.active=true;this.box.hidden=false;
    this.creature=0;
    root.classList.add('touring');
    if(innerWidth<735)panelVisible(false);
    this.go(0);return true;
  }
  stop(){
    if(!this.active)return;
    cancelAnimationFrame(this.tracker);
    this.active=false;this.box.hidden=true;this.session=null;
    this.mark.hidden=true;root.classList.remove('touring');
  }
  nearest(){
    const w=time.view,field=scene.fieldW||innerWidth;
    const candidates=(scene.points||[]).filter(p=>p.a&&w.get(p.a.id)&&
      p.px>60&&p.px<field-50&&p.py>80&&p.py<innerHeight-130);
    const score=p=>Math.hypot(p.px-field*.53,p.py-innerHeight*.42)+(p.a.n[1]?0:80);
    const target=candidates.sort((a,b)=>score(a)-score(b))[0];
    return target?.a.id||w.life.find(a=>a.n[1])?.id||w.life[0]?.id||0;
  }
  go(index){
    if(!this.active)return;
    this.busy=true;
    try{
      cancelAnimationFrame(this.tracker);
      this.index=clamp(index,0,this.count-1);
      const w=time.view;
      if(this.index===0){
        this.preselected=scene.select;
        this.creature=w.get(this.firstSubject)?.id||w.get(this.creature)?.id||w.get(scene.select)?.id||this.nearest();
        this.firstSubject=0;
        const track=()=>{if(this.active&&this.index===0){const target=scene.points?.find(p=>p.a.id===this.creature);if(target&&!this.mark.hidden)this.mark.style.transform='translate('+(target.px-this.radius)+'px,'+(target.py-this.radius)+'px)';this.tracker=requestAnimationFrame(track)}};
        this.tracker=requestAnimationFrame(track);
      }else if(this.index<=3){
        // Keep one individual through the tour. Founders have their own
        // explanation even when other families already have offspring.
        const chosen=w.get(this.creature)||w.get(scene.select)||w.life[0];
        if(chosen){
          this.creature=chosen.id;
          if(scene.select!==chosen.id||panel.id!==chosen.id)select(chosen.id);
          if(root.classList.contains('closed'))panelVisible(true);
          panel.mode=this.index===3?'Learning':'Profile';
          panel.update(time,scene,true);
          panel.body.scrollTop=0;
          const visible=this.index===1?'.ob-bio':this.index===2?'.ob-comparison,.ob-trait-block':'.ob-learning';
          const target=panel.body.querySelector(visible);
          if(target&&target.getBoundingClientRect().bottom>panel.body.getBoundingClientRect().bottom)
            panel.body.scrollTop+=target.getBoundingClientRect().top-panel.body.getBoundingClientRect().top;
        }
      }
      if(this.index>=4&&innerWidth<740&&!root.classList.contains('closed'))panelVisible(false);
      this.text();
      this.place();
      this.card.classList.remove('lt-animate');void this.card.offsetWidth;
      this.card.classList.add('lt-animate');
    }finally{this.busy=false}
  }
  text(){
    const a=time.view.get(this.creature),n=a?.name||'this Lume',step=this.index;
    let heading,body,target,next;
    switch(step){
      case 0:
        heading='Meet a Lume';
        body=a?'The larger lights are Lumes. Select any one to inspect it, or meet '+n+' in the ring.':'A new population will appear after extinction. Learn what to watch for as the world fills up.';
        next=a?'Meet '+n:'Continue';target='creature';break;
      case 1:
        heading='Energy keeps them alive';
        body='A pale mote feeds one Lume. It takes two to open a pearl. The white mark at 99 is the energy an adult needs to divide.';
        next=a?.n[1]?'See the family':'See the traits';target='[data-part="energy"]';break;
      case 2:
        heading=a?.n[1]?'Look for a change':'A first generation';
        body=a?.n[1]?'Compare '+n+' with its parent, '+nameOf(a.n[1])+'. A white tick on a trait bar shows the parent’s score.':n+' is a founder. These traits can pass to the next generation. Open an offspring’s profile to see both bodies side by side.';
        next='Explore learning';target='.ob-comparison,.ob-trait-block';break;
      case 3:
        heading='Learning lasts';
        body='See how the same situation looks to the brain at birth and today. Young Lumes can copy adults and pass on some of what they learn.';
        next='Learn to replay';target='.ob-learning';break;
      case 4:
        heading='Catch a missed encounter';
        body='Change speed or pause. Drag the timeline back up to five minutes to replay an encounter. Press End or select Replay to return to the present.';
        next='Your influence';target='#deck';break;
      case 5:
        heading='A touch of influence';
        body='Choose a power and a place. Bloom adds food, Sanctuary protects and Blight drains energy. Charges refill over time. Try the 3D lens when the tide falls.';
        next='Finish';target='#influence';break;
    }
    this.target=target;
    this.card.querySelector('h2').textContent=heading;
    this.card.querySelector('p').textContent=body;
    this.card.querySelector('.lt-count').textContent=(step+1)+' / '+this.count;
    this.card.querySelectorAll('.lt-track i').forEach((i,n)=>i.classList.toggle('lt-lit',n<=step));
    this.card.querySelector('[data-tour="skip"]').hidden=step===this.count-1;
    this.back.hidden=step===0;this.film.hidden=step!==this.count-1||typeof witnessLandfall!=='function';
    this.next.textContent=next;
    if(step!==this.count-1)this.next.insertAdjacentHTML('beforeend',panel.icon('right',13));
  }
  update(){
    if(!this.active||this.busy)return;
    if(this.session!==time||opening||$('modal')?.open||root.classList.contains('cinema')||!$('popup')?.hidden){this.stop();return}
    if(this.index===0){
      if(scene.select&&scene.select!==this.preselected&&time.view.get(scene.select)){
        this.creature=scene.select;this.go(1);return;
      }
      if(!time.view.get(this.creature)&&time.view.count){this.creature=this.nearest();this.text()}
    }else if(this.index<=3){
      if(!time.view.get(this.creature)||root.classList.contains('closed')){
        if(!time.view.count){this.stop();return}
        this.creature=scene.select||this.nearest();
        this.go(0);return;
      }
      if(scene.select&&scene.select!==this.creature){
        this.creature=scene.select;this.go(1);return;
      }
      if(this.index<3&&panel.mode==='Learning'){this.go(3);return}
      if(!scene.select||panel.mode!==(this.index===3?'Learning':'Profile')){this.stop();return}
    }
    this.place();
  }
  place(){
    if(!this.active)return;
    const vw=innerWidth,vh=innerHeight,gap=16;
    const width=this.card.offsetWidth,height=this.card.offsetHeight;
    const dim=innerWidth<=735,visible=!root.classList.contains('closed');
    const dock=$('deck').getBoundingClientRect(),side=$('panel').getBoundingClientRect();
    const inPanel=this.index>0&&this.index<4;
    const worldRight=visible&&!dim?side.left:vw;
    const point=this.index===0?scene.points?.find(p=>p.a?.id===this.creature):null;
    let rect=null;
    if(point){
      const r=this.radius=Math.max(19,Math.min(110,(point.r||13)*scene.z*scene.sc*1.55+7));
      rect={left:point.px-r,right:point.px+r,top:point.py-r,bottom:point.py+r};
      if(point.px<0||point.px>worldRight||point.py<60||point.py>vh-110)rect=null;
    }else if(this.index>0){
      const el=inPanel?panel.body.querySelector(this.target):document.querySelector(this.target);
      if(el&&el.getClientRects().length)rect=el.getBoundingClientRect();
      if(rect&&inPanel){
        const host=panel.body.getBoundingClientRect();
        const top=Math.max(host.top,rect.top),bottom=Math.min(host.bottom,rect.bottom);
        rect=bottom-top<24?null:{left:rect.left,right:rect.right,top,bottom};
      }
    }
    let x=vw/2-width/2,y=vh-height-120;
    if(this.index===0){
      x=dim?(vw-width)/2:Math.max(gap,Math.min(84,worldRight-width-gap));
      y=dim?dock.top-height-gap:78;
      if(rect&&rect.left<x+width+12&&rect.right>x-12&&rect.top<y+height+12&&rect.bottom>y-12){
        const opposite=dim?72:dock.top-height-gap;
        if(opposite>55)y=opposite;
      }
    }else if(inPanel){
      x=side.left-width-gap;
      y=rect?(rect.top+rect.bottom-height)/2:80;
      if(x<gap){
        x=(vw-width)/2;
        y=rect&&rect.top>vh*.5?60:vh-height-10;
      }else y=clamp(y,68,Math.max(68,dock.top-height-gap));
    }else if(this.index===4){
      x=(dock.left+dock.right-width)/2;y=dock.top-height-gap;
    }else{
      x=rect?rect.right+gap:(vw-width)/2;
      y=rect?(rect.top+rect.bottom-height)/2:dock.top-height-gap;
      if(x+width>vw-10){
        x=(vw-width)/2;
        y=rect?.bottom+14<dock.top-height?rect.bottom+gap:(rect?.top||dock.top)-height-gap;
      }else y=clamp(y,68,Math.max(68,dock.top-height-gap));
    }
    this.card.style.left=Math.round(clamp(x,9,vw-width-9))+'px';
    this.card.style.top=Math.round(clamp(y,9,vh-height-9))+'px';
    this.mark.hidden=!rect;
    if(rect){
      const pad=this.index===0?0:5;
      this.mark.style.transform='translate('+Math.round(rect.left-pad)+'px,'+Math.round(rect.top-pad)+'px)';
      this.mark.style.width=(rect.right-rect.left+pad*2)+'px';
      this.mark.style.height=(rect.bottom-rect.top+pad*2)+'px';
      this.mark.classList.toggle('lt-point',this.index===0);
      this.mark.classList.toggle('lt-deck',this.index===4);
    }
  }
}
