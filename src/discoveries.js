// Discovery cards use logged encounters and measurements. They never request
// extra simulation ticks or consume a random draw. Only explicit clicks seek.
class DiscoveryFeed {
  constructor(){
    this._enabled=true;
    const el=this.el=document.createElement('div');
    el.id='discoveries';el.hidden=true;
    el.innerHTML='<svg class="dc-lead" aria-hidden="true"><path/><circle r="3"/></svg>'+
      '<section class="dc-card" aria-label="New discovery">'+
      '<div class="dc-label"><i></i><strong></strong><time></time><button data-dc="close" aria-label="Dismiss discovery" title="Dismiss discovery">'+icon('close',15)+'</button></div>'+
      '<div aria-live="polite" aria-atomic="true"><h3></h3><p></p></div>'+
      '<div class="dc-links"><button data-dc="watch">'+icon('play',12)+'Replay</button>'+
      '<button data-dc="see"><span></span><svg width="12" height="12" viewBox="0 0 12 12" aria-hidden="true"><path d="m4 2 4 4-4 4" fill="none" stroke="currentColor" stroke-width="1.4" stroke-linejoin="round" stroke-linecap="round"/></svg></button></div>'+
      '<div class="dc-meter"></div></section>';
    this.card=el.querySelector('section');
    this.lead=el.querySelector('.dc-lead');
    this.watch=el.querySelector('[data-dc=watch]');
    this.inspect=el.querySelector('[data-dc=see]');
    $('universe').appendChild(el);
    this.reset();
    el.addEventListener('click',e=>{
      const task=e.target.closest('[data-dc]')?.dataset.dc;
      const current=this.current,t=this.session;
      if(!task||!current)return;
      this.close();
      if(task==='watch')replay(current.event);
      if(task==='see'){
        if(t.view.get(current.subject))select(current.subject);
        else message(nameOf(current.subject,t.seed)+' is no longer alive. Look in Events to replay this moment.');
      }
    });
    this.card.addEventListener('keydown',e=>{
      if(e.key==='Escape'){e.stopPropagation();this.close()}
    });
    window.addEventListener('resize',()=>{if(this.current&&!this.place())this.close()});
  }
  get enabled(){return this._enabled}
  set enabled(value){
    this._enabled=!!value;
    if(!this._enabled){this.pending=null;this.close()}
  }
  reset(){
    this.session=null;this.current=null;this.pending=null;this.el.hidden=true;
    this.shown=new Map();this.next=0;this.ready=0;
  }
  close(){
    this.current=null;this.el.hidden=true;
    this.ready=Math.max(this.ready,performance.now()+6500);
  }
  // Identify the biggest inherited change, comparing the child to its stored
  // parent genes. Both scores refer to birth and remain true after a death.
  birth(t,e,offer){
    const a=t.live.get(e.a),m=nameOf(e.a,t.seed),p=nameOf(e.b,t.seed);
    if(!a||a.n[1]!==e.b)return;
    const original=a.parentBody;
    if(!original)return;
    const facts=TRAITS.map((trait,i)=>{
      const before=Math.round(original.g[i]*100),after=Math.round(a.g[i]*100);
      return {i,trait,before,after,d:Math.abs(after-before)};
    }).sort((x,y)=>y.d-x.d);
    const v=facts[0];
    // A population comparison is a snapshot of the living cohort at the
    // observation time, which can be several ticks past the birth at 30×.
    const w=t.live;
    if(w.count>=12&&(v.d>=7||a.pairs!==original.pairs)){
      let solitary=true,highest=true,lowest=true;
      for(let j=0;j<w.count;j++){
        const other=w.slots[j];if(other===a)continue;
        const score=Math.round(other.g[v.i]*100);
        if(other.pairs===a.pairs)solitary=false;
        if(score>=v.after)highest=false;
        if(score<=v.after)lowest=false;
      }
      if(solitary&&a.pairs!==original.pairs)
        offer('legs',107,'A rare set of legs',
          'Of '+w.count+' living Lumes, only '+m+' had '+2*a.pairs+' legs. Its parent '+p+' had '+2*original.pairs+'.','Inheritance','dna',e.a,w.tick);
      if(v.d>=7&&(highest||lowest))
        offer('extreme',97,(highest?'Highest':'Lowest')+' '+v.trait.toLowerCase()+' score',
          m+' scored '+v.after+' out of 100, '+(highest?'above':'below')+' every other living Lume. Its parent '+p+' scored '+v.before+'.','Inheritance','dna',e.a,w.tick);
    }
    if(a.pairs!==original.pairs){
      const change=a.pairs>original.pairs?'More':'Fewer';
      offer('legs',87,change+' legs than its parent',
        m+' has '+(2*a.pairs)+' legs. Its parent '+p+' has '+(2*original.pairs)+'.'+
        (a.onLand?'':' They unfold on land.'),'Inheritance','dna');
    }
    if(v.d>=14){
      offer('shift',91,v.trait+' changed by '+v.d+' points',
        m+' scored '+v.after+' out of 100. Its parent '+p+' scored '+v.before+'.','Inheritance','dna');
    }
    if(v.d>=3&&!this.shown.size){
      const raised=v.after>v.before;
      offer('offspring',35,'A family difference',
        m+' inherited a '+(raised?'higher':'lower')+' '+v.trait.toLowerCase()+' score than '+p+' ('+v.after+' vs '+v.before+').','Generation '+a.n[3],'fork');
    }
  }
  consider(t,e,now){
    const w=t.live,m=nameOf(e.a,t.seed),p=nameOf(e.b,t.seed);
    const offer=(key,priority,title,body,tag,glyph,subject=e.a,tick=e.t)=>{
      const last=this.shown.get(key);
      if(last!==undefined&&now-last<(priority>=80?38000:75000))return;
      if(this.pending&&this.pending.priority>=priority)return;
      this.pending={event:e,tick,subject,key,priority,title,body,tag,glyph,seen:now};
    };
    if(e.type===2)this.birth(t,e,offer);
    if(e.type===13)offer('branch',110,'A new '+CLANS[e.ca]+' lineage',
      m+' was born into a new colour line after a large mutation. Its parent '+p+' belongs to '+CLANS[e.cb]+'.','New branch','fork');
    if(e.type===17)offer('shore',82,'Born on dry ground',
      m+' was born on land with '+e.extra*2+' legs. '+p+' is its parent.','Land birth','wave');
    if(e.type===4||e.type===6||e.type===7){
      // Scan only backwards from the trigger. Even during fast-forward, a
      // later event cannot contribute evidence for an earlier observation.
      for(let i=t.log.length-1;i>=0;i--){
        const o=t.log[i];
        if(o.k>=e.k||o.type!==e.type||o.t>=e.t)continue;
        if(o.t<t.first||o.t<e.t-ROLL)break;
        if(e.type===4&&((o.a===e.b&&o.b===e.a)||(o.a===e.a&&o.b===e.b))){
          offer('pair',76,'Another pearl together',
            m+' and '+p+' opened two pearls together, '+this.span(e.t-o.t)+' apart.','Cooperation','bond');break;
        }
        if(e.type===6&&o.a===e.b&&o.b!==e.a){
          offer('lesson',73,'From pupil to mentor',
            p+' copied '+nameOf(o.b,t.seed)+'. '+this.span(e.t-o.t,true)+' later, '+m+' copied '+p+'.','Learning','lesson',e.b);break;
        }
        if(e.type===7&&o.a===e.b&&o.b===e.a){
          offer('gift',65,'A gift returned',
            p+' gave '+m+' energy. '+this.span(e.t-o.t,true)+' later, '+m+' gave some back.','Sharing','share');break;
        }
      }
    }
    // In a new world, highlight the first few ways to observe behaviour.
    if(w.tick<=80*HZ&&!this.shown.size){
      if(e.type===6&&e.ca!==e.cb)
        offer('example',19,'A lesson across lineages',
          m+' of '+CLANS[e.ca]+' copied '+p+' of '+CLANS[e.cb]+' after watching an energy gain.','Learning','lesson');
      if(e.type===4)
        offer('example',20,'A shared discovery',
          m+' and '+p+' reached a pearl together. Each gained up to '+e.extra+' energy.','Cooperation','bond');
    }
  }
  span(ticks,first=false){
    const s=Math.round(ticks/HZ);
    if(ticks<HZ)return first?'Less than a second':'less than a second';
    return s===1?'1 second':s<60?s+' seconds':Math.floor(s/60)+'m'+(s%60?' '+s%60+'s':'');
  }
  blocked(){
    return !!opening||!!tour.active||!!$('modal').open||
      !$('popup').hidden||root.matches('.opening,.placing,.touring')||
      !$('toast').hidden||!$('loading').hidden;
  }
  update(t,sc){
    const now=performance.now();
    if(this.session!==t){
      this.reset();this.session=t;
      // Never emit a backlog from an opened file or a fork.
      this.next=t.nextEvent;this.ready=now+2500;
    }
    this.scene=sc;
    if(!this._enabled||t.isPast||document.hidden||root.matches('.cinema')){
      this.next=t.nextEvent;this.pending=null;
      if(this.current)this.close();
      return;
    }
    if(this.pending&&(this.pending.event.t<t.first||now-this.pending.seen>16000))this.pending=null;
    if(t.nextEvent>this.next){
      // Avoid waking from a background tab with a five-minute queue. Earlier
      // encounters are still available as evidence for a fresh observation.
      const cutoff=Math.max(t.first,t.live.tick-12*HZ);
      for(let i=Math.max(0,t.log.length-Math.min(128,t.nextEvent-this.next));i<t.log.length;i++){
        const e=t.log[i];if(e.k<this.next||e.t<cutoff)continue;
        if(e.type!==2&&e.type!==4&&e.type!==6&&e.type!==7&&e.type!==13&&e.type!==17)continue;
        this.consider(t,e,now);
      }
      this.next=t.nextEvent;
    }
    if(this.blocked()){
      if(this.current)this.close();
      this.ready=Math.max(this.ready,now+2250);return;
    }
    if(this.current){
      const elapsed=now-this.current.opened,hover=this.card.matches(':hover,:focus-within');
      const ttl=hover?16000:9500;
      if(this.current.event.t<t.first||elapsed>ttl){this.close();return}
      if(this.layout!==root.className&&!this.place()){this.close();return}
      this.inspect.hidden=!t.live.get(this.current.subject);
      this.el.classList.toggle('dc-end',elapsed>ttl-450);
      this.card.style.setProperty('--left',String(Math.max(0,1-elapsed/9500)));
      this.connect();return;
    }
    if(this.pending&&now>=this.ready){
      const d=this.pending;
      this.current=d;d.opened=now;
      const c=this.card;
      this.el.style.setProperty('--accent',COLORS[d.subject===d.event.a?d.event.ca:d.event.cb]);
      c.querySelector('i').innerHTML=icon(d.glyph,15);
      c.querySelector('strong').textContent=d.tag;
      c.querySelector('time').textContent=fmtTime(d.tick).replace(/^00:/,'');
      c.querySelector('time').title='Observation time';
      this.watch.title='Replay the event at '+fmtTime(d.event.t).replace(/^00:/,'');
      c.querySelector('h3').textContent=d.title;
      c.querySelector('p').textContent=d.body;
      this.inspect.hidden=!t.live.get(d.subject);
      this.inspect.querySelector('span').textContent='Inspect '+nameOf(d.subject,t.seed);
      this.el.classList.remove('dc-end');this.el.hidden=false;c.style.setProperty('--left','1');
      if(!this.place()){this.current=null;this.el.hidden=true;return}
      this.pending=null;this.shown.set(d.key,now);
    }
  }
  marker(){
    const sc=this.scene;
    const p=sc?.points?.find(o=>o.a.id===this.current?.subject);
    if(!p)return null;
    const radius=Math.max(14,(p.screenR||p.r*sc.sc*sc.z)*1.47+5);
    return {x:p.px,y:p.py,r:radius};
  }
  // Keep controls stationary. Only the leader follows the subject.
  place(){
    this.layout=root.className;
    const bound=this.bounds=this.freeArea();
    const {left,right,top,bottom}=bound;
    const w=this.card.offsetWidth,h=this.card.offsetHeight,gap=28;
    if(right-left<w||bottom-top<h){this.el.hidden=true;return false}
    const p=this.marker();
    let x=left,y=top;
    if(p&&this.inside(p)){
      const dx=p.r+gap;
      if(p.x+dx+w<=right)x=p.x+dx;
      else if(p.x-dx-w>=left)x=p.x-dx-w;
      else x=clamp(p.x-w*.5,left,right-w);
      if(p.x>x-p.r&&p.x<x+w+p.r){
        if(p.y+dx+h<=bottom)y=p.y+dx;
        else if(p.y-dx-h>=top)y=p.y-dx-h;
        else y=p.y>(top+bottom)/2?top:bottom-h;
      }else y=clamp(p.y-h/2,top,bottom-h);
    }
    this.card.style.left=Math.round(x)+'px';this.card.style.top=Math.round(y)+'px';
    this.connect();return true;
  }
  freeArea(){
    const rect=name=>$(name)?.getBoundingClientRect();
    const bar=rect('bar'),side=rect('panel'),deck=rect('deck'),tools=rect('viewTools');
    const lens=rect('lensTools'),tab=rect('showPanel');
    const hint=$('hint').style.opacity==='0'?null:rect('hint');
    return {
      top:Math.max(bar?.bottom||0,lens?.bottom||0,tab?.bottom||0)+12,
      bottom:Math.min(innerHeight,deck?.top||innerHeight,hint?.top||innerHeight)-14,
      left:Math.max(12,(tools?.right||4)+10),
      right:Math.min(innerWidth,side?.left||innerWidth)-12
    };
  }
  inside(p){
    const {left,right,top,bottom}=this.bounds;
    return p.x>=left&&p.x<=right&&p.y>=top&&p.y<=bottom;
  }
  connect(){
    const p=this.marker(),line=this.lead;
    line.style.visibility='hidden';
    if(!p||!this.inside(p))return;
    const rect=this.card.getBoundingClientRect();
    const x=clamp(p.x,rect.left+5,rect.right-5),y=clamp(p.y,rect.top+5,rect.bottom-5);
    const dist=Math.hypot(p.x-x,p.y-y);
    if(dist<p.r+12||dist-p.r>180)return;
    const tx=p.x+(x-p.x)*p.r/dist,ty=p.y+(y-p.y)*p.r/dist;
    line.firstElementChild.setAttribute('d','M'+x+' '+y+' L'+tx+' '+ty);
    const dot=line.lastElementChild;
    dot.setAttribute('cx',tx);dot.setAttribute('cy',ty);line.style.visibility='visible';
  }
}
