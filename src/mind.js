// A diagnostic instrument, never part of a Lume's nervous system. All arrays
// are owned by this view. No calls to respond(), exploration RNG or UI rewards.
const MIND_INPUTS=[
  ['Food',[2,3,4,5,6,7],'Distance and direction to motes and pearls'],
  ['Neighbours',[8,9,10,11,14,15,16,17,18,26],'Local crowd, relative movement, kinship, trust and contact'],
  ['Light calls',[12,13,27],'Nearby signals in two bands and the direction of a caller'],
  ['Body',[1,19,20],'Energy, alarm and recent gain'],
  ['Terrain',[21,22,23],'Land underfoot and nearby world boundaries'],
  ['Movement',[24,25],'Previous turn and thrust'],
  ['Traces',[28,29,30,31],'Recent light traces in the environment'],
  ['Memory',[32,33,34,35,36,37,38,39,40,41],'The previous ten recurrent activations']
];
const MIND_POLES=[['Left','Right'],['Slow','Fast'],['Give','Take'],['Warm','Cool']];
const mindNum=(x,n=2)=>(x>.5/10**n?'+':'')+x.toFixed(n).replace(/^-0\.00$/,'0.00');
class NeuralTape {
  // Recompute a single noiseless preference in a detached numeric copy.
  // Use the wasm arrays recorded at the decision, never today's observations.
  static response(sample,drop=-1,birth=false){
    const neurons=birth?sample.born:sample.hidden,policy=birth?sample.initial:sample.policy;
    const sat=z=>z/Math.sqrt(1+z*z),x=Float64Array.from(sample.inputs),h=new Float64Array(10);
    if(drop>=0)for(const i of MIND_INPUTS[drop][1])x[i]=0;
    const dot=(weights,k)=>{let s=0;for(let i=0;i<42;i++)s+=weights[42*k+i]*x[i];return s};
    for(let j=0;j<10;j++){
      const old=x[32+j];
      h[j]=old+(.18+.055*j)*(sat(dot(neurons,j))-old);
    }
    x.set(h,32);
    return {h,out:Array.from({length:4},(_,j)=>sat(dot(policy,j)))};
  }
  static snapshot(a){
    const m=a.mind;
    return {tick:m.tick,stats:m.stats.slice(),inputs:m.inputs.slice(),memory:m.memory.slice(),
      hidden:m.hidden.slice(),born:m.born.slice(),policy:m.policy.slice(),initial:m.initial.slice(),
      prob:a.prob.slice(),prior:a.prior.slice(),motor:a.motor.slice(),lessons:a.n[9]};
  }
  constructor(timeline,id){
    this.rows=[];
    const a=timeline.view.get(id);
    if(!a?.mind?.stats[0])return;
    // Restore one exact bookmark in a third engine. Scrubbing a decision
    // while replaying a world leaves both original clocks untouched.
    const end=a.mind.tick,start=Math.max(timeline.first,a.n[4],end-47*6);
    const src=timeline.frames.slice().reverse().find(row=>row.t<=start);
    if(src&&end>=start){
      const reel=Object.create(timeline);
      reel.past=new Engine(timeline.seed);reel.past.load(src.bytes);
      for(let tick=end-6*Math.floor((end-start)/6);tick<end;tick+=6){
        reel.replayTo(tick);
        const item=reel.past.get(id);
        if(item?.mind?.stats[0]&&item.mind.tick===tick)this.rows.push(NeuralTape.snapshot(item));
      }
    }
    this.rows.push(NeuralTape.snapshot(a));
  }
}
// Small live readout in Learning. Brightness and height encode the recurrent
// values. The dots are drawn again only at decision time.
function mindRibbon(div,a){
  const b=div.querySelector('.mind-open'),s=a.mind;
  if(!s||!b)return;
  b.disabled=!s.stats[0];
  if(b.dataset.step===String(s.stats[0]))return;
  b.dataset.step=s.stats[0];
  b.querySelector('small').textContent=s.stats[0]?s.stats[0]+' decisions  ·  Explore':'Waiting for a decision';
  b.querySelector('svg').innerHTML=Array.from(s.memory,(x,i)=>{
    const y=16-12*x,col=x>0?'#80f5eb':'#b69fff';
    return '<path stroke="'+col+'" opacity=".6" d="M'+(i*6+2)+' 16V'+y+'"/><circle fill="'+col+'" cx="'+(i*6+2)+'" cy="'+y+'" r="1.7"/>';
  }).join('');
}
function mindView(id){
  const a=time.view.get(id);
  if(!a?.mind?.stats[0]){message('Wait for a Lume to make a decision.');return}
  const tape=new NeuralTape(time,id),rows=tape.rows;
  const initial=rows.length-1,subject=a.name;
  let at=initial,probe=-1,timer=null;
  const graph=`<div class="mind-head"><canvas width="170" height="170" aria-hidden="true"></canvas>
    <div><small>DECISION REPLAY &nbsp;·&nbsp; GEN ${a.n[3]}</small><h2 id="mindTitle">Inside ${subject}’s mind</h2></div>
    <div class="mind-step"></div></div>
    <div class="mind-main">
      <div class="mind-stage">
        <div class="mind-legend"><span>Inputs</span><span>10 memory cells</span><span>Responses</span></div>
        <div class="mind-grid">
          <div class="mind-senses">${MIND_INPUTS.map(([name,,hint],i)=>'<button type="button" title="'+hint+'" aria-pressed="false" data-sense="'+i+'">'+name+'<i></i></button>').join('')}</div>
          <svg viewBox="0 0 380 336" preserveAspectRatio="none" class="mind-net" role="img" aria-label="Weighted input contributions to ten recurrent cells and their four outputs"></svg>
          <div class="mind-out">${ACT.map((name,i)=>'<div><strong>'+name+'</strong><div class="mind-meter"><i></i><u></u></div><span>'+MIND_POLES[i][0]+'<span>'+MIND_POLES[i][1]+'</span></span></div>').join('')}</div>
        </div>
        <div class="mind-key"><span><i></i>Positive</span><span><i></i>Negative</span><span>Line weight shows strength</span></div>
      </div>
      <aside><div class="mind-aside-head"><b>What changed?</b><button id="mindReset">Reset</button></div>
        <p id="mindResult"></p>
        <div class="mind-table"></div>
        <div class="mind-find"><strong>Try a different input</strong><p>Choose an input on the left to remove it from a copy of this decision. The world stays paused.</p></div>
        <div class="mind-stats"></div>
      </aside>
    </div>
    <div class="mind-controls">
      <button aria-label="Previous decision" id="mindPrev">‹</button>
      <button id="mindPlay"></button>
      <button aria-label="Next decision" id="mindNext">›</button>
      <div class="mind-history"><div></div><input aria-label="Decision" id="mindSeek" type="range" min="0" max="${initial}" value="${initial}"></div>
      <span id="mindClock"></span>
    </div>
    <details class="mind-explain"><summary>How does this brain learn?</summary>
    <p>Every six simulation ticks, 32 inputs (including a constant) and ten memory values feed a recurrent neural network. The Lume tries a small random variation of each response. Energy gained or lost helps it predict later rewards and adjust the connections involved in recent decisions. It can also copy nearby adults.</p>
    <p>The diagram groups inputs by sense. Each line shows their combined signed contribution to a memory cell, or a cell’s contribution to an output. Responses also include direct sensory connections and a constant, omitted from the lines for clarity. The white marker shows the comparison value. The table includes all connections. Values run from −1 to +1 before random exploration.</p>
    <p>Birth uses inherited weights with the same incoming memories and sensations. Now uses the weights after learning. A test sets one input group to zero for this decision only. It cannot show what would have happened if the Lume had lived its whole life without a sense.</p></details>`;
  showModal('', '<div class="mind-room">'+graph+'</div>');
  modal.querySelector('h2').remove();
  const q=s=>modal.querySelector(s),room=q('.mind-room');
  const portrait=q('.mind-head canvas'),pen=portrait.getContext('2d');
  drawPortrait(pen,a,38+13*a.g[2],time.view.tick/HZ);
  const seek=q('#mindSeek'),playButton=q('#mindPlay');
  // The tiny histogram is the surprise of the reinforcement signal, not
  // a success score. Each bar has an exact 6-tick alignment with the thumb.
  q('.mind-history div').innerHTML=rows.map((row,i)=>'<i title="Prediction error '+mindNum(row.prob[4])+'" style="left:'+(i/Math.max(1,initial)*100)+'%;height:'+(3+Math.min(1,Math.sqrt(Math.abs(row.prob[4])))*23)+'px;background:'+(row.prob[4]>=0?'#62d5c5':'#ac95e6')+'"></i>').join('');
  function stop(){clearInterval(timer);timer=null;playButton.textContent='Replay'}
  function paint(){
    const r=rows[at],testing=probe>=0,base=testing?r.prob:r.prior;
    const {h,out}=NeuralTape.response(r,probe),compare=testing?out:r.prob;
    seek.value=at;seek.setAttribute('aria-valuetext','Decision '+r.stats[0]+' of '+rows[initial].stats[0]);
    q('#mindPrev').disabled=at===0;q('#mindNext').disabled=at===initial;seek.disabled=playButton.disabled=!initial;
    q('#mindClock').textContent=shortClock(r.tick)+'.'+String(Math.floor(r.tick%16*100/16)).padStart(2,'0');
    q('.mind-step').innerHTML='<small>DECISION</small><b>'+r.stats[0]+' / '+rows[initial].stats[0]+'</b>';
    q('#mindReset').disabled=!testing;
    drawMindNetwork(q('.mind-net'),r,h,probe);
    room.querySelectorAll('[data-sense]').forEach((el,i)=>{
      el.setAttribute('aria-pressed',String(i===probe));
      const strength=Math.max(...MIND_INPUTS[i][1].map(k=>Math.abs(r.inputs[k])));
      el.style.setProperty('--signal',Math.min(1,strength));
    });
    const change=Array.from(compare,(v,i)=>v-base[i]);
    const best=change.reduce((k,x,i)=>Math.abs(x)>Math.abs(change[k])?i:k,0);
    let d=change[best];
    const description=testing?'Without '+MIND_INPUTS[probe][0].toLowerCase():'With experience';
    const direction=[d>0?'turn further right':'turn further left',d>0?'increase thrust':'reduce thrust',d>0?'lean towards taking':'lean towards giving',d>0?'favour cooler light':'favour warmer light'][best];
    q('#mindResult').innerHTML=Math.abs(d)<.005?'All four responses are nearly identical.':description+', '+subject+(testing?' would tend to ':' tends to ')+'<b>'+direction+'</b> in this situation.';
    const entries=room.querySelectorAll('.mind-out>div');
    q('.mind-table').innerHTML='<div><span>Response</span><span>'+(testing?'Now':'Birth')+'</span><span>'+(testing?'Test':'Now')+'</span></div>'+
      ACT.map((label,i)=>{
        const node=entries[i],shift=x=>clamp((1+x)*50,0,100)+'%';
        node.querySelector('u').style.left=shift(base[i]);
        const bar=node.querySelector('i');
        bar.style.width=Math.abs(compare[i])*50+'%';
        bar.style.left=shift(Math.min(0,compare[i]));
        bar.style.background=compare[i]<0?'#b89cff':'#81efda';
        return '<div class="'+(best===i&&Math.abs(d)>=.005?'loud':'')+'"><span>'+label+'</span><b>'+mindNum(base[i])+'</b><b>'+mindNum(compare[i])+'</b></div>';
      }).join('');
    q('.mind-find strong').textContent=testing?'Testing without '+MIND_INPUTS[probe][0].toLowerCase():'Test one input';
    q('.mind-find p').textContent=testing?MIND_INPUTS[probe][2]+' set to zero in a copy. Select again to restore.':'Select a group on the left to remove it from a copy of this decision. The world stays paused.';
    const changed=r.hidden.reduce((n,x,i)=>n+(Math.abs(x-r.born[i])>1e-5),0);
    q('.mind-stats').innerHTML='<div title="Net energy reward since the previous decision"><span>Energy reward</span><b>'+mindNum(r.stats[1])+'</b></div><div title="Memory weights differing by more than 0.00001 from birth"><span>Memory weights changed</span><b>'+changed+' / 420</b></div>';
  }
  room.querySelectorAll('[data-sense]').forEach(el=>el.onclick=()=>{probe=probe===+el.dataset.sense?-1:+el.dataset.sense;paint()});
  q('#mindReset').onclick=()=>{probe=-1;paint()};
  const move=n=>{stop();at=clamp(n,0,initial);paint()};
  q('#mindPrev').onclick=()=>move(at-1);q('#mindNext').onclick=()=>move(at+1);
  seek.oninput=()=>move(+seek.value);
  playButton.onclick=()=>{
    if(timer){stop();return}
    if(at>=initial)at=0;
    playButton.textContent='Pause';paint();
    timer=setInterval(()=>{if(!room.isConnected||!modal.open){stop();return}at++;paint();if(at===initial)stop()},375);
  };
  modal.addEventListener('close',stop,{once:true});stop();paint();
}
function drawMindNetwork(svg,r,h,probe){
  const nodes=Array.from(h,(v,j)=>[190-27*Math.cos((j-4.5)*.62),20+j*32.8]);
  let lines='',cells='';
  function edge(s,t,val){
    const m=Math.abs(val);
    if(m<.003)return;
    const [x,y]=s,[u,v]=t,dx=(u-x)*.53;
    const k=Math.min(1,Math.sqrt(m*1.65));
    lines+='<path d="M'+x+' '+y+'C'+(x+dx)+' '+y+' '+(u-dx)+' '+v+' '+u+' '+v+'" stroke="'+(val>0?'#73e7dc':'#ba99ff')+'" stroke-width="'+(.28+2.4*k)+'" opacity="'+(.06+.64*k)+'"/>';
  }
  for(let j=0;j<10;j++){
    const [x,y]=nodes[j],v=h[j],colour=v>=0?'#7affee':'#c7a9ff',power=Math.abs(v);
    MIND_INPUTS.forEach(([,indices],i)=>{
      if(i!==probe)edge([0,21+i*42],nodes[j],indices.reduce((s,k)=>s+r.hidden[j*42+k]*r.inputs[k],0));
    });
    for(let k=0;k<4;k++)edge(nodes[j],[380,42+k*84],r.policy[k*42+32+j]*v);
    const radius=5.9+5.8*power;
    cells+='<g fill="'+colour+'"><title>Memory cell '+(j+1)+'  '+mindNum(v,3)+'</title>'+
       '<circle cx="'+x+'" cy="'+y+'" r="'+(radius+7)+'" opacity=".065"/>'+
       '<circle cx="'+x+'" cy="'+y+'" r="'+radius+'" stroke="'+colour+'" fill="#0a1e34"/>'+
       '<circle cx="'+x+'" cy="'+y+'" r="'+(radius-2.8)+'" opacity="'+(.22+.75*power)+'"/></g>';
  }
  svg.innerHTML='<g fill="none">'+lines+'</g>'+cells;
}
