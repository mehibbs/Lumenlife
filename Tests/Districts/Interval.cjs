'use strict';
// Sparse membership fixture. No simulation or interpolation of a recorded path.
const {archive} = require('./Study.cjs');
const {observe} = require('./Routes.cjs');
const w = archive().groups.find(r => r.seed === 71014 && r.social === 0 && r.epoch === 2);
const first = 18500, through = 23203;
const sites = w.sites.filter(s => s.site === 3 || s.site === 4);
const visible = (r, tick) => sites.some(s => s.site === r.site && s.enrol <= tick);
for (const s of sites) console.log('C', s.site, s.enrol, s.x, s.y);
for (const r of w.stays) {
    if (visible(r, r.to) && r.from <= through)
        console.log('P', r.site, r.id, r.gen, r.entry, r.death, Math.max(r.from, first), Math.min(r.to, through));
}
for (const u of w.uses) {
    if (visible(u, u.tick) && u.tick <= through)
        console.log('U', u.site, u.id, u.entry, u.tick, u.frond, u.maker, u.start);
}
for (const l of observe({...w, sites}, through).legs)
    console.log('T', l.id, l.from, l.to, l.depart, l.arrive, Number(l.back),
        l.origin?.tick ?? 0, l.destination?.tick ?? 0);
