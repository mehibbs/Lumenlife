// Optional Landfall weather. Run with Node. This reads no audio or game data.
// Unpitched noise only. Use at unity, starting with the crossing camera.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const rate = 48000;
const stop = 17 * rate;
const frames = 23.5 * rate; // 21.6 s of film, plus the main cue's release.
const mix = [new Float64Array(stop), new Float64Array(stop)];

let state = 0x5f031dfa;
function random() {
  state ^= state << 13;
  state ^= state >>> 17;
  state ^= state << 5;
  return (state >>> 0) / 4294967296;
}
const noise = () => random() * 2 - 1;
const range = (a,b) => a + (b - a) * random();
const amplitude = dB => 10 ** (dB / 20);
const dB = level => +(20 * Math.log10(level)).toFixed(2);
function ramp(t, a, b) {
  const x = Math.min(1, Math.max(0, (t - a) / (b - a)));
  return x * x * (3 - 2 * x);
}
// Shape a moving noise field with two non-resonant low passes and a DC cut.
// Calibration is per layer, before camera distance and weather envelopes.
const pole = hz => 1 - Math.exp(-2 * Math.PI * hz / rate);
function field(low, high) {
  const samples = new Float64Array(stop);
  const h = pole(low), l = pole(high);
  let bass = 0, a = 0, b = 0, energy = 0;
  for (let i = 0; i < stop; ++i) {
    a += l * (noise() - a);
    b += l * (a - b);
    bass += h * (b - bass);
    samples[i] = b - bass;
    energy += samples[i] ** 2;
  }
  const scale = Math.sqrt(stop / energy);
  for (let i = 0; i < stop; ++i) samples[i] *= scale;
  return samples;
}
function wash(low, high, level, width, envelope) {
  const centre = field(low, high), gain = amplitude(level);
  const common = Math.sqrt(1 - width * width);
  for (let c = 0; c < 2; ++c) {
    const side = field(low, high);
    for (let i = 0; i < stop; ++i) {
      mix[c][i] += gain * envelope(i / rate, c) * (common * centre[i] + width * side[i]);
    }
  }
}
// The wind sweeps across the lens, followed by finer, wider sheets of rain.
const gust = (t,a,b,c) => ramp(t,a,b) * (1 - ramp(t,b,c));
const rain = t => (.34 + .66 * ramp(t, .2, 3.5)) *
  (1 - .22 * ramp(t, 9.9, 11.2)) * (1 - .92 * ramp(t, 12.3, 13.68)) *
  (1 - ramp(t, 13.68, 16.85));
const palm = t => 1 - .75 * ramp(t,6.2,6.76) * (1 - ramp(t,7.34,7.94));
wash(76, 315, -44, .68, (t,c) => {
  const s = t - c * .34;
  return (.36 + .59 * gust(s,.4,3.9,7.2) + .7 * gust(s,6,9.1,13.4)) *
    (1 - ramp(t, 12.2, 16.6));
});
wash(320, 3400, -45, .9, (t,c) => {
  const s = t + c * .27;
  return rain(t) * (.6 + .4 * palm(t)) *
    (.76 + .27 * gust(s,.9,2.2,3.8) + .34 * gust(s,3.2,5.2,6.55) +
     .26 * gust(s,7.4,8.6,10.5) + .21 * gust(s,10.1,11.8,13.2));
});
wash(2350, 6650, -53, .94, t => rain(t) * palm(t));

// A field of tiny spray impacts and occasional closer drops on the shallows.
// Each splash darkens as it decays. Leave Hal's 6.9 s contact unobstructed.
function splashes(perSecond, near) {
  for (let t = 0; t < 15.9; t -= Math.log(1 - random()) / perSecond) {
    const distance = near ? 1 : .28;
    const body = range(.6,1.5);
    const theta = range(.06,1.51);
    const g = distance * rain(t) * (.35 + .65 * random() ** 2) *
      (1 - ramp(t,6.26,6.65) * (1 - ramp(t,7.39,7.85)));
    if (!g) continue;
    const left = g * Math.cos(theta), right = g * Math.sin(theta);
    const n = Math.round(rate * body * (near ? .046 : .018));
    const offset = Math.round(t * rate);
    const cutoff = pole((near ? 5800 : 7800) / body), dc = pole(near ? 690 : 1800);
    let wet = 0, low = 0;
    for (let j = 0; j < n; ++j) {
      const x = j / n;
      wet += cutoff * (1 - .77 * x) * (noise() - wet);
      low += dc * (wet - low);
      const v = (near ? .085 : .072) * (wet - low) * ramp(x,0,.038) * (1 - x) ** 4;
      mix[0][offset+j] += left * v;
      mix[1][offset+j] += right * v;
    }
  }
}
splashes(380, false);
splashes(24, true);

// One fork at 10.55 s. Its distant front arrives 900 ms later. The short
// opening has enough texture for small speakers. The lower tail rolls away
// before the crest of the wide shot. Keep the deepest band close to mono.
const delay = t => t - 11.45;
function roll(t, attack, decay) {
  return ramp(t,0,attack) * Math.exp(-Math.max(0,t-attack) / decay);
}
wash(245, 1760, -41, .48, t => roll(delay(t),.042,.104));
wash(107, 445, -35, .47, t => {
  const u = delay(t);
  return roll(u,.048,.285) + .43 * roll(u-.28,.1,.37) + .22 * roll(u-.76,.17,.28);
});
wash(34, 98, -29, .18, t => {
  const u = delay(t);
  return (roll(u,.083,.39) + .53 * roll(u-.36,.16,.57) +
    .31 * roll(u-.94,.21,.49)) * (1 - ramp(u,1.59,3.13));
});

const pcm = Buffer.alloc(frames * 4);
let peak = 0, power = 0;
for (let i = 0; i < stop; ++i) {
  const edge = ramp(i,0,.036*rate) * (1 - ramp(i,16.7*rate,stop));
  for (let c = 0; c < 2; ++c) {
    const x = mix[c][i] * edge;
    assert(Number.isFinite(x) && Math.abs(x) < .96);
    pcm.writeInt16LE(Math.round(x * 32767), 4*i + 2*c);
    peak = Math.max(peak, Math.abs(x));
    power += x*x;
  }
}
const header = Buffer.alloc(44);
header.write('RIFF'); header.writeUInt32LE(pcm.length + 36,4);
header.write('WAVEfmt ',8); header.writeUInt32LE(16,16);
header.writeUInt16LE(1,20); header.writeUInt16LE(2,22);
header.writeUInt32LE(rate,24); header.writeUInt32LE(rate * 4,28);
header.writeUInt16LE(4,32); header.writeUInt16LE(16,34);
header.write('data',36); header.writeUInt32LE(pcm.length,40);
fs.writeFileSync(path.join(__dirname,'S_Rain.wav'), Buffer.concat([header,pcm]));
console.log({frames, peakDBFS:dB(peak), rmsFirst17s:dB(Math.sqrt(power / (2 * stop)))});
