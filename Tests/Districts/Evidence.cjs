'use strict';
const {life, sameWorld} = require('./Routes.cjs');
const windowTicks = 120 * 16;

function traffic(legs, first) {
    const forward = legs.filter(l => l.from === first).length;
    const lines = new Set(legs.map(l => l.root).filter(n => n > 0));
    // Ordered recurrence within a founder line does not establish descent.
    const follows = (a, b) => a.root > 0 && a.root === b.root && a.gen > 0 &&
        b.gen === a.gen + 1 && a.arrive < b.depart && life(a) !== life(b);
    return {trips: legs.length, forward, reverse: legs.length - forward,
        returns: legs.filter(l => l.back).length, travellers: new Set(legs.map(life)).size,
        lines: lines.size, successive: legs.some(a => legs.some(b => follows(a, b))),
        parentChild: legs.some(a => legs.some(b => follows(a, b) && a.id === b.parent))};
}

// Proposed comparison on structured fixtures only. The 9.6 same-place
// copies measure activity at the changed site and cannot populate this test.
function downstream(scope, a, b, trial) {
    if (!trial || !sameWorld(scope, trial) || trial.source !== a.site || trial.target !== b.site ||
        a.site === b.site || !a.service || a.service !== trial.service || !a.complete || !b.complete ||
        !Number.isInteger(trial.tick) || trial.tick < Math.max(a.enrol, b.enrol) ||
        trial.tick + windowTicks > scope.through || !trial.foodMatch || !trial.unworkedMatch ||
        !Number.isInteger(trial.minLoss) || trial.minLoss <= 0) return null;
    const {intact, sham, broken} = trial;
    // Measure body-ticks in the OTHER disk in (tick, tick + 1920].
    for (const r of [intact, sham, broken]) {
        if (!r || r.site !== b.site || r.from !== trial.tick + 1 || r.to !== trial.tick + windowTicks ||
            !r.complete || !Number.isInteger(r.bodyTicks) || r.bodyTicks < 0) return null;
        for (const k of ['startState', 'incoming', 'availability', 'otherServices']) {
            if (r[k] == null || r[k] !== intact[k]) return null;
        }
    }
    if (intact.disabled !== 0 || sham.disabled !== 0 || broken.disabled !== a.site ||
        intact.bodyTicks !== sham.bodyTicks) return null;
    return intact.bodyTicks - broken.bodyTicks >= trial.minLoss;
}

function connections(result, trials = []) {
    const {scope, districts, legs} = result;
    const pairs = [];
    for (const [i, a] of districts.entries()) for (const b of districts.slice(i + 1)) {
        const enrolled = Math.max(a.enrol, b.enrol);
        const link = legs.filter(l => (l.from === a.site && l.to === b.site) ||
            (l.from === b.site && l.to === a.site));
        const both = link.filter(l => l.origin && l.destination);
        const all = traffic(link, a.site), guests = traffic(both, a.site);
        const entire = traffic(both.filter(l => l.fullExposures), a.site);
        const gap = Math.max(0, ...[a, b].flatMap(d => d.empty.map(g =>
            g.to - Math.max(enrolled, g.from - 1))));
        const known = a.complete && b.complete;
        const services = Boolean(a.service && b.service);
        const trialsHere = trials.filter(t => sameWorld(scope, t) &&
            ((t.source === a.site && t.target === b.site) || (t.source === b.site && t.target === a.site)));
        const trial = trialsHere.length === 1 ? trialsHere[0] : null;
        const disrupted = trial?.source === b.site ? downstream(scope, b, a, trial) : downstream(scope, a, b, trial);
        const tests = {
            history: known, follow120: scope.through - enrolled >= windowTicks,
            vacancy60: known ? gap <= 960 : null,
            traveller: all.trips > 0, independent: all.lines >= 2 && all.travellers >= 2,
            twoWay: all.forward > 0 && all.reverse > 0, successive: all.successive,
            usedBoth: guests.trips > 0, independentGuests: guests.lines >= 2 && guests.travellers >= 2,
            twoWayUse: guests.forward > 0 && guests.reverse > 0, successiveUse: guests.successive,
            verifiedServices: services, differentServices: services && a.service !== b.service,
            downstreamLoss: disrupted
        };
        pairs.push({a: a.site, b: b.site, enrolled, ticks: scope.through - enrolled,
            longestVacancy: known ? gap : null, all, guests, entire, tests});
    }
    return pairs;
}

function tally(pairs) {
    const conditions = {};
    for (const {tests} of pairs) for (const [key, value] of Object.entries(tests)) {
        const counts = conditions[key] ??= {pass: 0, fail: 0, unknown: 0};
        counts[value === null ? 'unknown' : value ? 'pass' : 'fail']++;
    }
    return {pairs: pairs.length, conditions,
        qualifying: pairs.filter(p => Object.values(p.tests).every(v => v === true)).length};
}

module.exports = {connections, tally};
