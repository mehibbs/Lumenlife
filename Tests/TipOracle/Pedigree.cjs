'use strict';
// Recover every editable field from the observed admissions alone. This
// path needs neither a native executable nor candidate-produced keys.
const assert = require('node:assert/strict');

function mix(x) {
    x = Math.imul(x ^ (x >>> 16), 0x7feb352d);
    x = Math.imul(x ^ (x >>> 15), 0x846ca68b);
    return (x ^ (x >>> 16)) >>> 0;
}
function draw(f, domain, ordinal) {
    if (!f.parent) return 0;
    return [domain, f.era, f.parent, f.id, ordinal].reduce((h,k) => mix(h ^ k), f.seed);
}
function step(key) {
    return [-1,1][key % 16] ?? 0;
}
function reflect(start, delta) {
    const x = start+delta;
    return x > 4 ? 8-x : x < -4 ? -8-x : x;
}
function rebuild(input) {
    const histories = new Map();
    return input.map(f => {
        const {seed,era,id,parent,birth,entry,death} = f;
        if (!histories.has(seed)) histories.set(seed,[null]);
        const records = histories.get(seed);
        assert.equal(records.length,id);
        const p = records[parent];
        assert(!parent || (p && p.era === era && p.entry < entry && (!p.death || p.death > entry)));
        const root = p ? p.root : id;
        const units = p ? reflect(p.units, step(draw(f,0x47525701,0))) : 0;
        const topologyKey = draw(f,0x54495001,0);
        const spreadKey = draw(f,0x54495001,1);
        const proposal = parent ? [1,2][topologyKey % 64] ?? 0 : 0;
        const keys = p ? [p.key0,p.key1].filter(Boolean) : [id];
        let lost = 0;
        if (proposal === 1 && keys.length === 1) keys.push(id);
        if (proposal === 2 && keys.length === 2) [lost] = keys.splice((topologyKey >>> 6) % 2,1);
        const [key0,key1=0] = keys;
        const source = k => !k || k === root ? 0 : k === id ? p.key0 : records[k].key0;
        const accepted = +(key1 === id || !!lost);
        const inherited = p?.spread ?? 0;
        const delta = key1 ? step(spreadKey) : 0;
        const spread = key1 ? reflect(inherited,delta) : 0;
        const duplicate = key1 && !accepted ? reflect(p.duplicate,delta) : 0;
        const links = key1 && !accepted && spread === inherited ? p.links+1 : 0;
        const silent = +(accepted && spread === inherited);
        const row = {seed,era,id,parent,birth,entry,death,root,units,
            key0,from0:source(key0),key1,from1:source(key1),proposal,accepted,lost,
            inherited,step:delta,spread,duplicate,links,silent,topologyKey,spreadKey};
        records.push(row);
        return row;
    });
}

module.exports = rebuild;
