"""Headless UE 5.9 batch importer for M:/DevilApproaches_Masters/audio/sfx_full_pass/*.wav."""
import os
import unreal

SRC_DIR = r"M:\DevilApproaches_Masters\audio\sfx_hd_alfred"
DEST_ROOT = "/Game/DevilApproaches/Audio/SFX"


def main():
    if not os.path.isdir(SRC_DIR):
        raise RuntimeError(f"Missing SFX directory: {SRC_DIR}")

    wavs = sorted(f for f in os.listdir(SRC_DIR) if f.lower().endswith(".wav"))
    if not wavs:
        raise RuntimeError(f"No WAV files found in {SRC_DIR}")

    eal = unreal.EditorAssetLibrary
    if not eal.does_directory_exist(DEST_ROOT):
        eal.make_directory(DEST_ROOT)

    tasks = []
    for fname in wavs:
        t = unreal.AssetImportTask()
        t.filename = os.path.join(SRC_DIR, fname)
        t.destination_path = DEST_ROOT
        t.destination_name = os.path.splitext(fname)[0]
        t.automated = True
        t.replace_existing = True
        t.save = True
        tasks.append(t)

    unreal.log(f"[FullSFXImport] Importing {len(tasks)} WAVs into {DEST_ROOT}...")
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    eal.save_directory(DEST_ROOT, only_if_is_dirty=False, recursive=True)

    verified = 0
    for fname in wavs:
        name = os.path.splitext(fname)[0]
        obj = eal.load_asset(f"{DEST_ROOT}/{name}")
        if isinstance(obj, unreal.SoundWave) and obj.get_editor_property("duration") > 0.03:
            verified += 1
        else:
            unreal.log_error(f"[FullSFXImport] Invalid SoundWave: {DEST_ROOT}/{name}")

    unreal.log(f"[FullSFXImport] Verified {verified}/{len(wavs)} SoundWaves.")
    if verified != len(wavs):
        raise RuntimeError(f"Expected {len(wavs)} SoundWaves, verified {verified}")


if __name__ == "__main__":
    main()
