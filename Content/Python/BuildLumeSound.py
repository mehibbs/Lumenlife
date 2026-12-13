"""Import the locally rendered Landfall cue and unpitched surf into Unreal.

Run in UnrealEditor-Cmd with -run=pythonscript -script=<this file>.
The .wav masters are outside Content. Only the cooked SoundWaves ship.
"""
import os
import wave
import unreal as ue

DEST = "/Game/Lumen"
SOURCE = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Bridge", "Audio")
LIB = ue.EditorAssetLibrary


def import_wave(name, loop, frames):
    filepath = os.path.abspath(os.path.join(SOURCE, name + ".wav"))
    with wave.open(filepath, "rb") as stream:
        if (stream.getnchannels(), stream.getsampwidth(), stream.getframerate(), stream.getnframes()) != (2, 2, 48000, frames):
            raise RuntimeError("Unexpected master format in " + filepath)

    asset_path = DEST + "/" + name
    if not LIB.does_asset_exist(asset_path):
        task = ue.AssetImportTask()
        for field, value in dict(filename=filepath, destination_path=DEST,
                                 automated=True, replace_existing=False, save=False).items():
            task.set_editor_property(field, value)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        # Wait on the import for engine builds that dispatch asynchronously.
        if hasattr(task, "get_objects"):
            task.get_objects()

    sound = LIB.load_asset(asset_path)
    if not isinstance(sound, ue.SoundWave):
        raise RuntimeError("Expected native SoundWave at " + asset_path)
    sound.set_editor_property("looping", loop)
    sound.set_editor_property("compression_quality", 90)
    if hasattr(ue, "SoundWaveLoadingBehavior") and hasattr(ue.SoundWaveLoadingBehavior, "FORCE_INLINE"):
        sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
    if not LIB.save_loaded_asset(sound, False):
        raise RuntimeError("Could not save " + asset_path)
    ue.log("Sound ready " + asset_path + "  Looping=" + str(loop))


def build():
    if not LIB.does_directory_exist(DEST):
        LIB.make_directory(DEST)
    import_wave("S_Crossing", False, 1128000)
    import_wave("S_Rain", False, 1128000)
    import_wave("S_Water", True, 1152000)
    import_wave("S_Sea", True, 1152000)
    import_wave("S_FirstTide", False, 8640000)
    import_wave("S_Weave", False, 1152000)
    ue.log("LUMEN_SOUND_OK")


if __name__ == "__main__":
    build()
