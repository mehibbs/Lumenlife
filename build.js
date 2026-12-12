// Build with Node 18+ from this directory. No dependencies are needed.
const fs = require('node:fs'), path = require('node:path');
const read = name => fs.readFileSync(path.join(__dirname, 'src', name),'utf8');
const out = path.resolve(process.argv[2] || path.join(__dirname,'dist'));
fs.mkdirSync(out, {recursive:true});
const js = ['random','names','evolution','drawing','relief','creatures','icons','panel','music','genesis','notes','app'].map(name=>read(name+'.js')).join('\n\n');
const wasm=fs.readFileSync(path.join(__dirname,'src','engine.wasm')).toString('base64');
const html = read('index.html').replace('/* STYLES */',()=>read('style.css')+'\n'+read('panel.css')+'\n'+read('notes.css')).replace('/* LOGIC */',()=>js.replace('WASM_BASE64',wasm));
fs.writeFileSync(path.join(out,'index.html'),html);
console.log('Built '+path.join(out,'index.html')+' ('+Buffer.byteLength(html)+' bytes)');
