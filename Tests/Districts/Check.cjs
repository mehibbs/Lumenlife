'use strict';
const assert = require('node:assert/strict');
const {fixture, guest, stay, shade, checkRoutes} = require('./Fixtures.cjs');
const {observe} = require('./Routes.cjs');
const {connections} = require('./Evidence.cjs');
const {archive, study} = require('./Study.cjs');

function comparisons() {
    const data = fixture({end: 2000});
    data.stays.push(stay(1, 3, 6), stay(2, 8, 10));
    data.uses.push(shade(1, 5), shade(2, 10));
    function second(who) {
        const stays = [...data.stays, stay(2, 60, 65, who), stay(1, 75, 80, who)];
        const uses = [...data.uses, shade(2, 62, who), shade(1, 79, who)];
        return connections(observe({...data, stays, uses}))[0];
    }
    const child = {...guest, id: 7, entry: 45, birth: 45, gen: 3, parent: 4};
    const family = second(child);
    assert(family.tests.twoWayUse && family.tests.successiveUse && family.guests.parentChild);
    assert(!family.tests.independentGuests && !family.tests.differentServices);
    assert(!second({...child, gen: 4}).tests.successiveUse);
    const other = second({...child, root: 1, parent: 6});
    assert(other.tests.independentGuests && !other.tests.successiveUse && !other.guests.parentChild);
    const meals = data.uses.map(u => ({...u, kind: 'meal'}));
    const passing = connections(observe({...data, uses: meals}))[0];
    assert.equal(passing.all.trips, 1);
    assert(!passing.tests.verifiedServices && !passing.tests.usedBoth && !passing.tests.twoWay);
    const at = t => connections(observe(data, t))[0].tests.vacancy60;
    assert.equal(at(978), true);  // last occupant of site 1 at 18
    assert.equal(at(979), false);

    // Synthetic units only. No effect threshold has been estimated in a sea.
    const arm = {site: 2, from: 51, to: 1970, complete: true, bodyTicks: 720, disabled: 0,
        startState: 11, incoming: 12, availability: 13, otherServices: 14};
    const observed = observe(data);
    const trial = {...observed.scope, source: 1, target: 2, service: 'shade', tick: 50,
        minLoss: 240, foodMatch: true, unworkedMatch: true, intact: arm, sham: {...arm},
        broken: {...arm, disabled: 1, bodyTicks: 480}};
    const compare = changes => connections(observed, [{...trial, ...changes}])[0].tests.downstreamLoss;
    assert.equal(compare({}), true);
    assert.equal(compare({broken: {...trial.broken, bodyTicks: 481}}), false);
    for (const change of [{site: 1}, {disabled: 0}, {from: 50}, {to: 1969}, {complete: false},
        {startState: 8}, {incoming: 8}, {availability: 8}, {otherServices: 8}]) {
        assert.equal(compare({broken: {...trial.broken, ...change}}), null);
    }
    for (const change of [{epoch: 2}, {sham: null}, {sham: {...arm, bodyTicks: 719}}, {service: 'meal'},
        {foodMatch: false}, {unworkedMatch: false}, {minLoss: 0}]) assert.equal(compare(change), null);
    assert.equal(connections(observe(data, 1969), [trial])[0].tests.downstreamLoss, null);
}

function verify() {
    const data = archive();
    const {coverage, summary, results} = study(data);
    assert.deepEqual(coverage, {
        digest: '7b0db92c101afdcf58efa32c51dfbefee3dc81b56e82b67fecb5cfe001435393',
        worlds: 96, withoutTrackedSite: 86, locations: 215, noIndividualTracks: 191,
        tracked: 24, overlaps: 9, kept: 15, linkedWorlds: 4, historicalCandidates: 0
    });
    assert.deepEqual([summary.pairs, summary.trips, summary.returns, summary.usedBoth,
        summary.fullExposures, summary.qualifying], [6, 45, 11, 5, 2, 0]);
    assert.deepEqual([summary.travellers, summary.noCredit, summary.oneEnd], [34, 22, 18]);
    assert.deepEqual(summary.vacancyFailures.map(r => r.pairs), [2, 0, 0]);
    const failures = Object.fromEntries(Object.entries(summary.conditions).map(([name, c]) => {
        assert.equal(c.pass + c.fail + c.unknown, summary.pairs);
        assert.equal(c.unknown, ['downstreamLoss', 'moreActivity'].includes(name) ? 6 : 0);
        return [name, c.fail];
    }));
    assert.deepEqual(failures, {history: 0, follow120: 2, vacancy60: 0, traveller: 2,
        independent: 4, twoWay: 3, successive: 3, usedBoth: 4, independentGuests: 5,
        twoWayUse: 5, successiveUse: 5, verifiedServices: 0, differentServices: 6,
        downstreamLoss: 0, settlement96: 6, usedRenewal96: 2, balanced: 6, moreActivity: 0, fixedSupplyGain: 1});

    const sea = (seed, social) => results.find(r => r.map.scope.seed === seed && r.map.scope.social === social);
    const [busy] = sea(71002, 1).pairs;
    assert.deepEqual([busy.all.trips, busy.all.travellers, busy.guests.trips], [12, 11, 0]);
    const [single, short, late] = sea(71009, 0).pairs;
    assert.deepEqual([single.all.trips, single.all.lines, single.guests.trips], [7, 1, 1]);
    for (const p of [short, late]) assert.deepEqual([p.ticks, p.all.trips], [168, 0]);
    const split = data.nearby.find(s => !s.social && s.seed === 71028 && s.a === 312 && s.b === 290);
    assert.deepEqual([split.start, split.end, split.users, split.both], [18344, 21260, 4, 0]);
    assert.equal(sea(71028, 0).pairs.length, 0);
    assert.deepEqual(sea(71012, 1).map.districts[0].longestEmpty, {from: 19592, to: 21713});
    for (const w of data.groups) {
        // Adding a location cannot change earlier arrivals, including #426 in 71009.
        const arrivals = o => o.legs.map(l => [l.id, l.from, l.to, l.arrive]);
        const all = observe(w);
        for (const site of w.sites) {
            const tick = site.enrol - 1;
            assert.deepEqual(arrivals(observe(w, tick)), arrivals(all).filter(r => r[3] <= tick));
        }
    }
    const story = sea(71014, 0), [pair] = story.pairs;
    assert.equal(story.map.scope.epoch, 2);
    assert.deepEqual(story.overlaps, [{site: 5, earlier: 4}]);
    assert.deepEqual([pair.all.forward, pair.all.reverse, pair.all.travellers], [14, 11, 16]);
    assert(pair.guests.successive && !pair.guests.parentChild && !pair.entire.successive);
    const legs = story.map.legs.rows.filter(l => l.origin && l.destination);
    assert.deepEqual(legs.map(l => l.id), [312, 324, 364, 390]);
    assert.deepEqual(legs.filter(l => l.fullExposures).map(l => l.id), [312, 324]);
    const [x] = legs;
    assert.deepEqual([x.from, x.origin.frond, x.origin.tick, x.lastInside, x.arrive,
        x.to, x.destination.frond, x.destination.tick], [4, 182, 22017, 22151, 22198, 3, 176, 22270]);
    const at = tick => observe(data.groups.find(w => w.seed === 71014), tick).legs.find(l => l.id === 312);
    assert.equal(at(22197), undefined);
    assert.equal(at(22269).destination, null);
    assert.deepEqual(at(22270), x);
    assert(story.controls.filter(s => s.site !== 5).every(s => s.food > s.focal && !s.balanced));
    console.log('Verified all 96 archived endpoints and the 24 fixed presence histories');
    console.log(JSON.stringify({coverage, summary}, null, 2));
}

checkRoutes();
comparisons();
verify();
