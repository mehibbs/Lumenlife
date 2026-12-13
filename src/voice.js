// One brief, wordless vocal gesture. The light signal already exists in
// the world. This is an observer's rendering and never reaches the brain.
function lumeVoice(ctx,a,strength){
  const g=a.g,c=a.calls,sr=ctx.sampleRate,level=Math.min(1,Math.abs(strength));
  const rand=new Stream('Breath '+a.id+' '+Math.round(strength*1000));
  const lift=strength>0, double=rand.next()<.19+.55*level;
  const seconds=(double?.429:.262)+.09*level+.081*(1-g[0])+rand.range(0,.057);
  const count=Math.round(seconds*sr),buffer=ctx.createBuffer(1,count,sr),out=buffer.getChannelData(0);
  // The three inherited light sensitivities and body size affect the
  // resonances, breathiness and the rate of vibration of the vocal folds.
  const throat=1.41-.30*g[2]+.074*c[1],voice=320-115*g[2]+34*c[0]+34*level;
  const breath=.041+.026*(1+c[2]),round=.44+.36*c[0]+.12*g[1];
  const onset=rand.next(),breakAt=rand.range(.32,.54),press=rand.range(.11,.23);
  const fwd=rand.range(.1,.82),end=rand.range(.22,.76),swing=rand.range(.17,.33);
  // Vary the opening of the jaw and the rounding of the lips independently.
  // Relatives share a vocal tract, but can make more than one vowel.
  const gap=rand.next(),lip=rand.next(),close2=rand.next(),lift2=rand.next();
  const rise=(x,lo,hi)=>{
    const v=Math.min(1,Math.max(0,(x-lo)/(hi-lo)));return v*v*(3-2*v);
  };
  // A parallel bank of damped vocal tract resonances. Recalculate the
  // filter angles at control rate, with a bandwidth wide enough for glides.
  const resonator=width=>{
    const r=Math.exp(-Math.PI*width/sr),sq=r*r;
    let last=0,older=0,k=0,gain=0;
    return (i,input,freq)=>{
      if(!(i&15)){
        const theta=Math.min(2.87,freq*throat*2*Math.PI/sr);
        k=2*r*Math.cos(theta);gain=2*(1-r)*Math.sin(theta);
      }
      const sample=gain*input+k*last-sq*older;
      older=last;last=sample;
      return sample;
    };
  };
  const F1=resonator(141),F2=resonator(189),F3=resonator(300);
  let phase=0,jitter=0,noise=0,flutter=0,energy=0;
  const closed=.094+.04*g[4];
  for(let i=0;i<count;i++){
    const t=i/count;
    const contact=double?rise(t,breakAt-.08,breakAt)*(1-rise(t,breakAt+.027,breakAt+.126)):0;
    const part=double?(t<breakAt?t/breakAt:(t-breakAt)/(1-breakAt)):t;
    const latter=double&&t>breakAt;
    const opening=rise(part,.023,(latter?.12:.06)+press*(.72+gap));
    const release=rise(part,.29+.31*lip,.88);
    const aperture=latter?.26+.69*close2:.15+.76*gap;
    const roundness=rise(latter?lift2:lip,.45,.79);
    const jaw=(.067+opening*aperture*(1-release*(.22+.68*end)))*(1-.94*contact);
    const front=(latter?end:fwd)+.34*c[1]*(opening-release)+.21*release*(1-2*roundness);
    const swell=rise(t,.0,.23)*(1-rise(t,.26,.66));
    const inflection=(lift?swing:-swing)*rise(t,.41+.21*gap,.95);
    const hz=voice*(.86+(.10+.23*lip)*swell+inflection+.14*jaw-.11*contact+jitter
      +(latter ? .26*(lift2-.5)*rise(part,0,.19):0));
    phase+=hz/sr;
    if(phase>=1){phase--;jitter=rand.range(-.018,.018);flutter=rand.range(.93,1.05)}
    // Asymmetric air flow, a brief closure, and a soft breath on release.
    const pulse=phase<.46?Math.sin(Math.PI*phase/.46)
      :phase<.46+closed?-(.46/closed)*Math.sin(Math.PI*(phase-.46)/closed):0;
    const raw=rand.next()*2-1,air=raw-.79*noise;noise=raw;
    const hiss=onset<.35?.28*(1-rise(t,.033,.155)):0;
    const pop=onset>.65?.31*Math.exp(-Math.abs(t-.089)*117):0;
    const stop=double?.31*Math.exp(-Math.abs(t-breakAt-.06)*96):0;
    const source=pulse*(.87+flutter*.13)*rise(t,0,.07)+air*(breath+pop+hiss+stop+.18*rise(t,.7,1));
    const signal=F1(i,source,270+561*jaw)
      +(.23+.63*jaw)*F2(i,source,990+1250*front+230*jaw-202*round-410*roundness)
      +(.052+.22*jaw)*F3(i,source,2360+540*front+192*jaw-130*roundness);
    const amp=rise(t,0,.066)*(1-rise(t,.74,1))*(.55+.45*jaw)*(1-.75*contact);
    out[i]=amp*(signal+.08*air*(hiss+pop+stop));
    energy+=out[i]*out[i];
  }
  // Match level between different bodies. Taper the DC correction at both
  // ends so even a chain of close calls begins and ends at zero.
  const gain=(.268+.056*level)/Math.sqrt(Math.max(1e-12,energy/count));
  let dc=0,weight=0;
  const edge=Math.round(.008*sr);
  for(let i=0;i<count;i++){
    out[i]=.727*Math.tanh(out[i]*gain);
    dc+=out[i];weight+=Math.min(1,i/edge,(count-1-i)/edge);
  }
  for(let i=0;i<count;i++)out[i]-=dc/weight*Math.min(1,i/edge,(count-1-i)/edge);
  return buffer;
}
