# Production tools

[Audio](Audio/README.md) holds the source recordings, offline renderers and credits for the sounds used in the game. The WAV files stay here so you can inspect them separately from the Unreal project assets.

To trace one effect, look up `S_Feed1` in the [sample counts](Audio/LifeSounds.json). The [Unreal sound importer](../Content/Python/BuildLumeSound.py) reads the listed masters and creates missing SoundWave assets under `Content/Lumen`.

For the commands and the steps to protect existing edits, see [Rebuild the audio](../Notes/Build.md#rebuild-the-audio).
