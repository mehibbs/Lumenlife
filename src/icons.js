const $=id=>document.getElementById(id);
const strokes={
  book:'M3 5q4-2 9 1 5-3 9-1v14q-4-2-9 1-5-3-9-1ZM12 6v14M6 9l3 .6M6 12.5l3 .6M15 9.6l3-.6M15 13.1l3-.6',down:'M6 9l6 6 6-6',clock:'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0M12 7v5l3 2',
  dna:'M4 2c0 11.8 16 7.8 16 20M20 2C20 14 4 10 4 22M5 6h14M5 18h14M9 9h6M9 15h6',
  wave:'M2 7q2.5-3 5 0t5 0 5 0 5 0M2 12q2.5-3 5 0t5 0 5 0 5 0M2 17q2.5-3 5 0t5 0 5 0 5 0',
  guide:'M21.5 12a9.5 9.5 0 1 1-19 0 9.5 9.5 0 0 1 19 0M9.2 9a2.8 2.8 0 1 1 4.7 2.1c-1.3.9-1.9 1.1-1.9 2.7M12 17h.01',
  save:'M5 3h11l5 5v11a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2ZM7 3v6h9V3M7 21v-7h10v7',
  full:'M9 3H4a1 1 0 0 0-1 1v5M15 3h5a1 1 0 0 1 1 1v5M9 21H4a1 1 0 0 1-1-1v-5m12 6h5a1 1 0 0 0 1-1v-5',
  shrink:'M9 3v6H3m12-6v6h6M9 21v-6H3m12 6v-6h6',
  camera:'M8 6l1.4-2h5.2L16 6h4a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2ZM16 13a4 4 0 1 1-8 0 4 4 0 1 1 8 0',
  side:'M5 4h14q2 0 2 2v12q0 2-2 2H5q-2 0-2-2V6q0-2 2-2ZM14 4v16m-4-11-3 3 3 3',
  layers:'m12 3 10 5-10 5L2 8ZM2 12l10 5 10-5M2 16l10 5 10-5',
  eye:'M2 12s3.4-7 10-7 10 7 10 7-3.4 7-10 7S2 12 2 12ZM15 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
  plus:'M5 12h14M12 5v14',minus:'M5 12h14',
  back:'M3.5 4.5v5h5M3.5 9.5a9 9 0 1 1 .4 7.2',forward:'M20.5 4.5v5h-5m5 0a9 9 0 1 0-.4 7.2',
  play:'M7 4v16l13-8Z',pause:'M6.5 4h3v16h-3ZM14.5 4h3v16h-3Z',
  file:'M3 7V5q0-2 2-2h5l2 3h7q2 0 2 2v2M3 7v12a2 2 0 0 0 2 2h13q2 0 2-2l2-9H7l-3 9',
  fork:'M6 21V3m-3 3 3-3 3 3m-3 9c0-3 12-2 12-9V3m-3 3 3-3 3 3',
  close:'M6 6l12 12M6 18 18 6',check:'M4 12l5 5L20 6',
  pulse:'M2 12h5l3-8 4 16 3-8h5',music:'M9 17V5l11-2v12M9 17a3.5 2.7 0 1 1-7 0 3.5 2.7 0 1 1 7 0M20 15a3.5 2.7 0 1 1-7 0 3.5 2.7 0 1 1 7 0',
  bond:'M10 14a5 5 0 0 0 7 0l3-3a5 5 0 0 0-7-7l-1.5 1.5M14 10a5 5 0 0 0-7 0l-3 3a5 5 0 0 0 7 7l1.5-1.5',
  clash:'M18 3 6 21M5 6l4 3-4 2m14 7-4-3 4-2',
  lesson:'M2 10l10-5 10 5-10 5ZM6 13v4q6 5 12 0v-4M22 10v7',
  share:'M3 9h18l-5-5m5 11H3l5 5',star:'M12 2c1 7 3 9 10 10-7 1-9 3-10 10C11 15 9 13 2 12c7-1 9-3 10-10Z',
  orbit:'M20 12a8 8 0 1 1-16 0 8 8 0 1 1 16 0M15 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
  end:'M18.8 5.2a9.6 9.6 0 1 1-13.6 0M12 2v10',trail:'M3 17c2-15 9 5 18-11M3 21c2-15 9 5 18-11',
  text:'M5 7V4h14v3M12 4v16m-4 0h8',speaker:'M3 9h4l5-5v16l-5-5H3ZM16 8q4 4 0 8m3-11q7 7 0 14',
  mute:'M3 9h4l5-5v16l-5-5H3ZM16 9l6 6m-6 0 6-6'
};
function icon(key,size=19){
  const solid=['play','pause'].includes(key),skip=['back','forward'].includes(key);
  return '<svg width="'+size+'" height="'+size+'" viewBox="0 0 24 24" fill="'+(solid?'currentColor':'none')+'" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round" stroke-width="'+(solid?1:1.65)+'" aria-hidden="true"><path d="'+(strokes[key]||strokes.star)+'"/>'+(skip?'<text x="12" y="15.5" font-family="Segoe UI, sans-serif" font-weight="600" font-size="8.7" text-anchor="middle" stroke="none" fill="currentColor">10</text>':'')+'</svg>';
}
function fmtTime(ticks){
  const t=Math.max(0,Math.floor(ticks/HZ));
  return [Math.floor(t/3600),Math.floor(t/60)%60,t%60].map(x=>String(x).padStart(2,'0')).join(':');
}
function eventTitle(e){
  const a=nameOf(e.a),b=nameOf(e.b);
  switch(e.type){
    case 1:return e.extra===1?'The first Lumes appeared':'A new population took root';
    case 2:return b+' gave rise to '+a+' · Gen '+e.extra;
    case 3:return a+(e.extra?' reached old age':' ran out of energy');
    case 4:return a+' and '+b+' opened a pearl';
    case 5:return a+' drew energy from '+b;
    case 6:return a+' learned from '+b;
    case 7:return a+' shared energy with '+b;
    case 8:return a+' and '+b+' formed a bond';
    case 9:return 'The water began to recede';
    case 10:return a+' reached land first';
    case 11:return 'The last Lume died';
    case 12:return a+' and '+b+' became rivals';
    case 13:return a+' founded a new '+CLANS[e.ca]+' branch';
    case 14:return 'A bloom filled the area with food';
    case 15:return 'A sanctuary sheltered nearby Lumes';
    case 16:return 'Blight spread through a patch';
    case 17:return a+' was born on land with '+e.extra*2+' legs';
    default:return 'World event';
  }
}
function eventIcon(e){return icon(['','star','fork','end','orbit','clash','lesson','share','bond','wave','star','end','clash','dna','star','orbit','pulse','fork'][e.type],16)}
document.querySelectorAll('[data-icon]').forEach(el=>el.innerHTML=icon(el.dataset.icon));
