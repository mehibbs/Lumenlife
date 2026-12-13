# The First Tide · Audio masters

The opening uses Lumenlife 3.0’s existing electronic performances of public-domain editions and its original unpitched cloud, pressure and bubble effects. The stereo PCM masters run at 48 kHz with 16-bit samples.

| File | Duration | Frames | Peak |
| --- | ---: | ---: | ---: |
| S_FirstTide.wav | 180 s | 8,640,000 | −9.63 dBFS |
| S_Sea.wav | 24 s | 1,152,000 | −29.96 dBFS |

## Cues and editions

- **0.035 s** · Erik Satie, [Gymnopédie No. 1](https://commons.wikimedia.org/wiki/File:IMSLP03213-Satie-GymnopediesOrEd.pdf), 1888, bars 1–16. The original pressure and foam layer follows the descent through clouds and water, with arrivals at 4.82, 7.23, 9.52 and 18.93 seconds.
- **24.000 s** · The effects layer closes. The same Satie performance carries into live observation, retaining its reverb and note tails.
- **76.244 s** · J. S. Bach, [Prelude in C major, BWV 846](https://vmirror.imslp.org/files/imglnks/usimg/9/96/IMSLP02206-BWV0846.pdf), Kroll’s 1866 engraving, page 3, bars 1–19.
- **152.164 s** · Ludwig van Beethoven, [Piano Sonata No. 14, Op. 27 No. 2](https://commons.wikimedia.org/wiki/File:Sonata_quasi_una_fantasia.pdf), Cappi’s 1802 edition, first movement, opening excerpt. The master fades from 173.50 to 179.96 seconds.

The live continuation here is a fixed rendering of 3.0’s quiet-world playlist. Gameplay speed and world events do not retime its individual notes. The Debussy crossing remains a separate cue. The optional underwater bed is a low-pass version of the existing unpitched water and wind loop, with one complete pass to initialise the filter for a continuous seam.

## Reproduction and checks

Run `node render-first-tide.cjs <path-to-3.0-src>` with Node.js, Playwright and Chrome. The script uses the original `random.js`, `repertoire.js`, `music.js` and local `S_Water.wav`. An offline audio clock drives the existing scheduler every 450 ms. No browser, music service or additional instrument library is required to play the packaged game.

The title segment measures −21.6 LUFS integrated with a 9.0 LU loudness range and −9.6 dB true peak. Its timing matches the 3.0 reference reel with a best offset of zero samples in each four-second window over the first 24 seconds. The loop’s seam differs by one PCM step on the left and five on the right.
