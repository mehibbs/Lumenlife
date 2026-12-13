// Form short, inspectable observations from the visible event log. Each link
// points to a real event, never to an extrapolated state or inferred intention.
function fieldObservations(timeline){
  const end=timeline.view.tick, start=timeline.first;
  const log=timeline.log.filter(e=>e.t>=start&&e.t<=end);
  const births=new Map(),dead=new Set(),learned=new Map(),students=new Map();
  const pairs=new Map(),notes=new Map(),colours=new Map(),names=new Map();
  const register=(id,clan)=>{
    if(!id || colours.has(id))return;
    colours.set(id,clan);
    const n=nameOf(id);names.set(n,(names.get(n)||0)+1);
  };
  for(const e of log){register(e.a,e.ca);register(e.b,e.cb)}
  const who=id=>nameOf(id)+(names.get(nameOf(id))>1?' #'+id:'');
  const span=(a,b)=>{
    const t=(b.t-a.t)/HZ;
    if(t<1)return 'less than a second';
    const s=Math.round(t);
    if(s<60)return s+'s';
    return Math.floor(s/60)+'m'+(s%60?' '+s%60+'s':'');
  };
  // Keep the most distinctive occurrence of each pattern. Ties go to
  // the latest occurrence, so an active pair cannot fill every row.
  function keep(kind,group,rank,title,body,ids,links,direction=''){
    const t=links.at(-1).t,old=notes.get(kind);
    if(old&&(old.rank>rank||(old.rank===rank&&old.t>=t)))return;
    notes.set(kind,{group,rank,t,title,body,ids,links,direction});
  }
  for(const e of log){
    const {a,b,type}=e;
    if(type===2){
      const first=births.get(b);
      if(first&&first.b!==a&&!dead.has(first.b)){
        keep('family','Life',82,'Three generations at once',
          who(first.b)+' was still alive when its offspring '+who(b)+' gave rise to '+who(a)+', generation '+e.extra+'.',
          [first.b,b,a],[first,e],'forward');
      }
      births.set(a,e);
    }
    if(type===3)dead.add(a);
    if(type===6){
      const prior=learned.get(b);
      if(prior&&prior.b!==a&&prior.t<e.t){
        const diversity=new Set([prior.cb,e.cb,e.ca]).size;
        keep('relay','Learning',90+diversity,'From learner to mentor',
          who(b)+' copied '+who(prior.b)+'. After '+span(prior,e)+', '+who(a)+' copied '+who(b)+'.',
          [prior.b,b,a],[prior,e],'forward');
      }
      learned.set(a,e);
      if(!students.has(b))students.set(b,new Map());
      const seen=students.get(b);
      if(!seen.has(a))seen.set(a,e);
    }
    if([4,5,7].includes(type)){
      const key=a<b?a+'_'+b:b+'_'+a;
      if(!pairs.has(key))pairs.set(key,{4:[],5:[],7:[]});
      pairs.get(key)[type].push(e);
    }
    if(type===10)keep('landfall','Life',110,'First landfall',
      who(a)+(e.extra>=2?' was the first Lume to spend three straight seconds on land.':' reached dry ground as the tide receded.'),[a],[e]);
    if(type===13)keep('branch','Life',99,'A new lineage',
      'A large mutation separated '+who(a)+' from the '+CLANS[e.cb]+' branch of its parent, '+who(b)+'.',
      [b,a],[e],'forward');
    if(type===11)keep('extinction','Life',101,'The last light went out',
      'The population reached zero in epoch '+e.extra+'.',[],[e]);
    if(type===1&&e.extra>1)keep('restart','Life',103,'Life returned',
      'A new population appeared at the start of epoch '+e.extra+'.',[],[e]);
  }
  for(const [mentor,learners] of students){
    if(learners.size<2)continue;
    const events=[...learners.values()],first=events[0],last=events.at(-1);
    const groups=new Set(events.map(e=>e.ca)).size;
    keep('school','Learning',76+Math.min(10,learners.size),'One adult, '+learners.size+' learners',
      who(mentor)+' was copied by '+learners.size+' different youngsters'+(groups>1?' across '+groups+' lineages':'')+'.',
      [first.a,mentor,last.a],[first,last],'outward');
  }
  for(const p of pairs.values()){
    for(const kind of [5,7]){
      const items=p[kind],first=items[0],second=items.find(e=>e.a!==first.a);
      if(!second)continue;
      const {a,b}=first;
      const gap=second.t-first.t;
      if(kind===7)keep('return','Encounters',84+Math.min(4,gap/(10*HZ)),'A gift returned',
        gap<HZ?who(a)+' and '+who(b)+' gave each other energy within a second.':
          who(a)+' gave energy to '+who(b)+'. '+span(first,second)+' later, '+who(b)+' gave some back.',
        [a,b],[first,second],'both');
      else keep('duel','Encounters',52+Math.min(12,items.length),'A rivalry',
        who(a)+' and '+who(b)+' each drew energy from the other. This pair recorded '+items.length+' siphons.',
        [a,b],[first,second],'both');
    }
    if(p[4].length>1){
      const first=p[4][0],last=p[4].at(-1);
      keep('cores','Encounters',85+Math.min(4,p[4].length),'The same pair returns',
        who(first.a)+' and '+who(first.b)+' opened '+p[4].length+' pearls together over '+span(first,last)+'.',
        [first.a,first.b],[first,last],'pair');
    }
    if(p[4].length&&p[5].length){
      const joint=p[4][0],other=p[5][0],links=[joint,other].sort((a,b)=>a.k-b.k);
      keep('switch','Encounters',74,'Cooperation and competition',
        who(other.a)+' and '+who(other.b)+' opened a pearl together. '+who(other.a)+' also drew energy from '+who(other.b)+'.',
        [other.a,other.b],links,'pair');
    }
  }
  if(notes.size<4){
    // A young world might have only one event. Describe exactly that evidence.
    const short={
      1:['Life','The founding population'],2:['Life','A new generation'],4:['Encounters','A shared pearl'],
      6:['Learning','A lesson nearby'],7:['Encounters','A gift of energy'],5:['Encounters','Energy changed hands'],
      8:['Encounters','A bond formed'],9:['Life','The falling tide']
    };
    const used=new Set([...notes.values()].flatMap(n=>n.links.map(e=>e.k)));
    for(const type of [6,4,2,7,8,5,9,1]){
      const e=log.find(entry=>entry.type===type&&!used.has(entry.k));
      if(!e||notes.size>=4)continue;
      const ids=[e.a,e.b].filter(Boolean);
      if([6,2,5].includes(type))ids.reverse();
      const body=e.type===1?'The first Lumes appeared in this world.':eventTitle(e)+'.';
      keep('single'+type,short[type][0],20,short[type][1],body,ids,[e],[4,8].includes(type)?'pair':'forward');
    }
  }
  const entries=[...notes.values()].sort((a,b)=>b.rank-a.rank||b.t-a.t);
  return {entries,who,colours,start,end};
}

function openNotes(timeline,hooks){
  const {entries,who,colours,start,end}=fieldObservations(timeline);
  const format=t=>fmtTime(t).replace(/^00:/,'');
  const groups=['All','Learning','Encounters','Life'].filter(g=>g==='All'||entries.some(n=>n.group===g));
  const clips=[];
  const stamp=e=>{
    const idx=clips.push(e)-1;
    const label='Replay '+format(e.t)+' · '+eventTitle(e);
    return '<button type="button" data-fn-clip="'+idx+'" title="'+escaped(label)+'" aria-label="'+escaped(label)+'">'+
      icon('play',11)+format(e.t)+'</button>';
  };
  const chain=n=>{
    const node=id=>'<span><i style="--fn-dot:'+COLORS[colours.get(id)]+'"></i>'+escaped(who(id))+'</span>';
    let html='';
    n.ids.forEach((id,k)=>{
      if(k){
        const left=n.direction==='both'||n.direction==='outward'&&k===1;
        const right=n.direction==='both'||n.direction==='forward'||n.direction==='outward'&&k===2;
        html+='<svg viewBox="0 0 38 10" width="38" height="10" aria-hidden="true"><path d="M2 5h34'+
          (left?'M6 1 2 5l4 4':'')+(right?'M32 1l4 4-4 4':'')+'"/></svg>';
      }
      html+=node(id);
    });
    return html;
  };
  const card=n=>'<article data-fn-group="'+n.group+'"><div class="fn-title">'+
    '<i>'+eventIcon(n.links.at(-1))+'</i><strong>'+escaped(n.title)+'</strong></div>'+
    '<p>'+escaped(n.body)+'</p><div class="fn-row"><div class="fn-chain">'+chain(n)+'</div>'+
    '<div class="fn-clips">'+n.links.filter((e,i)=>!i||e.t-n.links[0].t>=HZ).map(stamp).join('<span>›</span>')+'</div></div></article>';
  const tabs=groups.length>1?'<div class="fn-tabs">'+groups.map((g,i)=>
    '<button data-fn-filter="'+g+'" aria-pressed="'+(i===0)+'">'+g+'</button>').join('')+'</div>':'';
  showModal('Field notes','<div class="fn-root"><div class="fn-books">'+
    '<button data-fn-book="recent" aria-pressed="true">'+icon('clock',14)+'Recent</button>'+
    '<button data-fn-book="history" aria-pressed="false">'+icon('dna',15)+'World history</button></div>'+
    '<section class="fn-recent"><div class="fn-window">'+
    '<span>'+escaped(timeline.name)+'</span><span>'+icon('clock',14)+format(start)+' – '+format(end)+'</span></div>'+
    (entries.length?'<p>Select a timestamp to replay the moment.</p>'+tabs+entries.map(card).join(''):
      '<p>No encounters recorded in this stretch of time. Let the world run a little longer.</p>')+
    '</section><section class="fn-history" hidden></section></div>');
  const wrap=modal.querySelector('.fn-root');
  const past=wrap.querySelector('.fn-history'),recent=wrap.querySelector('.fn-recent');
  modal.scrollTop=0;
  wrap.onclick=event=>{
    const button=event.target.closest('button');if(!button)return;
    if(button.dataset.fnBook){
      recent.hidden=button.dataset.fnBook==='history';past.hidden=!recent.hidden;
      for(const tab of wrap.querySelectorAll('[data-fn-book]'))tab.setAttribute('aria-pressed',String(tab===button));
      if(recent.hidden&&!past.childNodes.length)openWorldHistory(timeline,past,stamp,format);
      modal.scrollTop=0;return;
    }
    if(button.dataset.fnInspect){
      const id=Number(button.dataset.fnInspect);
      if(timeline.view.get(id)){modal.close();select(id)}
      return;
    }
    if(button.dataset.fnClip!==undefined){hooks.replay(clips[+button.dataset.fnClip]);return}
    const filter=button.dataset.fnFilter;
    if(!filter)return;
    for(const tab of wrap.querySelectorAll('[data-fn-filter]'))tab.setAttribute('aria-pressed',String(tab===button));
    for(const item of recent.querySelectorAll('article'))item.hidden=filter!=='All'&&item.dataset.fnGroup!==filter;
  };
}

// Reconstruct an illustration from each recorded animal's own birth traits.
// Identical events share a card when one newborn breaks several records.
function openWorldHistory(timeline,host,stamp,format){
  const w=timeline.view,h=timeline.history,items=new Map();
  const rank=[10,17,20,13,24,21,22,23,6,2,1];
  const name=id=>nameOf(id,timeline.seed);
  const types={
    1:'One of the founders',2:'First offspring',6:'First lesson',10:'First landfall',
    13:'A lineage branches',17:'First birth on land',20:'Largest trait change',
    21:'Four legs',22:'Six legs',23:'Eight legs',24:'Life returns'
  };
  const caption=r=>{
    const who=name(r.id),other=name(r.b);
    switch(r.key){
      case 1:return who+' was among the 30 original Lumes in this world.';
      case 2:return other+' gave rise to '+who+', the first of a new generation.';
      case 6:return who+' copied '+other+' after the adult gained energy.';
      case 10:return who+' spent three straight seconds on land, walking on '+2*r.extra+' legs.';
      case 13:return 'A mutation split '+who+' from the '+CLANS[r.cb]+' lineage of its parent, '+other+'.';
      case 17:return other+' gave rise to '+who+' on dry ground.';
      case 20:{
        const {trait,delta}=WorldHistory.change(r),amount=Math.abs(delta);
        return TRAITS[trait]+' changed by '+amount+(amount===1?' point':' points')+', from '+
          Math.round(r.parent[trait]*100)+' in '+other+' to '+Math.round(r.genes[trait]*100)+' in '+who+'.';
      }
      case 24:return who+' was among the new founders when epoch '+r.extra+' began after extinction.';
      default:return who+' inherited '+2*landPairs(r.genes)+' legs. Its parent '+other+' had '+2*landPairs(r.parent)+'.';
    }
  };
  for(const row of h.at(w.tick).sort((a,b)=>rank.indexOf(a.key)-rank.indexOf(b.key))){
    const key=row.t+':'+row.id;
    if(!items.has(key))items.set(key,[]);
    items.get(key).push(row);
  }
  const collection=[...items.values()];
  host.innerHTML='<div class="fn-window"><span>'+escaped(timeline.name)+' · Epoch '+w.h[3]+'</span><span>'+
    icon('clock',14)+format(h.from)+' – '+format(w.tick)+'</span></div>'+
    '<p>Portraits preserve inherited traits beyond the five-minute replay.'+
    (h.from?' Firsts and records cover the time since import.':'')+'</p>'+
    (collection.length?collection.map(group=>{
      const r=group[0];
      const event={t:r.t,type:r.key===24?1:r.key>=20?2:r.key,a:r.id,ca:r.clan,b:r.b,cb:r.cb,extra:r.extra,x:r.x,y:r.y};
      const replayable=r.t>=timeline.first;
      const clip=replayable?stamp(event):'<time>'+icon('clock',12)+format(r.t)+' · Archived</time>';
      const inspect=w.get(r.id)?'<button data-fn-inspect="'+r.id+'">Inspect '+escaped(name(r.id))+'</button>':'';
      const notes=group.map(caption).join(' ');
      return '<div class="fn-plate" style="--line:'+COLORS[r.clan]+'">'+
        '<canvas width="272" height="272" aria-hidden="true"></canvas><div class="fn-detail">'+
        '<b>'+types[r.key]+'</b><h3>'+escaped(name(r.id))+' '+CLANS[r.clan]+'</h3>'+
        '<small>Gen '+r.gen+' · #'+r.id+'</small><p>'+escaped(notes)+'</p>'+
        '<div class="fn-clips">'+clip+inspect+'</div></div></div>';
    }).join(''):'<p>New discoveries will appear as the population grows.</p>');
  const plates=[...host.querySelectorAll('canvas')].map((cv,i)=>{
    const r=collection[i][0],ctx=cv.getContext('2d'),f=new Float32Array(136);f[24]=r.hue;
    const a={id:r.id,g:r.genes,f,clan:r.clan,motor:[0,0,0,0],calls:[0,0,0,0],colour:COLORS[r.clan],
      pairs:landPairs(r.genes),groundBlend:r.dry,onLand:!!r.dry,walkCycle:.13};
    return {cv,ctx,a,recorded:r.t/HZ};
  });
  const paint=(plate,seconds)=>{
    const {ctx,a,recorded}=plate;
    ctx.clearRect(0,0,272,272);drawPortrait(ctx,a,48+12*a.g[2],recorded+seconds);
  };
  for(const plate of plates)paint(plate,0);
  // Animate only the specimen under examination. The world stays paused.
  if(!matchMedia('(prefers-reduced-motion: reduce)').matches)for(const plate of plates){
    let active=false;
    plate.cv.parentElement.addEventListener('pointerenter',()=>{
      if(active)return;
      active=true;
      const began=performance.now();let last=0;
      function breathe(now){
        if(!modal.open||!host.isConnected||host.hidden||!plate.cv.parentElement.matches(':hover')){active=false;return}
        if(now-last>52){paint(plate,(now-began)/1000);last=now}
        requestAnimationFrame(breathe);
      }
      requestAnimationFrame(breathe);
    });
  }
}
