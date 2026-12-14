'use strict';
const assert = require('node:assert/strict');
const {observe, snapshot, vacancies} = require('./Routes.cjs');

const world = {run: 'fixture', seed: 1, social: 0, epoch: 1};
const guest = {id: 4, entry: 2, birth: 2, root: 2, parent: 2, gen: 2, death: 0};
const disk = (site, x, enrol = 10) => ({...world, site, x, y: 0, start: 1, enrol});
const stay = (site, from, to, who = guest) => ({...world, ...who, site, from, to});
const shade = (site, tick, who = guest) => ({...world, ...who, site, tick, start: tick - 1,
    kind: 'guestShade', inside: 1, frond: 10 + site, born: 1, revision: 1, maker: 3, episode: site});
const fixture = (changes = {}) => ({...world, end: 100,
    sites: [disk(1, 0), disk(2, 210)], stays: [stay(1, 12, 18), stay(2, 34, 40)],
    uses: [shade(1, 16), shade(2, 37)], ...changes});

function checkRoutes() {
    const data = fixture(), before = structuredClone(data);
    const result = observe(data), [leg] = result.legs;
    assert.deepEqual(data, before);
    assert.equal(result.legs.length, 1);
    assert.deepEqual([leg.lastInside, leg.depart, leg.arrive, leg.origin.tick, leg.destination.tick],
        [18, 19, 34, 16, 37]);
    assert.equal(observe(data, 33).legs.length, 0);
    assert.equal(observe(data, 34).legs[0].destination, null);
    assert.equal(observe(data, 37).legs[0].destination.tick, 37);
    assert.equal(result.districts[0].service, null); // no qualification yet at enrolment
    const inactive = fixture({sites: [disk(1, 0), disk(2, 210, 18)]});
    assert.equal(observe(inactive, 17).districts.length, 1);
    assert.equal(observe(inactive).legs.length, 0);
    assert.equal(observe(inactive).interrupted[0].reason, 'before enrolment');

    // Names, slots, other copies, entry reuse and an object moving alone cannot join a path.
    for (const change of [{id: 7}, {entry: 3}, {birth: 1}, {epoch: 2}, {seed: 2},
        {social: 1}, {run: 'copy'}]) {
        const next = {...data.stays[1], ...change};
        assert.equal(observe(fixture({stays: [data.stays[0], next]})).legs.length, 0);
    }
    const load = {...world, ...guest, from: 15, to: 39, frond: 7, born: 1};
    assert.equal(observe(fixture({holds: [load], stays: [], uses: []})).legs.length, 0);
    assert.deepEqual(observe(fixture({holds: [load]})).legs[0].carried, {frond: 7, born: 1});
    for (const change of [{id: 8}, {birth: 1}, {to: 33}, {from: 19}, {run: 'copy'}]) {
        assert.equal(observe(fixture({holds: [{...load, ...change}]})).legs[0].carried, null);
    }
    for (const change of [{kind: 'meal'}, {kind: 'retention'}, {kind: 'footing'}, {inside: 0},
        {maker: guest.id}, {entry: 3}, {run: 'copy'}, {tick: 41}]) {
        const x = observe(fixture({uses: [data.uses[0], {...data.uses[1], ...change}]}));
        assert.equal(x.legs[0].destination, null);
        assert.equal(x.districts[1].shade, 0);
    }

    // Two closed disks that touch conflict. Input order does not select the winner.
    const repeat = fixture({sites: [disk(3, 192), ...data.sites.toReversed()],
        stays: [stay(3, 26, 28), ...data.stays.toReversed(), stay(1, 12, 17), stay(2, 35, 39)],
        uses: [shade(3, 27), ...data.uses.toReversed(), shade(1, 16)]});
    assert.deepEqual(observe(repeat), {...result, overlaps: [{site: 3, earlier: 1}]});
    assert.throws(() => observe(fixture({uses: [...data.uses, {...shade(1, 16), frond: 18}]})),
        /conflicting shade credits/);
    const chain = fixture({sites: [...before.sites, disk(3, 430)],
        stays: [...before.stays, stay(3, 50, 55), stay(2, 70, 80)]});
    assert.deepEqual(observe(chain).legs.map(l => [l.from, l.to, l.back]),
        [[1, 2, false], [2, 3, false], [3, 2, true]]);
    // A third location known only much later must not erase a completed leg.
    const late = fixture({sites: [...data.sites, disk(3, 430, 60)], stays: [...data.stays, stay(3, 21, 24)]});
    assert.deepEqual(observe(late, 59).legs, observe(late).legs);
    assert.throws(() => observe(fixture({stays: [stay(1, 12, 18), stay(2, 18, 40)]})), /simultaneous/);
    const partial = fixture({missing: [{...world, from: 20, to: 21}]});
    const cut = observe(partial);
    assert(!cut.legs.length && !cut.districts[0].complete);
    assert.equal(cut.interrupted[0].reason, 'missing');
    assert.equal(observe(partial, 20).districts[0].occupants, null);
    assert.deepEqual(snapshot(observe(partial, 20)).missing.rows, [{from: 20, to: 20}]);
    assert.equal(observe(partial, 22).districts[0].occupants, 0);
    const exits = observe(fixture({stays: [stay(1, 15, 18), stay(1, 21, 24),
        stay(2, 31, 40, {...guest, id: 9, death: 45})]}));
    assert.deepEqual(exits.interrupted.map(e => e.reason), ['same site', 'death', 'cutoff']);
    assert.equal(observe(fixture({stays: [stay(1, 11, 18, {...guest, death: 19})]})).interrupted.length, 0);

    // Vacancy uses the union of all stays. A missing tick interrupts the clock.
    const present = [stay(1, 10, 13), stay(1, 11, 17), stay(1, 18, 19)];
    assert.deepEqual(vacancies(present, 19), []);
    assert.deepEqual(vacancies(present, 979), [{from: 20, to: 979}]);
    assert.deepEqual(vacancies(present, 980), [{from: 20, to: 980}]);
    assert.deepEqual(vacancies(present, 980, [{from: 120, to: 125}]), [{from: 20, to: 119}]);
    assert.deepEqual(vacancies([], 980), []);

    const busy = fixture({end: 2000, uses: [], stays: Array.from({length: 70},
        (_, i) => stay(1 + (i % 2), 20 + i * 25, 22 + i * 25))});
    const view = snapshot(observe(busy));
    assert.equal(view.legs.total, 69);
    assert.equal(view.legs.rows.length, 32);
    assert.equal(view.districts[0].empty.rows.length, 8);
    assert.throws(() => { view.legs.rows[0].arrive = 1; }, TypeError);
    const crowded = fixture({sites: Array.from({length: 9}, (_, i) => disk(i + 1, i * 210))});
    assert.equal(snapshot(observe(crowded)).overflow, true);
}

if (require.main === module) {
    checkRoutes();
    console.log('Verified district selection, identity, journey order, shade, gaps and map bounds');
}
module.exports = {fixture, guest, stay, shade, checkRoutes};
