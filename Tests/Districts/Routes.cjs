'use strict';
// Offline observer. A record belongs to one run, ruleset and founding era.
// Ticks are completed ticks. Presence intervals include both endpoints.
const assert = require('node:assert/strict');
const radius = 96;
const sameWorld = (w, r) => w.run === r.run && w.seed === r.seed &&
    w.social === r.social && w.epoch === r.epoch;
const life = r => [r.id, r.entry, r.birth ?? '?'].join('/');
const order = (a, b) => a.from - b.from || a.to - b.to;
const count = (rows, field) => new Set(rows.map(r => r[field])).size;

// Selection never reads subsequent occupancy, guest counts or outcomes.
function select(sites, through) {
    const kept = [], overlaps = [];
    const ordered = sites.filter(s => s.enrol <= through)
        .sort((a, b) => a.enrol - b.enrol || a.site - b.site);
    assert.equal(count(ordered, 'site'), ordered.length);
    for (const s of ordered) {
        assert(Number.isFinite(s.x) && Number.isFinite(s.y) && s.start <= s.enrol);
        const earlier = kept.find(p => Math.hypot(p.x - s.x, p.y - s.y) <= 2 * radius);
        if (earlier) overlaps.push({site: s.site, earlier: earlier.site});
        else kept.push(s);
    }
    return {kept, overlaps};
}

// Union of all living centres. Leading silence is not a vacancy. A gap
// in observation breaks the clock and cannot establish an empty interval.
function vacancies(stays, through, missing = []) {
    const empty = [];
    let last = null;
    for (const r of [...stays, ...missing.map(g => ({...g, missing: true}))].sort(order)) {
        if (r.from > through) break;
        if (last !== null && r.from > last + 1) empty.push({from: last + 1, to: r.from - 1});
        last = r.missing ? null : Math.max(last ?? 0, r.to);
    }
    if (last !== null && last < through) empty.push({from: last + 1, to: through});
    return empty;
}

// Merge repeated or overlapping exports of a stay before following the
// animal. Simultaneous membership in two selected disks is inconsistent.
function visits(rows, through, missing) {
    const byLife = new Map();
    for (const r of rows.sort((a, b) => order(a, b) || a.site - b.site || a.id - b.id)) {
        const {id, entry, birth = null, root, gen, parent, site, from} = r;
        const to = Math.min(r.to, through), death = r.death <= through ? r.death : 0;
        assert(Number.isInteger(id) && id > 0 && Number.isInteger(entry) && entry <= from);
        assert(birth === null || (Number.isInteger(birth) && birth <= entry));
        assert(from <= to && (!death || death > to) && !missing.some(g => from <= g.to && to >= g.from));
        const who = {id, entry, birth, root, gen, parent, death};
        const key = life(who);
        if (!byLife.has(key)) byLife.set(key, []);
        const track = byLife.get(key), prev = track.at(-1);
        if (prev) {
            assert.deepEqual(prev.who, who, 'inconsistent life history');
            assert(prev.site === site || prev.to < from, 'simultaneous districts');
            if (prev.site === site && prev.to + 1 >= from) {
                prev.to = Math.max(prev.to, to);
                continue;
            }
        }
        track.push({who, site, from, to, credits: []});
    }
    return byLife;
}

// Only the archived, clean 9.6 guest threshold is recognised. A piece
// inside the disk is insufficient when its beneficiary is outside.
function attachShade(tracks, uses) {
    for (const u of uses.sort((a, b) => a.tick - b.tick || a.frond - b.frond)) {
        if (u.kind !== 'guestShade' || !u.inside || !u.maker || u.maker === u.id) continue;
        const stay = tracks.get(life(u))?.find(v =>
            v.site === u.site && v.from <= u.tick && u.tick <= v.to);
        if (!stay) continue;
        const {start, tick, episode, frond, born, revision, maker} = u;
        assert(start <= tick && episode > 0 && frond > 0 && born <= start && revision >= 0);
        // The shade accumulator has a single winner for this guest and tick.
        const credit = {start, tick, episode, frond, born, revision, maker};
        if (stay.credits.at(-1)?.tick === tick) assert.deepEqual(stay.credits.at(-1), credit,
            'conflicting shade credits');
        else stay.credits.push(credit);
    }
}

function observe(data, through = data.end) {
    const {run, seed, social, epoch} = data;
    assert(run && epoch > 0 && Number.isInteger(through) && through <= data.end);
    const scope = {run, seed, social, epoch, through};
    const local = r => sameWorld(scope, r);
    const {kept, overlaps} = select(data.sites.filter(local), through);
    const sites = new Map(kept.map(s => [s.site, s]));
    const missing = (data.missing ?? []).filter(r => local(r) && r.from <= through)
        .map(r => ({from: r.from, to: Math.min(r.to, through)})).sort(order);
    const rows = data.stays.filter(r => local(r) && sites.has(r.site) && r.from <= through);
    const tracks = visits(rows, through, missing);
    attachShade(tracks, data.uses.filter(r => local(r) && sites.has(r.site) && r.tick <= through));
    const holds = (data.holds ?? []).filter(local);
    const legs = [], interrupted = [];
    const stays = [...tracks.values()].flat();
    const districts = kept.map(({site, x, y, start, enrol}) => {
        const here = stays.filter(r => r.site === site);
        const credits = here.flatMap(r => r.credits);
        const empty = vacancies(here, through, missing);
        const longestEmpty = empty.reduce((best, g) =>
            !best || g.to - g.from > best.to - best.from ? g : best, null);
        const occupants = missing.some(g => g.to === through) ? null : here.filter(v => v.to === through).length;
        return {site, x, y, start, enrol, service: credits.some(c => c.tick <= enrol) ? 'shade' : null,
            shade: credits.length, occupants, empty, longestEmpty, complete: !missing.some(g => g.to >= start)};
    });
    for (const history of tracks.values()) {
        // Prior occupancy establishes the site's history, but adding a new
        // disk must never split a journey already completed before enrolment.
        const track = history.filter(v => v.to > sites.get(v.site).enrol);
        let previous = null;
        for (let i = 0; i < track.length; i++) {
            const a = track[i], b = track[i + 1], {who} = a;
            const depart = a.to + 1; // first tick out
            if (depart > through || (who.death && depart >= who.death)) continue;
            const stop = b ? Math.max(b.from, sites.get(b.site).enrol + 1) : (who.death || through);
            const gap = missing.find(g => g.from <= stop && g.to >= depart);
            if (gap || !b || a.site === b.site || a.to <= sites.get(b.site).enrol) {
                const reason = gap ? 'missing' : !b ? (who.death ? 'death' : 'cutoff') :
                    a.site === b.site ? 'same site' : 'before enrolment';
                interrupted.push({id: who.id, entry: who.entry, birth: who.birth, site: a.site,
                    depart, stop: gap ? gap.from : stop, reason});
                if (gap) previous = null;
                continue;
            }
            // Only consecutive visits can contribute a leg. A -> B -> C
            // never also contributes A -> C. No route between samples is inferred.
            const since = Math.max(sites.get(a.site).enrol, sites.get(b.site).enrol);
            const origin = a.credits.findLast(c => c.tick > since) ?? null;
            const destination = b.credits[0] ?? null;
            const fullExposures = a.credits.some(c => c.start > since && c.start >= a.from) &&
                b.credits.some(c => c.start >= b.from);
            const held = holds.find(h => life(h) === life(who) && h.frond > 0 &&
                h.born <= h.from && h.from <= a.to && h.to >= b.from);
            const {id, entry, birth, root, gen, parent} = who;
            const leg = {id, entry, birth, root, gen, parent, from: a.site, to: b.site,
                lastInside: a.to, depart, arrive: b.from, origin, destination, fullExposures,
                carried: held ? {frond: held.frond, born: held.born} : null,
                back: previous?.from === b.site && previous.to === a.site};
            legs.push(leg);
            previous = leg;
        }
    }
    legs.sort((a, b) => a.arrive - b.arrive || a.id - b.id);
    interrupted.sort((a, b) => a.stop - b.stop || a.id - b.id);
    return {scope, districts, overlaps, legs, interrupted, missing};
}

function freeze(value) {
    if (value && typeof value === 'object') {
        Object.values(value).forEach(freeze);
        Object.freeze(value);
    }
    return value;
}

// A small snapshot, separate from the analysis. Withhold the map on site
// overflow. Give totals for the clipped lists, never a continuous trail.
function snapshot(result) {
    const {scope, districts, legs, interrupted, missing} = result;
    const recent = (rows, n) => ({total: rows.length, rows: rows.slice(-n)});
    const view = districts.length > 8 ? {scope, overflow: true} : {
        scope, overflow: false, radius, missing: recent(missing, 8),
        districts: districts.map(d => ({...d, empty: recent(d.empty, 8)})),
        legs: recent(legs, 32), interrupted: recent(interrupted, 16)
    };
    return freeze(structuredClone(view));
}

module.exports = {observe, snapshot, vacancies, sameWorld, life};
