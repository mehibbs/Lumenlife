const assert = require('node:assert/strict')
const crypto = require('node:crypto')
const fs = require('node:fs')
const path = require('node:path')

const [offline, guide, receipt] = process.argv.slice(2)
assert.deepEqual(fs.readdirSync(offline), ['Story.html'])
const html = fs.readFileSync(path.join(offline, 'Story.html'), 'utf8')
assert.match(html, /default-src 'none'; img-src data:/)
assert.match(html, /<title>Two seconds in the bay<\/title>/)
assert.doesNotMatch(html, /<script|<audio|<video|<iframe|url\(|@import|https?:|file:|[a-z]:\\|Seed 709|Rule 3|Near the waterline|Brin at first light|What happened to this life/i)
const cards = [...html.matchAll(/<article id="s(\d+)">(.+?)<\/article>/g)].map(match => match[2])
assert.equal(cards.length, 3)
assert.doesNotMatch(html, /born -\d/)
for (const card of cards) assert.match(card, /Lume #7 \(founder, entered at tick 0\)/)
assert.match(cards[0], /Tick 277.*Photo at tick 277/)
assert.match(cards[1], /Tick 293.*Gap of 15.*Record only.*Between two pictures/)
assert.doesNotMatch(cards[1], /<img/)
assert.match(cards[2], /Tick 309.*Gap of 15.*Photo at tick 309/)
assert.equal(new Set(cards.map(card => card.match(/Personal world · ([0-9a-f]{32}) · Era 1/)[1])).size, 1)
for (const [, target] of html.matchAll(/href="([^"]+)"/g)) {
    assert.match(target, /^#(top|s[1-3])$/)
    assert.ok(html.includes('id="' + target.slice(1) + '"'))
}
const images = [...html.matchAll(/<img alt="[^"]+" src="data:image\/bmp;base64,([^"]+)">/g)]
assert.equal(images.length, 2)
console.log('PASS isolated story with two pictures, a dated gap and the approved editor text')

// Independently recompute all three downsampled colour channels in shot order.
const hashes = fs.readFileSync(receipt, 'utf8').trim().split(/\s+/)
assert.equal(new Set(hashes).size, 2)
for (const [index, image] of images.entries()) {
    const hash = hashes[index]
    assert.match(hash, /^[a-f0-9]{64}$/)
    const raw = fs.readFileSync(path.join(guide, hash + '.bmp'))
    assert.equal(crypto.createHash('sha256').update(raw).digest('hex'), hash)
    const copy = Buffer.from(image[1], 'base64')
    for (const [bytes, width, height] of [[raw, 1920, 1080], [copy, 1280, 720]]) {
        assert.equal(bytes.toString('ascii', 0, 2), 'BM')
        assert.equal(bytes.length, 54 + width * height * 4)
        assert.equal(bytes.readUInt32LE(10), 54)
        assert.equal(bytes.readInt32LE(18), width)
        assert.equal(bytes.readInt32LE(22), -height)
        assert.equal(bytes.readUInt16LE(28), 32)
    }
    let offset = 54
    for (let y = 0; y < 720; y++) {
        for (let x = 0; x < 1280; x++) {
            const top = Math.floor(1.5 * y)
            const left = Math.floor(1.5 * x)
            const height = 1 + (y % 2)
            const width = 1 + (x % 2)
            for (let channel = 0; channel < 3; channel++) {
                let sum = 0
                for (let row = top; row < top + height; row++)
                    for (let col = left; col < left + width; col++)
                        sum += raw[54 + (1920 * row + col) * 4 + channel]
                assert.equal(copy[offset++], Math.round(sum / (height * width)))
            }
            assert.equal(copy[offset++], 255)
        }
    }
}
console.log('PASS both picture copies match the two pinned source photos pixel for pixel after scaling')
