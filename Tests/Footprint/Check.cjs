'use strict';
// Offline only. An optional folder is an independent run of the same protocol.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const {createHash} = require('node:crypto');
const {archive, study} = require('../Districts/Study.cjs');
const root = path.resolve(__dirname, '../../Notes/Data/10.6/Footprint');
const end = 28800;
const sum = (rows, fn) => rows.reduce((s, row) => s + fn(row), 0);
const count = (rows, fn) => rows.filter(fn).length;
const csv = (dir, name) => fs.readFileSync(path.join(dir, name + '.csv'), 'utf8').replaceAll('\r\n', '\n');

function parse(data, label) {
    const [header, ...lines] = data.trimEnd().split('\n'), keys = header.split(',');
    assert.equal(keys.length, new Set(keys).size);
    return lines.map(line => {
        const fields = line.split(',');
        assert.equal(fields.length, keys.length, line);
        assert(fields.every((f,i) => f.trim() && (keys[i] === label || Number.isFinite(+f))), line);
        return Object.fromEntries(fields.map((value,i) => [keys[i], keys[i] === label ? value : +value]));
    });
}
function tables(directory) {
    const hash = createHash('sha256'), data = {};
    for (const name of ['Access','Additions','Cover','Guests','Journey','Pickups','Returns','Seas','Stock','Strips','Transfers']) {
        const text = csv(root, name);
        if (directory) assert(csv(directory, name) === text, name + ' differs from archive');
        hash.update(name).update(text);
        data[name] = parse(text);
    }
    assert.equal(hash.digest('hex'), 'c001166cbf5911ef4f2ff7fcc85918339d3cb8921d11d0f23c2e8ff27e16caba');
    return data;
}
function mask(r, strips) {
    const cells = new Set();
    let grouped = 0;
    for (const s of strips) {
        assert([s.row, s.x0, s.x1].every(Number.isInteger));
        assert(s.x0 >= 0 && s.x0 < s.x1 && s.x1 <= 96 && [0,1].includes(s.standing));
        for (let i = s.x0; i < s.x1; i++) {
            const key = s.row * 96 + i;
            assert(Math.hypot(2*i - 95, 2*s.row - 95) <= 96 && !cells.has(key));
            cells.add(key);
            grouped += 4 * s.standing;
        }
    }
    assert.equal(grouped, r.standingArea);
    assert.equal(cells.size * 4, r.area);
    return cells;
}
function site(data, locations, seed, site) {
    const here = rows => rows.filter(r => r.seed === seed && r.site === site);
    const d = here(locations).find(r => !r.social && !r.kind && r.found);
    assert.equal(d.type, seed === 71014 ? 'pair' : 'first');
    const C = here(data.Cover), S = here(data.Stock), A = here(data.Additions), G = here(data.Guests);
    const P = here(data.Pickups), R = here(data.Strips);
    const first = seed === 71014 ? 7051 : 3953;
    const extra = seed === 71014 ? [22017,22151,22198,22270] : [11994,11995,12508,12686,12687,13216];
    const fine = new Set([first,d.enrol,end,...extra]), ticks = new Set(fine);
    for (let t = Math.ceil(first / 160) * 160; t <= end; t += 160) ticks.add(t);
    const [loose, ...completed] = C;
    assert.deepEqual(completed.map(r => r.tick), [...ticks].sort((a,b) => a-b));
    assert(loose.looseStart && loose.tick === data.Seas.find(r => r.seed === seed).firstPool);
    assert(loose.loose === loose.local && loose.ungathered === loose.local && !loose.standingArea);
    const at = t => completed.find(r => r.tick === t);
    const start = at(d.enrol), last = at(end);
    const inPlace = (x,y) => Math.hypot(x-d.x,y-d.y) <= 96;
    let error = 0;
    for (const r of C) {
        assert.deepEqual([r.x,r.y,r.enrol], [d.x,d.y,d.enrol]);
        if (!r.looseStart) assert.equal(r.epoch, d.epoch);
        assert(r.area <= r.unworn && r.deepArea <= r.area && r.noLinks <= r.area);
        assert(r.unplaced <= r.area && r.standingArea <= r.area && r.largest <= r.area);
        assert.equal(r.union, r.area + r.food - r.both);
        assert(r.both <= r.food && r.both <= r.area);
        assert(r.run <= 192 && r.run + r.widest <= 192 && !!r.widest === !!r.gaps);
        assert.equal(r.fineArea >= 0, !!r.looseStart || fine.has(r.tick));
        if (r.fineArea < 0) continue;
        error = Math.max(error, Math.abs(r.fineArea - r.area));
        const stock = S.filter(s => s.tick === r.tick && s.looseStart === r.looseStart);
        assert.equal(stock.length, new Set(stock.map(s => s.piece)).size);
        const local = stock.filter(s => s.inside);
        assert(stock.every(s => !!s.inside === inPlace(s.x,s.y) && s.born <= r.tick && s.wear <= 1));
        assert.equal(r.local, local.length);
        assert.equal(r.held, count(local, s => s.owner));
        const free = local.filter(s => !(s.owner || s.l1 || s.l2 || s.l3));
        assert.equal(r.loose, free.length);
        assert.equal(r.ungathered, count(free, s => !s.grabTick));
        assert(Math.abs(r.wearSum - sum(local, s => s.wear)) < 1e-6);
    }
    const cells = [loose,start,last].map(r => mask(r, R.filter(s => s.tick === r.tick)));
    const retained = 4 * count([...cells[1]], key => cells[2].has(key));
    const previous = S.filter(s => s.tick === d.enrol);
    const same = previous.map(p => {
        const q = S.find(s => s.tick === end && s.piece === p.piece);
        if (q.born !== p.born) assert(data.Returns.some(r => r.seed === seed && r.piece === p.piece && r.oldBorn === p.born));
        return {p,q};
    }).filter(({p,q}) => p.born === q.born);
    const stayed = same.filter(({q}) => q.inside);
    const unchanged = stayed.filter(({p,q}) => p.revision === q.revision);
    const exact = unchanged.filter(({p,q}) => p.x === q.x && p.y === q.y && p.angle === q.angle);
    for (const a of A) {
        assert(a.epoch === d.epoch && a.tick >= first && inPlace(a.x1,a.y1));
        assert(a.heldSince >= a.born && a.heldSince <= a.tick && a.removed <= a.joins);
        assert(a.area >= a.mute && a.area >= a.cut && a.both <= Math.min(a.mute,a.cut));
        if (!a.removed) assert(a.cut === a.area && a.both === a.mute);
        assert.equal(a.gained + a.retained, a.area);
        assert.equal(a.lost + a.retained, a.lift);
        if (at(a.tick)) assert.equal(at(a.tick).area, a.area);
    }
    const matches = (a,g) => a.piece === g.piece && a.born === g.born && a.tick === g.placed &&
        a.maker === g.maker && a.revision === g.revision && a.epoch === g.epoch;
    for (const g of G) {
        assert(g.tick > g.placed && g.credit >= Math.fround(.056) && g.maker !== g.user);
        if (g.placed >= first) assert(A.some(a => matches(a,g)));
        else assert(S.some(p => p.tick === first && p.piece === g.piece && p.born === g.born && p.placed === g.placed));
    }
    const positive = A.filter(a => a.gained > a.lost);
    const used = positive.filter(a => G.some(g => matches(a,g)));
    const losses = A.filter(a => a.gained < a.lost);
    const usedLosses = losses.filter(a => G.some(g => matches(a,g)));
    const guest = G.find(g => matches(used[0],g));
    const after = r => r.tick >= d.enrol;
    const pickups = [];
    for (const v of here(data.Access)) {
        assert.equal(v.absent + v.distant + v.reachable, v.positive);
        assert.equal(v.ungatheredPicks + v.competitor, v.reachable);
        assert.equal(v.lowGripInReach + v.reachable, v.reachUngathered);
        assert(v.reachUngathered <= v.reachLoose && v.reachLoose <= v.loose && v.loose <= v.free);
        assert(v.gained + v.lost <= v.returnExposed && v.returnExposed <= v.positive);
        const p = P.filter(r => (r.start >= d.enrol) === !!v.enrolled);
        assert.deepEqual([p.length,sum(p,r => r.loose),sum(p,r => r.ungathered)],
            [v.pickups,v.loosePicks,v.ungatheredPicks]);
        for (const r of p.filter(r => r.placed && r.inside)) {
            assert(A.some(a => a.piece === r.piece && a.born === r.born && a.maker === r.user &&
                a.heldSince === r.start && a.tick === r.release && a.joins === r.joins && a.flags === r.flags));
        }
        pickups.push({enrolled:v.enrolled, short:count(p,r => r.release && !r.placed),
            local:count(p,r => r.placed && r.inside), away:count(p,r => r.placed && !r.inside),
            held:count(p,r => !r.release), scarce:2*v.reachable < v.positive});
    }
    return {seed,site,area:[loose.area,start.area,last.area],retained,gained:last.area-retained,lost:start.area-retained,
        survival:[previous.length,same.length,stayed.length,unchanged.length,exact.length],error,
        placements:[A.length,positive.length,used.length],later:[count(A,after),count(positive,after),count(used,after)],
        negative:[losses.length,usedLosses.length],first:[positive[0].tick,used[0].tick,guest.tick],pickups};
}

function trace(data, old) {
    const w = study(old).results.find(r => r.map.scope.seed === 71014 && !r.map.scope.social);
    const leg = w.map.legs.rows.find(r => r.id === 312 && r.origin && r.destination);
    const positions = data.Journey, runs = [];
    assert.equal(positions.length, leg.destination.tick - leg.origin.tick + 1);
    for (const [i,r] of positions.entries()) {
        assert.deepEqual([r.seed,r.epoch,r.birth,r.tick,r.held,r.heldBorn],
            [71014,2,21331,leg.origin.tick + i,0,0]);
        if (i) assert.deepEqual([r.x0,r.y0],[positions[i-1].x1,positions[i-1].y1]);
        assert(r.increment >= 0 && r.increment <= r.raw + 1e-7 && r.discount >= 0 && r.discount < 1);
        const covered = r.discount >= .1;
        if (!i || runs.at(-1).covered !== covered) runs.push({covered,from:r.tick,distance:0});
        runs.at(-1).to = r.tick;
        runs.at(-1).distance += Math.hypot(r.x1-r.x0,r.y1-r.y0);
    }
    for (const [event,number] of [[leg.origin,leg.from],[leg.destination,leg.to]]) {
        const centre = data.Cover.find(r => r.site === number);
        const inside = positions.filter(r => Math.hypot(r.x1-centre.x,r.y1-centre.y) <= 96);
        assert.equal(number === leg.from ? inside.at(-1).tick : inside[0].tick,
            number === leg.from ? leg.lastInside : leg.arrive);
        const r = positions.find(r => r.tick === event.tick);
        assert(r.qualified && event.frond === r.winner && event.maker === r.maker);
        const stock = data.Stock.find(p => p.site === number && p.tick === r.tick && p.piece === r.winner);
        assert(stock.grabTick > stock.placed && stock.revision === event.revision && stock.born === event.born);
    }
    assert.deepEqual(positions.filter(r => r.qualified).map(r => [r.tick,r.winner]),
        [[22017,182],[22184,22],[22270,176]]);
    assert(!positions.some(r => r.winner === 91));
    assert.deepEqual(runs.map(r => [r.covered,r.from,r.to]),
        [[true,22017,22084],[false,22085,22172],[true,22173,22270]]);
    return {runs,zero:count(positions,r => !r.discount),total:sum(runs,r => r.distance),
        raw:sum(positions,r => r.raw),increment:sum(positions,r => r.increment)};
}

function rejoin(data) {
    const service = path.resolve(root,'../../10.5/Service');
    const w = parse(csv(service,'Work')).find(r => r.seed === 71012 && !r.social && r.tick === 12687 && r.p === 130);
    const a = data.Additions.find(r => r.seed === w.seed && r.tick === w.tick && r.piece === w.p);
    assert.deepEqual([a.born,a.revision,a.maker,a.heldSince,a.x0,a.y0,a.a0,a.x1,a.y1,a.a1],
        [w.born,w.revision,w.id,w.grab,w.liftX,w.liftY,w.liftAngle,w.x,w.y,w.angle]);
    assert.deepEqual([a.area,a.mute,a.cut,a.both,a.lift,a.gained,a.lost],[13764,12720,12960,12088,12088,1676,0]);
    const link = (tick,piece,peer) => data.Stock.some(r => r.seed === w.seed && r.tick === tick &&
        r.piece === piece && r.born === w.born && [r.l1,r.l2,r.l3].includes(peer));
    for (const tick of [11994,11995,12686,12687,13216]) {
        const joined = tick === 11994 || tick >= 12687;
        assert.equal(link(tick,130,45), joined);
        assert.equal(link(tick,45,130), joined);
    }
    const credit = parse(csv(service,'Credits')).find(r => r.seed === w.seed && !r.social &&
        r.user === 124 && r.p === w.p && r.last === 13216 && !r.mode);
    const guest = data.Guests.find(r => r.seed === w.seed && r.piece === w.p && r.user === credit.user &&
        r.tick === credit.last && r.placed === a.tick && r.revision === a.revision);
    assert(Math.abs(guest.credit - credit.focal) < 1e-7);
}
function transfers(data) {
    // Enumerate every cross-disk move from the independent local placements.
    const net = [];
    for (const a of data.Additions) {
        const from = data.Cover.find(r => r.seed === a.seed && r.epoch === a.epoch &&
            r.site !== a.site && Math.hypot(a.x0-r.x,a.y0-r.y) <= 96);
        if (!from) continue;
        const t = data.Transfers.find(r => r.seed === a.seed && r.tick === a.tick && r.piece === a.piece);
        assert.deepEqual([t.from,t.to,t.epoch,t.born,t.revision,t.maker,t.heldSince,t.toArea,t.toLift],
            [from.site,a.site,a.epoch,a.born,a.revision,a.maker,a.heldSince,a.area,a.lift]);
        assert.equal(t.net, t.fromArea - t.fromLift + t.toArea - t.toLift);
        assert.equal(t.fineNet, t.fromFine - t.fromFineLift + t.toFine - t.toFineLift);
        assert(data.Pickups.some(p => p.seed === a.seed && p.site === t.from && p.start === a.heldSince &&
            p.user === a.maker && p.piece === a.piece && p.born === a.born && p.release === a.tick &&
            p.local && !p.inside && p.placed));
        assert(!data.Guests.some(g => g.seed === t.seed && g.site === t.to && g.piece === t.piece &&
            g.born === t.born && g.revision === t.revision && g.placed === t.tick));
        net.push([t.tick,t.net,t.fineNet]);
    }
    assert.equal(net.length,data.Transfers.length);
    assert.deepEqual(net,[[10122,1488,1487],[22095,828,827],[23879,216,219]]);
}
function check(directory) {
    const data = tables(directory), old = archive();
    for (const s of data.Seas) {
        const w = old.worlds.find(r => !r.social && r.seed === s.seed);
        assert.deepEqual([s.tick,s.world,s.tide,s.social,s.epoch,s.placements],
            [w.tick,w.hash,w.tideHash,w.socialHash,w.epoch,w.placements]);
    }
    const locations = parse(csv(path.resolve(root,'../../9.6/Continuity'),'Opportunity'),'type');
    const sites = [[71014,4],[71014,3],[71012,2]].map(([seed,id]) => site(data,locations,seed,id));
    const journey = trace(data,old);
    rejoin(data);
    transfers(data);
    const image = fs.readFileSync(path.join(root,'Maps.svg'),'utf8').replaceAll('\r\n','\n');
    assert(image === require('./Maps.cjs').maps(data), 'Maps.svg does not match the archived cells');
    console.log(JSON.stringify({sites,journey},null,2));
    console.log('PASS two historical endpoints, three sites, 451 snapshots, 134 placements, 278 pickups, 3 transfers, #312 and the rejoin');
}
if (require.main === module) check(process.argv[2]);
module.exports = {tables,root};
