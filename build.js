// Build with Node 18+ from this directory. No dependencies are needed.
const fs = require('node:fs'), path = require('node:path');
const read = name => fs.readFileSync(path.join(__dirname, 'src', name),'utf8');
const out = path.resolve(process.argv[2] || path.join(__dirname,'dist'));
fs.mkdirSync(out, {recursive:true});
const js = ['random','names','evolution','drawing','pelagic','relief','creatures','icons','mind','panel','tour','repertoire','music','voice','calls','title','genesis','notes','influence','orbit','discoveries','walkers','biosphere','lens','sea','shore','crossing','director','app'].map(name=>read(name+'.js')).join('\n\n');
const wasm=fs.readFileSync(path.join(__dirname,'src','engine.wasm')).toString('base64');
const shore=fs.readFileSync(path.join(__dirname,'src','v2.wasm')).toString('base64');
const old=fs.readFileSync(path.join(__dirname,'src','v1.wasm')).toString('base64');
const three=fs.readFileSync(path.join(__dirname,'vendor','build','three.min.js'),'utf8');
const html = read('index.html').replace('/* THREE BUILD */',()=>three).replace('/* STYLES */',()=>read('style.css')+'\n'+read('panel.css')+'\n'+read('notes.css')+'\n'+read('tour.css')+'\n'+read('second.css')+'\n'+read('discoveries.css')+'\n'+read('mind.css')).replace('/* LOGIC */',()=>js.replace('WASM_BASE64',wasm).replace('LEGACY_BYTES',old).replace('SHORE_BYTES',shore));
fs.writeFileSync(path.join(out,'index.html'),html);
console.log('Built '+path.join(out,'index.html')+' ('+Buffer.byteLength(html)+' bytes)');
