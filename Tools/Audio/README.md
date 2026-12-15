# Lumenlife audio

[Wild repertoire](Score.md) · [Wildlife and water](LifeSounds.md) · [The First Tide](FirstTide.md) · [The first shared shelter](Weave.md) · [Player controls](../../Notes/Guide.md#audio)

## From master to game

Trace the rain layer from `S_Rain.wav` to the [Unreal importer](../../Content/Python/BuildLumeSound.py). It checks the channel count, sample rate, bit depth and length before importing a missing sound into `/Game/Lumen`. Existing sound assets keep their edits.

The [audio build instructions](../../Notes/Build.md#rebuild-the-audio) explain how to check the masters and refresh an asset. The crossing credits and recording details follow.

## Landfall audio

The source for the crossing is **Claude Debussy, Clair de lune**, from *Suite bergamasque*, Fromont, Paris, 1905, pages 16–17. This cue uses the opening part of Lumenlife 3.0’s electronic adaptation of bars 37–46. The public-domain piano engraving is [preserved by the Bibliothèque nationale de France](https://commons.wikimedia.org/wiki/File%3ASuite_bergamasque%2C_Claude_Debussy_-_n%C2%B0_1._Pr%C3%A9lude_%3B_n%C2%B0_2._Menuet_%3B_n%C2%B0_3._Clair_de_lune_%3B_n%C2%B0_4._Passepied_-_btv1b100770024_%2815_of_27%29.jpg). Lumenlife uses its own Web Audio instruments and no third-party recording.

The cue reuses the existing in-game performance in isolation. Its 3.0 piano arrangement, instrumentation, and triggering stay intact. The prior scene's music does not carry in. The wet press was cued at 6.90 seconds, to match the observed support event in Hal’s 3.0 film. This baked effect is specific to Opal Deep, seed 306. The wide-shot crest follows at 13.6 seconds. When the film ends at 21.6 seconds, the final 1.9 seconds fade out as the observer returns to the live world. Skipping the film should fade out the cue promptly.

The exported masters are stereo 48 kHz 16-bit PCM. The 4.1 weather layer, S_Rain.wav, contains only unpitched wind, rain and thunder. Run `node render-rain.cjs` to reproduce it. It starts with the crossing, leaves space around 6.9 s, introduces thunder at 11.45 s and is silent after 17 s. The game plays the effect at unity gain unless muted or in clear weather.

| Master | Duration | Peak | Description |
| --- | ---: | ---: | --- |
| S_Crossing.wav | 23.5 seconds | −10.21 dBFS | One-shot music, air and shore effects |
| S_Water.wav | 24 seconds | −26.46 dBFS | Looping water and wind from filtered stereo noise only |

Run `Content/Python/BuildLumeSound.py` from Unreal’s Python commandlet. It imports the included masters as SoundWave assets under `/Game/Lumen`. The Python script sets the water wave to loop during direct playback. The shipped game does not need Python or a browser. The optional regeneration tool `node render.cjs <path-to-3.0-src>` uses Node, Playwright, and Chrome. It reads `random.js`, `repertoire.js` and `music.js` from Lumenlife 3.0 source. The masters are included, so this step is optional.
