// Rebuild the README figures from the checked-in native results. No packages needed.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');

const root = path.resolve(__dirname, '..');
const write = process.argv[2] === '--write';
assert(write || process.argv.length === 2, 'Use --write to regenerate, or no arguments to check');
function rows(file) {
  // These tables have simple, unquoted fields.
  const [header, ...records] = fs.readFileSync(path.join(root, 'Notes/Data', file + '.csv'), 'utf8').trim().split(/\r?\n/);
  const keys = header.split(',');
  return records.map(line => {
    const values = line.split(',');
    assert.equal(values.length, keys.length, file);
    return Object.fromEntries(keys.map((k, i) => [k, values[i] !== '' && Number.isFinite(+values[i]) ? +values[i] : values[i]]));
  });
}
const sum = (data, key) => data.reduce((s, row) => s + row[key], 0);
const sea = '#0a1d30', white = '#eef9ff', dim = '#bbd1e3', grid = '#314b61';
const mint = '#76eed0', gold = '#ffca87';
const label = (x, y, s, size = 18, fill = dim, anchor = 'start', weight = 400) =>
  `<text x="${x}" y="${y}" font-size="${size}" fill="${fill}" text-anchor="${anchor}" font-weight="${weight}">${s}</text>`;
const line = (x, y, x2, y2, stroke = grid, width = 1) =>
  `<path d="M${x} ${y}L${x2} ${y2}" fill="none" stroke="${stroke}" stroke-width="${width}"/>`;
const point = (x, y, alt) => alt
  ? `<path d="M${x} ${y}m0 -7l7 7 -7 7 -7 -7Z" fill="${gold}" stroke="${sea}" stroke-width="2"/>`
  : `<circle cx="${x}" cy="${y}" r="6" fill="${mint}" stroke="${sea}" stroke-width="2"/>`;
const curve = (d, alt) =>
  `<path d="${d}" fill="none" stroke="${alt ? gold : mint}" stroke-width="3.5"${alt ? ' stroke-dasharray="7 6"' : ''}/>`;
const legend = (x, s, alt) => curve(`M${x} 36h42`, alt) + point(x + 21, 36, alt) + label(x + 54, 42, s, 19, white);

function render(file, title, desc, elements) {
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 420" width="960" height="420" role="img" aria-labelledby="title desc">
<title id="title">${title}</title>
<desc id="desc">${desc}</desc>
<rect width="960" height="420" rx="18" fill="${sea}"/>
<g font-family="Arial, Helvetica, sans-serif" stroke-linejoin="round">
${label(28, 45, title, 27, white, 'start', 700)}
${line(28, 69, 932, 69)}
${elements.join('\n')}
</g>
</svg>
`;
  const dest = path.join(root, 'Notes/Images', file + '.svg');
  if (write) fs.writeFileSync(dest, svg);
  else assert(fs.readFileSync(dest, 'utf8').replaceAll('\r\n', '\n') === svg, `Rebuild ${file}.svg with --write`);
  console.log(`${write ? 'Wrote' : 'Checked'} ${file}.svg`);
}

function lesson() {
  const paths = rows('6.0/Paths');
  const end = rows('6.0/Outcomes').find(d => d.arm === 'one' && d.tick === 7030);
  const hz = 16, start = end.lesson, fork = (end.firstRngSplit - start) / hz;
  const tracks = ['noop', 'one'].map(arm => paths.filter(d => d.arm === arm && d.tick >= start));
  const out = [
    legend(510, 'Copied Hal', false), legend(706, 'Lesson omitted', true),
    label(28, 101, 'Route in the first 12 s', 20, white),
    label(344, 101, 'Food energy absorbed in the first minute', 20, white),
    line(290, 88, 290, 365)
  ];
  // Keep the two axes of the route at the same scale. Both plots start at the lesson.
  const px = p => (60 + (p.x - 446) * 1.06).toFixed(1);
  const py = p => (120 + (p.y - 529) * 1.06).toFixed(1);
  const tx = seconds => +(362 + seconds * 9.2).toFixed(2);
  const fy = food => 337 - food * 2.3;
  for (let food = 0; food <= 90; food += 15) {
    out.push(label(346, fy(food) + 6, food, 17, dim, 'end'), line(tx(0), fy(food), tx(60), fy(food)));
  }
  for (let t = 0; t <= 60; t += 12) {
    out.push(label(tx(t), 365, t + ' s', 17, dim, 'middle'));
  }
  out.push(line(tx(12), 124, tx(12), 343, '#7997a7'), line(tx(fork), 124, tx(fork), 343, dim, 1.5));
  out.push(label(tx(fork) + 10, 309, 'Birth', 17), label(tx(fork) + 10, 330, fork + ' s', 17));
  for (const [i, track] of tracks.entries()) {
    assert.equal(track.length, 60 * hz + 1);
    assert(track.every((p, j) => p.tick === start + j));
    const route = track.slice(0, 12 * hz + 1);
    const last = route.at(-1);
    out.push(curve('M' + route.map(p => px(p) + ' ' + py(p)).join('L'), i));
    out.push(point(px(last), py(last), i));
    let steps = `M${tx(0)} ${fy(0)}`;
    for (const [j, p] of track.entries()) {
      if (j && p.food !== track[j - 1].food) {
        assert.equal(p.food - track[j - 1].food, 15);
        steps += `H${tx(j / hz)}V${fy(p.food)}`;
      }
    }
    out.push(curve(steps + 'H' + tx(60), i), point(tx(12), fy(last.food), i));
    assert.deepEqual([last.food, track.at(-1).food], [i ? 30 : 45, 90]);
  }
  out.push(label(182, 352, 'Start', 17, white, 'end'), label(42, 222, '12 s', 17, white));
  out.push(label(28, 398, 'Each step is one meal. A birth on the recorded path changes the random draws after 20.375 s.'));
  render('zora', 'Zora’s two paths', 'At twelve seconds Zora has absorbed 45 food energy with the lesson and 30 without. At one minute both have 90.', out);
}

// Every episode has four checkpoints. Only the last gives the episode length.
// Correct and attempts refer to the interval since the previous checkpoint.
function credit() {
  const episodes = rows('6.0/Probe').filter(d => d.through > 128);
  const keys = new Set(episodes.map(d => [d.seed, d.arm, d.mapping, d.task, d.gap].join('/')));
  assert.equal(keys.size, 64 * 8 * 2 * 8);
  assert.equal(episodes.length, keys.size);
  assert.equal(sum(episodes, 'through'), 2031616);
  const out = [
    legend(460, 'Usual trace (0.84)', false), legend(700, 'Long trace (0.94)', true),
    label(28, 101, 'Contribution still in the trace', 20, white),
    label(467, 101, 'Correct turns by reward delay', 20, white),
    line(441, 88, 441, 365)
  ];
  const x = n => 88 + 19 * n;
  const y = share => +(329 - share * 194).toFixed(1);
  for (const v of [0, .25, .5, .75, 1]) {
    out.push(label(73, y(v) + 6, 100 * v + '%', 16, dim, 'end'), line(x(0), y(v), x(16), y(v)));
  }
  for (const n of [0, 4, 8, 12, 16]) out.push(label(x(n), 354, n, 17, dim, 'middle'));
  out.push(label(241, 385, 'Decisions since the action', 17, dim, 'middle'));
  for (const [i, retention] of [.84, .94].entries()) {
    const values = Array.from({ length: 17 }, (_, n) => x(n) + ' ' + y(retention ** n));
    out.push(curve('M' + values.join('L'), i));
    for (const n of [4, 8, 12, 16]) out.push(point(x(n), y(retention ** n), i));
  }
  const xpos = pct => +(600 + (pct - 50) * 14.5).toFixed(1);
  for (const pct of [50, 55, 60, 65, 70]) {
    out.push(line(xpos(pct), 135, xpos(pct), 329), label(xpos(pct), 354, pct + '%', 16, dim, 'middle'));
  }
  out.push(label(699, 385, 'Decisions 129–256  ·  64 seeds', 17, dim, 'middle'));
  for (const [i, gap] of [2, 8, 16].entries()) {
    const row = 166 + i * 66;
    const rates = ['active', 'long'].map(arm => {
      const data = episodes.filter(d => d.task === 'credit' && d.gap === gap && d.arm === arm);
      assert.equal(data.length, 128);
      assert(data.every(d => d.through === 256 && d.attempts === data[0].attempts));
      return 100 * sum(data, 'correct') / sum(data, 'attempts');
    });
    out.push(label(468, row + 6, gap + ' moves', 17, dim), line(xpos(rates[0]), row, xpos(rates[1]), row, dim, 2));
    for (const [j, pct] of rates.entries()) {
      const left = pct < rates[1 - j];
      out.push(point(xpos(pct), row, j), label(xpos(pct) + (left ? -12 : 12), row + 6,
        pct.toFixed(1) + '%', 18, j ? gold : mint, left ? 'end' : 'start', 700));
    }
    console.log(`Delay ${gap} decisions, correct turns (%) ${rates.map(n => n.toFixed(2)).join(' / ')}`);
  }
  render('credit', 'Which turn earned the reward?', 'A longer trace preserves more of an earlier action. Accuracy falls from 68.8% to 65.6% with two intervening decisions and rises from 54.0% to 57.5% with eight.', out);
}

lesson();
credit();
