// Performance data transcribed from the historical engravings in SCORE.md.
// All pitch values are MIDI semitone numbers. Durations below use seconds.
// A passage is a list of bars. A bar stores its own notes and articulation.
const REPERTOIRE=(()=>{
  const bar=(seconds)=>({seconds,events:[]});
  const hit=(b,p,t,len,voice,strength=1)=>{
    if(Array.isArray(p)){for(const n of p)hit(b,n,t,len,voice,strength);return}
    b.events.push({p,t,len,voice,strength});
  };

  // E. Satie, Gymnopédie No. 1, first 16 bars. The tune and tied F# cross
  // bar lines. Preserve the same base performance as the original release.
  const gymno=[],beat=60/38;
  for(let n=0;n<16;n++){
    const b=bar(3*beat);
    const [bass,...chord]=n%2?[38,57,61,66]:[43,59,62,66];
    hit(b,bass,0,3*beat,'deep');
    hit(b,chord,beat,2*beat,'silk');
    if(n===4||n===12){
      [78,81,79,78,73,71,73,74,69].forEach((p,i)=>hit(b,p,(i+1)*beat,(i===8?3:1)*beat,'glass',Math.sin(.8+.18*i)));
    }
    if(n===8)hit(b,66,0,12*beat,'held');
    gymno.push(b);
  }

  // J.S. Bach, Prelude in C major, BWV 846, bars 1–19.
  // Kroll, Bach-Gesellschaft XIV (1866), p. 3, first five systems.
  // The first two notes of each figure are sustained by independent voices.
  const patterns=[
    [60,64,67,72,76], [60,62,69,74,77], [59,62,67,74,77], [60,64,67,72,76],
    [60,64,69,76,81], [60,62,66,69,74], [59,62,67,74,79], [59,60,64,67,72],
    [57,60,64,67,72], [50,57,62,66,72], [55,59,62,67,71], [55,58,64,67,73],
    [53,57,62,69,74], [53,56,62,65,71], [52,55,60,67,72], [52,53,57,60,65],
    [50,53,57,60,65], [43,50,55,59,65], [48,52,55,60,64]
  ];
  const prelude=patterns.map(([lo,inner,x,y,z],i)=>{
    const b=bar(i===18?5.1:i===17?4.55:i<4?4.08:3.81),s=b.seconds/16;
    for(let repeat=0;repeat<2;repeat++){
      const t=repeat*8*s;
      hit(b,lo,t,s*8,'bow',i===18?.84:1);
      hit(b,inner,t+s,s*7,'reed',.94);
      [x,y,z,x,y,z].forEach((p,j)=>hit(b,p,t+s*(2+j),s,'pluck',(.84+.11*(j%3))*(1-.08*repeat)));
    }
    return b;
  });

  // L. van Beethoven, Op. 27 No. 2, I, Adagio sostenuto, bars 1–9.
  // The left hand holds octaves under the 12 triplet notes in each bar.
  const adagioFigures=[
    [[37,49], [56,61,64], null, null, []],
    [[35,47], [56,61,64], null, null, []],
    [[33,45], [57,61,64], [30,42], [57,62,66], []],
    [[32,44], [56,60,66,56,61,64], [32,44], [56,61,63,54,60,63], []],
    [[37,44,49], [56,61,64], null, null, [[3,68,.75],[3.75,68,.25]]],
    [[36,44,51], [56,63,66], null, null, [[0,68,3],[3,68,.75],[3.75,68,.25]]],
    [[37,49], [56,61,64], [30,42], [57,61,66], [[0,68,2],[2,69,2]]],
    [[35,47], [56,59,64], [35,47], [54,59,63], [[0,68,2],[2,66,1],[3,68,1]]],
    [[40,52], [56,59,64], null, null, [[0,64,1]]]
  ];
  const adagio=adagioFigures.map(([low,a,second,b,melody],k)=>{
    const m=bar(k===8?6.7:k>=4?5.45:5.69),q=m.seconds/4;
    hit(m,low,0,q*(second?2:4),'hull');
    if(second)hit(m,second,q*2,q*2,'hull');
    for(let i=0;i<12;i++){
      const f=i>=6&&b?b:a;
      hit(m,f[i%f.length],i*q/3,q/3,'felt',1-.09*(i%3));
    }
    for(const [at,p,d] of melody)hit(m,p,at*q,d*q,'solo');
    return m;
  });

  // C. Debussy, Clair de lune, Suite bergamasque. Fromont 1905, pp. 16–17.
  // The En animant ascent, forte crest and first four Calmato bars.
  // Each array of 18 attacks follows the printed sixteenth-note arpeggios.
  // Voices crossing the two staves stay in one chronological line.
  const clair=[];
  function surge(seconds,low,flow,upper,strength){
    const m=bar(seconds),s=seconds/18;
    for(const [at,p,d] of low)hit(m,p,at*s,d*s,'tide',strength);
    flow.forEach((p,i)=>{if(p)hit(m,p,i*s,s,'spray',strength)});
    for(const [at,p,d] of upper)hit(m,p,at*s,d*s,'arc',strength);
    clair.push(m);
  }
  surge(3.25,[[0,59,6],[6,61,6],[12,64,6]],
    [61,64,68,71,0,76,64,68,71,73,0,80,68,71,73,76,0,85],
    [[0,85,4],[3,73,1],[4,80,2],[6,88,4],[9,76,1],[10,85,2],[12,92,4],[15,80,1],[16,88,2]],.77);
  surge(3.25,[[0,68,6],[6,66,6],[12,65,6]],
    [0,69,73,80,85,81,0,69,73,78,85,81,66,69,73,78,85,81],
    [[0,92,6],[6,90,12]],.85);
  surge(3.25,[[0,64,6],[6,63,6],[12,61,6]],
    [66,69,73,78,85,81,66,69,73,78,85,81,64,69,73,76,0,85],
    [[0,90,12],[12,93,4],[16,95,2]],.92);
  surge(3.25,[[0,59,6],[6,57,6],[12,56,6]],
    [0,63,66,66,73,69,0,61,64,66,73,69,0,59,64,69,76,80],
    [[0,78,12],[12,81,4],[16,83,2]],1.03);
  surge(3.70,[[0,54,12],[12,54,6]],
    [0,61,64,66,69,73,76,78,76,73,69,66,64,66,64,61,57,54],
    [[0,[85,88],2],[2,[83,87],2],[4,[81,85],2],[6,[80,83],3],[9,[78,81],5],[14,[76,80],2],[16,[75,78],2]],1.18);
  surge(4.10,[[0,42,1],[12,57,6]],
    [0,49,52,54,57,61,64,61,57,54,52,49,42,49,42,49,42,49],
    [[0,[73,76],2],[2,[71,75],2],[4,[69,73],2],[6,[68,71],2],[8,[66,69],2],[10,[64,68],4],[14,[63,66],2],[16,[61,64],2]],.92);
  for(let i=0;i<2;i++)surge(4.85,[],Array.from({length:18},(_,i)=>i%2?51:44),
    [[0,[61,63],12],[0,54,4],[4,56,2],[6,58,4],[10,61,2],[12,[60,63,66],4],[16,[63,66,70],2]],.56);
  for(let i=0;i<2;i++)surge(i?5.5:4.85,[],
    [44,39,44,51,44,51,56,51,56,63,56,51,56,51,...(i?[56,51,56,51]:[44,51,44,39])],
    [[0,[61,66,70],2],[2,[68,72,77],2],[4,[66,70,75],2],[6,[61,66,70],2],[8,58,2],[10,61,2],
     [12,[66,68],6],[12,58,2],[14,60,2],[16,63,2]],.55);

  const item=(title,credit,label,bars)=>({title,credit,label,bars,seconds:bars.reduce((a,b)=>a+b.seconds,0)});
  return {
    satie:item('Gymnopédie No. 1','Erik Satie · 1888','Stillness · Satie',gymno),
    bach:item('Prelude in C major','J. S. Bach · BWV 846','Growth · Bach',prelude),
    beethoven:item('Moonlight Sonata','L. van Beethoven · 1802','Peril · Beethoven',adagio),
    debussy:item('Clair de lune','Claude Debussy · 1905','Landfall · Debussy',clair)
  };
})();
