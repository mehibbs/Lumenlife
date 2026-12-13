'use strict';
// node Tests/Gatherings.cjs Saved/Checks/Baseline.csv [optional other CSV]
// A detector for possible social sites, not a trigger or a learned action.
const fs = require('node:fs');
for (const filename of process.argv.slice(2)) {
  const worlds = new Map();
  const pos = new Set(['gift','pair','lesson']);
  const kinds = {gift:0,pair:0,lesson:0,drain:0};
  for(const row of fs.readFileSync(filename,'utf8').trim().split(/\r?\n/).slice(1)){
    const [seed,epoch,tick,kind,a,b,x,y] = row.split(',');
    if(!worlds.has(seed)) worlds.set(seed,[]);
    if(kind==='hash') continue;
    if(!Object.hasOwn(kinds,kind)) throw Error(row);
    ++kinds[kind];
    worlds.get(seed).push({epoch:+epoch,t:+tick,kind,a:+a,b:+b,x:+x,y:+y});
  }
  let repeated=0, multi=0, eligible=0, strong=0;
  const examples=[];
  for(const [seed,all] of worlds){
    const events=all.filter(e=>pos.has(e.kind));
    if(events.length)++eligible;
    let best=null,strict=false,basic=false;
    for(let i=0;i<events.length;i++){
      const p=events[i], cluster=[], ids=new Set(), times=new Set();
      const partners=new Map();
      let repeats=false,changed=false;
      for(let j=i;j<events.length&&events[j].t-p.t<=90*16;j++){
        const e=events[j];
        if(e.epoch!==p.epoch || (e.x-p.x)**2+(e.y-p.y)**2>90**2)continue;
        cluster.push(e);times.add(e.t);
        for(const [a,b] of [[e.a,e.b],[e.b,e.a]]){
          ids.add(a);
          if(!partners.has(a))partners.set(a,new Map());
          const met=partners.get(a);
          for(const [old,t] of met)if(e.t-t>=20*16){
            repeats=true;
            if(b!==old)changed=true;
          }
          if(!met.has(b))met.set(b,e.t);
        }
      }
      if(ids.size<3||times.size<3)continue;
      basic=true;
      if(!repeats)continue;
      if(changed)strict=true;
      if(!best || (changed&&!best.changed) || (changed===best.changed && ids.size>best.count))best={seed,changed,count:ids.size,cluster};
    }
    if(basic)++multi;
    if(best){++repeated;examples.push(best);}
    if(strict)++strong;
  }
  console.log(filename,JSON.stringify({worlds:worlds.size,kinds,eligible,multi,repeated,strong}));
  examples.sort((a,b)=>b.count-a.count);
  if(examples.length){
    const top=examples[0];
    console.log('Example',top.seed,top.count,top.changed);
    console.table(top.cluster.slice(0,14));
  }
}
