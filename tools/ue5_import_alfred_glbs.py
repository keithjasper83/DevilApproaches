"""Batch-import Alfred-generated PBR .glb meshes into UE 5.9 Content/DevilApproaches/Meshes/.

Run headlessly via:
  "C:/Users/Keith/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" ^
    "c:/Dev/DevilApproaches/unreal/DevilApproaches/DevilApproaches.uproject" ^
    -run=pythonscript -script="c:/Dev/DevilApproaches/tools/ue5_import_alfred_glbs.py" -unattended -nopause -nosplash
"""
import os
import unreal

MASTERS_MESH_DIR = r"M:\DevilApproaches_Masters\meshes"
DEST_ROOT = "/Game/DevilApproaches/Meshes"

HELD_ASSETS = {"CHR_C06_DEVIL_GATE_MASTER.glb"}

GLB_FILES = [
    "ENV_LIMESTONE_WALL_MOD_01.glb",
    "ENV_BASALT_PILLAR_01.glb",
    "ENV_ORE_VEIN_01.glb",
    "PROP_GATE_COLOSSUS_BRAZIER_01.glb",
    "CHR_C04_OVERSEER_MASTER.glb",
    "CHR_C02_COMMANDER_MASTER.glb",
    "CHR_C03_ARCHIVIST_MASTER.glb",
    "CHR_C05_ENVOY_MASTER.glb",
    # CHR_C06_DEVIL_GATE_MASTER.glb HELD per provenance review (REF_VISUAL_DIR_GATE_COLOSSUS)
]

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
tasks = []

for fname in GLB_FILES:
    src = os.path.join(MASTERS_MESH_DIR, fname)
    if not os.path.isfile(src):
        unreal.log_warning(f"[DA Import] Missing source GLB: {src}")
        continue
    asset_name = os.path.splitext(fname)[0]
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = f"{DEST_ROOT}/{asset_name}"
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)

if tasks:
    unreal.log(f"[DA Import] Importing {len(tasks)} GLB assets into {DEST_ROOT}...")
    asset_tools.import_asset_tasks(tasks)
    unreal.EditorAssetLibrary.save_directory(DEST_ROOT, only_if_is_dirty=False, recursive=True)
    unreal.log("[DA Import] Batch import finished.")
else:
    unreal.log_warning("[DA Import] No GLB tasks queued.")
