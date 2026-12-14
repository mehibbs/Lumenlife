'use strict';
// Analyse the published 9.6 intervals without replaying any world.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const {createHash} = require('node:crypto');
const {observe, snapshot, vacancies, sameWorld, life} = require('./Routes.cjs');
const {connections, tally} = require('./Evidence.cjs');
const run = '9.6/usual';
const directory = path.resolve(__dirname, '../../Notes/Data/9.6/Continuity');
const sameSite = (a, b) => sameWorld(a, b) && a.site === b.site;
const total = (rows, f) => rows.reduce((sum, r) => sum + Number(f(r)), 0);

function archive() {
    const hash = createHash('sha256');
    function read(name) {
        const csv = fs.readFileSync(path.join(directory, name + '.csv'), 'utf8').replaceAll('\r\n', '\n');
        hash.update(name).update(csv);
        const [header, ...lines] = csv.trimEnd().split('\n'), keys = header.split(',');
        return lines.map(line => {
            const cells = line.split(',');
            assert.equal(cells.length, keys.length, name);
            const row = {run};
            cells.forEach((v, i) => {
                assert(v.length, name);
                row[keys[i]] = Number.isFinite(+v) ? +v : v;
            });
            return row;
        });
    }
    const worlds = read('Seas').filter(s => s.arm === 'usual'), endpoints = read('Attribution');
    const locations = read('Locations'), nearby = read('Pairs'), presence = read('Presence');
    const use = read('Use'), empty = read('Vacancy'), controls = read('Opportunity'), copies = read('SamePlace');
    for (const w of worlds) {
        const ref = endpoints.find(r => r.seed === w.seed && r.social === w.social);
        for (const field of ['hash', 'tideHash', 'socialHash']) assert.equal(w[field], ref[field]);
        assert.equal(w.nearbyPairs, nearby.filter(r => r.seed === w.seed && r.social === w.social).length);
    }
    // Only pair midpoints have full per-animal presence and use tables.
    // A and B in Pairs.csv are nearby shelters within ONE study location.
    const groups = new Map();
    for (const loc of locations.filter(r => r.type === 'pair')) {
        const {seed, social, epoch, site, start, enrol, endEra} = loc;
        const key = [seed, social, epoch].join('/');
        if (!groups.has(key)) groups.set(key, {run, seed, social, epoch, end: endEra,
            sites: [], stays: [], uses: [], controls: []});
        const w = groups.get(key);
        assert.equal(w.end, endEra);
        const here = r => sameSite(loc, r);
        const lead = nearby.find(here);
        assert(lead && lead.enrol === enrol && lead.start === start && start <= enrol && enrol <= endEra);
        const [focal, shade, food] = controls.filter(here);
        const supply = copies.filter(here);
        assert.deepEqual([focal, shade, food].map(r => r.kind), [0, 1, 2]);
        assert.deepEqual(supply.map(r => r.mode), [0, 1, 2]);
        assert(focal.found && focal.enrol === enrol && focal.through === endEra);
        assert(Math.hypot(focal.x - loc.x, focal.y - loc.y) < 0.001);
        // Follow.c used these single-precision centres for membership.
        w.sites.push({run, seed, social, epoch, site, start, enrol, x: focal.x, y: focal.y});
        const stays = presence.filter(here);
        assert(stays.every(v => v.from >= start && v.to <= endEra));
        w.stays.push(...stays);
        const gaps = vacancies(stays, endEra);
        assert.equal(Math.max(0, ...gaps.map(g => g.to - g.from + 1)), loc.longest);
        assert.deepEqual(gaps.filter(g => g.to - g.from + 1 > 960),
            empty.filter(here).map(({from, to}) => ({from, to})));
        const uses = use.filter(here);
        assert.equal(uses.length, loc.visits);
        assert.equal(total(uses, v => v.inside), loc.guestsInside);
        for (const v of uses) {
            const present = stays.filter(t => t.id === v.user && t.from <= v.tick && t.to >= v.tick);
            assert.equal(present.length, v.inside);
            if (!v.inside) continue;
            const [{entry, root, gen, parent}] = present;
            assert(v.line === root && v.gen === gen && v.parent === parent && v.maker !== v.user);
            // This release records entry, not a founder's actual birth.
            w.uses.push({...v, id: v.user, entry, kind: 'guestShade'});
        }
        const activity = total(stays, v => Math.max(0,
            Math.min(v.to, enrol + 1920) - Math.max(v.from - 1, enrol)));
        assert.equal(activity, focal.ticks);
        assert.equal(supply[0].ticks, activity);
        assert.equal(shade.balanced + food.balanced, loc.tight);
        const completeCopies = supply.every(c => c.matched && c.end - enrol === 1920);
        assert(supply.every(c => c.inputs === supply[0].inputs && c.local === supply[0].local &&
            c.pearls === supply[0].pearls));
        w.controls.push({site, settlement96: Boolean(loc.candidate), usedRenewal96: Boolean(loc.firstRenewed),
            balanced: loc.tight === 2, moreActivity: loc.tight === 2 ? loc.better === 2 : null,
            fixedSupplyGain: completeCopies ? Boolean(loc.equalInput) : null,
            // Body-ticks. A missing alternative is distinct from no occupation.
            focal: activity, shade: shade.matched ? shade.ticks : null, food: food.matched ? food.ticks : null,
            localCopies: supply.map(c => c.matched ? c.ticks : null)});
    }
    return {worlds, locations, nearby, groups: [...groups.values()], digest: hash.digest('hex')};
}

function study(data) {
    const {worlds, locations, nearby, groups, digest} = data;
    const results = groups.map(w => {
        const result = observe(w), pairs = connections(result);
        for (const pair of pairs) {
            // The historical settlement comparison is an end-of-record
            // prerequisite only. Never leak this through a rewound map.
            const sites = w.controls.filter(c => c.site === pair.a || c.site === pair.b);
            assert.equal(sites.length, 2);
            for (const k of ['settlement96', 'usedRenewal96', 'balanced', 'moreActivity', 'fixedSupplyGain']) {
                pair.tests[k] = sites.some(s => s[k]) ? true : sites.some(s => s[k] === null) ? null : false;
            }
        }
        assert.equal(total(pairs, p => p.all.trips), result.legs.length);
        return {map: snapshot(result), overlaps: result.overlaps, controls: w.controls, pairs,
            travellers: new Set(result.legs.map(life)).size,
            noCredit: result.legs.filter(l => !l.origin && !l.destination).length,
            oneEnd: result.legs.filter(l => Boolean(l.origin) !== Boolean(l.destination)).length,
            exits: Object.fromEntries(Object.entries(Object.groupBy(result.interrupted, r => r.reason))
                .map(([reason, rows]) => [reason, rows.length]))};
    });
    const pairs = results.flatMap(r => r.pairs);
    const coverage = {digest, worlds: worlds.length, withoutTrackedSite: worlds.filter(s => !s.nearbyPairs).length,
        locations: locations.length, noIndividualTracks: locations.length - nearby.length,
        tracked: nearby.length, overlaps: total(results, r => r.overlaps.length),
        kept: total(results, r => r.map.districts.length), linkedWorlds: results.filter(r => r.pairs.length).length,
        historicalCandidates: total(locations, s => s.candidate)};
    const summary = {...tally(pairs), travellers: total(results, r => r.travellers),
        trips: total(pairs, p => p.all.trips), returns: total(pairs, p => p.all.returns),
        noCredit: total(results, r => r.noCredit), oneEnd: total(results, r => r.oneEnd),
        usedBoth: total(pairs, p => p.guests.trips), fullExposures: total(pairs, p => p.entire.trips),
        vacancyFailures: [480, 960, 1920].map(ticks => ({ticks, pairs: pairs.filter(p => p.longestVacancy > ticks).length}))};
    return {coverage, summary, results};
}

if (require.main === module) console.log(JSON.stringify(study(archive()), null, 2));
module.exports = {archive, study};
