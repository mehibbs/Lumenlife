// Run with node Tests/ProbeSites.cjs. Check the source tree without building a sea.
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const root = path.resolve(__dirname, '..');
const sites = new Map();
const consumers = new Map();
const calls = new Map();
const guards = new Map();
const requested = new Set();

for (const folder of ['LumenCore/Core', 'Tests']) {
    const base = path.join(root, folder);
    for (const name of fs.readdirSync(base, {recursive: true}).sort()) {
        if (!/\.(c|h|ps1|cjs)$/.test(name)) continue;
        const file = path.join(base, name);
        if (file === __filename) continue;
        const source = fs.readFileSync(file, 'utf8');
        const label = path.relative(root, file);
        const script = /\.(ps1|cjs)$/.test(name);
        for (const [, site] of source.matchAll(/\/\* TEST:([a-z0-9-]+) \*\//g)) {
            if (script) {
                consumers.set(site, label);
            } else {
                assert(!sites.has(site), 'Duplicate '+site+' in '+sites.get(site)+' and '+label);
                sites.set(site, label);
            }
        }
        if (script) {
            for (const [, hook] of source.matchAll(/#ifn?def (LL_TEST_\w+)/g))
                requested.add(hook);
            continue;
        }
        // A guard can remain in place even after the observation it protects
        // disappears. Count the calls independently of the macro definitions.
        for (const [, hook] of source.matchAll(/^#ifn?def (LL_TEST_\w+)/gm))
            guards.set(hook, (guards.get(hook) || 0) + 1);
        const code = source.replace(/^[ \t]*#.*$/gm, '').replace(/\/\/.*|\/\*[\s\S]*?\*\//g, '');
        for (const [, hook] of code.matchAll(/\b(LL_TEST_\w+)\s*\(/g))
            calls.set(hook, (calls.get(hook) || 0) + 1);
    }
}

for (const [site, script] of consumers)
    assert(sites.has(site), 'Missing '+site+' used by '+script);
for (const [site, file] of sites)
    assert(consumers.has(site), 'Unused '+site+' in '+file);

// Two read paths receive the same pulse. All three policies share the
// inheritance treatment. Capacity gates the input count and both evaluations.
for (const hook of new Set([...requested, ...guards.keys(), ...calls.keys()])) {
    const expected = hook === 'LL_TEST_PULSE' ? 2 : 1;
    assert.equal(guards.get(hook), hook === 'LL_TEST_CAPACITY' ? 3 : expected, hook+' guards');
    assert.equal(calls.get(hook), hook === 'LL_TEST_RETENTION' ? 3 : expected, hook+' calls');
}
console.log('PASS', sites.size, 'unique source sites with consumers and', calls.size, 'guarded hooks');
