// A portable, offline reading of the measured paths. No simulation in JS.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const here=path.join(__dirname,'..');
const file=name=>path.join(here,'Notes/Data/6.0',name+'.csv');
const [_,...lines]=fs.readFileSync(file('Paths'),'utf8').trim().split(/\r?\n/);
const tracks=['noop','one'].map(arm=>lines.filter(l=>l.startsWith(arm+',')).map(l=>l.split(',').slice(1).map(Number)));
assert(tracks.every(list=>list.length===993&&list.every(([tick],i)=>tick===6038+i)));
const imagePath=process.argv[2]||path.join(here,'Saved/Checks/Packaged/Lesson/Saved/Lessons/08-original.png');
const destination=process.argv[3]||path.join(here,'Saved/What-Zora-kept.html');
const image=fs.readFileSync(imagePath).toString('base64');
const page=`<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>What Zora kept · Lumenlife 6.0</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#061520;color:#eff7f9;font:17px/1.56 'Segoe UI',sans-serif}
main{max-width:1120px;padding:4vw;margin:auto}header{display:grid;grid-template-columns:1fr 1.4fr;gap:4%;align-items:center}
h1,h2{font-family:Georgia,serif;font-weight:400;line-height:1.1}h1{font-size:clamp(38px,5vw,70px);letter-spacing:-.04em;margin:.2em 0}h2{font-size:32px;margin:.8em 0 .4em}
p{color:#bdcfd7}b,strong{font-weight:600;color:#fff}img{width:100%;display:block;border:1px solid #314957}
small{letter-spacing:.16em;color:#75ddca;font-size:12px}button{border:1px solid #4c6673;border-radius:4px;color:#dbecf1;background:#0d2431;padding:10px 15px;font:inherit;cursor:pointer}
button[aria-pressed=true],button:hover{background:#19474f;color:white;border-color:#65d4c7}nav{display:flex;gap:6px;flex-wrap:wrap}
input{width:100%;accent-color:#70e9d9;cursor:pointer;margin:20px 0}section{border-top:1px solid #244354;margin-top:2em;padding-top:1em}
.graph{background:#0a2132;border:1px solid #294656;margin:6px 0;padding:18px;display:grid;grid-template-columns:1.5fr 1fr;gap:5%;align-items:center}
svg{display:block;width:100%;background:#071b28}path{fill:none;stroke-width:3;stroke-linecap:round;stroke-linejoin:round}
#at{font-variant-numeric:tabular-nums;color:#bad1dc}#legend{line-height:1.3}#legend div{font-size:1rem;padding:12px 0}#legend b{font-size:2em;display:block}
#legend .real,#legend .real b{color:#72ecda}#legend .copy,#legend .copy b{color:#ffcc87}
#note{min-height:3em;color:#e0e8ef}footer{font-size:14px;color:#9fb9c7;margin-top:3em}
@media(max-width:750px){header,.graph{display:block}#legend{display:flex;gap:18px;flex-wrap:wrap}nav button{font-size:14px;padding:8px}.graph{padding:9px}main{padding:22px}}
</style><main>
<header><div><small>LUMENLIFE 6.0 &nbsp; / &nbsp; OPAL DEEP</small><h1>What Zora kept</h1>
<p>Hal took energy from Zora. Three ticks later, she copied him. Would she have found the same food if she had missed that lesson?</p>
</div><img alt="Hal and Zora at the moment of imitation in the 6.0 game" src="data:image/png;base64,${image}"></header>
<section><h2>Follow one minute, twice</h2>
<p>The gold path is a <b>simulation on a copy</b>. Only the imitation writes for Zora at tick 6,070 were omitted. Both paths use the same scale and show the last twelve seconds of movement.</p>
<nav aria-label="Jump to an observation"><button data-t="6070">Decision</button><button data-t="6118">3 seconds</button><button data-t="6178">Hal dies</button><button data-t="6262">12 seconds</button><button data-t="6396">First birth differs</button><button data-t="7030">60 seconds</button></nav>
<input aria-label="Simulation tick" id="time" type="range" min="6038" max="7030" value="6262">
<div class="graph"><svg viewBox="0 0 520 330" role="img" aria-label="Trails of the original and the copy, with dots where Zora fed">
<defs><pattern id="grid" width="20" height="20" patternUnits="userSpaceOnUse"><circle fill="#254759" cx="10" cy="10" r="1.35"/></pattern></defs>
<rect width="100%" height="100%" fill="url(#grid)"/>
<g id="paths"></g></svg>
<div><span id="at"></span><div id="legend"></div></div></div>
<p id="note" aria-live="polite"></p></section>
<section><h2>How much changed?</h2>
<p>With the same view, memory and random draw, Zora’s turn preference was <b>−0.3259</b> with the lesson and <b>−0.3080</b> without it. Exploration pushed both turns in the other direction. Her final steering controls were <b>+0.3245</b> and <b>+0.3408</b>.</p>
<p>Hal died 6.75 seconds later. By then Zora had eaten twice on the original shore and had yet to eat on the copy. At 12 seconds the difference was one meal. By 60 seconds both had absorbed the same amount. At tick 6,396 a birth changed the sequence of random draws. Later energy totals also reflect reproduction and other encounters.</p>
<p>On a fresh patch with no other Lumes, fronds or trails, the two sets of weights gave different preferences. <b>None of the 16 test directions changed the sign of the sampled turn</b> at any of the four checks. This case shows why a lasting change of behaviour is still an open question.</p></section>
<footer>Seed 306 &nbsp; / &nbsp; Epoch 1 &nbsp; / &nbsp; Zora #61 and Hal #48 &nbsp; / &nbsp; 16 ticks per second<br>Source data in Notes/Data/6.0. Run Watch Zora.cmd in the Windows folder to inspect the lesson in 3D.</footer>
</main><script>
const tracks=${JSON.stringify(tracks)};
const get=id=>document.getElementById(id);
const buttons=[...document.querySelectorAll('button')];
function draw(){
 const tick=Number(get('time').value),i=tick-6038,offset=(tick-6070)/16;
 const shown=tracks.map(list=>list.slice(Math.max(0,i-192),i+1));
 const pts=shown.flat(),xs=pts.map(p=>p[1]),ys=pts.map(p=>p[2]);
 const cx=(Math.max(...xs)+Math.min(...xs))/2,cy=(Math.max(...ys)+Math.min(...ys))/2;
 const scale=Math.min(1.4,460/(Math.max(...xs)-Math.min(...xs)),270/(Math.max(...ys)-Math.min(...ys)));
 const xy=p=>[260+(p[1]-cx)*scale,165+(p[2]-cy)*scale];
 let art='',legend='';
 shown.forEach((list,j)=>{
    const color=j?'#ffcc87':'#72ecda',p=list.at(-1);
    art+='<path stroke="'+color+'" '+(j?'stroke-dasharray="7 5"':'')+' d="M'+list.map(q=>xy(q).join(',')).join(' L')+'"/>';
    list.forEach((q,k)=>{
      if(k!==list.length-1&&(!k||q[5]===list[k-1][5]))return;
      const [u,v]=xy(q);
      art+='<circle cx="'+u+'" cy="'+v+'" r="'+(k===list.length-1?7:4)+'" fill="'+color+'" stroke="#061520"/>';
    });
    legend+='<div class="'+(j?'copy':'real')+'">'+(j?'Simulation on a copy':'Recorded path')+'<b>'+p[5].toFixed(1)+'</b>food energy absorbed<br>'+p[4].toFixed(2)+' body energy</div>';
 });
 get('paths').innerHTML=art;get('legend').innerHTML=legend;
 get('at').textContent='Tick '+tick.toLocaleString('en-GB')+'   /   '+(offset>0?'+':'')+offset.toFixed(4)+' s';
 get('note').textContent=tick<6070?'The histories are still identical.':tick<6175?'The first steering difference is small. Neither Zora has fed since the lesson.':tick<6179?'Two closely spaced meals arrive on the recorded path. Hal dies at tick 6,178.':tick<6396?'The copies are still using the same random draws. Each dot along a trail marks a meal.':'The random streams have diverged. These are later observations, with more than one possible cause.';
 buttons.forEach(b=>b.setAttribute('aria-pressed',Number(b.dataset.t)===tick));
}
buttons.forEach(b=>b.onclick=()=>{get('time').value=b.dataset.t;draw()});
get('time').oninput=draw;draw();
</script></html>`;
fs.writeFileSync(destination,page);
console.log(destination);
