// The Explorer proof writes Stability.csv beside its 23 existing pictures.
// node Tests/ExplorerStability/Check.cjs <path-to-Stability.csv>
// node Tests/ExplorerStability/Check.cjs --self-test
const assert = require('node:assert/strict')
const fs = require('node:fs')

const header = 'target,input,phase,anchor,left,top,right,bottom'
const phases = ['before', 'pressed', 'released', 'first update', 'second update']
const family = ['LifeSearch', 'LifeRow82']
const traits = ['LifePlot', 'LifeLineSearch', 'LifeTrait2']
const cases = [
  ['LifeRow84', 'pointer', family],
  ['LifeRow83', 'keyboard', family],
  ['LifeTrait0', 'pointer', traits],
  ['LifeTrait1', 'keyboard', traits],
  ['LifeLine3', 'pointer', ['LifePlot', 'LifeLine19', 'LifeTrait2']],
  ['LifeTrait2', 'pointer', ['LifeGraphPane1', 'LifeTrait3']]
]

function check(csv) {
  const lines = csv.trim().split(/\r?\n/)
  assert.equal(lines.shift(), header)
  let index = 0
  let peak = 0
  for (const [target, input, neighbours] of cases) {
    const original = new Map()
    for (const [phase, name] of phases.entries()) {
      for (const anchor of [target, 'LifeClose', 'LifeClock', ...neighbours]) {
        const label = [target, input, String(phase), anchor]
        const fields = (lines[index++] || '').split(',')
        assert.deepEqual(fields.slice(0, 4), label, 'missing or out-of-order sample')
        const edges = fields.slice(4).map(value => value.trim() ? Number(value) : NaN)
        assert.ok(edges.length === 4 && edges.every(Number.isFinite), 'invalid edges')
        assert.ok(edges[2] > edges[0] && edges[3] > edges[1], 'empty anchor')
        if (phase === 0) original.set(anchor, edges)
        const drift = Math.max(...edges.map((value, i) => Math.abs(value - original.get(anchor)[i])))
        assert.ok(drift < 0.5, `${target} moved ${anchor} by ${drift} px on ${name}`)
        peak = Math.max(peak, drift)
      }
    }
  }
  assert.equal(index, lines.length, 'unexpected samples')
  return { samples: index, peak }
}

function selfTest() {
  // Synthetic bounds test the reader only. Keep them out of the game report.
  const rows = [header]
  for (const [target, input, neighbours] of cases) {
    for (const phase of phases.keys()) {
      for (const anchor of [target, 'LifeClose', 'LifeClock', ...neighbours]) {
        rows.push([target, input, phase, anchor, 10, 20, 30, 40].join(','))
      }
    }
  }
  const csv = rows.join('\n')
  const shift = (sample, bottom) => csv.replace(sample + ',10,20,30,40', sample + ',10,20,30,' + bottom)
  assert.deepEqual(check(csv), { samples: 165, peak: 0 })
  assert.equal(check(shift('LifeRow84,pointer,1,LifeRow82', 40.25)).peak, 0.25)
  assert.throws(() => check(shift('LifeRow84,pointer,1,LifeRow82', 41)), /on pressed/)
  assert.throws(() => check(shift('LifeTrait1,keyboard,3,LifePlot', 40.5)), /on first update/)
  assert.throws(() => check(rows.slice(0, -1).join('\n')), /missing/)
  assert.throws(() => check(csv.replace(',10,20,30,40', ',10,20,10,40')), /empty anchor/)
  console.log('PASS reader self-test, including single-frame jumps, incomplete data and empty bounds')
}

const input = process.argv[2]
if (input === '--self-test') selfTest()
else if (input) {
  const { samples, peak } = check(fs.readFileSync(input, 'utf8'))
  console.log(`PASS ${samples} Explorer bounds, maximum drift ${peak.toFixed(4)} px`)
} else throw new Error('Supply the Explorer Stability.csv path or --self-test')
