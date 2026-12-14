'use strict';
// Rebuild the diagram solely from archived midpoint cells and totals.
const fs = require('node:fs');
const path = require('node:path');
const number = n => n.toLocaleString('en-US');
const ink = '#102f43', subtle = '#415d6e', grouped = '#00756c', other = '#efb653', open = '#dae4ea';
function maps(data) {
    const out = [
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1020 938" width="1020" height="938" role="img" aria-labelledby="title desc">',
        '<title id="title">Shade at three fixed locations</title>',
        '<desc id="desc">Each row shows the same 192-unit disk from loose stock through enrolment to the last tick. Since enrolment, site 4 gained 2,072 square units of shade, site 3 lost 3,780 and site 2 lost 6,408.</desc>',
        '<rect width="1020" height="938" fill="#fbfcfa"/>',
        '<g font-family="Segoe UI, Arial, sans-serif">'
    ];
    function text(x,y,value,size=17,weight=400,fill=ink,anchor='start') {
        out.push(`<text x="${x}" y="${y}" font-size="${size}" font-weight="${weight}" fill="${fill}" text-anchor="${anchor}">${value}</text>`);
    }
    text(32,44,'Where shade cut movement cost by at least 10%',30,700);
    for (const [x,colour,legend] of [[33,grouped,'Standing group'],[256,other,'Other shade'],[444,open,'Below threshold']]) {
        out.push(`<rect x="${x}" y="69" width="20" height="16" rx="3" fill="${colour}"/>`);
        text(x+28,83,legend);
    }
    text(985,83,'Area in square world units',17,400,subtle,'end');
    const columns = [352,608,864];
    ['Loose pool','Enrolment','Tick 28800'].forEach((s,i) => text(columns[i],132,s,20,650,ink,'middle'));
    for (const [row,site] of [4,3,2].entries()) {
        const records = data.Cover.filter(r => r.site === site);
        const loose = records.find(r => r.looseStart), start = records.find(r => r.tick === r.enrol);
        const last = records.at(-1), delta = last.area - start.area;
        const top = 148 + 246 * row;
        out.push(`<path d="M32 ${top}H988" stroke="#bfd0d8"/>`);
        text(32,top+54,`Sea ${start.seed}   ·   Site ${site}`,18,500,subtle);
        text(32,top+86,['Departure','Arrival','Rejoin'][row],25,700);
        text(32,top+132,`Enrolled at ${start.tick}`,17,400,subtle);
        text(32,top+173,(delta < 0 ? '−' : '+') + number(Math.abs(delta)),27,700);
        text(32,top+197,'since enrolment',16,400,subtle);
        [loose,start,last].forEach((r,i) => {
            const cx = columns[i], cy = top + 108;
            const strips = data.Strips.filter(s => s.seed === r.seed && s.site === site && s.tick === r.tick);
            out.push(`<g transform="translate(${cx-96} ${cy-96}) scale(2)">`,
                `<title>Sea ${r.seed}, site ${site}, tick ${r.tick}. Standing group area ${number(r.standingArea)}.</title>`,
                `<circle cx="48" cy="48" r="48" fill="${open}"/>`);
            for (const band of [0,1]) {
                const rows = strips.filter(s => s.standing === band);
                const line = rows.map(s => `M${s.x0} ${s.row}h${s.x1-s.x0}v1H${s.x0}Z`).join('');
                if (line) out.push(`<path fill="${band ? grouped : other}" d="${line}"/>`);
            }
            out.push('<circle cx="48" cy="48" r="48" fill="none" stroke="#3c6472" stroke-width="0.6"/>','</g>');
            text(cx,top+231,number(r.area),20,650,ink,'middle');
        });
    }
    text(32,916,'Each circle spans 192 units. The first loose reeds in Sea 71014 predate the second era.',17,400,subtle);
    return out.concat('</g>','</svg>','').join('\n');
}
if (require.main === module) {
    const {tables,root} = require('./Check.cjs');
    fs.writeFileSync(path.join(root,'Maps.svg'),maps(tables()));
}
module.exports = {maps};
