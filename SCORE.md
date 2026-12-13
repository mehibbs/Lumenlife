# Lumenlife · Listening guide

The music is performed locally by Web Audio. Each mood uses an electronic orchestration of a historical public-domain score. The app uses no third-party recordings, playback services or generated compositions.

Open the waveform button to adjust volume or choose an individual piece. **Follow the world** is the default. **M** toggles all sound. Your listening preferences are kept locally.

## First steps and voices

A small wet press comes from the first supporting foot in the Landfall close-up. Its stereo position follows the point of contact. The splash at the waterline and the footfall are distinct events. You still hear both when you have chosen a particular piece of music.

The optional **Lume voices** control adds short wordless calls. The separate slider adjusts them relative to the overall mix. At ¼× or 1× a visible, rising light signal can prompt a call. A nearby second onset can also be heard. Most signals stay silent so that long sessions have space. Rapid playback, films and the roaming camera suspend the calls.

A Lume’s body size and inherited signal traits shape the sound. A small ripple beside the speaker follows its vocal envelope. The underlying neural controller still receives light signals. The observer’s voice setting does not affect learning or energy use.

## Scores

| Setting | Score and source | What changes |
| --- | --- | --- |
| Stillness | Erik Satie, [Gymnopédie No. 1](https://commons.wikimedia.org/wiki/File:IMSLP03213-Satie-GymnopediesOrEd.pdf), opening 16 bars, 1888 | The first release's soft sustained bass and glass-like stereo chords remain. A larger opening orchestration doubles existing pitches in low octaves. |
| Growth | J. S. Bach, [Prelude in C major, BWV 846](https://imslp.org/wiki/Prelude_and_Fugue_in_C_major,_BWV_846_(Bach,_Johann_Sebastian)), bars 1–19, [Kroll's 1866 engraving, p. 3](https://vmirror.imslp.org/files/imglnks/usimg/9/96/IMSLP02206-BWV0846.pdf) | Plucked, moving upper voices rise above a warm sustained lower register during a birth or cooperation surge. |
| Peril | Ludwig van Beethoven, [Piano Sonata No. 14, Op. 27 No. 2](https://commons.wikimedia.org/wiki/File:Sonata_quasi_una_fantasia.pdf), first movement, bars 1–9, Cappi's 1802 edition | Low octaves and slow triplets colour a sudden decline or population crisis. |
| Landfall | Claude Debussy, [Clair de lune](https://imslp.org/wiki/Clair_de_lune_-_piano_(Debussy,_Claude)), bars 37–46 from [Fromont's 1905 engraving, pp. 16–17](https://commons.wikimedia.org/wiki/File%3ASuite_bergamasque%2C_Claude_Debussy_-_n%C2%B0_1._Pr%C3%A9lude_%3B_n%C2%B0_2._Menuet_%3B_n%C2%B0_3._Clair_de_lune_%3B_n%C2%B0_4._Passepied_-_btv1b100770024_%2815_of_27%29.jpg) | The En animant ascent broadens into a crest around 13.6 seconds after the crossing and settles into the Calmato passage around 21.4 seconds. |

## The first twenty-four seconds

At sunrise, the bass in the second bar takes on a brighter edge. As the camera crosses the water at 7.23 seconds, a stereo wash closes around the listener. The upper frequencies recede behind a few small bursts of foam. The sound opens back out as the first Lume appears. During the title, the same held chord takes on a bowed colour. The score continues directly into the living world.

Skipping the sequence restores the full frequency range and fades out the film effects. If the browser waits for permission to play sound, the first interaction joins the performance at the current point in the scene.

## Listening over time

The automatic director watches population, births, deaths and encounters over 14 seconds of real time. It gives each main passage time to develop before reacting. Otherwise, a change every few births would interrupt the music at high simulation speeds. When a passage finishes, the director chooses another setting. The landfall passage is reserved for the crossing or an explicit selection.

Rewinding or speeding up the simulation does not change musical pitch or tempo. The audio system reads world statistics without consuming random numbers or affecting creatures. The opening follows its own score, then honours any manual listening selection. Each selection repeats until you switch to another setting or restore automatic playback.

The adaptations adjust tempo, register, instrumentation, expression and note releases. The opening and landfall scenes add filtered unpitched noise to convey air and water pressure. The source notes are in `src/repertoire.js`, and `src/music.js` performs them. The optional `node sound-review/check.cjs` diagnostic renders all four scores into a silent offline audio context and checks the director's responses.
