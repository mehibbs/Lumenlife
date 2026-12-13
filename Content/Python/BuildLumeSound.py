"""Import the local film, wild music and habitat recordings into Unreal.

Run in UnrealEditor-Cmd with -run=pythonscript -script=<this file>.
The .wav masters are outside Content. Only the cooked SoundWaves ship.
"""
import json
import os
import wave
import unreal as ue

DEST = "/Game/Lumen"
SOURCE = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Bridge", "Audio")
LIB = ue.EditorAssetLibrary


def import_wave(name, loop, frames, channels=2, prime=False):
    filepath = os.path.abspath(os.path.join(SOURCE, name + ".wav"))
    with wave.open(filepath, "rb") as stream:
        if (stream.getnchannels(), stream.getsampwidth(), stream.getframerate(), stream.getnframes()) != (channels, 2, 48000, frames):
            raise RuntimeError("Unexpected master format in " + filepath)

    asset_path = DEST + "/" + name
    present = LIB.does_asset_exist(asset_path)
    if not present:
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
    # A repeat run must leave the original masters and any hand edits intact.
    if present:
        if sound.get_editor_property("looping") != loop:
            raise RuntimeError("Loop setting differs in " + asset_path)
        ue.log("Preserving " + asset_path)
        return
    sound.set_editor_property("looping", loop)
    sound.set_editor_property("compression_quality", 90)
    loading = ue.SoundWaveLoadingBehavior
    sound.set_editor_property("loading_behavior", loading.PRIME_ON_LOAD if prime else loading.FORCE_INLINE)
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
    import_wave("S_Deep", False, 3456000, prime=True)
    import_wave("S_Dawn", False, 3552000, prime=True)
    import_wave("S_Distance", False, 4320000, prime=True)
    import_wave("S_Rise", False, 1128000)
    with open(os.path.join(SOURCE, "LifeSounds.json"), encoding="utf-8") as file:
        effects = json.load(file)
    loops = {"S_Drift", "S_Foam", "S_Drizzle"}
    kinds = ("Feed", "Share", "Give", "Take", "Bud", "Loss", "Scavenge", "Pursuit")
    hits = {"S_" + kind + str(i) for kind in kinds for i in (1, 2)}
    if set(effects) != loops | hits:
        raise RuntimeError("Unexpected wild effects bank")
    for name, frames in effects.items():
        import_wave(name, name in loops, frames, 2 if name in loops else 1)
    ue.log("LUMEN_SOUND_OK")


if __name__ == "__main__":
    build()
