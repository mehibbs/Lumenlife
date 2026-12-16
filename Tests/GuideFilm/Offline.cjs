const assert = require('node:assert/strict')
const fs = require('node:fs')

process.chdir('Offline')
assert.deepEqual(fs.readdirSync('.'), ['Story.html'])
const html = fs.readFileSync('Story.html', 'utf8')
assert.ok(html.startsWith('<!doctype html>') && html.endsWith('</html>'))
assert.match(html, /default-src 'none'; img-src data:/)
assert.doesNotMatch(html, /<(?:script|audio|video|iframe|link|object|embed|form)\b|url\(|@import|file:|https?:|private|Discarded|Seed |Rule |ReplayFixture|[a-z]:\\/i)
assert.match(html, /Test colours · 浪 &amp; &lt;sun&gt;/)
const transcript = html.match(/<summary>Read as text<\/summary><pre dir="auto">([\s\S]*?)<\/pre>/)[1]
assert.match(transcript, /^Test colours · 浪 &amp; &lt;sun&gt;/)
assert.match(transcript, /Shot 1 of 3 · Hold for 3 s[\s\S]*Shot 2 of 3[\s\S]*Record only[\s\S]*One tick later[\s\S]*Shot 3 of 3/)
assert.doesNotMatch(transcript, /<|>|data:image/)
assert.match(html, /&lt;\/aside&gt;&lt;script&gt;unsafe\(\)&lt;\/script&gt; &quot;🌊&quot;/)
const cards = [...html.matchAll(/<article id="s(\d+)">(.+?)<\/article>/g)].map(match => match[2])
assert.equal(cards.length, 3)
const origins = cards.map(card => card.match(/Personal world · ([0-9a-f]{32}) · Era 1/)[1])
assert.equal(new Set(origins).size, 1)
assert.match(cards[0], /Tick 12584.*Frond #118 \(born 4058\).*Held by #105/)
assert.match(cards[1], /Tick 12585.*Placement .*by #105.*Record only.*One tick later/)
assert.doesNotMatch(cards[1], /<img/)
assert.match(cards[2], /Tick 13894.*Gap of 1308.*Last record.*Used by #148.*Photo at tick 13894\.25/)
assert.equal((html.match(/>Previous</g) || []).length, 2)
assert.equal((html.match(/>Next</g) || []).length, 2)
for (const [, target] of html.matchAll(/href="([^"]*)"/g)) {
    assert.match(target, /^#(top|s[1-3])$/)
    assert.ok(html.includes('id="' + target.slice(1) + '"'))
}
const images = [...html.matchAll(/<img alt="[^"]+" src="data:image\/bmp;base64,([^"]+)">/g)]
assert.equal(images.length, 2)
const expected = [[13, 51, 72, 255, 88, 144, 177, 255], [51, 1, 99, 255, 15, 16, 17, 255]]
for (const [i, image] of images.entries()) {
    const bytes = Buffer.from(image[1], 'base64')
    assert.equal(bytes.toString('ascii', 0, 2), 'BM')
    assert.equal(bytes.readUInt32LE(2), bytes.length)
    assert.equal(bytes.readUInt32LE(10), 54)
    assert.equal(bytes.readInt32LE(18), 2)
    assert.equal(bytes.readInt32LE(22), -1)
    assert.equal(bytes.readUInt16LE(28), 32)
    assert.deepEqual([...bytes.subarray(54)], expected[i])
}
console.log('PASS isolated HTML, exact photo bytes, local links, transcript, escaped captions, no private text or active content')
