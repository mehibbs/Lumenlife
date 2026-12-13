// All music is orchestrated from historical public-domain scores. See SCORE.md.
// New atmospheric transients are unpitched. Audio never drives the simulation.
class Soundscape {
  constructor(){
    this.ctx=null;this.volume=.38;this.on=true;this.bar=0;this.active=false;
    this.track='satie';this.mode='auto';this.mood='quiet';this.recent=[];
    this.choices=[{id:'auto',label:'Follow the world'},...Object.entries(REPERTOIRE).map(([id,v])=>({id,label:v.label}))];
    try{
      const a=this.ctx=new AudioContext({latencyHint:'playback'});
      this.out=a.createGain();this.out.gain.value=this.volume;this.out.connect(a.destination);
      this.mix=a.createGain();
      // Leave quiet passages alone. Round only the loudest peaks, before user gain.
      const ceiling=a.createWaveShaper(),curve=new Float32Array(8193);
      for(let i=0;i<curve.length;i++){
        const x=(i/4096-1)*4,m=Math.abs(x);
        curve[i]=Math.sign(x)*(m<=.55?m:.55+.36*Math.tanh((m-.55)/.36));
      }
      ceiling.curve=curve;
      // Web Audio clamps waveshaper input at unity. Allow four times that
      // range so even coincident attack and reverb peaks keep a soft edge.
      const pad=a.createGain();pad.gain.value=.25;
      const subsonic=a.createBiquadFilter();
      subsonic.type='highpass';subsonic.frequency.value=26;subsonic.Q.value=-2;
      this.mix.connect(subsonic).connect(pad).connect(ceiling).connect(this.out);

      // Stereo impulse with a diffuse late tail and a clear first arrival.
      const random=new Stream('Lumenlife soundstage');
      const impulse=a.createBuffer(2,Math.round(5.5*a.sampleRate),a.sampleRate);
      const noise=this.noise=a.createBuffer(2,Math.round(4*a.sampleRate),a.sampleRate);
      for(let k=0;k<2;k++){
        const ch=impulse.getChannelData(k),grain=noise.getChannelData(k);
        let damp=0;
        for(let i=0;i<ch.length;i++){
          const x=random.next()*2-1;
          if(i<grain.length)grain[i]=x;
          damp=.68*damp+.32*x;
          ch[i]=damp*(1-i/ch.length)**2.65*Math.min(1,i/(a.sampleRate*.054));
        }
      }
      this.room=a.createConvolver();this.room.buffer=impulse;
      const wet=a.createGain();wet.gain.value=.77;
      const bassTrim=a.createBiquadFilter();bassTrim.type='lowshelf';
      bassTrim.frequency.value=115;bassTrim.gain.value=-5;
      this.room.connect(bassTrim).connect(wet).connect(this.mix);
      // Harmonic spectra for the instruments. Detuning is confined to the
      // upper voices so the deepest register remains steady in mono.
      const wave=partials=>a.createPeriodicWave(new Float32Array(partials.length),Float32Array.from(partials));
      this.bass=wave([0,1,.36,.21,.11,.067,.034,.015,.009]);
      this.glass=wave([0,1,.21,.092,.038,.019,.008,.006,.004]);
      this.silk=wave([0,1,.09,.06,.015,.01]);
      this.harp=wave([0,1,.27,.13,.044,.094,.025,.015,.008]);
      this.felt=wave([0,1,.08,.052,.036,.012]);
      this.bow=wave([0,1,.42,.23,.132,.085,.061,.042,.028,.012]);
      a.onstatechange=()=>{
        this.status();
        if(a.state==='running'&&this.waiting){
          const {track,scene,start}=this.waiting;
          this.startScore(track,scene,undefined,(performance.now()-start)/1000);
        }
        if(a.state==='running'&&this.surfWaiting!=null){
          this.beginSurf((performance.now()-this.surfWaiting)/1000);
        }
      };
      const unlock=()=>{
        if(this.on&&a.state==='suspended')a.resume().catch(()=>{});
      };
      document.addEventListener('pointerdown',unlock);
      document.addEventListener('keydown',unlock);
      unlock();
      // Give the first visual frame ownership of the downbeat. If the opening
      // is disabled, the first scheduler pass starts the quiet rendering.
      this.timer=setInterval(()=>this.schedule(),450);
    }catch{this.on=false;this.ctx=null}
    this.status();
  }
  status(){
    const btn=$('sound');
    btn.classList.toggle('on',this.on&&this.ctx?.state==='running');
    btn.classList.toggle('muted',!this.on);
    btn.title=this.on&&this.ctx?.state==='suspended'?'Click to start music':'Music and volume  ·  M';
    btn.setAttribute('aria-label',btn.title);
  }
  set(value,vol=this.volume){
    if(!this.ctx){message('Sound is unavailable on this device.');return}
    this.on=value;this.volume=clamp(vol,0,1);
    if(value)this.ctx.resume().catch(()=>{});
    this.out.gain.setTargetAtTime(value?this.volume:0,this.ctx.currentTime,.036);
    this.status();
  }
  get title(){return REPERTOIRE[this.track].title}
  get credit(){return REPERTOIRE[this.track].credit}
  choose(id){
    if(!this.choices.some(item=>item.id===id)||!this.ctx)return;
    this.mode=id;
    if(id==='auto'){this.mood='quiet';return}
    if(this.track!==id||!this.bus)this.startScore(id);
  }
  // A reader, never a writer. Only clocked observations of population and
  // encounters influence the mix. No scenario reads back an audio decision.
  observe(w,timeline){
    if(!this.ctx||!w||timeline?.isPast||this.active)return;
    const now=this.ctx.currentTime;
    const sample={time:now,tick:w.tick,n:w.count,births:w.h[4],deaths:w.h[5],
      gifts:w.h[8]+w.h[6],raids:w.h[7],epoch:w.h[3]};
    if(this.world!==w||!this.recent.length||this.recent.at(-1).tick>w.tick){
      this.world=w;this.recent=[sample];this.mood='quiet';
      return;
    }
    if(w.tick===this.recent.at(-1).tick)return;
    this.recent.push(sample);
    while(this.recent.length>2&&(this.recent[1].time<now-14||this.recent.length>72))this.recent.shift();
    const a=this.recent[0],born=sample.births-a.births,died=sample.deaths-a.deaths;
    const help=sample.gifts-a.gifts,losses=sample.raids-a.raids;
    const peril=sample.n<=6||sample.epoch!==a.epoch||died>=born+3||
        (losses>=help*3+6&&died>born);
    const growing=born>=died+2||help>=losses+3;
    this.mood=peril?'peril':growing?'growth':'quiet';
    if(this.mode!=='auto'||!this.bus||this.ctx.state!=='running'||this.track==='debussy')return;
    // Leave room for the current piece. Slow changes can wait until its cadence.
    const played=now-this.started;
    if(peril&&this.track!=='beethoven'&&played>=24)this.startScore('beethoven');
    else if(this.mood==='growth'&&this.track!=='bach'&&played>=43)this.startScore('bach');
  }
  continuation(){
    if(this.mode!=='auto')return this.mode;
    if(this.mood==='peril'&&this.track!=='beethoven')return 'beethoven';
    if(this.mood==='growth'&&this.track!=='bach')return 'bach';
    // Calm stretches still change orchestration and score. Keep the Debussy
    // ascent exclusive to landfall or a listener's explicit selection.
    if(this.track==='satie')return this.mood==='peril'?'beethoven':'bach';
    if(this.track==='bach')return this.mood==='quiet'&&this.previous!=='beethoven'?'beethoven':'satie';
    return 'satie';
  }
  release(node,t,seconds){
    if(!node)return;
    const g=node.gain;
    g.cancelAndHoldAtTime(t);g.linearRampToValueAtTime(0,t+seconds);
  }
  startScore(track,scene='',at,elapsed=0){
    const a=this.ctx;if(!a||a.state==='closed')return;
    const now=a.currentTime,opening=scene==='intro',landing=scene==='shore';
    this.waiting=null;
    // A browser may only permit audio after the first gesture. Keep the
    // cinematic cues on the picture's clock and join the scene in progress.
    if((opening||landing)&&a.state==='suspended'&&a instanceof AudioContext){
      this.waiting={track,scene,start:performance.now()};
      this.active=opening;this.landing=landing;
      return;
    }
    const origin=now-elapsed;
    const t=at??(origin+(opening?.035:landing?.60:.85));
    this.release(this.bus,now,opening?.23:landing?.55:1.05);
    this.release(this.layer,now,.22);
    this.bus=a.createGain();
    let dry=this.bus;
    this.waterFilter=null;
    if(opening&&elapsed<9.47){
      // Go below the surface with the camera. The broad stereo field
      // contracts to the bass, leaving room around the first living pulse.
      const filter=this.waterFilter=a.createBiquadFilter(),f=filter.frequency;
      filter.type='lowpass';filter.Q.value=-5;
      let s=0,level=19000;
      for(const [end,target] of [[7.18,19000],[7.38,320],[8.49,250],[9.47,19000]]){
        if(end>elapsed){
          if(s<=elapsed)f.setValueAtTime(level*(target/level)**((elapsed-s)/(end-s)),now);
          f.exponentialRampToValueAtTime(target,origin+end);
        }
        s=end;level=target;
      }
      dry=this.bus.connect(filter);
    }
    dry.connect(this.mix);dry.connect(this.room);
    this.previous=this.track;this.track=track;this.started=this.next=t;
    this.bar=0;this.active=opening;this.landing=landing;
    this.layer=null;
    if(opening||landing){
      this.recent=[];
      const layer=this.layer=a.createGain(),fxSend=a.createGain();
      layer.connect(this.mix);fxSend.gain.value=.47;layer.connect(fxSend).connect(this.room);
      // Non-looping cinematic effects use the scene clock. Octave voices in
      // this layer double only the source score's existing bass and chords.
      const env=layer.gain;
      const shape=opening
        ?[[2.55,.95],[4.35,.42],[4.82,1],[5.45,.97],[7.23,.74],[7.71,.32],[8.45,.15],[9.52,1],[12.1,.92],[14.1,.41],[15.15,.31],[17.83,.08],[18.93,1],[20.5,.95],[23.98,0]]
        :[[3.75,.82],[7,.89],[11.5,.94],[12.9,.46],[13.62,1],[16.1,.92],[21.4,0]];
      let last=0,level=1;
      for(const [sec,v] of shape){
        if(sec>elapsed){
          if(last<=elapsed)env.setValueAtTime(level+(v-level)*(elapsed-last)/(sec-last),now);
          env.linearRampToValueAtTime(v,origin+sec);
        }
        last=sec;level=v;
      }
      if(elapsed>=last)env.setValueAtTime(0,now);
      if(opening)this.effects(origin+.035);
    }
    this.schedule();
  }
  beginIntro(){this.endLandfall();this.startScore('satie','intro')}
  endIntro(){
    if(!this.active)return;
    this.waiting=null;
    if(this.waterFilter){
      const f=this.waterFilter.frequency,t=this.ctx.currentTime;
      f.cancelAndHoldAtTime(t);f.exponentialRampToValueAtTime(19000,t+.17);
      this.waterFilter=null;
    }
    this.active=false;this.release(this.layer,this.ctx.currentTime,.32);this.layer=null;
    if(this.mode!=='auto'&&this.mode!==this.track)this.startScore(this.mode);
  }
  landfall(){
    const a=this.ctx;
    if(!a||a.state==='closed')return;
    this.endLandfall();
    this.touched=false;
    if(this.mode==='auto')this.startScore('debussy','shore');
    if(a.state==='suspended'&&a instanceof AudioContext)this.surfWaiting=performance.now();
    else this.beginSurf(0);
  }
  // Keep unpitched effects on their own bus so choosing music or reaching
  // the end of a manual track never restarts the crossing.
  beginSurf(elapsed){
    this.surfWaiting=null;
    if(elapsed>=21.4)return;
    const a=this.ctx,now=a.currentTime,t=now-elapsed;
    const surf=this.surf=a.createGain(),send=a.createGain();
    surf.connect(this.mix);send.gain.value=.36;surf.connect(send).connect(this.room);
    // Pull the breeze back before the wide shot. The score keeps its original
    // envelope. A late audio unlock joins whatever remains of the scene.
    let last=0,gain=1;
    for(const [when,value] of [[3.75,.82],[7,.89],[11.5,.9],[12.76,.14],[13.26,.10],[13.58,1],[16.1,.92],[21.4,0]]){
      if(when>elapsed){
        if(last<=elapsed)surf.gain.setValueAtTime(gain+(value-gain)*(elapsed-last)/(when-last),now);
        surf.gain.linearRampToValueAtTime(value,t+when);
      }
      last=when;gain=value;
    }
    this.shores(t+.035);
  }
  endLandfall(){
    this.surfWaiting=null;
    if(this.surf){
      this.release(this.surf,this.ctx.currentTime,.12);
      this.surf=null;
    }
    if(!this.landing)return;
    this.waiting=null;this.landing=false;
    // A skipped crossing leaves the piano playing without the film layer.
    this.release(this.layer,this.ctx.currentTime,.34);this.layer=null;
  }
  touchdown(pan=0,wet=true,bodySize=.5){
    if(this.touched||!this.surf)return false;
    this.touched=true;
    if(!this.on||!this.volume||this.ctx.state==='closed')return false;
    // The toe comes down on the creature's own motion clock. The pad compresses,
    // a few grains move, then water drains from the outer edges of the foot.
    const t=this.ctx.currentTime+.012,m=clamp(bodySize,0,1),side=clamp(pan,-1,1)*.76;
    this.air(t,.017,.19+.09*m,.74+.37*m,54,760-245*m,155,side);
    this.air(t+.009,.037,.135,wet?.184:.103,415,wet?4300:3100,790,side);
    if(wet){
      this.air(t+.049,.006,.073,.176,960,6810,1270,side-.08);
      this.air(t+.134+.059*m,.009,.112,.19,530,4390,990,side+.11);
      this.air(t+.304+.07*m,.005,.080,.113,1460,8030,1770,side-.05);
    }
    return true;
  }
  // A wide, filtered noise gesture. No pitched oscillators are used for FX.
  air(start,attack,decay,level,hp,from,to,width=1){
    if(start<this.ctx.currentTime)return;
    const a=this.ctx,src=a.createBufferSource(),bassCut=a.createBiquadFilter();
    const lp=a.createBiquadFilter(),amp=a.createGain();
    src.buffer=this.noise;src.loop=true;
    bassCut.type='highpass';bassCut.frequency.value=hp;bassCut.Q.value=-3;
    lp.type='lowpass';lp.Q.value=-2;
    lp.frequency.setValueAtTime(from,start);
    lp.frequency.exponentialRampToValueAtTime(to,start+attack+decay*.4);
    const g=amp.gain;
    g.setValueAtTime(0,start);
    g.linearRampToValueAtTime(level*.18,start+attack*.45);
    g.linearRampToValueAtTime(level,start+attack);
    g.exponentialRampToValueAtTime(level*.14,start+attack+decay*.46);
    g.exponentialRampToValueAtTime(.00001,start+attack+decay);
    if(!width){amp.channelCount=1;amp.channelCountMode='explicit'}
    src.connect(bassCut).connect(lp).connect(amp);
    const destination=this.surf||this.layer;
    if(width&&width!==1){
      const pos=a.createStereoPanner();pos.pan.value=width;
      amp.connect(pos).connect(destination);
    }else amp.connect(destination);
    src.start(start,(start*.71)%3.5);src.stop(start+attack+decay+.01);
  }
  effects(t){
    // The swells use broad filtered stereo noise, including two deep arrivals
    // just before the opening title and the full-world reveal.
    this.air(t,.21,2.15,2.1,33,280,68,0);
    this.air(t+.08,.12,1.22,.105,390,3800,590);
    this.air(t+.55,1.67,2.12,.083,205,410,3100);
    this.air(t+2.57,2.07,2.45,.13,135,400,3300);
    this.air(t+4.69,.095,2.6,1.72,33,300,71,0);
    this.air(t+4.71,.085,2.44,.134,430,5480,810,-.32);
    this.air(t+4.77,.22,2.08,.101,610,3750,850,.46);
    // The two sides cross the rolling horizon at different moments.
    // Broadband cloud hiss, a short bow splash, then pressure and bubbles.
    this.air(t+5.14,1.22,.86,.156,205,580,3290,-.57);
    this.air(t+5.91,1.19,.82,.199,114,295,4100,.54);
    this.air(t+7.065,.13,.44,.234,320,7420,460,-.28);
    this.air(t+7.111,.094,.65,.208,455,5950,390,.43);
    this.air(t+7.14,.095,1.91,1.61,38,710,73,0);
    this.air(t+7.21,.32,1.33,.295,69,1060,164);
    const spray=new Stream('Foam under the surface');
    for(let i=0;i<12;i++){
      const delay=spray.range(.03,.91);
      this.air(t+7.18+delay,.016,.08+.39*delay,.109*(1-.69*delay),
        460,spray.range(1900,5100),510,spray.range(-.92,.92));
    }
    this.air(t+8.36,1.06,1.31,.139,110,260,3400);
    this.air(t+9.39,.10,3.6,2.58,31,242,63,0);
    this.air(t+9.46,.19,3.3,.185,160,3100,420);
    this.air(t+9.63,1.47,3.8,.058,920,2800,4500);
    this.air(t+12.2,1.95,1.61,.13,200,2000,630);
    this.air(t+15.5,3.36,1.32,.29,135,260,3540);
    this.air(t+18.79,.11,4.35,2.4,31,247,63,0);
    this.air(t+18.84,.24,3.9,.235,155,4310,520);
    this.air(t+18.91,1.75,3.12,.086,650,1800,4800);
  }
  shores(t){
    this.air(t,.54,2.28,1.54,35,358,103,0);
    this.air(t,.65,3.55,.139,144,386,2430);
    this.air(t+1.92,1.84,3,.08,575,1100,3320);
    this.air(t+5.25,.61,1.26,.063,410,1000,3710);
    // First contact at 5.8 seconds. A narrow splash spreads into a wider
    // wash on the receding side of the camera as the feet unfold.
    this.air(t+5.66,.105,.49,.191,310,5290,760,-.52);
    this.air(t+5.69,.13,1.32,.74,53,790,132,0);
    this.air(t+5.82,.36,1.68,.108,530,5710,890,.47);
    this.air(t+6.01,.072,.51,.094,312,2700,430,-.14);
    this.air(t+6.31,.29,1.35,.049,380,2390,667,-.32);
    this.air(t+9.72,2.12,1.53,.101,170,284,3690);
    this.air(t+13.46,.135,3.78,2.69,32,247,74,0);
    this.air(t+13.51,.19,3.3,.219,130,3510,540);
    this.air(t+13.63,2.1,4.91,.059,510,1640,4610);
  }
  tone(bus,midi,start,hold,power,attack,tail,timbre,pan=0,cents=0){
    const late=this.ctx.currentTime-start;
    if(late>0){
      if(late>=hold)return;
      start+=late;hold-=late;attack=Math.min(.11,attack);
    }
    const a=this.ctx,o=a.createOscillator(),env=a.createGain(),g=env.gain;
    o.setPeriodicWave(timbre);
    o.frequency.value=440*2**((midi-69)/12);o.detune.value=cents;
    g.setValueAtTime(0,start);g.linearRampToValueAtTime(power,start+attack);
    g.exponentialRampToValueAtTime(power*.53,start+Math.max(attack+.06,hold*.84));
    g.exponentialRampToValueAtTime(.000001,start+hold+tail);
    o.connect(env);
    if(pan){
      const position=a.createStereoPanner();position.pan.value=pan;
      env.connect(position).connect(bus);
    }else env.connect(bus);
    o.start(start);o.stop(start+hold+tail+.08);
  }
  perform(e,t){
    const {p,len,voice,strength}=e,b=this.bus;
    const v=strength*(this.track==='debussy'&&this.bar>=6?1.55:1);
    const side=.37*Math.sin(p*.82+this.bar*.31),high=p>=80?.75:1;
    if(this.track==='satie'){
      const bloom=this.active&&this.layer&&this.bar<5;
      const reveal=this.bar===2||this.bar===4;
      if(voice==='deep'){
        this.tone(b,p,t,len,.126,.46,2.85,this.bass);
        if(bloom){
          const weight=[.25,.175,.32,.11,.325][this.bar];
          this.tone(this.layer,p-12,t,len*.85,weight,reveal?.11:.17,2.5,this.bass);
          this.tone(this.layer,p,t,len*.83,weight*.66,reveal?.065:.16,2.6,this.silk);
          // Articulate the existing bass on small speakers at sunrise.
          if(this.bar===1)this.tone(this.layer,p,t,len*.25,.071,.071,1.57,this.bow);
        }
        return;
      }
      const lead=voice==='glass',pan=.26*Math.sin(p*1.3+this.bar*.065);
      const tint=.5+.5*Math.sin(this.bar*.043+p*.11);
      const level=v*(lead?.046:voice==='held'?.035:.036);
      for(const k of [-1,1]){
        this.tone(b,p,t,len,level*(lead?.86:.7),lead?.22:.91,3.2,
          k<0?this.silk:this.glass,pan+k*(lead?.22:.45),k*(1.7+1.1*tint));
        if(bloom){
          this.tone(this.layer,p,t,len,level*[1.38,.91,1.75,.76,1.64][this.bar],
            reveal?.28:.67,3.7,this.glass,k*.79,k*4.5);
          // The title assembles during bar three. Let the same held notes
          // acquire brighter upper partials while the letters settle.
          if(this.bar===2)this.tone(this.layer,p,t,len*.76,level*.51,
            .85,2.3,this.bow,k*.52,k*1.8);
        }
      }
    }else if(this.track==='bach'){
      // A gentle, bright plucked register over bowed, sustained notes.
      if(voice==='bow'){
        this.tone(b,p,t,len,.071*v,.21,1.85,this.silk,-.26);
        this.tone(b,p-12,t,len,.084*v,.22,1.77,this.bass);
      }else if(voice==='reed'){
        this.tone(b,p,t,len,.051,.19,1.32,this.glass,.17);
      }else{
        this.tone(b,p,t,len,.058*v,.024,1.85,this.harp,side*1.75);
        this.tone(b,p,t,len,.031*v,.11,1.4,this.silk,-side*1.8,3.2);
      }
    }else if(this.track==='beethoven'){
      if(voice==='hull'){
        this.tone(b,p,t,len,p<42?.126:.066,.27,2.8,this.bass,p<42?0:side*.53);
      }else if(voice==='solo'){
        this.tone(b,p,t,len,.067,.055,2.7,this.glass,-.21);
        this.tone(b,p,t,len,.044,.15,2.7,this.silk,.37,3);
      }else{
        this.tone(b,p,t,len,.074*v,.055,2.6,this.felt,side*.84);
        this.tone(b,p,t,len,.037*v,.12,1.4,this.silk,-side*1.57,-3.1);
      }
    }else{
      // Fromont’s piano voices move from high arpeggios to a forte descent.
      // An octave registration carries the peak across small speakers.
      const emphasis=this.landing&&this.bar<6;
      const crest=emphasis&&this.bar===4;
      if(voice==='tide'){
        this.tone(b,p,t,len,.069*v,.11,1.97,this.glass,-.16);
        this.tone(b,p-12,t,len,.094*v,.15,1.88,this.bass);
        if(emphasis&&p>=50)this.tone(this.layer,p-24,t,len,(crest?.211:.13)*v,.12,2.4,this.bass);
      }else if(voice==='spray'){
        this.tone(b,p,t,len,.055*v*high,.033,1.62,this.harp,side*1.83);
        this.tone(b,p,t,len,.029*v,.077,1.34,this.silk,-side*1.52,2.1);
      }else{
        const bright=.043*v*high;
        for(const k of [-1,1]){
          this.tone(b,p,t,len,bright,.13,2.34,k<0?this.glass:this.silk,k*.5,k*2.75);
          if(emphasis)this.tone(this.layer,p-12,t,len,(crest?.064:.046)*v,.16,2.5,this.bow,k*.77,k*3.8);
        }
      }
    }
  }
  schedule(until){
    const a=this.ctx;if(!a||a.state==='closed')return;
    if(this.waiting)return;
    if(!this.bus){this.startScore(this.mode==='auto'?'satie':this.mode);return}
    if(this.bar&&this.next<a.currentTime)this.next=a.currentTime+.07;
    const score=REPERTOIRE[this.track];
    // Queue full bars several seconds ahead so drawing delays cannot disrupt
    // sound. An old bus fades even when its final notes are already queued.
    while(this.next<(until??a.currentTime+6.4)&&this.bar<score.bars.length){
      const measure=score.bars[this.bar];
      measure.events.forEach(e=>this.perform(e,this.next+e.t));
      this.next+=measure.seconds;this.bar++;
    }
    if(this.bar===score.bars.length&&this.next<=a.currentTime+.36){
      this.startScore(this.continuation(),'next',this.next+.42);
    }
  }
}
