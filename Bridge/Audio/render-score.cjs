// Local, offline performances of public-domain scores. Node.js only.
// See Score.md for the historical sources and musical edits.
'use strict';

const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const scores = require('./sea-scores.cjs');

const rate = 48000, tau = 2*Math.PI;
const sample = seconds => Math.round(seconds*rate);
const limit = (x,lo=0,hi=1) => Math.min(hi,Math.max(lo,x));
const ease = x => { const u=limit(x); return u*u*(3-2*u); };
const db = power => 10*Math.log10(power);
const decibels = value => 10**(value/20);
const equal = pitch => 440*2**((pitch-69)/12);

function series(seed) {
    let x = seed;
    return () => {
        x ^= x<<13;
        x ^= x>>>17;
        x ^= x<<5;
        return (x>>>0)/4294967296;
    };
}

// Each desk shares a spectral envelope. Its players have different seats,
// initial pitch errors, formant peaks, bow pressure, breath and vibrato.
// Pitch scatter and vibrato are in cents. Attack and release are in seconds.
const orchestra = {
    //      players, pan, span, level, attack, release, tuning, vibrato, air
    bow:     [6, -.06, .82, .94, .166, .21, 10, 16, .056],
    veil:    [5,  .04, .84, .87, .285, .31,  9, 12, .039],
    horn:    [3,  .13, .55, .96, .151, .18,  6,  3, .018],
    pipe:    [2,    0, .26, 1.2, .213, .35,  3,  1, .015],
    bore:    [2, -.04, .56, .83, .126, .17,  5,  6, .024],
    reed:    [1,  .07,   0,1.37, .083, .09,  2, 13, .062],
    oboe:    [1,  .16,   0, 1.5, .064, .08,  2, 11, .105],
    flute:   [1, -.18,   0,1.72, .073, .08,  2, 13, .151]
};

const tableSize = 1024, mask = tableSize-1;
const sine = Float64Array.from({length:tableSize},(_,i)=>Math.sin(tau*i/tableSize));
function partials(voice, f, random) {
    const body = new Float64Array(tableSize+1);
    const sheen = new Float64Array(tableSize+1);
    const colour = .958+.084*random();
    let power = 0;
    for (let n=1;n<=60 && f*n<13500;n++) {
        const hz=n*f*colour;
        const peak=(centre,width)=>Math.exp(-.5*((hz-centre)/width)**2);
        let a;
        switch(voice) {
        case 'bow':
        case 'veil':
            a=(.55+.57*peak(274,61)+.69*peak(505,110)+.71*peak(984,202)
                +.27*peak(1580,232)+1.04*peak(2620,450)+.46*peak(4250,530));
            a*=n**(voice==='bow' ? -.99 : -1.28) * Math.exp(-hz/(voice==='bow' ? 5200 : 3200));
            break;
        case 'reed':
            a=(.47+1.36*peak(865,244)+.4*peak(1550,166)+.5*peak(2450,370))
                *n**(-1.1)*Math.exp(-hz/5300);
            break;
        case 'oboe':
            a=(.56+.76*peak(1170,236)+.43*peak(2050,314)+.19*peak(3630,423))
                *n**(-.94)*Math.exp(-hz/5500);
            break;
        case 'flute':
            a=(n===1 ? 1 : n===2 ? .32 : n===3 ? .178 : .52/n)*Math.exp(-hz/1950);
            break;
        case 'bore':
            a=(n%2 ? 1 : .32) * n**(-1.16) * (1+.65*peak(528,160)+.63*peak(1310,272))*Math.exp(-hz/2600);
            break;
        case 'horn':
            a=(.68+.64*peak(475,220)+.45*peak(822,290))*n**(-.88)*Math.exp(-hz/1760);
            break;
        case 'pipe':
            a=([1,.55,.25,.147,.042,.051,.002,.023][n-1] || 0)*Math.exp(-hz/2750);
            break;
        }
        if (a<.0003) continue;
        a*=.82+.36*random();
        power+=a*a;
        const shift=Math.floor(random()*tableSize);
        const bright=limit((n-1)*.33+.2*hz/3500);
        for (let i=0;i<tableSize;i++) {
            const component=a*sine[(i*n+shift)&mask];
            body[i]+=component*(1-bright);
            sheen[i]+=component*bright;
        }
    }
    body[tableSize]=body[0];
    sheen[tableSize]=sheen[0];
    return {body,sheen,normal:1/Math.sqrt(power)};
}

function placement(position, level) {
    const angle=(1+limit(position,-1,1))*Math.PI*.25;
    return [Math.cos(angle)*level, Math.sin(angle)*level];
}

function ensemble(event, random, left, right) {
    const {voice,midi,start,end,level,shape}=event;
    const [count,centre,spread,volume,attack,release,tuning,vib,noise]=orchestra[voice];
    const hz=equal(midi), seconds=end-start;
    const string=voice==='bow'||voice==='veil';
    const gain=level*volume/Math.sqrt(count) * limit((500/hz)**.39,.37,1.21);
    const base=centre+(string ? limit((60-midi)/76,-.25,.25) : 0);
    for (let seat=0;seat<count;seat++) {
        const position=(count>1 ? spread*(2*seat/(count-1)-1) : 0) + base + .07*(random()-.5);
        const [l,r]=placement(position*limit(hz/180,.17,1),gain*(.87+.26*random()));
        const {body,sheen,normal}=partials(voice,hz,random);
        const delay=Math.min(.048,.09*seconds)*(random()-.48);
        const begin=sample(start+delay);
        const a=Math.min(.37*seconds,attack)*(.8+.4*random())*(shape==='accent' ? .69 : 1);
        const tail=Math.min(release,seconds*.28)*(.74+.58*random());
        const n=sample(seconds+tail);
        assert(begin>=0 && begin+n<=left.length, 'Incomplete note');
        const tune=(2*random()-1)*tuning;
        const speed=4.6+1.17*random(), depth=vib*(.69+.51*random());
        const oscillation=random()*tau, breath=random()*tau;
        const climb=voice==='flute' ? -6 : voice==='horn' ? -14 : -9;
        const pressure=limit(.35+.59*level,.45,1.19);
        const change=tableSize*hz/rate;
        const slow=1-Math.exp(-tau*(voice==='flute' ? 820 : 330)/rate);
        const fast=1-Math.exp(-tau*(voice==='flute' ? 4950 : 3190)/rate);
        let phase=random()*tableSize, low=0,high=0;
        // Interpolate all controls between blocks. No discontinuous change
        // of amplitude or oscillator frequency at a voice boundary.
        function controls(t) {
            const on=ease(t/a);
            const arc=Math.sin(Math.PI*limit(t/seconds));
            const vibPhase=oscillation+tau*t*speed+.43*Math.sin(breath+t*4.93);
            const movement=Math.sin(vibPhase)*ease(t/.23);
            const cents=tune+depth*movement+climb*Math.exp(-t*46)
                +.23*depth*Math.sin(t*7.82+breath)+1.8*Math.sin(t*2.21+oscillation);
            const pulse=.93+.034*Math.sin(breath+t*3.7)+.023*Math.sin(t*9.14+oscillation)
                +.03*movement;
            const weight=shape==='fade' ? 1-.79*ease((t/seconds-.14)*1.15)
                : shape==='swell' ? .67+.42*arc
                : shape==='accent' ? 1+.42*Math.exp(-t*6) : .88+.12*arc;
            const env=on*(1-ease((t-seconds+.14*tail)/(1.14*tail)))*pulse*weight;
            const brightness=pressure*(.85+.23*arc+.11*Math.sin(t*2.89+breath)
                +.25*Math.exp(-t*12));
            return [change*2**(cents/1200), env*normal, brightness,
                noise*env*(1+2.8*Math.exp(-t*21))];
        }
        let [step,amp,colour,air]=controls(0);
        for (let i=0;i<n;i+=96) {
            const next=Math.min(i+96,n), width=next-i;
            const [st,am,cl,ar]=controls(next/rate);
            const ds=(st-step)/width, da=(am-amp)/width, dc=(cl-colour)/width, dr=(ar-air)/width;
            for (let j=begin+i;j<begin+next;j++) {
                const pos=phase|0, u=phase-pos;
                const b=body[pos]+(body[pos+1]-body[pos])*u;
                const s=sheen[pos]+(sheen[pos+1]-sheen[pos])*u;
                const rough=random()-.5;
                low+=slow*(rough-low);
                high+=fast*(rough-high);
                const v=amp*(b+colour*s)+(high-low)*air;
                left[j]+=l*v;
                right[j]+=r*v;
                phase+=step;
                if (phase>=tableSize) phase-=tableSize;
                step+=ds; amp+=da; colour+=dc; air+=dr;
            }
        }
    }
}

// Independently decaying stretched partials give Debussy's upper register
// a different attack from the bowed parts. The short high partials decay
// into the longer low ones, as on an instrument with a felt hammer.
function struck(event,random,left,right) {
    const {voice,start,end,midi,level}=event;
    const glass=voice==='glass', hz=equal(midi);
    const pan=limit((midi-62)/62,-.22,.5)+.27*(random()-.5);
    const [l,r]=placement(pan,level*limit((380/hz)**.46,.24,1.3));
    const begin=sample(start+.016*random());
    const sustain=(glass ? 2.25 : 1.2)*limit((430/hz)**.4,.46,1.64);
    const hold=Math.max(.24,end-start);
    const seconds=Math.min(hold+1.6,sustain*5.4,(left.length-begin)/rate);
    const stiffness=glass ? .00064 : .000145;
    for (let h=1;h<=12;h++) {
        const freq=hz*h*Math.sqrt((1+stiffness*h*h)/(1+stiffness));
        if (freq>14100) break;
        const phi=tau*freq/rate;
        const fade=Math.exp(-(1+.44*(h-1))/(sustain*rate));
        const re=Math.cos(phi)*fade, im=Math.sin(phi)*fade;
        const initial=tau*random();
        const coefficient=(h===1 ? 1 : (glass ? .48 : .75)/h)*Math.exp(-freq/6410);
        let x=Math.cos(initial)*coefficient, y=Math.sin(initial)*coefficient;
        const up=1/sample(glass ? .032 : .013);
        const ring=sample(hold), off=1/sample(1.6);
        for (let i=0;i<sample(seconds);i++) {
            const v=y*ease(i*up)*(1-ease((i-ring)*off));
            left[i+begin]+=v*l;
            right[i+begin]+=v*r;
            const z=x*re-y*im;
            y=x*im+y*re;
            x=z;
        }
    }
}

// Independent early reflections, then eight recirculating paths. A
// Householder reflection preserves energy before absorption in the walls.
// Short all-pass cascades diffuse the input before the long paths.
function hall(left,right,decay,wet) {
    const n=left.length;
    function scatter(input, delays) {
        const result=new Float32Array(input);
        for(const lag of delays) {
            const history=new Float32Array(lag);
            let head=0;
            for(let i=0;i<n;i++) {
                const v=result[i], w=history[head];
                result[i]=w-.59*v;
                history[head]=v+.59*result[i];
                if(++head===lag) head=0;
            }
        }
        return result;
    }
    const l=scatter(left,[293,487,797,1091]);
    const r=scatter(right,[349,601,719,953]);
    const sizes=[1559,1913,2221,2713,3083,3461,3727,4253];
    const circles=sizes.map(k=>new Float64Array(k));
    const gains=sizes.map(k=>10**(-3*k/(rate*decay)));
    const indices=new Int32Array(8), arrival=new Float64Array(8);
    const lOut=new Float32Array(n), rOut=new Float32Array(n);
    const rolloff=1-Math.exp(-tau*5500/rate);
    let mid=0, side=0;
    for(let i=0;i<n;i++) {
        let sum=0;
        for(let j=0;j<8;j++) {
            arrival[j]+=rolloff*(circles[j][indices[j]]-arrival[j]);
            sum+=arrival[j];
        }
        sum*=.25;
        const a=i>=1207 ? l[i-1207] : 0, b=i>=1207 ? r[i-1207] : 0;
        for(let j=0;j<8;j++) {
            const input=(j%2 ? a : b)*(j<4 ? 1 : -1);
            const position=indices[j];
            circles[j][position]=input+(arrival[j]-sum)*gains[j];
            indices[j]=position+1===sizes[j] ? 0 : position+1;
        }
        const lateL=arrival[0]+arrival[1]-arrival[2]-arrival[3]+arrival[4]-arrival[5]+arrival[6]-arrival[7];
        const lateR=arrival[0]-arrival[1]+arrival[2]-arrival[3]-arrival[4]-arrival[5]+arrival[6]+arrival[7];
        let x=left[i]+wet*(.22*a+.157*lateL), y=right[i]+wet*(.22*b+.157*lateR);
        if(i>3200) {
            x+=wet*(.19*right[i-847]+.13*left[i-1499]-.095*right[i-2621]+.087*r[i-3191]);
            y+=wet*(.18*left[i-1009]+.14*right[i-1741]-.093*left[i-2411]+.083*l[i-3109]);
        }
        mid+=.0025*((x+y)*.5-mid);
        side+=.0148*((x-y)*.5-side);
        const scale=ease(i/sample(.035))*ease((n-1-i)/sample(.96));
        lOut[i]=(x-mid-.74*side)*scale;
        rOut[i]=(y-mid+.74*side)*scale;
    }
    return [lOut,rOut];
}

function biquad(b0,b1,b2,a1,a2) {
    let z0=0,z1=0;
    return x=>{
        const y=b0*x+z0;
        z0=b1*x-a1*y+z1;
        z1=b2*x-a2*y;
        return y;
    };
}

// 48 kHz stereo BS.1770 K-weighting. 400 ms blocks overlap by 75%.
// The peak readout is a sample peak.
function meter(left,right) {
    function weighting() {
        const shelf=biquad(1.53512485958697,-2.69169618940638,1.19839281085285,-1.69065929318241,.73248077421585);
        const hp=biquad(1,-2,1,-1.99004745483398,.99007225036621);
        return value=>hp(shelf(value));
    }
    const L=weighting(), R=weighting();
    let peak=0, total=0, balance=0, mono=0, energy=0, leap=0;
    const bins=[];
    for(let i=0;i<left.length;i++) {
        const l=left[i],r=right[i];
        total+=l*l+r*r;
        balance+=l*l-r*r;
        mono+=(l+r)*(l+r)/2;
        peak=Math.max(peak,Math.abs(l),Math.abs(r));
        if(i) leap=Math.max(leap,Math.abs(l-left[i-1]),Math.abs(r-right[i-1]));
        energy+=L(l)**2+R(r)**2;
        if(i%4800===4799) {
            bins.push(energy/4800);
            energy=0;
        }
    }
    const average=values=>values.reduce((a,b)=>a+b,0)/values.length;
    const LU=value=>db(value)-.691;
    const absolute=bins.slice(3).map((_,i)=>average(bins.slice(i,i+4))).filter(x=>LU(x)>-70);
    const cutoff=average(absolute)*.1;
    const loudness=LU(average(absolute.filter(x=>x>cutoff)));
    const windows=bins.slice(29).map((_,i)=>LU(average(bins.slice(i,i+30)))).sort((a,b)=>a-b);
    assert(Math.abs(balance)<total*.24 && mono<total*.97,'Check the stereo field');
    return {loudness, peak:db(peak*peak), mono:db(mono/total), step:db(leap*leap),
        quiet3s:windows[Math.floor(.10*windows.length)], hot3s:windows.at(-1)};
}

function render(score) {
    const {name,seed,seconds,parts}=score;
    const [loudness,decay,amount]={
        Deep:[-26.7,4.7,1.02], Dawn:[-25.8,2.61,.71],
        Distance:[-26,3.36,.77], Rise:[-23.35,3.84,.83]
    }[name];
    const frames=sample(seconds), random=series(seed);
    const dryL=new Float64Array(frames),dryR=new Float64Array(frames);
    for(const note of parts) {
        if (note.voice==='glass'||note.voice==='felt') struck(note,random,dryL,dryR);
        else ensemble(note,random,dryL,dryR);
    }
    const [left,right]=hall(dryL,dryR,decay,amount);
    const before=meter(left,right);
    const gain=decibels(Math.min(loudness-before.loudness,-7-before.peak));
    const wav=Buffer.alloc(44+4*frames);
    wav.write('RIFF',0);
    wav.writeUInt32LE(36+4*frames,4);
    wav.write('WAVEfmt ',8);
    wav.writeUInt32LE(16,16);
    wav.writeUInt16LE(1,20);
    wav.writeUInt16LE(2,22);
    wav.writeUInt32LE(rate,24);
    wav.writeUInt32LE(rate*4,28);
    wav.writeUInt16LE(4,32);
    wav.writeUInt16LE(16,34);
    wav.write('data',36);
    wav.writeUInt32LE(4*frames,40);
    for(let i=0;i<frames;i++) {
        for(const channel of [left,right]) {
            const value=channel[i]*gain;
            const dither=(random()-random())*ease(i/320)*ease((frames-1-i)/4800);
            const integer=Math.round(value*32768+dither);
            assert(Math.abs(integer)<32768);
            wav.writeInt16LE(integer,44+4*i+(channel===right ? 2 : 0));
            channel[i]=integer/32768;
        }
    }
    const readings=meter(left,right);
    assert.equal(wav.readUInt32LE(44),0);
    assert.equal(wav.readUInt32LE(wav.length-4),0);
    assert(readings.peak<=-6.99 && readings.step < -18 && readings.mono > -3);
    assert(Math.abs(readings.loudness-loudness)<1 && readings.hot3s-readings.quiet3s>3);
    const file=path.join(__dirname,'S_'+name+'.wav');
    const digest=crypto.createHash('sha256').update(wav).digest('hex');
    console.log(name, frames, Object.fromEntries(Object.entries(readings).map(([k,v])=>[k,v.toFixed(2)])),digest);
    if(process.argv.includes('--check')) assert(fs.readFileSync(file).equals(wav),'Master differs: '+name);
    else fs.writeFileSync(file,wav);
}

assert(process.argv.length===2 || (process.argv.length===3 && process.argv[2]==='--check'),
    'Usage: node render-score.cjs [--check]');
for(const make of scores) render(make());
