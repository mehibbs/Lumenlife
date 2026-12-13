// Run node render-weave.cjs in Bridge/Audio. No downloads or audio devices.
// The only pitched source is the project's own Beethoven rendering in
// S_FirstTide.wav. See Weave.md for the 1802 edition and camera cues.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const pcm = fs.readFileSync(path.join(__dirname,'S_FirstTide.wav'));
const hash = bytes => crypto.createHash('sha256').update(bytes).digest('hex');
assert.equal(hash(pcm),'c02d63449f6756b406de46aec2928c0d86d98c95e942798dcb71fd95d53969cf');
const rate = 48000, frames = 24*rate, start = Math.round(152.164*rate);
assert.equal(pcm.readUInt32LE(24),rate);
assert.equal(pcm.readUInt16LE(22),2);
assert.equal(pcm.readUInt16LE(34),16);
assert.equal(pcm.toString('ascii',36,40),'data');
assert(start+frames <= pcm.readUInt32LE(40)/4);
let seed = 0x47e5f43b;
const random = () => {
  seed ^= seed<<13;
  seed ^= seed>>>17;
  seed ^= seed<<5;
  return (seed>>>0)/4294967296;
};
const fx = [new Float64Array(frames),new Float64Array(frames)];
const gain = db => 10**(db/20);
const db = v => +(20*Math.log10(v)).toFixed(2);
const rise = (t,a,b) => {
  const u = Math.min(1,Math.max(0,(t-a)/(b-a)));
  return u*u*(3-2*u);
};
const breath = (t,a,b,c,d) => rise(t,a,b)*(1-rise(t,c,d));
const pole = hz => -Math.expm1(-2*Math.PI*hz/rate);

// Low-passed air with a soft high-pass for handling noise. Wet impulses
// lose their high end first. Use a warm-up so slow filters start in motion.
function texture(n,lo,hi,dark=0) {
  const v = new Float64Array(n);
  const k = pole(hi), slow = pole(lo);
  let a=0,b=0,c=0,d=0,power=0;
  for(let i=-Math.min(n,1600);i<n;i++) {
    const l = k*(1-dark*Math.max(0,i/n));
    a += l*(2*random()-1-a);
    b += l*(a-b);
    c += slow*(b-c);
    d += slow*(b-c-d);
    if(i>=0) {
      v[i] = b-c-d;
      power += v[i]*v[i];
    }
  }
  const scale = Math.sqrt(n/power);
  for(let i=0;i<n;i++)v[i] *= scale;
  return v;
}
function wash(lo,hi,level,spread,shape) {
  const centre = texture(frames,lo,hi);
  const common = Math.sqrt(1-spread*spread), amp = gain(level);
  for(let ch=0;ch<2;ch++) {
    const side = texture(frames,lo,hi);
    for(let i=0;i<frames;i++)
      fx[ch][i] += amp*shape(i/rate,ch)*(common*centre[i]+spread*side[i]);
  }
}
// The shore recedes under the canopy, then opens across the full field.
wash(85,490,-42,.65,(t,c) =>
  .6*breath(t,0,1,4,5.7)+.89*breath(t,4.7,5.68+.22*c,6.06,7.1)+
  .62*breath(t,7.4,8.7,8.92,9.23)+.54*breath(t,9.7,10.3,10.73,11.45)+
  .53*breath(t,15.1,16.14,16.9,18.9)+breath(t,17,18.45-.52*c,19.2,23.9));
wash(780,4700,-50,.91,(t,c) =>
  .52*breath(t,1,2.4,4.8,5.8)+.72*breath(t,6.3,7,8.87,9.26)+
  .66*breath(t,9.48,9.8,10.4,11.16)+
  1.22*breath(t,15.15+.33*c,17.57+.4*c,19,21.5)+.62*breath(t,19,21.5,22,23.98));
wash(32,102,-32,.18,t =>
  .22*breath(t,.05,.46,.57,1.7)+.36*breath(t,4,5.5,5.65,6.33)+
  .31*breath(t,8.13,9.06,9.1,9.29)+.51*breath(t,9.45,9.57,9.69,10.7)+
  .48*breath(t,14.35,15.93,16.04,16.5)+breath(t,16.19,16.98,17.19,19.56));
wash(105,750,-37,.87,(t,c) =>
  .36*breath(t,2.42,3.6,3.74,4.6)+.35*breath(t,7.1,8.3,8.51,9.17)+
  breath(t,15.35+.24*c,16.87+.28*c,17.28+.53*c,19.76));

// Each contact has independent inertia, direction and filter history.
// All tactile sounds are aperiodic, with no oscillators or pitch source.
function contact(time,len,lo,hi,level,pan,attack=.04,tail=2.8,dark=.68) {
  const n=Math.round(rate*len), offset=Math.round(rate*time);
  const v=texture(n,lo,hi,dark);
  const left=Math.sqrt(1-pan),right=Math.sqrt(1+pan),amp=gain(level);
  for(let i=0;i<n;i++) {
    const u=i/n, x=amp*v[i]*rise(u,0,attack)*(1-u)**tail;
    fx[0][offset+i]+=left*x;
    fx[1][offset+i]+=right*x;
  }
}
function brush(time,len,pan,travel,level,grains) {
  contact(time,len,650,3900,level-3,pan,.31,1.24,.29);
  for(let j=0;j<grains;j++) {
    const u=random(), size=.4+1.6*random();
    const distance=Math.min(.95,Math.max(-.95,pan+travel*u+(random()-.5)*.15));
    contact(time+len*u,.019*size,1450/size,8000/size,
      level-2-8*random()-18*(u-.48)**2,distance,.046,3.18);
  }
}
brush(.67,.41,-.23,.16,-36,38);
contact(1.033,.14,155,850,-32,-.12);
brush(1.49,1.11,-.06,.21,-37,50);
brush(2.89,.81,.27,-.38,-35,63);
contact(3.54,.085,340,1140,-33,.12);
brush(4.03,.57,.09,.18,-38,56);
brush(6.46,.49,.32,-.14,-35,50);
brush(7.26,1.43,.18,-.43,-36,98);
brush(8.842,.347,-.13,.08,-35,45);
// Silence the fine detail just before the stem catches. A wet snap,
// two fibres springing back, then displaced water falling away.
contact(9.45,.043,570,4350,-25,-.09,.015,3.85);
contact(9.452,.209,112,710,-25,0,.022,3.54);
contact(9.469,.028,1840,6340,-31,.11);
contact(9.506,.12,335,1860,-30,.08);
brush(9.527,.237,.06,.23,-36,31);
brush(9.692,.703,-.12,-.36,-40,34);
for(let j=0;j<34;j++)
  contact(9.59+random()**2*1.12,.043+random()*.078,555,3400,
    -39-10*random(),1.6*random()-.8);
brush(11.71,.68,.54,-.45,-39,35);
contact(12.458,.295,112,730,-34,.24,.085);
brush(12.536,.293,-.12,-.3,-38,21);
brush(13.358,.491,-.36,.17,-40,40);
contact(14.072,.266,166,975,-37,-.16);
brush(14.51,.35,-.31,-.24,-42,29);
brush(21.36,.556,.37,-.24,-42,21);

// Retain one continuous, stereo, sample-for-sample score excerpt. Only
// its gain changes. The separate water component takes over at the end.
const output=Buffer.alloc(44+4*frames);
pcm.copy(output,0,0,44);
output.writeUInt32LE(output.length-8,4);
output.writeUInt32LE(output.length-44,40);
let peak=0,power=0,side=0,mono=0;
for(let i=0;i<frames;i++) {
  const t=i/rate;
  const music=rise(t,0,.114)*(1-rise(t,21.32,23.92))*
    gain(-.8+2.1*rise(t,1.65,5.75)-4.7*breath(t,8.71,9.24,9.64,10.52)-
      .91*breath(t,10.82,11.77,13.3,14.76)+5.11*rise(t,14.4,17.08)-2.3*rise(t,19.65,22.1));
  const sample=ch=>fx[ch][i]+music*pcm.readInt16LE(44+4*(start+i)+2*ch)/32768;
  const l=sample(0),r=sample(1);
  peak=Math.max(peak,Math.abs(l),Math.abs(r));
  power+=l*l+r*r; side+=(l-r)**2; mono+=(l+r)**2;
  output.writeInt16LE(Math.round(l*32767),44+4*i);
  output.writeInt16LE(Math.round(r*32767),46+4*i);
}
assert(peak<.6&&peak>.13&&side>0&&mono>side);
assert.equal(output.readUInt32LE(44),0);
assert.equal(output.readUInt32LE(output.length-4),0);
fs.writeFileSync(path.join(__dirname,'S_Weave.wav'),output);
console.log({frames,rate,peak:db(peak),rms:db(Math.sqrt(power/(2*frames))),
  mono:db(Math.sqrt(mono/(4*frames))),side:db(Math.sqrt(side/(4*frames))),sha256:hash(output)});
