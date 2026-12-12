'use strict';

// Only the simulation's stream belongs to the world. Drawing and UI have independent streams.
const TAU = Math.PI * 2;
const clamp = (x, lo, hi) => Math.min(hi, Math.max(lo, x));
const lerp = (a,b,t) => a + (b-a)*t;
function hashSeed(s){
  let h = 2166136261;
  for (const ch of String(s)) h = Math.imul(h ^ ch.codePointAt(0), 16777619);
  return h >>> 0;
}
class Stream {
  constructor(seed){ this.state = hashSeed(seed); }
  next(){
    let z = this.state = (this.state + 0x6D2B79F5) >>> 0;
    z = Math.imul(z ^ (z >>> 15), z | 1);
    z ^= z + Math.imul(z ^ (z >>> 7), z | 61);
    return ((z ^ (z >>> 14)) >>> 0) / 4294967296;
  }
  range(lo, hi){return lerp(lo, hi, this.next())}
  int(n){return Math.floor(this.next()*n)}
  normal(){return (this.next()+this.next()+this.next()+this.next()-2)*1.73}
  pick(arr){return arr[this.int(arr.length)]}
}
function dist2(a,b){
  const dx = a.x - b.x, dy = a.y - b.y;
  return dx*dx+dy*dy;
}
