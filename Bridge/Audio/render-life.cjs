// Procedural water, weather and animal contacts. No samples, music or simulation data.
// node render-life.cjs writes the bank. Add --check to compare it without writing.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const rate = 48000;
const tau = 2 * Math.PI;
const frames = seconds => Math.round(rate * seconds);
const amp = dB => 10 ** (dB / 20);
const dB = a => 20 * Math.log10(a);
const clip = x => Math.min(1, Math.max(0, x));
const smooth = x => clip(x) ** 2 * (3 - 2 * clip(x));

function stream(seed) {
  return (low = 0, high = 1) => {
    seed ^= seed << 13;
    seed ^= seed >>> 17;
    seed ^= seed << 5;
    return low + (high - low) * ((seed >>> 0) / 4294967296);
  };
}

// Every event in a bed is its own windowed source. Write through the loop
// boundary so tails can continue on the other side without a global fade.
function scene(seed, seconds, stereo) {
  const rand = stream(seed);
  const n = frames(seconds);
  const left = new Float64Array(n);
  const right = stereo ? new Float64Array(n) : null;
  function emit(time, len, level, pan, sample) {
    const count = frames(len);
    const start = (frames(time) % n + n) % n;
    assert(stereo || (time >= 0 && frames(time) + count <= n), 'Truncated animal contact');
    const gain = amp(level);
    const l = gain * Math.sqrt(1 - pan);
    const r = gain * Math.sqrt(1 + pan);
    for (let j = 0; j < count; ++j) {
      const x = sample(j / (count - 1), j);
      const k = (start + j) % n;
      left[k] += l * x;
      if (stereo) right[k] += r * x;
    }
  }

  // Turbulence, spray and the roughness of moving skins. A flurry of
  // contact starts bright and loses its short wavelengths as it trails.
  function rush(time, len, level, pan, low, high, attack, fall = 2, dark = .65) {
    const pole = hz => -Math.expm1(-tau * hz / rate);
    const a = pole(high), b = pole(low);
    const norm = Math.sqrt(12 / a) / (1 - .52 * b / a);
    let wet = 0, mist = 0, base = 0;
    emit(time, len, level, pan, u => {
      const gain = a * (1 - dark * u);
      wet += gain * (rand(-1, 1) - wet);
      mist += gain * (wet - mist);
      base += b * (mist - base);
      const env = smooth(u / attack) * (1 - clip((u - attack) / (1 - attack))) ** fall;
      return norm * (mist - base) * env;
    });
  }

  // Pressure across deforming air pockets or wet shell. A noisy impulse
  // excites a damped cavity, whose size changes rapidly as it collapses.
  // Limit the time a mode survives to a handful of oscillations.
  function pocket(time, hz, cycles, level, pan, bend = .48) {
    const len = cycles * 5 / hz;
    const w = tau * hz / rate;
    const damping = Math.exp(-5 / frames(len));
    let prev = 0, older = 0;
    emit(time, len, level, pan, (u, j) => {
      const motion = w * (1 + bend * u * (2 - u));
      const drive = (j === 1 ? 1 : rand(-.27, .27) * (1 - clip(u * 8))) * w;
      const x = drive + damping * (2 * Math.cos(motion) * prev - damping * older);
      older = prev;
      prev = x;
      return x * (1 - smooth((u - .55) / .45));
    });
  }

  // A single release entrains many smaller bubbles. Most rupture early and
  // travel together. Delayed, smaller flecks move towards the edge of the group.
  function spill(time, span, count, size, level, pan, spread) {
    for (let j = 0; j < count; j++) {
      const u = rand() ** 1.85;
      const hz = size * rand(.58, 1.92) * (1 + .45 * u);
      const side = stereo ? Math.max(-.98, Math.min(.98, pan + rand(-1, 1) * spread)) : 0;
      const v = level - u * 7 - rand(0, 14);
      pocket(time + u * span, hz, rand(1.4, 4.3), v, side, rand(.17, .84));
    }
  }

  // A textured edge shedding irregular grains of water or plant fibre.
  function grains(time, span, count, size, level, pan, spread = 0) {
    for (let j = 0; j < count; j++) {
      const u = rand();
      const speed = rand(.62, 1.66) / size;
      const where = Math.max(-.98, Math.min(.98, pan + spread * (u - .5)));
      rush(time + u * span, .016 / speed, level - 25 * (u - .35) ** 2 - rand(0, 13),
        where, 1110 * speed, 5440 * speed, rand(.02, .17), rand(2.3, 4.3));
    }
  }
  return {seconds, rand, rush, pocket, spill, grains, data: stereo ? [left, right] : [left]};
}

// Scatter the higher band into short, independent paths for the two ears.
// The all-pass chains conserve energy. Feed a full cycle through before
// collecting samples so that reflections of the last front are already
// present when the loop begins.
function scatter(data, cutoff, depth, distance) {
  for (let c = 0; c < 2; c++) {
    const x = data[c];
    const taps = c ? [131, 211, 283, 409] : [109, 227, 317, 383];
    const filters = taps.map(delay => {
      const ring = new Float64Array(Math.round(delay * distance));
      let head = 0;
      return input => {
        const out = ring[head] - .58 * input;
        ring[head] = input + .58 * out;
        if (++head === ring.length) head = 0;
        return out;
      };
    });
    const pole = -Math.expm1(-tau * cutoff / rate);
    let low = 0;
    for (let j = -x.length; j < x.length; j++) {
      const dry = x[j < 0 ? x.length + j : j];
      low += pole * (dry - low);
      const diffuse = filters[3](filters[2](filters[1](filters[0](dry - low))));
      if (j >= 0) x[j] += depth * diffuse;
    }
  }
}

// The animal is heard through the water nearest it. A short, lossy cluster
// of five reflections returns to the camera. Each reflection scatters into
// the others, and shorter wavelengths are absorbed first. Keep a direct
// onset for localisation, and leave all panning to the game.
function wetSkin(x, amount, depth) {
  const delay = [7.1, 11.3, 14.7, 21.7, 27.4].map(ms =>
    new Float64Array(frames(ms * .001 * depth)));
  const taps = new Float64Array(delay.length);
  const head = new Int32Array(delay.length);
  const fade = delay.map(ring => amp(-60 * ring.length / frames(.235 * depth)));
  const k = -Math.expm1(-tau * 4150 / rate);
  const wet = amount / Math.sqrt(delay.length);
  let direct = 0, low = 0;
  for (let i = 0; i < x.length; i++) {
    direct += .62 * (x[i] - direct);
    let sum = 0, reflection = 0;
    for (let j = 0; j < delay.length; j++) {
      taps[j] += k * (delay[j][head[j]] - taps[j]);
      sum += taps[j];
      reflection += (j & 1 ? -1 : 1) * taps[j];
    }
    for (let j = 0; j < delay.length; j++) {
      delay[j][head[j]] = direct + (taps[j] - 2 * sum / delay.length) * fade[j];
      if (++head[j] === delay[j].length) head[j] = 0;
    }
    const mix = direct + wet * reflection;
    low += .0048 * (mix - low);
    x[i] = (mix - low) * smooth((x.length - i - 1) / frames(.035));
  }
}

// Overlapping low pressure fronts, fine fingers of current, then wakes of
// trapped air. Keep the sub-bass narrow and bring the smallest bubbles close.
function drift(s) {
  const {rand, rush, spill, pocket} = s;
  for (let t = .14; t < s.seconds; t += rand(1.3, 3.7)) {
    const size = rand(.72, 1.38);
    const pan = rand(-.65, .65);
    rush(t, 8.75 * size, -3, .21 * pan, 51, 138, .37, 1.26, .34);
    rush(t + .8, 6.5 * size, -7, pan, 91, 439, .27, 1.7, .59);
    rush(t + 2.3, 4.4 * size, -14, -pan, 219, 910, .48, 2.4);
  }
  for (let t = .63; t < s.seconds; t += rand(1.41, 3.88)) {
    const pan = rand(-.8, .8);
    const size = rand(.65, 1.58);
    const v = rand(-3, 3);
    rush(t - .39, 1.18 * size, v - 11, pan, 243, 1160, .33);
    spill(t, .34 * size, 23, 627 / size, v + 4, pan, .10);
    spill(t + .09, .69 * size, 34, 1405 / size, v - 3, pan * .84, .39);
    spill(t + .31, .81 * size, 12, 830 / size, v - 3, pan * .61, .55);
  }
  for (let i = 0; i < 174; i++) {
    pocket(rand(0, s.seconds), rand(510, 2330), rand(1.8, 3.2), rand(-20, -5), rand(-.9, .9));
  }
  scatter(s.data, 135, 1.07, 1.74);
}

// A breaking edge sends beads forward. Grit scrapes in the opposite
// direction on the way back. Individual flecks of foam have no fixed pulse.
function foam(s) {
  const {rand, rush, spill, grains} = s;
  for (let t = .53; t < s.seconds; t += rand(1.78, 3.44)) {
    const size = rand(.7, 1.39);
    const pan = rand(-.63, .63);
    const v = rand(-3, 2);
    rush(t - .77, 3.8 * size, v, pan * .56, 135, 470, .21, 1.55);
    rush(t - .28, 1.78 * size, v - 8, pan, 218, 1790, .27, 1.97);
    for (let j = 0; j < 7; j++) {
      const dt = rand(.02, .81) * size;
      const side = rand(-.7, .7) + .37 * pan;
      rush(t + dt, rand(.44, 1.46), v - 11, side, 940, 4750, .23, 1.57);
      spill(t + dt, rand(.21, .78), 52, rand(922, 2094), v + 1, side, .29);
    }
    rush(t + .82, 2.65 * size, v - 9, -pan, 325, 1890, .43, 1.58);
    grains(t + 1.08, 2.13 * size, 453, 1.58, v - 10, -pan, -.68 * pan);
  }
  for (let i = 0; i < 118; i++) {
    const t = rand(0, s.seconds), pan = rand(-.89, .89);
    spill(t, .24, Math.ceil(rand(9, 27)), rand(1580, 2510), rand(-18, -6), pan, .11);
  }
  scatter(s.data, 240, 1.22, .73);
}

// Distant rain spreads across the stereo field. The nearest drops impact
// in two parts, a quick spray followed by a cavity closing on the surface.
function drizzle(s) {
  const {rand, rush, pocket} = s;
  for (let t = .2; t < s.seconds; t += rand(.37, 1.54)) {
    const pan = rand(-.85, .85);
    rush(t, rand(2.2, 4.2), -4, pan, 365, 2040, .32, 1.12, .29);
    rush(t + .2, rand(1.8, 3.2), -11, -pan, 1370, 6450, .4, 1.18, .36);
  }
  for (let t = .01; t < s.seconds; t -= Math.log(1 - rand()) / 276) {
    const size = rand(.56, 1.55);
    const pan = rand(-.96, .96);
    rush(t, .017 * size, rand(-15, -1), pan, 1640 / size, 7120 / size, .046, 3.71);
  }
  for (let t = .03; t < s.seconds; t -= Math.log(1 - rand()) / 22) {
    const size = rand(.58, 1.48);
    const pan = rand(-.94, .94);
    const v = rand(-9, 2);
    rush(t, .049 * size, v, pan, 740 / size, 4500 / size, .017, 4.8);
    pocket(t + size * .009, 2080 / size, rand(1.3, 2.48), v + 6, pan);
    if (rand() < .24) {
      rush(t + .01, .053 * size, v + 2, pan, 323, 1290, .18, 3.3);
      pocket(t + .02, 781 / size, 1.86, v + 10, pan, -.28);
    }
  }
  scatter(s.data, 330, 1.25, .82);
}

// The two takes have different proportions, surface sizes and release times.
// Each stays still in space until panned with its subject in the game.
const contacts = {
  Feed({rush, spill, pocket}, second) {
    // A short intake through a closing aperture.
    const t = second ? .104 : .082;
    rush(.001, t + .076, -10, 0, 354, 2244, t / (t + .076), 3.83);
    spill(.009, t, 17, second ? 680 : 1130, 2, 0, 0);
    pocket(t, second ? 467 : 536, 3.8, 6, 0, -.69);
    rush(t, .153, -6, 0, 163, 531, .17, 2.67);
    spill(t + .014, .136, 24, 1374, 2, 0, 0);
  },
  Share({rush, spill, pocket}, second) {
    // A seam opens into two separate releases of trapped water.
    const t = second ? .119 : .159;
    rush(.001, .238, -9, 0, 243, 716, .27, 1.62);
    spill(.023, .111, 37, second ? 1421 : 923, 1, 0, 0);
    pocket(.038, 517, 3.5, 3, 0, -.22);
    rush(t, .27, -10, 0, 478, 1725, .16, 1.44);
    spill(t + .022, .214, 42, second ? 1251 : 1340, 2, 0, 0);
    spill(t + .063, .147, 30, second ? 941 : 768, 4, 0, 0);
    rush(t + .011, .27, -11, 0, 144, 495, .32, 1.51);
  },
  Give({rush, grains, spill}, second) {
    // A brush with a soft outward stream behind it.
    const t = second ? .099 : .125;
    grains(.003, t + .06, second ? 63 : 84, second ? 1.48 : 1.2, -8, 0);
    rush(.001, .267, -6, 0, 424, 2497, .38, 2.64);
    rush(.062, .314, -5, 0, 251, 749, .32, 1.5);
    spill(t + .023, .235, 39, second ? 1070 : 983, 4, 0, 0);
    spill(t + .127, .113, 16, second ? 1457 : 1303, 3, 0, 0);
    grains(t + .082, .157, 18, 1.26, -10, 0);
  },
  Take({rush, grains, pocket, spill}, second) {
    // A damp shell striking and catching. A very short second edge
    // distinguishes this recoil from the leading rush of a pursuit.
    const t = second ? .042 : .026;
    rush(.001, .043, -4, 0, 492, 3430, .036, 3.68);
    pocket(.002, second ? 1170 : 857, 2.9, 5, 0, -.29);
    rush(.004, .129, -2, 0, 115, 548, .043, 2.45);
    pocket(t, second ? 443 : 558, 2.24, 6, 0, -.52);
    rush(t, .125, -6, 0, 218, 1330, .026, 2.22);
    grains(t + .006, .052, 22, 1.14, -10, 0);
    spill(t + .023, .089, 11, 1440, -1, 0, 0);
  },
  Bud({rush, spill, grains, pocket}, second) {
    // The sac draws tight, peels, gives way, then lets the air escape.
    const t = second ? .198 : .236;
    rush(.001, .154, -6, 0, 225, 1150, .19, 2.74);
    spill(.01, .061, 18, 690, -1, 0, 0);
    pocket(.044, second ? 297 : 342, 3.17, 5, 0, -.48);
    rush(.014, t + .04, -6, 0, 105, 394, .58, 1.45);
    grains(.056, t - .04, 54, 1.54, -13, 0);
    rush(t - .005, .055, -8, 0, 774, 3930, .17, 3.44);
    pocket(t, second ? 198 : 235, 3.24, 6, 0, -.45);
    rush(t, .41, -4, 0, 78, 494, .18, 1.73);
    spill(t + .004, .118, 58, 718, 5, 0, 0);
    spill(t + .071, .34, 73, 1140, 4, 0, 0);
    rush(t + .04, .455, -9, 0, 222, 1528, .16, 2.1);
    spill(t + .235, .254, 35, 1024, 3, 0, 0);
  },
  Loss({rush, spill}, second) {
    // Pores close one by one. The higher air band goes first.
    const t = second ? .117 : .082;
    rush(.002, .44, -13, 0, 421, 2070, .23, 2.12, .93);
    spill(.011, .33, 42, second ? 770 : 1100, -3, 0, 0);
    rush(.022, .594, -5, 0, 152, 546, .22, 2.35, .91);
    spill(t, .304, 31, second ? 531 : 432, 0, 0, 0);
    rush(t, .67, -3, 0, 65, 258, .42, 1.75, .82);
    spill(t + .291, .319, 16, 435, -3, 0, 0);
  },
  Scavenge({rand, rush, grains, pocket, spill}, second) {
    // Irregular clumps of wet grain breaking against a dull edge.
    const breaks = second ? [.003, .074, .106, .229] : [.003, .045, .154, .192, .286];
    for (const t of breaks) {
      const v = -t * 23;
      const size = rand(.76, 1.37);
      rush(t, .068 * size, v - 7, 0, 214, 1413, .31, 1.44);
      grains(t + .009, .055, 25, 2.17, v - 6, 0);
      pocket(t + .012, 634 / size, 1.98, v + 2, 0, -.32);
      spill(t + .007, .076, 22, 1132, v + 3, 0, 0);
    }
    rush(.019, .422, -7, 0, 144, 405, .19, 1.37);
  },
  Pursuit({rush, spill, grains, pocket}, second) {
    // A bow wave extends past the catch and rebounds.
    const t = second ? .097 : .061;
    rush(.001, .231, -4, 0, 257, 1538, t / .231, 2.72);
    rush(.005, .27, -5, 0, 57, 345, .26, 2.08);
    rush(t, .073, -3, 0, 621, 3120, .037, 3.71);
    pocket(t + .001, second ? 358 : 411, 2.24, 6, 0, -.53);
    spill(t + .009, .131, 29, second ? 768 : 1023, 2, 0, 0);
    rush(t + .046, .341, -6, 0, 165, 804, .21, 2.1);
    grains(t + .098, .207, 42, 1.54, -12, 0);
    spill(t + .143, .209, 36, 1264, 1, 0, 0);
  }
};

// Stereo beds use ungated K-weighted energy. For brief, mono contacts the
// reference is the loudest 50 ms of the gesture, with a sample peak guard.
function levels(data) {
  // ITU-R BS.1770 K pre-filter and high pass at 48 kHz.
  function biquad(b0, b1, b2, a1, a2) {
    let z1 = 0, z2 = 0;
    return x => {
      const y = x * b0 + z1;
      z1 = x * b1 - y * a1 + z2;
      z2 = x * b2 - y * a2;
      return y;
    };
  }
  const n = data[0].length, width = frames(.05);
  let peak = 0, energy = 0, loudest = 0, weighted = 0;
  for (const channel of data) {
    const pre = biquad(1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, .73248077421585);
    const hp = biquad(1, -2, 1, -1.99004745483398, .99007225036621);
    let sum = 0;
    for (let i = 0; i < n; i++) {
      const v = channel[i];
      peak = Math.max(peak, Math.abs(v));
      energy += v * v;
      sum += v * v;
      if (i >= width) sum -= channel[i - width] ** 2;
      loudest = Math.max(loudest, sum);
      weighted += hp(pre(v)) ** 2;
    }
  }
  return {peak: dB(peak), rms: dB(Math.sqrt(energy / (data.length * n))),
    hot: dB(Math.sqrt(loudest / width)), K: dB(Math.sqrt(weighted / n)) - .691};
}

function wave(data, target, ceiling) {
  const channels = data.length, n = data[0].length;
  const levelsIn = levels(data);
  const gain = amp(Math.min(target - (channels === 1 ? levelsIn.hot : levelsIn.K), ceiling - levelsIn.peak));
  const stride = channels * 2;
  const out = Buffer.alloc(44 + n * stride);
  out.write('RIFF');
  out.writeUInt32LE(out.length - 8, 4);
  out.write('WAVEfmt ', 8);
  out.writeUInt32LE(16, 16);
  out.writeUInt16LE(1, 20);
  out.writeUInt16LE(channels, 22);
  out.writeUInt32LE(rate, 24);
  out.writeUInt32LE(rate * stride, 28);
  out.writeUInt16LE(stride, 32);
  out.writeUInt16LE(16, 34);
  out.write('data', 36);
  out.writeUInt32LE(out.length - 44, 40);
  for (let c = 0; c < channels; c++) {
    const x = data[c];
    for (let i = 0; i < n; i++) {
      const sample = Math.round(x[i] * gain * 32768);
      assert(Number.isFinite(sample) && Math.abs(sample) < 32768);
      out.writeInt16LE(sample, 44 + stride * i + 2 * c);
      x[i] = sample / 32768;
    }
  }
  return out;
}

// Put the transport start near a quiet crossing on both channels. Rotate
// the whole circular buffer, preserving every original neighbour and tail.
function startPoint(data) {
  let best = Infinity, cut = 0;
  for (let i = 1; i < frames(.25); i++) {
    let cost = 0;
    for (const ch of data) cost += ch[i] ** 2 + ch[i - 1] ** 2 + 8 * (ch[i] - ch[i - 1]) ** 2;
    if (cost < best) {best = cost; cut = i;}
  }
  for (const ch of data) {
    const head = ch.slice(0, cut);
    ch.copyWithin(0, cut);
    ch.set(head, ch.length - cut);
  }
}

const check = process.argv[2] === '--check';
assert(process.argv.length === 2 || (check && process.argv.length === 3), 'Expected no arguments or --check');
function output(name, bytes) {
  const file = path.join(__dirname, name);
  if (!check) fs.writeFileSync(file, bytes);
  else if (name.endsWith('.wav')) {
    assert(bytes.equals(fs.readFileSync(file)), name + ' differs from render');
  } else {
    assert.deepEqual(JSON.parse(fs.readFileSync(file, 'utf8')), JSON.parse(bytes.toString()));
  }
}
const manifest = {};
function save(name, data, target, ceiling) {
  const n = data[0].length;
  if (data.length === 2) startPoint(data);
  const pcm = wave(data, target, ceiling);
  const info = levels(data);
  const stereo = data.length === 2;
  assert(info.peak <= ceiling + .02);
  for (const ch of data) {
    const mean = ch.reduce((a, b) => a + b, 0) / n;
    assert(Math.abs(mean) < amp(-75), name + ' has a DC offset');
  }
  let extra = '';
  if (stereo) {
    let mono = 0, side = 0;
    for (let i = 0; i < n; i++) {
      mono += (data[0][i] + data[1][i]) ** 2;
      side += (data[0][i] - data[1][i]) ** 2;
    }
    const fold = dB(Math.sqrt(mono / (mono + side)));
    const edge = data.map(x => {
      let delta = 0;
      for (let i = 1; i < n; i++) delta += (x[i] - x[i - 1]) ** 2;
      return Math.abs(x[n - 1] - x[0]) / Math.sqrt(delta / (n - 1));
    });
    extra = '   fold ' + fold.toFixed(2) + '   edge / RMS delta ' + edge.map(x => x.toFixed(2)).join(', ');
    assert(edge.every(x => x < 1), name + ' has an abrupt seam');
    assert(fold > -2 && fold < -.3);
    assert(Math.abs(info.K - target) < .1);
  } else {
    assert(data[0][0] === 0 && data[0][n - 1] === 0);
    assert(Math.abs(info.hot - target) < 1);
  }
  console.log(name.padEnd(14), n.toString().padStart(7),
    ...Object.values(info).map(x => x.toFixed(2).padStart(7)), extra);
  manifest[name] = n;
  output(name + '.wav', pcm);
}
console.log('Master          frames    peak     RMS    50ms       K');
for (const [name, seconds, target, seed, build] of [
  ['Drift', 37, -44, 0x460511f9, drift],
  ['Foam', 29, -43, 0x487df982, foam],
  ['Drizzle', 19, -39, 0x52434c35, drizzle]
]) {
  const s = scene(seed, seconds, true);
  build(s);
  save('S_' + name, s.data, target, -19);
}
for (const [kind, seconds, target, ceiling, seed] of [
  ['Feed',     .30, -30, -15, 0xf6233952],
  ['Share',    .46, -27, -13, 0x77191d21],
  ['Give',     .43, -29, -15, 0x32ca18f9],
  ['Take',     .25, -26, -12, 0xdab60025],
  ['Bud',      .82, -23, -10, 0xeb142cb9],
  ['Loss',     .86, -27, -13, 0x47de987a],
  ['Scavenge', .49, -27, -13, 0x7bd0511c],
  ['Pursuit',  .52, -24, -11, 0x36867d43]
]) {
  let first;
  for (let take = 1; take <= 2; take++) {
    const s = scene(take === 1 ? seed : seed ^ 0x61c88647, seconds, false);
    contacts[kind](s, take === 2);
    wetSkin(s.data[0], kind === 'Take' ? .28 : .42, take === 1 ? 1.11 : 1.23);
    save('S_' + kind + take, s.data, target, ceiling);
    const x = s.data[0];
    if (take === 1) first = x;
    else {
      let xy = 0, xx = 0, yy = 0;
      for (let i = 0; i < x.length; i++) {
        xy += x[i] * first[i];
        xx += x[i] ** 2;
        yy += first[i] ** 2;
      }
      assert(Math.abs(xy) < .5 * Math.sqrt(xx * yy), kind + ' takes are too similar');
    }
  }
}
output('LifeSounds.json', Buffer.from(JSON.stringify(manifest, null, 2) + '\n'));
console.log(check ? 'PASS bank and manifest match the render.' : 'Rendered ' + Object.keys(manifest).length + ' effects.');
