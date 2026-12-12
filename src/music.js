// Slow electronic orchestration of Erik Satie's Gymnopédie No. 1, 1888,
// bars 1–16. Original engraving, IMSLP #03213, first page of No. 1.
// https://commons.wikimedia.org/wiki/File:IMSLP03213-Satie-GymnopediesOrEd.pdf
// All musical events come from those bars. Atmospheric effects are a
// separate, unpitched noise layer. This clock never advances the simulation.
class Soundscape {
  constructor(){
    this.ctx=null;this.volume=.38;this.on=true;this.bar=0;this.active=false;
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
      // Harmonic spectra for three instruments. Detuning is confined to the
      // upper voices so the deepest register remains steady in mono.
      const wave=partials=>a.createPeriodicWave(new Float32Array(partials.length),Float32Array.from(partials));
      this.bass=wave([0,1,.36,.21,.11,.067,.034,.015,.009]);
      this.glass=wave([0,1,.21,.092,.038,.019,.008,.006,.004]);
      this.silk=wave([0,1,.09,.06,.015,.01]);
      a.onstatechange=()=>this.status();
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
  startScore(intro){
    const a=this.ctx,now=a.currentTime,t=now+.046;
    if(this.bus){
      // Watching the opening a second time releases the old orchestration.
      this.bus.gain.setTargetAtTime(0,now,.043);
      this.endIntro();
    }
    this.bus=a.createGain();this.bus.connect(this.mix);this.bus.connect(this.room);
    this.active=intro;this.bar=0;this.next=t;
    if(intro){
      const layer=this.layer=a.createGain(),fxSend=a.createGain();
      layer.connect(this.mix);fxSend.gain.value=.45;layer.connect(fxSend).connect(this.room);
      // Ignition, aperture, negative space, then the scale reveal. The
      // large dynamics belong only to these first bars and never loop.
      const g=layer.gain;
      g.setValueAtTime(1,t);
      for(const [dt,v] of [[5,1],[7.1,.61],[8.25,.24],[9.51,1],[11.9,1],[15.3,0]])
        g.linearRampToValueAtTime(v,t+dt);
      this.effects(t);
    }
    this.schedule();
  }
  beginIntro(){
    if(this.ctx&&this.ctx.state!=='closed')this.startScore(true);
  }
  endIntro(){
    this.active=false;
    if(!this.layer)return;
    const g=this.layer.gain,t=this.ctx.currentTime;
    g.cancelAndHoldAtTime(t);g.setTargetAtTime(0,t,.067);this.layer=null;
  }
  // A wide, filtered noise gesture. No pitched oscillators are used for FX.
  air(start,attack,decay,level,hp,from,to,width=1){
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
    src.connect(bassCut).connect(lp).connect(amp).connect(this.layer);
    src.start(start,(start*.71)%3.5);src.stop(start+attack+decay+.01);
  }
  effects(t){
    // Pressure through water, a flash of air around the title, then a broader
    // inward breath and an outward rush as the full habitat comes into focus.
    this.air(t,.19,2.1,2.25,33,280,68,0);
    this.air(t+.08,.12,1.22,.12,390,3800,590);
    this.air(t+.32,1.35,1.7,.09,205,410,3100);
    this.air(t+1.57,.065,2.7,1.32,37,260,78,0);
    this.air(t+1.61,.23,4.3,.078,480,5700,760);
    this.air(t+6.85,2.61,1.25,.135,130,290,2800);
    this.air(t+9.43,.092,3.6,2.53,31,242,63,0);
    this.air(t+9.48,.21,3.3,.17,160,3100,420);
    this.air(t+9.63,1.47,3.8,.058,920,2800,4500);
  }
  tone(bus,midi,start,hold,power,attack,tail,timbre,pan=0,cents=0){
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
  note(midi,t,len,level,voice){
    const bloom=this.active&&this.bar<3;
    if(voice===0){
      this.tone(this.bus,midi,t,len,level,.46,2.85,this.bass);
      // Octave doubling of the score's bass on the opening and the wide shot.
      if(bloom){
        const reveal=this.bar===2;
        const weight=[.22,.105,.31][this.bar];
        this.tone(this.layer,midi-12,t,len*.85,weight,reveal?.11:.17,2.5,this.bass);
        this.tone(this.layer,midi,t,len*.83,weight*.66,reveal?.065:.16,2.6,this.silk);
      }
      return;
    }
    const lead=voice===2,pan=.26*Math.sin(midi*1.3+this.bar*.065);
    const tint=.5+.5*Math.sin(this.bar*.043+midi*.11);
    for(const side of [-1,1]){
      this.tone(this.bus,midi,t,len,level*(lead?.86:.7),lead?.22:.91,3.2,
        side<0?this.silk:this.glass,pan+side*(lead?.22:.45),side*(1.7+1.1*tint));
      if(bloom){
        // Spread the original chord in stereo. The upper partials open up
        // as the camera pulls away from the first cell.
        this.tone(this.layer,midi,t,len,level*[1.38,.58,1.68][this.bar],
          this.bar===2?.28:.67,3.7,this.glass,side*.79,side*4.5);
      }
    }
  }
  schedule(){
    const a=this.ctx;if(!a||a.state==='closed')return;
    if(!this.bus){this.startScore(false);return}
    if(this.next<a.currentTime)this.next=a.currentTime+.08;
    const beat=60/38;
    while(this.next<a.currentTime+8){
      const n=this.bar%16,t=this.next;
      const [bass,...chord]=n%2?[38,57,61,66]:[43,59,62,66];
      this.note(bass,t,3*beat,.126,0);
      for(const p of chord)this.note(p,t+beat,2*beat,.036,1);
      if(n===4||n===12){
        [78,81,79,78,73,71,73,74,69].forEach((p,i)=>this.note(p,t+(i+1)*beat,(i===8?3:1)*beat,.046*Math.sin(.8+.18*i),2));
      }
      if(n===8)this.note(66,t,12*beat,.035,1);
      this.next+=3*beat;this.bar++;
    }
  }
}
