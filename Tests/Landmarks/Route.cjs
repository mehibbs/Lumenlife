'use strict';
// Standalone check or regeneration from the committed measurements with Node.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const dir=process.argv[2]==='--study'?path.resolve('Summary'):path.resolve(__dirname,'../../Notes/Data/9.2/Landmarks');
function read(name){
    const [header,...lines]=fs.readFileSync(path.join(dir,name+'.csv'),'utf8').trim().split(/\r?\n/);
    const keys=header.split(',');
    return lines.map(line=>Object.fromEntries(line.split(',').map((v,i)=>[keys[i],Number.isFinite(+v)?+v:v])));
}
const here=r=>r.seed===71028&&r.social===1&&r.epoch===1&&r.episode===44;
const route=r=>here(r)&&r.id===89&&r.kind==='shelter'&&r.start===8290;
const walk=read('Paths').filter(route),pieces=read('Pieces').filter(here),trip=read('Trips').find(route);
const gaps=read('Intervals'),heights=read('Heights'),quiet=gaps.reduce((a,b)=>!b.occupied&&b.last-b.first>a.last-a.first?b:a);
assert.equal(walk.length,trip.end-trip.start+1);
assert.equal(pieces.length,4);
assert.equal(heights.length,750);
assert.equal(quiet.first,8636);assert.equal(quiet.last,9719);
assert.equal(gaps[0].first,trip.start);assert.equal(gaps.at(-1).last,pieces[0].end);
assert(gaps.every((g,i)=>!i||g.first===gaps[i-1].last+1));
const at=t=>walk[t-trip.start];
const num=n=>n.toLocaleString('en-US');
const f=n=>+n.toFixed(2);
const X=x=>f(42+(x-1492)*2.5),Y=y=>f(135+(y-252)*2.5);
const pt=p=>X(p.x)+' '+Y(p.y);
let total=0;
for(const [i,p] of walk.entries()){
    assert.equal(p.tick,trip.start+i);
    if(i)total+=Math.hypot(p.x-walk[i-1].x,p.y-walk[i-1].y);
    assert(Math.abs(p.nearest-Math.min(...pieces.map(q=>Math.hypot(q.x-p.x,q.y-p.y))))<.0001);
}
assert(Math.abs(total-trip.distance)<.0001);
assert.equal(walk.find(p=>p.nearest>72).tick,trip.away);
assert.equal(walk.find(p=>p.nearest>150).tick,trip.out);
assert.equal(Math.max(...walk.map(p=>p.nearest)),trip.peak);

const bg='#091e31',ink='#ecf6fb',dim='#bad1da',gold='#ffcb84',mint='#75efd0',land='#163c45',water='#102f49';
const elements=[];
const add=markup=>elements.push(markup);
function label(x,y,txt,size=18,fill=ink,weight=400,align='start',extra=''){
    add('<text x="'+x+'" y="'+y+'" fill="'+fill+'" font-size="'+size+'" font-weight="'+weight+'" text-anchor="'+align+'" '+extra+'>'+txt+'</text>');
}
function line(d,stroke,width,extra=''){
    add('<path d="'+d+'" stroke="'+stroke+'" stroke-width="'+width+'" fill="none" '+extra+'/>');
}
function dot(x,y,r,color,stroke=bg,width=2){
    add('<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="'+color+'" stroke="'+stroke+'" stroke-width="'+width+'"/>');
}
const caps='letter-spacing="2"';
label(42,44,'SEA 71028    /    SECOND NATURE 9.0    /    PERRY #89',17,mint,700,'start',caps);
label(42,97,'Perry’s return to frond #5',42,ink,700);
label(1158,52,trip.distance.toFixed(2)+' units',28,ink,700,'end');
label(1158,91,((trip.end-trip.start)/16).toFixed(2)+' seconds between uses',21,dim,400,'end');
add('<defs><clipPath id="panel"><rect x="42" y="135" width="700" height="590" rx="12"/></clipPath></defs>');
add('<g clip-path="url(#panel)"><rect x="42" y="135" width="700" height="590" fill="'+land+'"/>');

// Linear contours on two triangles per native terrain cell. Water at height
// 120 remained constant throughout this interval. The paths use no smoothing.
assert(heights.every(r=>r.water===120));
for(const level of [120,135,150,165]){
    let low='',edges='';
    for(let y=0;y<24;y++)for(let x=0;x<29;x++){
        const i=y*30+x;
        for(const tri of [[i,i+1,i+31],[i,i+31,i+30]]){
            const crossings=[],poly=[];
            for(let k=0;k<3;k++){
                const a=heights[tri[k]],b=heights[tri[(k+1)%3]];
                if(a.height<=level)poly.push(a);
                if((a.height<=level)===(b.height<=level))continue;
                const t=(level-a.height)/(b.height-a.height);
                const p={x:a.x+t*(b.x-a.x),y:a.y+t*(b.y-a.y)};
                poly.push(p);crossings.push(p);
            }
            if(level===120&&poly.length>2)low+='M'+poly.map(pt).join('L')+'Z';
            if(crossings.length===2)edges+='M'+crossings.map(pt).join('L');
        }
    }
    if(low)add('<path d="'+low+'" fill="'+water+'"/>');
    line(edges,level===120?'#517e8e':'#28525a',level===120?2:1.2);
}
// Both exclusion boundaries are the outer envelope of four equal disks.
for(const radius of [72,150]){
    const center=k=>pieces.reduce((s,p)=>s+p[k],0)/pieces.length;
    const x=center('x'),y=center('y'),coords=[];
    for(let i=0;i<360;i++){
        const c=Math.cos(i*Math.PI/180),v=Math.sin(i*Math.PI/180);
        const r=Math.max(...pieces.map(p=>{
            const u=p.x-x,w=p.y-y,d=c*u+v*w;
            return d+Math.sqrt(radius*radius-u*u-w*w+d*d);
        }));
        coords.push(pt({x:x+c*r,y:y+v*r}));
    }
    line('M'+coords.join('L')+'Z','#9bc5c9',1.7,'stroke-dasharray="'+(radius===72?'7 6':'2 7')+'" opacity=".7"');
}
for(const p of [...pieces].sort((a,b)=>+(a.frond===5)-+(b.frond===5))){
    const tip=sgn=>pt({x:p.x+sgn*Math.cos(p.angle)*p.half,y:p.y+sgn*Math.sin(p.angle)*p.half});
    const stem='M'+tip(-1)+'L'+tip(1);
    line(stem,bg,16);
    line(stem,p.frond===5?'#f6e6af':'#8fb2b6',10);
    dot(X(p.x),Y(p.y),4,bg,'none');
}
label(114,495,'Frond #5',21,'#f6e6af',700);
line('M208 492L222 540','#f6e6af',1.6);
const stroke=(rows,color)=>line('M'+rows.map(pt).join('L'),color,5);
stroke(walk,bg);
stroke(walk.filter(p=>p.tick<=trip.peakTick),gold);
stroke(walk.filter(p=>p.tick>=trip.peakTick),mint);
for(const t of [8348,8410,8485,8553]){
    const p=at(t),prev=at(t-1);
    const angle=f(Math.atan2(p.y-prev.y,p.x-prev.x)*180/Math.PI);
    add('<path transform="translate('+pt(p)+') rotate('+angle+')" d="M-10 -8L10 0L-10 8Z" fill="'+(t<trip.peakTick?gold:mint)+'"/>');
}
const events=[
    [trip.start,331,552,gold,'Shade','Frond #5 saved Perry energy.'],
    [trip.away,471,567,gold,'Departure','Over 72 units from all four centres.'],
    [trip.out,665,452,gold,'Out of frond range','Over 150 units from every centre.'],
    [trip.peakTick,647,244,ink,'Farthest point',trip.peak.toFixed(2)+' units to the nearest centre.'],
    [trip.end,302,370,mint,'Return','Perry used #5 again.']
];
function badge(x,y,i,color){
    dot(x,y,16,color);
    label(x,y+6,i,18,bg,700,'middle');
}
for(const [j,[t,x,y,color]] of events.entries()){
    const p=at(t);
    line('M'+pt(p)+'L'+x+' '+y,color,1.6);
    dot(X(p.x),Y(p.y),5.7,color);
    badge(x,y,j+1,color);
}
line('M580 691H705M580 685V697M705 685V697',ink,2);
label(642.5,677,'50 units',17,ink,500,'middle');
label(66,173,'SHELTER 44',16,ink,700,'start',caps);
line('M66 200h35','#b7d6d8',2,'stroke-dasharray="7 6"');
label(113,206,'72 units',17,dim);
line('M66 227h35','#b7d6d8',2,'stroke-dasharray="2 7"');
label(113,233,'150 units',17,dim);
add('</g>');
label(784,158,'TICKS   /   16 PER SECOND',16,dim,700,'start',caps);
for(const [j,[t,,,color,title,description]] of events.entries()){
    const y=210+102*j;
    badge(801,y-7,j+1,color);
    label(835,y,num(t),21,color,700);
    label(912,y,title,20,ink,700);
    label(835,y+31,description,18,dim);
}
line('M784 681h48',gold,5);
label(848,688,'Outward',18);
line('M968 681h48',mint,5);
label(1032,688,'Back',18);

const tx=t=>f(42+1116*(t-trip.start)/(pieces[0].end+1-trip.start));
label(42,775,'Was anyone within 72 units of a frond centre?',23,ink,700);
add('<rect x="919" y="759" width="16" height="16" fill="'+mint+'"/>');
label(945,774,'Yes',18);
add('<rect x="1027" y="759" width="16" height="16" fill="#315267"/>');
label(1053,774,'No',18);
for(const g of gaps){
    add('<rect x="'+tx(g.first)+'" y="800" width="'+f(tx(g.last+1)-tx(g.first))+'" height="48" fill="'+(g.occupied?mint:'#315267')+'"/>');
    if(!g.occupied&&g!==quiet)label((tx(g.first)+tx(g.last+1))/2,831,((g.last-g.first+1)/16).toFixed(2)+' s',20,ink,700,'middle');
}
label((tx(quiet.first)+tx(quiet.last+1))/2,831,'Empty for '+((quiet.last-quiet.first+1)/16).toFixed(2)+' s    ·    ticks '+num(quiet.first)+'–'+num(quiet.last),21,ink,700,'middle');
label(42,882,num(trip.start),18,dim);
label(1158,882,num(pieces[0].end),18,dim,400,'end');
label(600,883,'The same four fronds remained in place throughout.',18,dim,400,'middle');

const svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="916" viewBox="0 0 1200 916" role="img" aria-labelledby="title description">',
    '<title id="title">Perry’s return to shelter 44 in Second Nature Sea 71028</title>',
    '<desc id="description">Perry left the four linked fronds and travelled '+trip.distance.toFixed(2)+' units between two shade benefits at frond 5. After the return nobody came within 72 units of a centre from tick 8636 through 9719.</desc>',
    '<rect width="1200" height="916" rx="16" fill="'+bg+'"/>',
    '<g font-family="Arial, Helvetica, sans-serif" stroke-linecap="round" stroke-linejoin="round">',
    ...elements,'</g>','</svg>',''].join('\n');
const file=path.join(dir,'Perry.svg');
if(process.argv[2]==='--study'||process.argv[2]==='--write')fs.writeFileSync(file,svg);
else assert(fs.readFileSync(file,'utf8').replaceAll('\r\n','\n')===svg,'Perry.svg does not match the measurements');
console.log('Verified '+walk.length+' route positions, four fronds and '+gaps.length+' presence intervals.');
