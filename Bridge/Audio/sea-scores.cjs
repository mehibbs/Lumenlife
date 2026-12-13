// The Sounding Sea. Reductions and instrumentation of the historical
// engravings identified in Score.md. Scientific pitch, concert pitch.
// Beat positions within each measure start at zero. No part is improvised.
'use strict';

const assert = require('node:assert/strict');

function key(written) {
    const [, letter, alteration, octave] = /^([A-G])(bb|b|#)?([0-8])$/.exec(written);
    return 12 * (1 + Number(octave)) + {C:0, D:2, E:4, F:5, G:7, A:9, B:11}[letter]
        + ({bb:-2, b:-1, '#':1}[alteration] || 0);
}

// Tempo follows a set of measured arrivals, independent of game time.
// Durations are in quarter notes in Debussy and Dvořák, eighths in Grieg.
function score(name, seconds, seed, beats, first, times) {
    const parts = [];
    const clock = position => {
        const i = Math.floor(position / beats);
        const u = position / beats - i;
        assert(i >= 0 && (i < times.length - 1 || (i === times.length - 1 && u === 0)), name + ' clock');
        return !u ? times[i] : times[i] + (times[i+1] - times[i]) * u;
    };
    const play = (voice, bar, at, length, pitches, level, shape = 'line') => {
        const beat = beats * (bar - first) + at;
        const start = clock(beat), end = clock(beat + length);
        assert(start >= 0 && end > start && end < seconds && level > 0, name + ' ' + voice);
        for (const pitch of pitches.split(' ')) {
            const midi = key(pitch);
            assert(midi >= 21 && midi <= 100, pitch);
            parts.push({start, end, voice, midi, level, shape});
        }
    };
    function line(voice, bar, text, lengths, levels, at = 0) {
        const notes = text.split(' ');
        assert.equal(notes.length, lengths.length);
        assert.equal(notes.length, levels.length);
        notes.forEach((note, i) => {
            if (note !== '-') play(voice, bar, at, lengths[i], note, levels[i]);
            at += lengths[i];
        });
    }
    return {name, seconds, seed, parts, play, line};
}

// Debussy, La cathédrale engloutie. Durand, D. & F. 7687, p. 38.
// The first 15 bars. A submerged low pedal and a very distant high one.
// Partials in the high pedal ring away while the close voices move.
function deep() {
    const s = score('Deep', 72, 2711, 6, 1,
        [.09,4.59,9.47,13.92,18.81,23.08,27.90,32.15,36.43,40.71,44.84,48.98,53.25,58.32,62.77,67.86]);
    const p = s.play;
    const tower = ['D4 G4 D5','E4 A4 E5','B4 E5 B5','D5 G5 D6','E5 A5 E6','B5 E6 B6'];
    const feet = ['D3 G3','E3 A3','B3 E4','D4 G4','E4 A4'];
    function figure(bar, at, step, length, amplitude) {
        const top = tower[step].split(' ');
        p('felt',bar,at,length,tower[step],amplitude * .65);
        p('veil',bar,at,length,top[0] + ' ' + top[1],amplitude * .64);
        p('glass',bar,at,length,top[2],amplitude * .44);
    }
    function pedal(bar, pitches, high, duration, amplitude) {
        p('pipe',bar,0,duration,pitches,amplitude);
        p('bow',bar,0,duration,pitches.split(' ').slice(1).join(' '),amplitude * .53,'swell');
        p('felt',bar,0,duration,pitches,amplitude * .87);
        if (high) p('glass',bar,0,5.9,high,amplitude * .45);
    }
    for (const [bar, low, answer, root, intensity] of [
        [1,'G1 D2 G2','D2','G1',.78], [3,'F1 C2 F2','C2','F1',.9], [5,'E1 B1 E2',null,null,1]
    ]) {
        pedal(bar,low,'D6 G6 D7',bar === 5 ? 6 : 12,intensity);
        for (let j = 0; j < 5; j++) {
            const power = intensity * [.84,.91,.95,1,.83][j];
            if (bar !== 5 || j !== 4) {
                const length = j === 4 ? 2.85 : 1;
                figure(bar,j + 1,j,length,power);
                p('bow',bar,j + 1,length,feet[j],.68 * power);
            }
        }
        if (answer) {
            p('felt',bar+1,1,.7,answer,.98);
            p('felt',bar+1,2,1.7,root,.83);
            p('felt',bar+1,4,1.95,answer,.9);
        }
    }
    // The E octaves persist between the changing, softer parts, mm. 5–13.
    for (const [bar, at, length] of [[5,5,2],[6,1,3],[6,4,4],[7,2,6],[8,2,6],[9,2,6],
                                    [10,2,6],[11,2,6],[12,2,4],[13,0,6]]) {
        p('felt',bar,at,length,'E4 E5 E6',bar === 6 ? .45 : .31);
        p('veil',bar,at,length,'E4 E5',bar === 6 ? .47 : .5,'swell');
    }
    for (const [bar, at, length, chord, gain] of [
        [7,4,4,'C#4 C#5 C#6',.81], [8,2,2,'D#4 D#5 D#6',.89], [8,4,2,'G#4 G#5 F#6',.87],
        [9,2,2,'C#4 C#5 C#6',.79], [9,4,4,'F#3 G#4 G#5',.89],
        [10,2,2,'A#3 A#4 A#5',.83], [10,4,2,'D#4 D#5 D#6',.91],
        [11,0,2,'B3 B4 B5',.98], [11,2,2,'F#3 G#4 G#5',1.07], [11,4,2,'A#3 A#4 A#5',1.21],
        [12,0,2,'D#4 D#5 D#6',1.32], [12,2,2,'C#4 C#5 C#6',1.1], [12,4,2,'D#4 D#5 D#6',.85],
        [13,0,6,'A3 B4 B5',.6]
    ]) {
        const [bass, middle, top] = chord.split(' ');
        p('bow',bar,at,length,bass,gain*.91,'swell');
        p('flute',bar,at,length,middle,.73 * gain);
        p('glass',bar,at,length,top,.48 * gain);
        p('felt',bar,at,length,chord,.26 * gain);
    }
    p('pipe',13,2,2,'E1 E2',.85);
    p('pipe',13,3,3,'B2',.58);
    p('pipe',13,4,2,'D1 D2',.83);
    // Final arch over A, quiet and even. The tied lower chords last two beats.
    for (const bar of [14,15]) pedal(bar,'A2 E3 A3',bar===14 ? 'B5 E6 B6' : null,6,.5);
    for (const [bar, at, length, chord] of [
        [14,1,1,'E4 B4 F5'],[14,2,2,'F4 C5 G5'],[14,4,1,'E4 B4 F5'],[14,5,2,'F4 C5 G5'],
        [15,1,1,'E4 B4 F5'],[15,2,2,'F4 C5 G5'],[15,4,1,'E4 B4 F5'],[15,5,1,'F4 C5 G5']
    ]) p('veil',bar,at,length,chord,.52);
    for (let i = 0; i < 5; i++) figure(14,i+1,i,1,.72);
    for (let i = 0; i < 6; i++) figure(15,i,5-i,1,.72);
    return s;
}

// Debussy, same engraving, p. 39, mm. 22–30. All arrivals in seconds.
// The sff G and the entry of the low C keep the filmed thunder clear.
// The first ff chord blooms into the wide shot at 13.6 s.
function rise() {
    const s = score('Rise', 23.5, 2729, 6, 22,
        [.055,2.19,4.30,6.48,8.48,10.54,12.61,15.10,17.63,20.62]);
    const p = s.play;
    p('pipe',22,0,6,'G1 D2 G2',.7);
    p('glass',22,0,6,'G5 D6 G6',.63);
    p('veil',22,0,6,'G5 D6',.38);
    p('bow',22,2,4,'C4 D4 C5 D5',.4);
    for (const [bar, at, lower, upper] of [
        [22,2,'G3 G4','G4 G5'],[22,4,'A3 A4','A4 A5'],
        [23,0,'D4 F4 G4 A4 C5','D5 G5 C6 D6'],[23,2,'G3 G4',null],
        [23,4,'A3 A4','F5 A5'],[24,0,'D4 F4 G4 A4 C5 D5','D5 F5'],
        [24,2,'G3 G4',null],[24,4,'A3 A4',null],
        [25,0,'D4 F4 G4 A4 C5','D5 A5 D6']
    ]) {
        p('bow',bar,at,2,lower,.63);
        p('felt',bar,at,2,lower,.68);
        if (upper) p('veil',bar,at,2,upper,.44);
    }
    for (const bar of [23,24]) p('veil',bar,2,4,'C4 D4 F4',.48);
    // Octave stream folded down one register for the high strings.
    const stream = [.7,.68,.72,.8,.85,.88,.95,.96,1];
    s.line('glass',23,'D6 C6 B5 A5 B5 A5 G5 F5 E5',Array(9).fill(1),stream,3);
    s.line('veil',23,'D5 C5 B4 A4 B4 A4 G4 F4 E4',Array(9).fill(1),stream.map(v=>.69*v),3);
    for (const bar of [25,26]) {
        p('bow',bar,2,4,'A3 D4 F4',.65);
        p('horn',bar,2,2,'G3 G4',.64);
        p('horn',bar,4,2,'A3 A4',.71);
    }
    for (const bar of [26,27]) p('bow',bar,0,2,'C4 D4 F4 G4 A4 D5',.68);
    const descent = ['D2 D3','C2 C3','B1 B2','A1 A2','B1 B2','A1 A2','G1 G2','F1 F2','E1 E2',
                     'D1 D2','C2 C3','A1 A2','G1 G2','F1 F2','D1 D2'];
    descent.forEach((pair,i) => {
        p('felt',25,3+i,.95,pair,.81);
        p('bow',25,3+i,.92,pair,.68 + i * .025);
    });
    p('pipe',27,4,2,'G2',1.26,'accent');
    p('pipe',28,0,18,'C1 C2',1.66);
    p('bow',28,0,18,'C2',1.2,'swell');
    for (const [bar, at, length, low, high, gain] of [
        [28,2,2,'G2 C3 E3 G3','C4 E4 G4 C5',1.21], [28,4,2,'A2 D3 F3 A3','D4 F4 A4 D5',1.19],
        [29,0,3,'D3 G3 B3 D4','G4 B4 D5 G5',1.3], [29,3,1,'C3 F3 A3 C4','F4 A4 C5 F5',1.15],
        [29,4,1,'B2 E3 G3 B3','E4 G4 B4 E5',1.07], [29,5,1,'A2 D3 F3 A3','D4 F4 A4 D5',1],
        [30,0,2,'A2 D3 F3 A3','D4 F4 A4 D5',.96], [30,2,2,'E2 A2 C3 E3','A3 C4 E4 A4',.86],
        [30,4,2,'B2 E3 G3 B3','E4 G4 B4 E5',.79]
    ]) {
        p('horn',bar,at,length,low,.71 * gain,'accent');
        p('bow',bar,at,length,low,.76 * gain);
        p('bow',bar,at,length,high,.98 * gain);
        p('pipe',bar,at,length,high,.42 * gain);
        p('glass',bar,at,length,high.split(' ').at(-1),gain);
    }
    return s;
}

// Dvořák, Largo, Simrock 10275, paired primo and secondo, pp. 22–25.
// First nineteen measures. The chords use the spellings of the piano
// reduction, including the doubly flattened B in the opening crescendo.
function distance() {
    const s = score('Distance', 90, 9502, 4, 1,
        [.08,4.71,9.37,13.70,18.16,22.46,27.08,31.54,36.14,40.54,
         45.03,49.29,53.72,57.95,62.67,67.19,71.73,76.00,80.52,85.82]);
    const p = s.play;
    for (const [bar,at,bass,harmony,top,level] of [
        [1,0,'E2 B2','E3 G#3 B3','E4',.61], [1,2,'D2 Bb2','D3 F3 Bb3','F4',.66],
        [2,0,'E2 B2','E3 G#3 B3','E4',.68], [2,2,'Db2 Ab2','Db3 F3 Ab3 Db4','Fb4',.72],
        [3,0,'Bbb1 Bbb2','Db3 Fb3 Bbb3 Db4','Gb4',.89], [3,2,'Gb1 Gb2','Gb3 Bbb3 Db4','Ab4',1.21],
        [4,0,'Db1 Db2','F3 Ab3 Db4','Ab4',1.42]
    ]) {
        const length = bar === 4 ? 4 : 2;
        const accent = bar === 4 ? 'fade' : 'line';
        p('pipe',bar,at,length,bass,level * .82,accent);
        p('horn',bar,at,length,harmony,level,accent);
        p('bow',bar,at,length,harmony,level * .47,accent);
        p('bore',bar,at,length,top,level,accent);
    }
    p('horn',3,2,1,'Db3',.78);
    p('horn',3,3,1,'Eb3',.91);
    p('bow',4,1,3,'Db2 Db3',.7,'fade');

    // The taper into bar 7 is intentionally very soft. Keep common tones
    // across the joins so that the first solo has only one attack.
    for (const [bar, at, length, pitches, level] of [
        [5,0,4.5,'Ab3 Db4 F4',.47],[5,0,1,'F3',.52],[5,0,4.5,'Db3',.56],[5,1.5,3,'F3',.45],
        [6,.5,.5,'Ab2 Eb3 Ab3 C4 Eb4',.46],[6,1,3,'Db2 Ab2 Db3 Ab3 Db4 F4',.43],
        [7,0,8,'Db2 Ab2',.46],[7,0,2,'F3 Ab3 Db4',.46],[7,2,2,'Db3 F3 Ab3',.49],
        [8,0,4,'Eb3 Gb3 Ab3 C4',.48],
        [9,0,2,'Db2 Ab2 Ab3',.52],[9,0,4,'F3',.52],[9,0,3,'Db4',.46],[9,2,2,'Gb2 Db3 A3',.55],
        [10,0,1,'Gb2 Db3 Bb3',.51],[10,0,2,'Gb3',.52],[10,1,1,'Ab2 Ab3',.5],
        [10,2,2,'Db2 Ab2 Db3 F3 Ab3',.58],
        [11,0,8,'Gb2 Db3 Db4',.76],[13,0,8,'Gb2 Db3 Db4',.83],
        [15,0,8,'Db2 Ab2 Ab3',.47],[15,0,2,'Db3 Db4',.54],
        [16,0,1,'Gb3',.61],[16,1,.75,'Eb3',.56],[16,1.75,.25,'F3',.62],[16,2,2,'Gb3',.69],
        [17,0,1,'Db2 Db3 F3',.79],[17,0,2,'Ab3',.72],[17,1,1,'C2 C3 Eb3 Eb4',.81],
        [17,2,1,'Bb1 Bb2',.96],[17,2,2,'Db3 F3',.93],[17,2,.75,'Db4',.89],[17,2.75,.25,'Eb4',.94],
        [17,3,1,'Ab1 Ab2 F4 Ab4',1.05],
        [18,0,2,'Ab1 Db3 Gb3',1.1],[18,0,4,'Ab2',.76],[18,0,.75,'Eb4 Gb4 Bb4',.85],
        [18,.75,.25,'Db4',.81],[18,1,.5,'Eb4',.74],[18,1.5,.5,'Bb3 Gb4',.64],
        [18,2,2,'Db2 Db3 F3 Ab3 Db4 F4',.71],
        [19,0,2,'Gb3',.48],[19,0,4,'Db4',.48],[19,0,1.5,'Bb4',.4],[19,1.5,.5,'Eb4',.42],
        [19,2,2,'Db3 Ab3 F4',.45]
    ]) p('veil',bar,at,length,pitches,level);
    // A reed on its own, answered by the two parts a third apart.
    const first = [.75,.25,1,.75,.25,1], echo = [.75,.25,.75,.25,2];
    const dotted = [.75,.25,1,.5,.5,1], straight = [.5,.5,.5,.5,2];
    const contour = [1,.87,1.04,.96,.84,.81];
    const call = 'F4 Ab4 Ab4 F4 Eb4 Db4';
    s.line('reed',7,call,first,contour);
    s.line('reed',8,'Eb4 F4 Ab4 F4 Eb4',echo,[.98,.89,1.05,.84,.8]);
    s.line('reed',9,call,first,contour.map(v=>v*1.07));
    s.line('reed',10,'Eb4 F4 Eb4 Db4 Db4',echo,[.96,.93,.87,.79,.76]);
    p('veil',10,1,.75,'C4',.45);
    for (const bar of [11,13]) {
        const intensity = bar === 11 ? 1 : 1.12;
        s.line('reed',bar,'Gb3 Bb3 Bb3 Ab3 F3 Gb3',[.5,.5,1,.5,.5,1],contour.map(v=>v*intensity*.82));
        s.line('flute',bar,'Bb4 Db5 Db5 C5 Ab4 Bb4',dotted,contour.map(v=>v*intensity*.98));
        s.line('reed',bar+1,'Gb3 Bb3 Ab3 F3 Gb3',straight,[.91,.85,.81,.74,.66]);
        s.line('flute',bar+1,'Bb4 Db5 C5 Ab4 Bb4',straight,[.98,.92,.85,.76,.72]);
        p('bow',bar,0,8,'Gb2 Db3',.57,'swell');
    }
    s.line('reed',15,call,first,contour.map(v=>v*.83));
    s.line('bore',15,'Db3 Ab2 F3 Db3',[.5,.5,.5,.5],[.44,.48,.56,.47],2);
    s.line('reed',16,'Eb4 F4 Ab4 F4 Eb4',echo,[.86,.83,.95,.85,.83]);
    s.line('reed',17,'F4 Ab4 Ab4 Db5 Eb5 F5',first,[.98,.91,1.11,1.18,1.16,1.27]);
    s.line('bow',17,'Db2 C2 Bb1 Ab1',[1,1,1,1],[.71,.82,1.05,1.17]);
    s.line('reed',18,'Eb5 Db5 Eb5 Bb4 Db5',echo,[1.26,1.13,1.04,.96,.84]);
    s.line('reed',19,'Eb5 Db5 Eb5 Bb4 Db5',echo,[.77,.71,.68,.61,.56]);
    return s;
}

// Grieg, Morning Mood, Peters plate 7188, pp. 1–5. Through the first
// strong downbeat at B. The E horn and A clarinet parts are at sounding pitch.
function dawn() {
    const s = score('Dawn', 74, 4601, 6, 1,
        [.085,2.42,4.62,6.96,9.29,11.62,13.76,15.99,18.34,20.59,22.78,25.05,27.36,
         29.67,31.76,33.94,36.22,38.32,40.48,42.48,44.66,46.94,49.05,51.23,53.58,
         55.84,58.00,60.21,62.45,65.23,69.46]);
    const p = s.play;
    const turn = [1,1,1,1,1,1], ripple = [1,1,1,1,.5,.5,.5,.5], end = [1,1,1,2];
    const cell = [.99,.95,.85,.8,.86,.93], wave = [1,.95,.86,.84,.87,.94,.87,.98];
    const rise = [1,.92,1.07,1.16,.95,1.05], fall = [1,.91,.82,.77];
    function tune(voice,bar,notes,lengths,levels,gain=1) {
        s.line(voice,bar,notes,lengths,levels.map(x=>x*gain));
    }
    function grace(voice,bar,at,notes,level) {
        s.line(voice,bar,notes,[.147,.158],[level*.61,level*.76],at-.305);
    }
    // Stagger the entrances. The viola and bassoon take over the last
    // three eighths of each response before the next colour enters.
    tune('flute',1,'B5 G#5 F#5 E5 F#5 G#5',turn,cell);
    tune('flute',2,'B5 G#5 F#5 E5 F#5 G#5 F#5 G#5',ripple,wave);
    grace('flute',2,1,'G#5 A5',.86);
    grace('flute',3,0,'G#5 A5',.9);
    tune('flute',3,'B5 G#5 B5 C#6 G#5 C#6',turn,rise);
    tune('flute',4,'B5 G#5 F#5 E5',end,fall);
    s.line('bow',4,'B3 G#3 F#3',[1,1,1],[.86,.74,.66],3);
    tune('oboe',5,'B4 G#4 F#4 E4 F#4 G#4',turn,cell);
    tune('oboe',6,'B4 G#4 F#4 E4 F#4 G#4 F#4 G#4',ripple,wave);
    tune('oboe',7,'B4 G#4 B4 C#5 G#4 C#5',turn,rise);
    tune('oboe',8,'D#5 B#4 A#4 G#4',[1,1,1,3],fall);
    s.line('bore',8,'D#4 B#3 A#3',[1,1,1],[.84,.72,.61],3);
    tune('flute',9,'D#6 B#5 A#5 G#5 A#5 B#5',turn,cell,.94);
    tune('flute',10,'D#6 B#5 A#5 G#5 A#5 B#5 A#5 B#5',ripple,wave);
    grace('flute',10,1,'B#5 C#6',.84);
    grace('flute',11,0,'B#5 C#6',.9);
    tune('flute',11,'D#6 B#5 D#6 E6 B#5 E6',turn,rise);
    tune('flute',12,'D#6 B#5 A#5 G#5',end,fall);
    s.line('bow',12,'D#4 B#3 A#3',[1,1,1],[.88,.74,.64],3);
    tune('oboe',13,'D#5 B#4 A#4 G#4 A#4 B#4',turn,cell);
    tune('oboe',14,'D#5 B#4 A#4 G#4 A#4 B#4 A#4 B#4',ripple,wave);
    grace('oboe',14,1,'B#4 C#5',.9);
    grace('oboe',15,0,'B#4 C#5',.9);
    tune('oboe',15,'D#5 B#4 D#5 E5 B#4 E5',turn,rise);
    tune('oboe',16,'E5 C#5 B4 A4',[1,1,1,3],fall);
    s.line('bore',16,'E4 C#4 B3',[1,1,1],[.85,.72,.61],3);
    tune('flute',17,'E6 C#6 B5 A5 B5 C#6 B5 C#6',ripple,wave,1.08);
    tune('oboe',18,'E5 C#5 B4 A4 B4 C#5 B4 C#5',ripple,wave,1.07);
    for (const bar of [19,20]) {
        const gain = bar===19 ? 1.08 : 1.24;
        s.line('flute',bar,'E6 C#6 B5',[1,1,1],[gain,gain*.93,gain*.89]);
        s.line('oboe',bar,'E5 C#5 B4',[1,1,1],[gain,gain*.93,gain*.89],3);
    }
    s.line('bore',20,'E4 C#4 B3',[1,1,1],[.87,.84,.79],3);
    // Wind harmony, followed by the thin divisi response in the strings.
    for (const [bar,at,len,pitches,level] of [
        [1,0,6,'E3 B3 E4 G#4',.48],[2,0,6,'E3 B3 E4 G#4',.49],[3,0,3,'E3 B3 E4 G#4',.53],
        [3,3,3,'C#3 C#4 E4 G#4 C#5',.62],[4,0,5,'E3 B3 E4 G#4 B4',.48],
        [9,0,6,'G#3 D#4 G#4 B#4',.52],[10,0,6,'G#3 D#4 G#4 B#4',.51],
        [11,0,3,'G#3 D#4 G#4 B#4',.55],[11,3,3,'E3 E4 G#4 B#4 E5',.6],
        [12,0,5,'G#3 D#4 G#4 B#4 D#5',.5],[17,0,6,'A3 E4 A4 C#5',.64],
        [19,0,3,'A3 E4 A4 C#5 E5',.67],[20,0,3,'A3 F#4 A4 C#5 E5',.68],
        [20,3,3,'A3 F#4 A4 C#5 E5',.74]
    ]) p('bore',bar,at,len,pitches,level);
    const e = 'E2 B2 E3 G#3 B3 E4 G#4', g = 'G#2 D#3 G#3 B#3 D#4 G#4 B#4';
    const b = 'B2 F#3 B3 D4 F#4 B4 D5';
    for (const [bar,at,len,pitches,level] of [
        [5,0,12,e,.48],[7,0,3,e,.49],[7,3,3,'C#2 C#3 E3 G#3 C#4 E4 G#4',.57],
        [8,0,7,g,.52],[13,0,12,g,.48],[15,0,3,g,.49],[15,3,3,'E2 C#3 G#3 C#4 E4 G#4 B#4',.55],
        [16,0,7,b,.58],[18,0,7,b,.62],[19,3,3,b,.65],
        [20,0,3,'B2 A3 B3 D4 F#4 B4 D5',.72],[20,3,3,'B2 A3 B3 D4 F#4 B4 D5',.83]
    ]) p('veil',bar,at,len,pitches,level);
    // Letter A. Four string groups play in octaves, then the sequence
    // climbs towards the held, bright dominant at B.
    const octaves = (bar, pitches, lengths, levels, gain) => {
        for (const [from,volume] of [[5,1],[4,.89],[3,.72]]) {
            const notes = pitches.replace(/[56]/g,n=>String(+n - 5 + from));
            tune('bow',bar,notes,lengths,levels,gain * volume);
        }
    };
    octaves(21,'B5 G#5 F#5 E5 F#5 G#5',turn,cell,.99);
    octaves(22,'B5 G#5 F#5 E5 F#5 G#5 F#5 G#5',ripple,wave,1);
    octaves(23,'B5 G#5 B5 C#6 G#5 C#6',turn,rise,1.08);
    octaves(24,'C#6 A5 G#5 F#5',[1,1,1,1],fall,1.1);
    octaves(25,'C#6 A5 G#5 F#5 G#5 A5',turn,cell,1.1);
    octaves(26,'C#6 A5 G#5 F#5 G#5 A5 G#5 A5',ripple,wave,1.16);
    octaves(27,'C#6 A5 C#6 D#6 A5 D#6',turn,rise,1.22);
    octaves(28,'D#6 B5 D#6 E6 B5 E6',turn,rise,1.29);
    octaves(29,'E6 C#6 E6 F#6 C#6 F#6',turn,rise,1.37);
    for (const [bar,at,graces] of [[22,1,'G#5 A5'],[23,0,'G#5 A5'],[26,1,'A5 B5'],
                                     [27,0,'A5 B5'],[28,0,'B5 C#6'],[29,0,'C#6 D#6']]) {
        grace('bow',bar,at,graces,.86);
    }
    for (const [bar,at,len,bass,chord,level] of [
        [21,0,6,'E1 E2','E3 B3 E4 G#4 B4 E5 G#5 B5',.6],
        [22,0,6,'E1 E2','E3 B3 E4 G#4 B4 E5 G#5 B5',.63],
        [23,0,3,'E1 E2','E3 B3 E4 G#4 B4 E5 G#5 B5',.67],
        [23,3,3,'E1 E2','E3 B3 E4 G#4 C#5 E5 G#5 C#6',.72],
        [24,0,4,'F#1 F#2','F#3 C#4 F#4 A4 C#5 E5 A5 C#6',.7],
        [25,0,6,'F#1 F#2','F#3 C#4 F#4 A4 C#5 E5 A5 C#6',.72],
        [26,0,6,'F#1 F#2','F#3 C#4 F#4 A4 C#5 E5 A5 C#6',.75],
        [27,0,3,'F#1 F#2','F#3 C#4 F#4 A4 C#5 E5 A5 C#6',.84],
        [27,3,3,'F#1 F#2','F#3 C#4 F#4 A4 D#5 F#5 A5 D#6',.91],
        [28,0,3,'G#1 G#2','G#3 D#4 G#4 B4 D#5 F#5 B5 D#6',.91],
        [28,3,3,'G#1 G#2','G#3 D#4 G#4 B4 E5 G#5 B5 E6',.95],
        [29,0,3,'A1 A2','A3 E4 A4 C#5 E5 G#5 C#6 E6',1],
        [29,3,3,'A1 A2','A3 E4 A4 C#5 F#5 A5 C#6 F#6',1.13],
        [30,0,6,'G#1 G#2','G#3 D#4 G#4 B#4 D#5 G#5 B#5 G#6',1.31]
    ]) {
        const shape = bar === 30 ? 'fade' : 'line';
        p('pipe',bar,at,len,bass,level*1.3,shape);
        p('horn',bar,at,len,chord.split(' ').slice(0,4).join(' '),level,shape);
        p('bore',bar,at,len,chord.split(' ').slice(4).join(' '),level*.67,shape);
    }
    s.line('bore',24,'B3 A3 G#3',[1,1,1],[.81,.89,.96],3);
    s.line('bow',24,'C#3 A2 G#2',[1,1,1],[.92,.98,1],3);
    p('bow',30,0,6,'G#3 D#4 G#4 B#4 D#5 G#5 B#5 G#6',1.14,'fade');
    return s;
}

module.exports = [deep, dawn, distance, rise];
