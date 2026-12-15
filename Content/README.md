# Unreal assets

Unreal exposes the assets in `Content/Lumen` as `/Game/Lumen`. The Python scripts in this folder run inside the editor to prepare materials and sounds.

Follow the rain effect from its [source master](../Tools/Audio/S_Rain.wav) through [BuildLumeSound.py](Python/BuildLumeSound.py). The importer checks the recording and creates `Lumen/S_Rain.uasset` if it is missing. The [packaging settings](../Config/DefaultGame.ini) include the whole Lumen asset directory in the cooked game.

See [Rebuild the audio](../Notes/Build.md#rebuild-the-audio) before replacing an existing asset.
