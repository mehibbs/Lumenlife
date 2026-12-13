# Music of the wild sea

The four stereo masters are electronic performances of three public-domain scores. They use local synthesis with no sampled instruments or external recordings. The notation in [sea-scores.cjs](sea-scores.cjs) is a set of playable reductions, with the historical notes and harmonies redistributed over an electronic ensemble. The performance times, dynamics, articulations and instrumental colours are specific to Lumenlife.

## Editions and adaptations

**Deep and Rise.** Claude Debussy, *La cathédrale engloutie*, No. X of *Préludes*, Book I. Paris, Durand et Cie., 1910, plate D. & F. 7687. [First edition, scan 521885, printed pages 38–39](https://s9.imslp.org/files/imglnks/usimg/0/0c/IMSLP521885-PMLP2394-Debussy_Claude-Pr%C3%A9ludes_1er_Livre_Durand_7687_scan.pdf#page=42).

- **Deep** takes bars 1–15, from the opening pedals through the quiet rising and falling arch. The high pedal rings away. The middle register carries the changing voices against the repeating E octaves. Bowed, flute and struck colours share the line. Sustained notes, repeated attacks and ties are simplified for the longer electronic releases.
- **Rise** takes bars 22–30 for the wild crossing. The descending high octaves sound one octave lower. A shortened ascent leads to the low C at 12.61 seconds, doubled at the octave. The first full chord starts at 13.44 seconds to bloom at the wide view. The last chord releases at 20.62 seconds. Neither rain nor a footstep is part of this performance.

**Dawn.** Edvard Grieg, *Morning Mood*, *Peer Gynt* Suite No. 1, Op. 46. Leipzig, Edition Peters, 1888, plate 7188. [Orchestral engraving, scan 521719, pages 1–5](https://s9.imslp.org/files/imglnks/usimg/a/a0/IMSLP521719-PMLP2533-Grieg_-_Peer_Gynt_Suite_No.1-1,_Op.46-1_%28Full_Score%29_%28etc%29.pdf#page=1). The scan reproduces the Peters engraving. The flute and oboe trade the theme before the string entrance at A. The performance takes bars 1–29 and holds the first harmony at B, bar 30. It omits the running figures after that attack, percussion and some doublings and ornaments. Wind and horn harmonies are condensed at concert pitch. The string line is spread across three octaves.

**Distance.** Antonín Dvořák, *From the New World*, Symphony No. 9, Op. 95, II, Largo. Berlin, N. Simrock, 1894, plate 10275. [Composer’s four-hand reduction, scan 03494, pages 22–25](https://s9.imslp.org/files/imglnks/usimg/3/3f/IMSLP03494-Dvorak_-_Symphony_No._9_Op.95_%284-hands%29.pdf#page=22). The title page uses the older numbering. Bars 1–19 pair the two players on facing pages. Horns present the opening chords, a reed takes the solo and a brighter voice joins the reply. The arrangement keeps the printed key, uses a bowed swell for the tremolo, merges shared pitches and simplifies repeated attacks and ties.

## Reproducing the performances

From the project root run `node Bridge/Audio/render-score.cjs --check` to render in memory and compare all four WAVs byte for byte with the included masters. Omit `--check` to replace the four source WAVs. No installation beyond Node.js is required. The comparison was tested with Node.js 24.24.0 on Windows x64. A change of numerical runtime can affect the last bit of PCM conversion. The packaged game uses the imported SoundWaves.

The [renderer](render-score.cjs) assigns each player a seat, spectral envelope and small independent changes in tuning and vibrato. Struck sounds have partials with separate decays. Early reflections feed into a stereo field with eight recirculating paths. Each cue has its own fixed random seed. The game clock and simulation supply no random numbers to these files.

| Master | Seconds | Stereo frames | LUFS | Sample peak dBFS | Mono change dB |
| --- | ---: | ---: | ---: | ---: | ---: |
| S_Deep.wav | 72 | 3,456,000 | −26.69 | −12.71 | −0.88 |
| S_Dawn.wav | 74 | 3,552,000 | −25.80 | −9.73 | −0.94 |
| S_Distance.wav | 90 | 4,320,000 | −26.00 | −10.90 | −1.01 |
| S_Rise.wav | 23.5 | 1,128,000 | −23.35 | −8.36 | −0.91 |

The masters use 48 kHz, 16-bit PCM. Integrated loudness uses K-weighted 400 ms blocks with 100 ms hops and absolute and relative gates. Mono change compares the power of the average of both channels with the average of their individual powers. All measurements precede game mixing.

See [First Tide](FirstTide.md), [Landfall](README.md) and [the first shared shelter](Weave.md) for the earlier performances.
