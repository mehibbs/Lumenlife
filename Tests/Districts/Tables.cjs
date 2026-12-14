'use strict';
// Deterministic tables derived solely from the 9.6 continuity archive.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {archive, study} = require('./Study.cjs');
const {sameWorld} = require('./Routes.cjs');
const folder = path.join(__dirname, '../../Notes/Data/10.6/Districts');
const source = archive(), {summary, results} = study(source);
const write = process.argv[2] === '--write';
assert(process.argv.length === 2 || (process.argv.length === 3 && write));
if (write) fs.mkdirSync(folder, {recursive: true});

function save(name, rows) {
    const keys = Object.keys(rows[0]);
    const csv = [keys.join(','), ...rows.map(row => {
        assert.deepEqual(Object.keys(row), keys);
        return keys.map(k => {
            const x = row[k];
            if (x === null) return 'NA';
            if (typeof x === 'boolean') return Number(x);
            assert(Number.isFinite(x) || (typeof x === 'string' && x && !/[,\n\r]/.test(x)), k);
            return x;
        }).join(',');
    }), ''].join('\n');
    const file = path.join(folder, name + '.csv');
    if (write) fs.writeFileSync(file, csv);
    assert.equal(fs.readFileSync(file, 'utf8').replaceAll('\r\n', '\n'), csv);
    console.log(name, rows.length);
}

const sites = [], pairs = [], journeys = [], exits = [];
const keys = ({seed, social, epoch}) => ({seed, social, epoch});
for (const r of results) {
    const {scope, districts, legs} = r.map;
    const group = source.groups.find(w => sameWorld(scope, w));
    assert(!r.map.overflow && legs.total === legs.rows.length);
    for (const s of group.sites) {
        const kept = districts.find(d => d.site === s.site);
        const rejected = r.overlaps.find(d => d.site === s.site);
        assert(Boolean(kept) !== Boolean(rejected));
        const loc = source.locations.find(l => sameWorld(scope, l) && l.site === s.site);
        const controls = r.controls.find(c => c.site === s.site);
        const {site, x, y, start, enrol} = s;
        sites.push({...keys(scope), site, x, y, start, enrol, through: scope.through,
            excludedBy: rejected?.earlier ?? 0, serviceAtEnrol: kept?.service ?? null,
            longest: loc.longest, vacancies: loc.empty, reoccupied: loc.reoccupied, usedRenewal96: loc.firstRenewed,
            balancedAlternatives: loc.tight, focal: controls.focal, unworked: controls.shade, food: controls.food,
            withUnworkedOnly: controls.localCopies[1], withoutShade: controls.localCopies[2],
            fixedSupplyGain: controls.fixedSupplyGain, settlement96: controls.settlement96});
    }
    for (const p of r.pairs) {
        pairs.push({...keys(scope), a: p.a, b: p.b, enrolled: p.enrolled, through: scope.through,
            ticks: p.ticks, longestVacancy: p.longestVacancy, ...p.all,
            guestTrips: p.guests.trips, guestForward: p.guests.forward, guestReverse: p.guests.reverse,
            guestTravellers: p.guests.travellers, guestLines: p.guests.lines, guestParentChild: p.guests.parentChild,
            entireTrips: p.entire.trips, entireSuccessive: p.entire.successive, ...p.tests});
    }
    for (const j of legs.rows) {
        const {id, entry, root, gen, parent, from, to, lastInside, depart, arrive, back, origin, destination} = j;
        journeys.push({...keys(scope), id, entry, root, gen, parent, from, to, lastInside, depart, arrive, back,
            fromUse: origin?.tick ?? 0, fromPiece: origin?.frond ?? 0,
            toUse: destination?.tick ?? 0, toPiece: destination?.frond ?? 0, fullExposures: j.fullExposures});
    }
    exits.push({...keys(scope), reentered: r.exits['same site'] ?? 0, died: r.exits.death ?? 0,
        cutoff: r.exits.cutoff ?? 0, beforeEnrol: r.exits['before enrolment'] ?? 0});
}
assert.equal(journeys.length, summary.trips);
assert.equal(pairs.length, summary.pairs);
assert.equal(sites.length, source.nearby.length);
save('Seas', source.worlds.map(({seed, social, nearbyPairs}) => ({
    seed, social, tracked: nearbyPairs, kept: sites.filter(r => r.seed === seed && r.social === social && !r.excludedBy).length,
    pairs: pairs.filter(r => r.seed === seed && r.social === social).length
})));
save('Sites', sites);
save('Pairs', pairs);
save('Journeys', journeys);
save('Unmatched', exits);
save('Conditions', Object.entries(summary.conditions).map(([test, values]) => ({test, ...values})));
