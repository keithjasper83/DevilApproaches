"""Batch-import verified 48 kHz / 24-bit SFX .wav files into UE 5.9 Content/DevilApproaches/Audio/SFX/.

Run headlessly via:
  "C:/Users/Keith/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" ^
    "c:/Dev/DevilApproaches/unreal/DevilApproaches/DevilApproaches.uproject" ^
    -run=pythonscript -script="c:/Dev/DevilApproaches/tools/ue5_import_sfx_wavs.py" -unattended -nopause -nosplash -nullrhi
"""
import os
import unreal

MASTERS_SFX_DIR = r"M:\DevilApproaches_Masters\audio\delivery\sfx"
DEST_ROOT = "/Game/DevilApproaches/Audio/SFX"

if not os.path.isdir(MASTERS_SFX_DIR):
    raise RuntimeError(f"[DA SFX Import] Missing source directory: {MASTERS_SFX_DIR}")

wav_files = sorted(
    f for f in os.listdir(MASTERS_SFX_DIR)
    if f.lower().endswith(".wav") and os.path.isfile(os.path.join(MASTERS_SFX_DIR, f))
)

if not wav_files:
    raise RuntimeError(f"[DA SFX Import] No WAV files found in {MASTERS_SFX_DIR}")

if not unreal.EditorAssetLibrary.does_directory_exist(DEST_ROOT):
    unreal.EditorAssetLibrary.make_directory(DEST_ROOT)

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
tasks = []

for fname in wav_files:
    src = os.path.join(MASTERS_SFX_DIR, fname)
    asset_name = os.path.splitext(fname)[0]
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = DEST_ROOT
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)

unreal.log(f"[DA SFX Import] Importing {len(tasks)} WAV assets into {DEST_ROOT}...")
asset_tools.import_asset_tasks(tasks)
unreal.EditorAssetLibrary.save_directory(DEST_ROOT, only_if_is_dirty=False, recursive=True)

imported = 0
for fname in wav_files:
    asset_name = os.path.splitext(fname)[0]
    obj_path = f"{DEST_ROOT}/{asset_name}"
    asset = unreal.EditorAssetLibrary.load_asset(obj_path)
    if isinstance(asset, unreal.SoundWave):
        imported += 1
        unreal.log(f"[DA SFX Import] Verified SoundWave: {obj_path} (duration={asset.get_editor_property('duration'):.3f}s)")
    else:
        unreal.log_error(f"[DA SFX Import] Failed to verify SoundWave: {obj_path} (got {type(asset)})")

unreal.log(f"[DA SFX Import] Finished: {imported}/{len(wav_files)} SoundWave assets verified in {DEST_ROOT}.")
if imported != len(wav_files):
    raise RuntimeError(f"[DA SFX Import] Expected {len(wav_files)} SoundWaves, verified {imported}.")
