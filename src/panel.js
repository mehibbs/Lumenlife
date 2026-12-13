// Observation only. Reads from the current engine, including during replay.
// The panel never holds a live slot across ticks, since deaths compact the array.
class Observatory {
  constructor(el,hooks){
    this.el=el;this.hooks=hooks;
    this.el.innerHTML='<div class="ob-head"></div><div class="ob-scroll" tabindex="-1"></div>';
    this.head=this.el.firstChild;this.body=this.el.lastChild;
    this.el.setAttribute('aria-label','Observatory');
    this.el.addEventListener('click',e=>this.click(e));
    this.el.addEventListener('change',e=>{
      if(e.target.classList.contains('ob-filter')){
        this.filter=+e.target.value;this.body.scrollTop=0;this.limit=60;this.refresh(true);
      }
    });
    this.el.addEventListener('pointermove',e=>{
      if(e.target.closest('.ob-chart'))this.chartPointer(e);
    });
    this.el.addEventListener('pointerout',e=>{
      if(e.target.closest('.ob-chart')&&!e.relatedTarget?.closest?.('.ob-chart'))this.hideTip();
    });
    this.reset();
  }
  reset(){
    this.time=null;this.favourite=null;
    this.id=0;this.page='Overview';this.oldPage='Overview';this.mode='Profile';this.key=null;
    this.filter=0;this.limit=60;this.version='';this.chartRows=[];this.rows=new Map();this.last=null;
    this.lastTick=-1;this.lastFeed=-Infinity;this.lastSelect=0;
  }
  inspect(id){
    if(id===this.id)return;
    if(!this.id)this.oldPage=this.page;
    this.id=id||0;this.mode='Profile';this.last=null;this.key=null;
    if(!id)this.page=this.oldPage;
    if(this.time)this.refresh(true);
  }
  update(timeline,scene,force=false){
    if(this.time!==timeline){
      // A branch, imported world or another visit to Opal Deep can have the
      // same seed and IDs. The observer's choice belongs to this slot only.
      this.favouriteKey='lumen-favourite:'+activeSlot+':'+timeline.seed;
      this.favourite=null;
      try{
        const m=JSON.parse(localStorage.getItem(this.favouriteKey));
        if(m&&[m.id,m.at,m.birth,m.clan,m.gen,m.parent].every(Number.isSafeInteger)&&
          m.id>0&&m.at>=0&&m.at>=m.birth&&m.clan>=0&&m.clan<CLANS.length&&m.gen>0)
          this.favourite=m;
      }catch{}
    }
    this.time=timeline;this.scene=scene;
    this.refresh(force);
  }
  icon(key,size=17){
    const path={
      close:'<rect x="3" y="4" width="18" height="16" rx="3"/><path d="M15 4v16m-7-11 3 3-3 3"/>',
      back:'<path d="M20 12H4m7-7-7 7 7 7"/>',
      right:'<path d="m9 6 6 6-6 6"/>',
      replay:'<path d="M3 8V3m0 5h5m-5 0a9 9 0 1 1 0 8"/><path d="m10 8 6 4-6 4Z" fill="currentColor" stroke="none"/>',
      lock:'<circle cx="12" cy="12" r="7.6"/><circle cx="12" cy="12" r="2"/><path d="M1.5 12H6m12 0h4.5M12 1.5V6m0 12v4.5"/>',
      check:'<path d="m5 13 4 4 10-10"/>',
      heart:'<path d="M12 20.5C9.7 18.4 2 13 2 7.9 2 2.5 8.5 1 12 6c3.5-5 10-3.5 10 1.9 0 5.1-7.7 10.5-10 12.6Z"/>',
      up:'<path d="M4 12h16m-8-8v16"/>',
      down:'<path d="M4 12h16"/>',
      hint:'<circle cx="12" cy="12" r="9"/><path d="M12 16v-5m0-3v-.1"/>',
      graph:'<path d="M3 18h18M3 14l6-5 4 2 8-7"/>',
      gene:'<path d="M5 3c0 12 14 6 14 18M19 3C19 15 5 9 5 21M6 6h12M6 18h12"/>',
      link:'<path d="M5 7v9a3 3 0 0 0 3 3h8M5 9h11"/><circle cx="5" cy="4" r="2"/><circle cx="18" cy="9" r="2"/><circle cx="18" cy="19" r="2"/>'
    }[key]||'';
    return '<svg viewBox="0 0 24 24" width="'+size+'" height="'+size+'" fill="none" stroke="currentColor" stroke-width="1.65" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'+path+'</svg>';
  }
  click(e){
    const b=e.target.closest('[data-ob]');if(!b)return;
    const task=b.dataset.ob, v=b.dataset.v;
    if(task==='collapse')this.hooks.collapse();
    if(task==='mind'){mindView(this.id);return}
    if(task==='guide')this.hooks.guide();
    if(task==='landfall'&&typeof witnessLandfall==='function')witnessLandfall();
    if(task==='notes'&&typeof notes==='function')notes();
    if(task==='tour'&&typeof tour!=='undefined')tour.start();
    if(task==='back'){this.hooks.select(0);return}
    if(task==='tab'){this.page=v;this.limit=60;this.filter=0;this.refresh(true)}
    if(task==='mode'){this.mode=v;this.refresh(true)}
    if(task==='follow'){this.hooks.follow(this.id);this.refresh(true)}
    if(task==='favourite')this.remember(+v);
    if(task==='return')this.returnTo(+v);
    if(task==='score'){
      const open=b.getAttribute('aria-expanded')!=='true';
      b.setAttribute('aria-expanded',String(open));
      this.body.querySelector('#scoreDetails').hidden=!open;
      if(open)this.worldScore(this.time.view);
    }
    if(task==='peak'){
      if(+v>=this.time.first&&+v<=this.time.view.tick)this.hooks.replay({t:+v,peak:true});
      else this.hooks.message('That peak has left the replay window.');
    }
    if(task==='revisit'){
      const m=this.favourite;
      if(m&&+v>=this.time.first&&+v<=this.time.view.tick){
        this.hooks.replay({t:+v});
        this.returnTo(m.id);
      }else this.hooks.message('That moment has left the replay window.');
    }
    if(task==='mark'){this.hooks.highlight(this.scene.highlight===+v?-1:+v);this.refresh(true)}
    if(task==='select'){
      if(this.time.view.get(+v))this.hooks.select(+v);
      else this.hooks.message('This Lume is no longer alive. Try replaying its last event.');
    }
    if(task==='replay'){
      const entry=this.rows.get(+v);
      if(entry && entry.t>=this.time.first)this.hooks.replay(entry);
      else this.hooks.message('This event has left the replay window.');
    }
    if(task==='chart'){
      if(!this.chartRows.length)return;
      const i=e.detail?this.chartIndex(e):Math.floor((this.chartRows.length-1)*.5);
      this.hooks.replay({t:this.chartRows[i][0],a:0});this.hideTip();
    }
    if(task==='events'){this.page='Events';this.filter=+v||0;this.limit=60;this.refresh(true)}
    if(task==='more'){this.limit+=60;this.refresh(true)}
  }
  btn(task,v,html,cls='',label=''){
    return '<button type="button" class="'+cls+'" data-ob="'+task+'" data-v="'+v+'"'+(label?' aria-label="'+label+'" title="'+label+'"':'')+'>'+html+'</button>';
  }
  remember(id){
    const w=this.time.view,a=w.get(id),clear=this.favourite?.id===id;
    if(!clear&&!a)return;
    this.favourite=clear?null:{id,at:w.tick,birth:a.n[4],clan:a.clan,gen:a.n[3],parent:a.n[1]};
    // Keep a frozen portrait at the chosen moment, even when that moment
    // eventually leaves the rolling replay. No simulation state is retained.
    if(!clear)try{this.favourite.photo=this.body.querySelector('.ob-hero canvas')?.toDataURL()}catch{}
    try{
      if(clear)localStorage.removeItem(this.favouriteKey);
      else localStorage.setItem(this.favouriteKey,JSON.stringify(this.favourite));
    }catch{this.hooks.message('This change is temporary. Local storage is unavailable.')}
    this.refresh(true);
  }
  returnTo(id){
    if(!this.time.view.get(id)){this.refresh(true);return}
    this.hooks.select(id);
    if(!this.scene.follow)this.hooks.follow(id);
  }
  memory(w){
    const m=this.favourite;
    if(!m||w.tick<m.birth){this.put('memory','');return}
    const a=w.get(m.id),name=nameOf(m.id,this.time.seed),clan=CLANS[m.clan];
    if(!a&&w.tick<m.at){this.put('memory','');return}
    const colour=COLORS[m.clan],parent=nameOf(m.parent,this.time.seed);
    let note='',actions='';
    if(a){
      const first=w.h[12]&&this.time.history.at(w.tick).some(row=>row.key===10&&row.id===a.id);
      const child=w.life.find(v=>v.n[1]===a.id);
      note=first?'The first Lume to reach land.':child?'Parent of '+child.name+'.':
        a.landBorn?'Born on land.':a.onLand?'Walking on '+2*a.pairs+' legs.':
        a.steps?'Back in the water.':m.parent?'Child of '+parent+'.':'One of the founders.';
      actions=this.btn('return',m.id,this.icon('lock',13)+' Follow','ob-link','Find and follow '+name);
    }else{
      // Match parent IDs in the displayed world only. A previously selected
      // subject can still be alive earlier in a replay.
      const child=w.life.find(v=>v.n[1]===m.id);
      const death=this.time.log.find(e=>e.type===3&&e.a===m.id&&e.t<=w.tick);
      const taught=child&&this.time.log.some(e=>e.type===6&&e.a===child.id&&e.b===m.id&&e.t<=w.tick);
      note=taught?child.name+' learned from '+name+'.':child?child.name+' is '+name+'’s child.':
        death?'Died at '+this.short(death.t)+'.':'Remembered from generation '+m.gen+'.';
      if(child)actions=this.btn('return',child.id,'Follow '+child.name+this.icon('right',13),'ob-link');
      // Prefer the instant the user chose, then an available pre-death frame.
      const at=m.at>=this.time.first?m.at:death?Math.max(this.time.first,death.t-6*HZ):-1;
      if(at>=this.time.first&&at<=w.tick&&(!death||at<death.t))
        actions+=this.btn('revisit',at,this.icon('replay',14)+' Revisit','ob-link','Revisit '+name+' at '+this.short(at));
    }
    const portrait=typeof m.photo==='string'&&m.photo.startsWith('data:image/png;base64,');
    this.put('memory','<div class="ob-keepsake" style="--tint:'+colour+'">'+
      (a?'<canvas width="132" height="132" aria-hidden="true"></canvas>':portrait?'<img alt="">':'<i>'+this.icon('heart',19)+'</i>')+
      '<div><strong>'+name+' '+clan+'</strong><span>'+note+'</span><div>'+actions+'</div></div>'+
      this.btn('favourite',m.id,this.icon('heart',16),'ob-pin','Remove '+name+' from favourites')+'</div>');
    if(a)this.portrait(this.body.querySelector('.ob-keepsake canvas'),a,w.tick/HZ,30);
    else if(portrait){
      const img=this.body.querySelector('.ob-keepsake img');
      if(!img.hasAttribute('src'))img.src=m.photo;
    }
  }
  put(key,html){
    const n=this.body.querySelector('[data-part="'+key+'"]');
    if(!n||n.__content===html)return;
    n.__content=html;n.innerHTML=html;
  }
  part(key,cls=''){return '<div data-part="'+key+'" class="'+cls+'"></div>'}
  title(label,right=''){return '<div class="ob-title"><strong>'+label+'</strong>'+right+'</div>'}
  num(n){return n.toLocaleString('en-GB')}
  short(t){const s=fmtTime(Math.max(0,t));return s.startsWith('00:')?s.slice(3):s}
  tabs(names,active,action){
    return '<div class="ob-tabs">'+names.map(n=>this.btn(action,n,n,n===active?'ob-active':'')).join('')+'</div>';
  }
  renderHeader(){
    const close=this.btn('collapse','',this.icon('close',19),'ob-collapse','Hide observatory');
    const text=this.id?this.btn('back','',this.icon('back')+this.oldPage,'ob-back','Return to '+this.oldPage):this.tabs(['Overview','Evolution','Events'],this.page,'tab');
    this.head.innerHTML=text+close;
    this.head.querySelector('.ob-active')?.setAttribute('aria-current','page');
    this.head.querySelector('.ob-back')?.setAttribute('title','Return to the world');
  }
  refresh(force=false){
    if(!this.time)return;
    const w=this.time.view,a=this.id?w.get(this.id):null;
    const key=this.id?this.id+':'+(a?this.mode:'gone'):this.page;
    const fresh=key!==this.key;
    if(!fresh && !force && this.lastTick===w.tick && this.lastSelect===this.scene.highlight && this.lastFollow===this.scene.follow)return;
    if(fresh){
      this.renderHeader();this.body.scrollTop=0;this.key=key;this.rows.clear();this.version='';
      this.lastFeed=-Infinity;this.chartRows=[];
    }
    if(this.id)this.inspectView(w,a,fresh,force);
    else if(this.page==='Overview')this.overview(w,fresh,force);
    else if(this.page==='Evolution')this.evolution(w,fresh);
    else this.events(w,fresh,force);
    this.lastTick=w.tick;this.lastSelect=this.scene.highlight;this.lastFollow=this.scene.follow;
  }
  overview(w,fresh,force){
    if(fresh){
      this.body.innerHTML=this.part('memory')+
        '<section class="ob-block ob-score" aria-label="World score">'+
          '<div class="ob-title"><button type="button" data-ob="score" aria-expanded="false" aria-controls="scoreDetails" title="How the score works">World score</button>'+
          this.btn('peak',0,this.icon('replay',14)+'<span>Replay peak</span>','ob-link')+'</div>'+
          '<div class="ob-reading">'+this.part('scoreNow')+'<canvas width="264" height="68" aria-hidden="true"></canvas>'+this.part('record')+'</div>'+
          '<div id="scoreDetails" hidden>'+this.part('scoreParts')+this.part('scoreRange','ob-note')+'</div>'+
        '</section><div class="ob-block ob-pop">'+
        this.title('Lumes alive',this.btn('tour','',this.icon('hint',14)+' Take a tour','ob-link','Take a guided tour'))+
        this.part('count','ob-count')+
        this.btn('chart','','<canvas width="540" height="130"></canvas><span class="ob-tip" hidden></span>','ob-chart','Replay population history')+
        this.part('axis','ob-axis')+this.part('tallies','ob-tallies')+'</div><div class="ob-block">'+
        this.title('Lineages',this.btn('tab','Evolution','What changed?'+this.icon('right',13),'ob-link'))+
        '<p class="ob-note ob-clue">Select a colour to highlight its family.</p>'+
        '<div class="ob-clans">'+CLANS.map((name,i)=>this.btn('mark',i,
          '<i class="ob-dot"></i><span>'+name+'</span><div class="ob-track"><i></i></div><b></b><small></small>','ob-clan','Highlight the '+name+' lineage ('+SHADE_NAMES[i]+')')).join('')+
        '</div>'+this.part('clanFocus','ob-focus')+'</div><div class="ob-block ob-recent">'+this.title('Recent events',this.btn('events',0,'View all'+this.icon('right',13),'ob-link'))+
        this.part('recent','ob-feed')+'</div>'+
        (typeof witnessLandfall==='function'?'<div class="ob-foot">'+this.btn('landfall','',this.icon('replay')+' Witness landfall '+this.icon('right',13),'ob-visit','Watch a separate world reach land')+'</div>':'');
    }
    this.memory(w);
    this.worldScore(w);
    const h=w.h;
    this.chartRows=this.time.samples.filter(row=>row[0]<=w.tick&&row[0]>=Math.max(this.time.first,w.tick-120*HZ));
    if(this.chartRows.at(-1)?.[0]!==w.tick)this.chartRows.push([w.tick,w.count]);
    const first=this.chartRows[0],diff=w.count-first[1],duration=Math.floor((w.tick-first[0])/HZ);
    const trend=duration<1?'Census started':diff?this.num(Math.abs(diff))+(diff>0?' more':' fewer')+' in '+this.span(duration):'Steady over '+this.span(duration);
    this.put('count','<b>'+this.num(w.count)+'</b><span class="'+(diff>0?'ob-positive':diff<0?'ob-negative':'')+'">'+trend+'</span>');
    const dry=w.life.filter(v=>v.onLand).length;
    this.put('tallies','<span>'+this.num(h[4])+' born</span><span>'+this.num(h[5])+' died</span>'+
      '<span>'+(w.h[12]?dry+' on land':this.num(w.count)+' in water')+'</span>');
    const counts=w.clanCounts;
    this.body.querySelectorAll('.ob-clan').forEach((b,i)=>{
      const v=counts[i],pc=w.count?100*v/w.count:0;
      b.style.setProperty('--tint',COLORS[i]);b.classList.toggle('ob-chosen',i===this.scene.highlight);
      b.setAttribute('aria-pressed',String(i===this.scene.highlight));
      b.querySelector('.ob-track i').style.width=pc+'%';b.querySelector('b').textContent=v;
      b.querySelector('small').textContent=Math.round(pc)+'%';
    });
    const focus=this.scene.highlight,focused=this.body.querySelector('.ob-focus');
    if(focus>=0){
      const members=w.life.filter(a=>a.clan===focus),oldest=members.sort((a,b)=>a.n[4]-b.n[4])[0];
      const energy=members.reduce((v,a)=>v+a.f[20],0)/members.length;
      const gen=members.reduce((v,a)=>Math.max(v,a.n[3]),0);
      if(fresh||force||this.lastSelect!==focus||!focused.matches(':hover,:focus-within')){
        this.put('clanFocus',this.title(CLANS[focus]+' lineage',this.btn('mark',focus,'Clear','ob-link'))+
          (oldest?this.person(w,oldest.id,'Oldest member')+
          '<p class="ob-note">Mean energy '+Math.round(energy)+' · Highest living gen '+gen+'</p>':
          '<p class="ob-note">No living members.</p>'));
      }
    }else this.put('clanFocus','');
    this.chart(this.body.querySelector('.ob-chart canvas'),this.chartRows.map(v=>v[1]),'#78f1e1',true);
    this.put('axis','<span>'+this.short(first[0])+'</span><span>Select chart to replay</span><span>'+(this.time.isPast?this.short(w.tick):'Now')+'</span>');
    if(fresh||force||this.lastFeed>w.tick||((w.tick-this.lastFeed>=HZ*2||this.rows.size<3)&&!this.freezeFeed())){
      const list=this.time.log.filter(e=>e.t<=w.tick&&e.t>=this.time.first);
      const chosen=[],seen=new Set();
      for(let k=list.length-1;k>=0&&chosen.length<5;k--){
        const e=list[k];
        if(seen.has(e.type)&&list.length>=7&&w.tick-e.t<9*HZ)continue;
        if(e.type===1&&chosen.length>=2)continue;
        seen.add(e.type);chosen.push(e);
      }
      const count=Math.max(2,Math.min(5,Math.floor((this.el.clientHeight-(this.el.clientHeight<=680?536:651))/45)));
      this.feed('recent',chosen.slice(0,count));this.lastFeed=w.tick;
    }
  }
  worldScore(w){
    const area=this.body.querySelector('.ob-score');
    const {score,best,recent,parts,rows,since,phase,phaseBest}=this.time.flourishing(w.tick);
    const stage=phase==='On shore'?'shore':'sea';
    this.put('scoreNow','<b>'+score+'</b><small> / 100</small>');
    this.put('record','<span>Best <b>'+best.score+'</b></span><small>at '+this.short(best.t)+'</small>');
    const peak=area.querySelector('[data-ob="peak"]');
    peak.disabled=!(recent&&w.tick>this.time.first);
    if(recent){
      peak.dataset.v=recent.t;
      const text='Replay '+stage+' peak'+(recent.score<best.score?' · '+recent.score:'');
      const label=peak.querySelector('span');
      if(label.textContent!==text)label.textContent=text;
      peak.title='Replay the best available '+stage+' score of '+recent.score+' at '+this.short(recent.t);
      peak.setAttribute('aria-label',peak.title);
    }else{
      peak.querySelector('span').textContent='Replay peak';
      peak.title='Waiting for a score in the replay window';
      peak.setAttribute('aria-label',peak.title);
    }
    const canvas=area.querySelector('canvas');
    const data=rows.map(row=>row[1]);
    if(data.length<2)data.push(score,score);
    this.chart(canvas,data,'#ffce8e');
    if(area.querySelector('#scoreDetails').hidden)return;
    const visible=rows.length?rows[0][0]:w.tick;
    this.put('scoreRange','World record since '+this.short(since)+'. The gold line starts at '+this.short(visible)+'. '+
      (phaseBest&&phaseBest.t<this.time.first?'The '+stage+' record of '+phaseBest.score+' is outside the replay window. ':'')+
      'Replay pauses at the highest '+stage+' score available in the last five minutes.');
    this.put('scoreParts',parts.map(p=>'<div class="ob-factor"><strong>'+p.name+'</strong><span>'+p.value+' / '+p.max+'</span>'+
      '<small>'+p.hint+'</small></div>').join(''));
  }
  span(s){
    s=Math.max(0,Math.round(s));
    return s<60?s+'s':Math.floor(s/60)+'m'+(s%60?' '+s%60+'s':'');
  }
  portrait(canvas,subject,seconds,radius){
    if(!canvas||!subject)return;
    const ctx=canvas.getContext('2d');
    ctx.save();
    ctx.clearRect(0,0,canvas.width,canvas.height);
    if(typeof drawPortrait==='function')drawPortrait(ctx,subject,radius,seconds);
    else organism(ctx,subject,canvas.width/2,canvas.height/2,radius,seconds,1,true);
    ctx.restore();
  }
  chart(canvas,values,col,main=false){
    const g=canvas.getContext('2d'),width=canvas.width,height=canvas.height;
    g.clearRect(0,0,width,height);
    if(!values.length)return;
    const hi=Math.max(...values),lo=Math.min(...values);
    const margin=main?Math.max(3,(hi-lo)*.24):Math.max(.006,(hi-lo)*.2);
    const y=n=>height-7-(height-14)*(n-lo+margin)/(hi-lo+2*margin);
    const x=i=>values.length===1?width-9:3+i*(width-13)/(values.length-1);
    if(main){
      g.strokeStyle='#97b8df29';g.lineWidth=1;g.setLineDash([4,6]);
      for(let k=0;k<3;k++){const py=15+k*(height-30)/2;g.beginPath();g.moveTo(0,py);g.lineTo(width,py);g.stroke()}
      g.setLineDash([]);
    }
    const line=new Path2D();
    values.forEach((v,i)=>{if(!i)line.moveTo(x(i),y(v));else line.lineTo(x(i),y(v))});
    g.lineWidth=main?3.4:3;g.lineCap='round';g.lineJoin='round';g.strokeStyle=col;g.stroke(line);
    const end=x(values.length-1),last=y(values.at(-1));
    if(main){
      const grad=g.createLinearGradient(0,0,0,height);
      grad.addColorStop(0,col+'50');grad.addColorStop(1,col+'02');
      line.lineTo(end,height);line.lineTo(x(0),height);line.closePath();g.fillStyle=grad;g.fill(line);
      g.fillStyle=col+'45';g.beginPath();g.arc(end,last,10,0,Math.PI*2);g.fill();
      g.fillStyle=col;g.beginPath();g.arc(end,last,5,0,Math.PI*2);g.fill();
    }
  }
  chartIndex(e){
    const rect=this.body.querySelector('.ob-chart').getBoundingClientRect();
    return Math.round(clamp((e.clientX-rect.left)/rect.width,0,1)*(this.chartRows.length-1));
  }
  chartPointer(e){
    if(!this.chartRows.length)return;
    const tip=this.body.querySelector('.ob-tip'),i=this.chartIndex(e),row=this.chartRows[i];
    tip.hidden=false;tip.textContent=this.short(row[0])+'  ·  '+row[1]+' alive';
    tip.style.left=clamp(i/Math.max(1,this.chartRows.length-1)*100,24,76)+'%';
  }
  hideTip(){const tip=this.body.querySelector('.ob-tip');if(tip)tip.hidden=true}
  freezeFeed(){
    return !!this.body.querySelector('.ob-feed:hover, .ob-feed:focus-within, .ob-more:focus-visible');
  }

  feed(part,items,empty='No events in this window.'){
    this.rows=new Map(items.map(e=>[e.k,e]));
    const html=items.map(e=>{
      const title=eventTitle(e).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
      const col=({1:'#8dc4fa',2:'#77edbd',3:'#95a3be',4:'#6de5df',5:'#ff93b1',6:'#c4abff',7:'#f7c582',8:'#7fe7b1',9:'#8ec8fc',10:'#7ff1df',11:'#f789a8',12:'#ff98b0',13:'#f7c386',14:'#8cf7b7',15:'#8dc4fa',16:'#ff93ab',17:'#fbd797'})[e.type]||'#91e5da';
      return this.btn('replay',e.k,'<span class="ob-glyph" style="color:'+col+'">'+eventIcon(e)+'</span>'+
        '<span class="ob-event-text">'+title+'</span><span class="ob-clock">'+this.short(e.t)+'</span>'+this.icon('replay',16),'ob-row','Replay '+title);
    }).join('');
    this.put(part,html||'<p class="ob-note">'+empty+'</p>');
  }
  events(w,fresh,force){
    const groups=[['All events'],['Births',2,17],['Deaths',3],['Shared pearls',4],['Energy taken',5],['Learning',6],['Sharing',7],['Relationships',8,12],['World changes',1,9,10,11,13,17],['Your nudges',14,15,16]];
    if(fresh){
      this.body.innerHTML='<div class="ob-block ob-archive">'+this.title('Event log','<select aria-label="Filter events" class="ob-filter">'+groups.map(([label],i)=>'<option value="'+i+'"'+(this.filter===i?' selected':'')+'>'+label+'</option>').join('')+'</select>')+
        this.part('desc','ob-note')+'</div><div class="ob-block">'+this.part('list','ob-feed')+this.part('pages')+'</div>';
    }
    if(!force&&!fresh&&w.tick>=this.lastFeed&&(this.freezeFeed()||this.body.scrollTop>24||w.tick-this.lastFeed<HZ))return;
    this.lastFeed=w.tick;
    const types=groups[this.filter],list=this.time.log.filter(e=>e.t<=w.tick&&e.t>=this.time.first&&(!this.filter||types.includes(e.type)));
    this.put('desc',this.num(list.length)+' since '+this.short(this.time.first)+'. Select an event to watch it again.');
    this.feed('list',list.slice(-this.limit).reverse());
    this.put('pages',list.length>this.limit?this.btn('more',0,'Show older events','ob-more'):'');
  }
  stat(label,value,cls=''){return '<div><span>'+label+'</span><b class="'+cls+'">'+value+'</b></div>'}
  shift(g,b){
    let index=0;
    for(let i=1;i<g.length;i++)if(Math.abs(g[i]-b[i])>Math.abs(g[index]-b[index]))index=i;
    const amount=Math.round(g[index]*100)-Math.round(b[index]*100);
    return {index,amount};
  }
  // Use an actual living descendant for the comparison. Parent traits come
  // from the child's record, so this works even after the parent's death.
  example(w,list,fresh){
    let candidate=null,best=0;
    for(const a of list)if(a.n[1]&&a.parentBody){
      const size=Math.abs(this.shift(a.g,a.ancestral).amount);
      if(!candidate || size>best){candidate=a;best=size}
    }
    const div=this.body.querySelector('.ob-example');
    if(!fresh&&div.matches(':hover,:focus-within')&&w.get(this.exampleId))candidate=w.get(this.exampleId);
    if(!candidate){
      this.exampleId=0;
      this.put('example','<p class="ob-note">The first generation is still exploring. When a young Lume appears, compare its body with its parent’s here.</p>');
      return;
    }
    const a=candidate;
    this.exampleId=a.id;
    this.put('example',this.compareMarkup(a,true));
    this.paintComparison(div,a,w);
  }
  compareMarkup(a,clickable=false){
    const shift=this.shift(a.g,a.ancestral),parent=nameOf(a.n[1]),id=a.id;
    const k=shift.index,legs=a.pairs&&a.parentBody.pairs&&a.onLand&&a.pairs!==a.parentBody.pairs;
    const caption=legs?a.name+' walks on '+(a.pairs*2)+' legs. '+parent+' has '+(a.parentBody.pairs*2)+'.':
      shift.amount?a.name+'’s '+TRAITS[k].toLowerCase()+' score '+(shift.amount>0?'rose':'fell')+' from '+Math.round(a.ancestral[k]*100)+' to '+Math.round(a.g[k]*100)+'.':
      'These traits are nearly identical.';
    function portrait(label,name,colour){
      return '<span style="--colour:'+colour+'"><canvas width="210" height="132"></canvas><b>'+name+'</b><small>'+label+'</small></span>';
    }
    const duo=portrait('Parent',parent,a.parentBody.colour||a.colour)+this.icon('right',17)+portrait('Gen '+a.n[3],a.name,a.colour);
    const shown=clickable?this.btn('select',id,duo,'ob-pair','Inspect '+a.name+' and compare inherited traits'):'<div class="ob-pair">'+duo+'</div>';
    return shown+'<p class="ob-take">'+caption+'</p>';
  }
  paintComparison(div,a,w){
    const portraits=div.querySelectorAll('.ob-pair canvas');
    const radius=genes=>21.5+genes[2]*13;
    this.portrait(portraits[0],a.parentBody,w.tick/HZ,radius(a.ancestral));
    this.portrait(portraits[1],a,w.tick/HZ,radius(a.g));
  }
  evolution(w,fresh){
    const groups=[['Pearls opened',6,3],['Gifts given',8,6],['Siphons',7,4],['Lessons learned',9,5]];
    if(fresh){
      this.body.innerHTML='<div class="ob-block ob-chapter">'+this.title('Across generations',this.btn('guide','',this.icon('hint'),'ob-link','How evolution works'))+
        this.part('example','ob-example')+'</div>'+
        '<div class="ob-block">'+this.title('Trait changes')+
        this.part('trend','ob-trend')+
        '<details class="ob-reveal"><summary>Compare all six traits</summary>'+
        this.part('range','ob-note')+'<div class="ob-changes">'+TRAITS.map(name=>
          '<div><span>'+name+'</span><canvas width="112" height="40"></canvas><b></b><small></small></div>').join('')+'</div></details></div>'+
        '<div class="ob-block">'+this.title('Habitat')+this.part('habitat','ob-stats')+'</div>'+
        '<div class="ob-block">'+this.title('Interactions','<small>Since the start</small>')+
        '<div class="ob-stats ob-act">'+groups.map(([label,idx,filter])=>this.btn('events',filter,'<span>'+label+'</span><b></b>'+this.icon('right',14),'','Show recent events for '+label.toLowerCase())).join('')+'</div></div>'+
        '<div class="ob-block">'+this.title('Meet the population')+this.part('leaders','ob-people')+'</div>';
    }
    const list=w.life;
    this.example(w,list,fresh);
    const rows=this.time.samples.filter(v=>v[0]>=this.time.first&&v[0]<=w.tick&&v[1]);
    this.put('range',rows.length?'Average scores out of 100. The final column shows the change since '+this.short(rows[0][0])+'.':'Waiting for new life.');
    const changes=[];
    this.body.querySelectorAll('.ob-changes div').forEach((row,i)=>{
      const data=rows.map(v=>v[7+i]);
      const v=data.at(-1),end=v==null?0:Math.round(v*100),start=data.length?Math.round(data[0]*100):0,d=end-start;
      row.querySelector('b').textContent=v==null?'–':end;
      const change=row.querySelector('small');
      change.textContent=data.length?(d>0?'+':'')+d:'–';change.className=d>0?'ob-positive':d<0?'ob-negative':'';
      this.chart(row.querySelector('canvas'),data,d<0?'#ffb98d':'#78f1e1');
      changes.push({i,d,start,end});
    });
    const biggest=changes.sort((a,b)=>Math.abs(b.d)-Math.abs(a.d))[0];
    this.put('trend',biggest.d?
      'Average '+TRAITS[biggest.i].toLowerCase()+' '+(biggest.d>0?'rose':'fell')+' from <b>'+biggest.start+'</b> to <b>'+biggest.end+'</b> out of 100 over '+this.span((rows.at(-1)[0]-rows[0][0])/HZ)+'.':
      'Average traits are holding steady. Births and deaths can shift the balance.');
    this.body.querySelectorAll('.ob-act b').forEach((el,i)=>el.textContent=this.num(w.h[groups[i][1]]));
    const top=(label,test,unit='')=>{
      let best=null;
      for(let a of list)if(!best||test(a)>test(best))best=a;
      return best&&test(best)>0?this.person(w,best.id,label,Math.floor(test(best))+unit):'';
    };
    if(!this.body.querySelector('.ob-people:hover, .ob-people:focus-within')||fresh||w.tick<this.lastTick)
      this.put('leaders',top('Oldest',a=>(w.tick-a.n[4])/HZ,'s')+top('Most offspring',a=>a.n[5])+top('Most lessons',a=>a.n[9])+top('Most gifts',a=>a.n[13])||'<p class="ob-note">Waiting for new life.</p>');
    let lights=0,cores=0;
    for(let k=2;k<w.lightI.length;k+=4){if(w.lightI[k]===1)lights++;else if(w.lightI[k]===2)cores++}
    const dry=list.filter(a=>a.onLand).length;
    const walker=list.filter(a=>a.onLand).sort((a,b)=>b.steps-a.steps)[0];
    this.put('habitat',this.stat('Motes',lights)+this.stat('Pearls',cores)+this.stat('On land',dry)+this.stat('In water',w.count-dry)+
      (walker?this.btn('select',walker.id,'Inspect '+walker.name+' on land '+this.icon('right',13),'ob-onland'):''));
  }
  person(w,id,label,extra=''){
    const a=w.get(id),text=nameOf(id);
    const html='<span>'+label+'</span><div><i class="ob-dot" style="--tint:'+(a?.colour||'#6c7790')+'"></i>'+
      '<b>'+text+'</b>'+(extra?'<small>'+extra+'</small>':'')+'</div>';
    return a?this.btn('select',id,html+this.icon('right',14),'ob-person','Inspect '+text+' #'+id):'<div class="ob-person" title="No longer alive">'+html+'<small>†</small></div>';
  }
  inspectView(w,a,fresh,force){
    if(!a){
      if(!fresh&&!force&&this.lastTick<=w.tick&&Math.floor(this.lastTick/(3*HZ))===Math.floor(w.tick/(3*HZ)))return;
      const death=this.time.log.find(e=>e.type===3&&e.a===this.id&&e.t<=w.tick);
      const children=w.life.filter(v=>v.n[1]===this.id);
      const kept=this.favourite?.id===this.id&&w.tick>=this.favourite.at;
      this.body.innerHTML=(kept?this.part('memory'):'<div class="ob-block"><div class="ob-name">'+nameOf(this.id)+'</div>'+
        '<p class="ob-note">'+(death?'Died at '+this.short(death.t)+'.':'This Lume is absent at this point in time.')+'</p>'+
        (this.last&&death?'<div class="ob-stats">'+this.stat('Generation',this.last.gen)+this.stat('Offspring',this.last.kids)+'</div>':'')+
        '</div>')+ (children.length?'<div class="ob-block">'+this.title('Living offspring')+children.map(v=>this.person(w,v.id,'Gen '+v.n[3])).join('')+'</div>':'')+
        '<div class="ob-block">'+this.title('Last recorded events')+this.part('moments','ob-feed')+'</div>';
      if(kept)this.memory(w);
      this.feed('moments',this.time.log.filter(e=>e.t>=this.time.first&&e.t<=w.tick&&(e.a===this.id||e.b===this.id)).slice(-8).reverse());return;
    }
    const n=a.n,f=a.f;
    this.last={gen:n[3],kids:n[5]};
    if(fresh){
      this.body.innerHTML='<div class="ob-block ob-bio"><div class="ob-hero"><canvas width="160" height="160"></canvas>'+
        '<div title="Lume #'+this.id+'"><div class="ob-name">'+a.name+'</div><span>'+CLANS[a.clan]+' · Gen '+n[3]+' · #'+a.id+'</span></div>'+
        '<div class="ob-controls">'+this.btn('follow',this.id,'','ob-follow','Toggle follow camera')+
        this.btn('favourite',this.id,this.icon('heart',13)+' Favourite','ob-favourite')+'</div></div>'+this.part('energy')+
        '<div class="ob-mini">'+this.part('age')+this.part('offspring')+this.part('lessons')+'</div></div>'+
        this.tabs(['Profile','Learning','Social'],this.mode,'mode')+'<div class="ob-details"></div>';
      this.body.querySelector('.ob-active')?.setAttribute('aria-current','page');
      this.body.style.setProperty('--accent-mote',a.colour);
    }
    const age=w.tick-n[4];
    const pin=this.body.querySelector('.ob-favourite'),saved=this.favourite?.id===a.id;
    pin.setAttribute('aria-pressed',String(saved));
    pin.title=saved?'Remove '+a.name+' from Overview':'Keep '+a.name+' in Overview'+(this.favourite&&w.tick>=this.favourite.at?' in place of '+nameOf(this.favourite.id):'');
    this.portrait(this.body.querySelector('.ob-hero canvas'),a,w.tick/HZ,38);
    const btn=this.body.querySelector('.ob-follow');
    if(fresh||this.lastFollow!==this.scene.follow){
      btn.innerHTML=this.icon(this.scene.follow?'check':'lock',14)+(this.scene.follow?'Following':'Follow');
      btn.setAttribute('aria-pressed',String(!!this.scene.follow));
    }
    this.put('energy','<div class="ob-small">Energy <b>'+Math.max(0,Math.floor(f[20]))+' <small>/ 122</small></b></div>'+
      '<div class="ob-track"><i style="width:'+clamp(f[20]/122*100,0,100)+'%"></i><em title="Division threshold · 99 energy"></em></div>'+
      '<div class="ob-vitals"><span>'+(f[20]>=99?'Enough energy to divide':Math.max(1,Math.ceil(99-f[20]))+' more for division')+'</span><b>'+(a.onLand?'Walking · '+2*a.pairs+' legs':'Swimming')+'</b></div>');
    this.put('age',this.stat('Age',this.short(age)));this.put('offspring',this.stat('Offspring',n[5]));this.put('lessons',this.stat('Lessons',n[9]));
    const div=this.body.querySelector('.ob-details');
    if(this.mode==='Profile'){
      if(fresh){
        const hasParent=n[1]&&a.parentBody;
        const labels=['Pace at full stride','How far it can sense food and neighbours','Body mass and the reach of its touch','How quickly experience changes its brain','How readily it copies successful adults','How well it moves and conserves energy on land'];
        div.innerHTML=(hasParent?'<div class="ob-block ob-comparison">'+this.title('What changed?')+this.part('duo')+'</div>':'')+
          '<div class="ob-block ob-trait-block">'+this.title('Inherited traits',n[1]?'<small>vs parent</small>':'<small>Founder</small>')+
          '<p class="ob-note">'+(n[1]?'White marks show the parent’s scores. ':'')+'Each trait is scored out of 100.</p>'+
          '<div class="ob-genes">'+TRAITS.map((label,i)=>{
            const v=Math.round(a.g[i]*100),d=v-Math.round(a.ancestral[i]*100);
            return '<div title="'+labels[i]+'"><span>'+label+'</span><div class="ob-track"><i style="width:'+v+'%"></i>'+(n[1]?'<em style="left:'+a.ancestral[i]*100+'%"></em>':'')+
              '</div><b>'+v+'</b><small class="'+(d>0?'ob-positive':d<0?'ob-negative':'')+'">'+(n[1]?(d>0?'+':'')+d:'')+'</small></div>';
          }).join('')+'</div>'+
          '<details class="ob-reveal"><summary>What do these traits do?</summary>'+
          '<div class="ob-gloss">'+TRAITS.map((trait,k)=>'<p><b>'+trait+'</b> · '+labels[k]+'.</p>').join('')+'</div></details></div>'+
          this.part('walk','ob-walk')+'<div class="ob-block">'+this.title('Family')+this.part('family')+'</div>';
      }
      if(n[1]&&a.parentBody){this.put('duo',this.compareMarkup(a));this.paintComparison(div,a,w)}
      this.put('walk',a.landAge>0||a.onLand?'<div class="ob-block">'+this.title('Life on land')+
        '<div class="ob-stats">'+this.stat('Steps',this.num(Math.floor(a.steps)))+this.stat('Time on land',this.span(a.landAge))+'</div></div>':'');
      const kids=w.life.filter(v=>v.n[1]===this.id);
      this.put('family',(n[1]?this.person(w,n[1],'Parent'):'<p class="ob-note">A founder of this population.</p>')+
        kids.map(v=>this.person(w,v.id,'Offspring')).join('')+(n[5]>kids.length?'<p class="ob-note">'+(n[5]-kids.length)+' offspring no longer alive.</p>':''));
    }else if(this.mode==='Learning'){
      if(fresh){
        div.innerHTML='<div class="ob-block ob-learning">'+this.title('What experience changed',this.btn('guide','',this.icon('hint'),'ob-link','How learning works'))+
          '<button type="button" data-ob="mind" class="mind-open"><svg viewBox="0 0 59 32" width="59" height="32" aria-hidden="true"></svg><span><b>Inside the mind</b><small></small></span>'+this.icon('right',15)+'</button>'+
          this.part('shift','ob-shift')+
          '<p class="ob-note">We compare the brain at birth with the brain now, giving both the same sensations and memory.</p>'+
          '<details class="ob-reveal"><summary>See all four signals</summary>'+
          this.part('signals','ob-brain')+
          '<p class="ob-note">Signals run from −1 to +1. Used includes random exploration. On contact an exchange above +0.28 can draw energy, while a value below −0.28 can give it. Transfers need time to recharge.</p></details></div>'+
          '<div class="ob-block">'+this.title('Learning from others')+this.part('mentor')+'</div>';
      }
      mindRibbon(div,a);
      const v=x=>(x>.005?'+':'')+x.toFixed(2).replace('-0.00','0.00');
      const changes=ACT.map((label,i)=>({label,i,d:a.prob[i]-a.prior[i]}));
      const {label,i,d}=changes.sort((a,b)=>Math.abs(b.d)-Math.abs(a.d))[0];
      const axes=[['Left','Right'],['Slower','Faster'],['Give','Take'],['Warm band','Cool band']];
      const track=(title,score)=>'<div class="ob-channel"><small>'+title+'</small><div><i style="left:'+clamp((score+1)*50,0,100)+'%"></i></div></div>';
      const story=['turn further '+(d>0?'right':'left'),d>0?'push forward harder':'use less thrust',d>0?'shift towards taking energy':'shift towards giving energy','shift towards the '+(d>0?'cool':'warm')+' light band'];
      this.put('shift',Math.abs(d)<.015?'<p>The brain is responding much as it did at birth.</p>':
        '<p>Right now, experience nudges '+a.name+' to <b>'+story[i]+'</b>.</p>'+
        '<div class="ob-signal"><div class="ob-poles"><b>'+label+'</b><small>'+axes[i][0]+'</small><small>'+axes[i][1]+'</small></div>'+
        track('At birth',a.prior[i])+track('Now',a.prob[i])+'</div>');
      this.put('signals','<div><span>Signal</span><span>At birth</span><span>Now</span><span>Used</span></div>'+
        ACT.map((label,i)=>'<div><span>'+label+'</span><b>'+v(a.prior[i])+'</b><b>'+v(a.prob[i])+'</b><b>'+v(a.motor[i])+'</b></div>').join(''));
      this.put('mentor',(n[8]?this.person(w,n[8],'Last mentor'):'<p class="ob-note">No demonstrations copied.</p>')+
        '<p class="ob-note">'+(n[1]?a.name+' inherited some of its parent’s learned responses.':'Founders start with random connections.')+' Young Lumes can copy adults they see gaining energy.</p>');
    }else{
      if(fresh)div.innerHTML='<div class="ob-block">'+this.title('Lifetime activity')+this.part('activity','ob-stats')+'</div>'+
        '<div class="ob-block">'+this.title('Remembered contacts')+this.part('contacts')+'</div>'+
        '<div class="ob-block">'+this.title('Recent moments')+this.part('moments','ob-feed')+'</div>';
      this.put('activity',this.stat('Motes eaten',n[10])+this.stat('Pearls opened',n[11])+this.stat('Gifts given',n[13])+this.stat('Siphons',n[12]));
      let ties='';
      for(let i=62;i<72;i+=2)if(n[i]){
        const score=Math.round(f[i+1]*100);
        ties+=this.person(w,n[i],score>0?'Trust':score<0?'Distrust':'Neutral',Math.abs(score)+'/100');
      }
      this.put('contacts',ties?'<p class="ob-note">Each score reflects help or harm this Lume remembers. Memories fade over time.</p>'+ties:'<p class="ob-note">No contacts remembered yet.</p>');
      if(fresh||force||w.tick<this.lastFeed||(!this.freezeFeed()&&w.tick-this.lastFeed>HZ)){
        this.feed('moments',this.time.log.filter(e=>e.t>=this.time.first&&e.t<=w.tick&&(e.a===this.id||e.b===this.id)).slice(-8).reverse());this.lastFeed=w.tick;
      }
    }
  }
}
