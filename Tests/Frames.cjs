// Local diagnostics for actual Unreal captures. No retouching or grading.
// Requires Node.js and pngjs. Run after a Proof pass with its tag.
'use strict';
const fs=require('fs'),path=require('path'),assert=require('node:assert/strict'),{PNG}=require('pngjs');
const area=path.resolve(__dirname,'../Saved/Checks'),tags=process.argv.slice(2);
for(const tag of tags){
 const dir=path.join(area,tag);
 const set=fs.readdirSync(dir).filter(f=>/^\d\d-.*\.png$/i.test(f)).sort();
 const file=path.join(dir,'Proof.log'),log=fs.readFileSync(file,'utf8');
 const states=Array.from(log.matchAll(/LUMEN_FRAME (\w+) (\d+)x(\d+) tick=(\d+) state=(\d+)/g));
 assert.equal(set.length,8,'Missing captures '+tag);assert.equal(states.length,8);
 const check={tag,frames:[],failures:[]};
 for(const [n,f] of set.entries()){
  const im=PNG.sync.read(fs.readFileSync(path.join(dir,f))),a=im.data;
  const histogram=Array(256).fill(0);
  let sum=0,tot=0,q=0,black=0,hot=0,normal=0,grad=0,edge=0;
  for(let y=Math.floor(.075*im.height); y<.92*im.height; y+=2){
   for(let x=4; x<im.width-4;x+=2){
     const i=(y*im.width+x)*4,v=.2126*a[i]+.7152*a[i+1]+.0722*a[i+2];
     ++tot;histogram[Math.round(v)]++;sum+=v;q+=v*v;
     black+=v<6;hot+=v>250;
     if(Math.abs(x/im.width-.5)<.19&&Math.abs(y/im.height-.5)<.21){
       const d=Math.abs(a[i+1]-a[i-3]);grad+=d;edge+=d>24;normal++;
     }
   }
  }
  let walk=0;const cum=histogram.map((v)=>walk+=v);
  const pct=v=>cum.findIndex(p=>p>=tot*v),r=x=>Number(x.toFixed(3));
  const row={name:states[n][1],size:im.width+'x'+im.height,tick:+states[n][4],digest:states[n][5],low:pct(.05),median:pct(.5),high:pct(.95),contrast:r(Math.sqrt(q/tot-(sum/tot)**2)),nearBlack:r(100*black/tot),over:r(100*hot/tot),edge:r(100*edge/normal),contrastCentre:r(grad/normal)};
  if(row.contrast<5||row.nearBlack>85||row.over>45)check.failures.push(f);
  check.frames.push(row);
 }
 const base=tags.length>1&&tag!==tags[0]?JSON.parse(fs.readFileSync(path.join(area,tags[0],'measure.json'),'utf8')):null;
 if(base)check.changedSnapshots=check.frames.filter((v,i)=>v.digest!==base.frames[i].digest).map(v=>v.name);
 console.table(check.frames);
 fs.writeFileSync(path.join(dir,'measure.json'),JSON.stringify(check,null,2));
 console.log(tag,'Issues',check.failures,'Recomputed world states',check.changedSnapshots);
 if(check.failures.length)process.exitCode=1;
}
