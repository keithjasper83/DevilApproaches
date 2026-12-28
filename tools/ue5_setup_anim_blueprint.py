"""UE 5.9 Python helper: import rigged FBX SkeletalMeshes + create BlendSpace/AnimBP shells.

Run headlessly inside Unreal Engine 5.9:
  "C:/Users/Keith/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" ^
    "c:/Dev/DevilApproaches/unreal/DevilApproaches/DevilApproaches.uproject" ^
    -run=pythonscript -script="c:/Dev/DevilApproaches/tools/ue5_setup_anim_blueprint.py" ^
    -unattended -nopause -nosplash

Refuses held assets (CHR_C06_DEVIL_GATE_MASTER).
"""
import os
import unreal

RIGGED_DIR = r"M:\DevilApproaches_Masters\rigged"
DEST_ROOT = "/Game/DevilApproaches/Characters"

HELD_ASSETS = {
    "CHR_C06_DEVIL_GATE_MASTER.fbx",
}

CLEARED_ASSETS = [
    "CHR_C04_OVERSEER_MASTER.fbx",
    "CHR_C02_COMMANDER_MASTER.fbx",
    "CHR_C03_ARCHIVIST_MASTER.fbx",
    "CHR_C05_ENVOY_MASTER.fbx",
]

LOCOMOTION_MAX_SPEED = 450.0  # cm/s


def build_skeletal_import_task(fbx_path, dest_path, asset_name):
    task = unreal.AssetImportTask()
    task.filename = fbx_path
    task.destination_path = dest_path
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = True
    task.save = True

    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_as_skeletal = True
    opts.import_animations = True
    opts.import_materials = True
    opts.import_textures = True
    opts.create_physics_asset = True
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH

    sk_data = opts.skeletal_mesh_import_data
    sk_data.import_morph_targets = False
    sk_data.convert_scene = True
    sk_data.force_front_x_axis = True
    sk_data.update_skeleton_reference_pose = False

    anim_data = opts.anim_sequence_import_data
    anim_data.animation_length = unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME
    anim_data.use_default_sample_rate = True
    anim_data.import_bone_tracks = True
    anim_data.remove_redundant_keys = False

    task.options = opts
    return task


def find_skeleton_in_folder(folder_path):
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    assets = registry.get_assets_by_path(folder_path, recursive=True)
    for data in assets:
        if str(data.asset_class_path.asset_name) == "Skeleton":
            return data.get_asset()
    return None


def find_anim_sequence(folder_path, keyword):
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    assets = registry.get_assets_by_path(folder_path, recursive=True)
    kw = keyword.lower()
    for data in assets:
        if str(data.asset_class_path.asset_name) == "AnimSequence":
            if kw in str(data.asset_name).lower():
                return data.get_asset()
    return None


def create_locomotion_blendspace(asset_tools, dest_path, asset_name, skeleton):
    bs_name = f"BS_{asset_name}_Locomotion"
    full_path = f"{dest_path}/{bs_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full_path):
        return unreal.EditorAssetLibrary.load_asset(full_path)

    factory = unreal.BlendSpaceFactory1D()
    factory.target_skeleton = skeleton
    bs = asset_tools.create_asset(bs_name, dest_path, unreal.BlendSpace1D, factory)
    if bs is None:
        unreal.log_warning(f"[DA Anim] Could not create BlendSpace1D: {full_path}")
        return None

    # Populate Idle (0 cm/s) and Walk (450 cm/s) when available
    idle_seq = find_anim_sequence(dest_path, "Idle")
    walk_seq = find_anim_sequence(dest_path, "Walk")
    try:
        param = bs.get_editor_property("blend_parameters")[0]
        param.display_name = "Speed"
        param.min = 0.0
        param.max = LOCOMOTION_MAX_SPEED
        if idle_seq:
            bs.add_sample(idle_seq, unreal.Vector(0.0, 0.0, 0.0))
        if walk_seq:
            bs.add_sample(walk_seq, unreal.Vector(LOCOMOTION_MAX_SPEED, 0.0, 0.0))
    except Exception as exc:
        unreal.log_warning(f"[DA Anim] BlendSpace sample setup skipped for {bs_name}: {exc}")

    unreal.EditorAssetLibrary.save_loaded_asset(bs)
    return bs


def create_anim_blueprint_shell(asset_tools, dest_path, asset_name, skeleton):
    abp_name = f"ABP_{asset_name}"
    full_path = f"{dest_path}/{abp_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full_path):
        return unreal.EditorAssetLibrary.load_asset(full_path)

    factory = unreal.AnimBlueprintFactory()
    factory.target_skeleton = skeleton
    factory.parent_class = unreal.AnimInstance
    abp = asset_tools.create_asset(abp_name, dest_path, unreal.AnimBlueprint, factory)
    if abp is None:
        unreal.log_warning(f"[DA Anim] Could not create AnimBlueprint: {full_path}")
        return None

    unreal.EditorAssetLibrary.save_loaded_asset(abp)
    unreal.log(
        f"[DA Anim] Created {abp_name}. Wire state machine per docs/production/ANIMATION_SPEC.md "
        "(Locomotion BS1D -> Dig / Attack / HitReact / Death / Celebrate / Annoyed)."
    )
    return abp


def main():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    targets = []

    for fname in CLEARED_ASSETS:
        if fname in HELD_ASSETS:
            unreal.log_warning(f"[DA Anim] Skipping held asset: {fname}")
            continue
        src = os.path.join(RIGGED_DIR, fname)
        if not os.path.isfile(src):
            unreal.log_warning(f"[DA Anim] Missing rigged FBX: {src}")
            continue
        asset_name = os.path.splitext(fname)[0]
        dest_path = f"{DEST_ROOT}/{asset_name}"
        tasks.append(build_skeletal_import_task(src, dest_path, asset_name))
        targets.append((asset_name, dest_path))

    if not tasks:
        unreal.log_warning("[DA Anim] No rigged FBX files found to import.")
        return

    unreal.log(f"[DA Anim] Importing {len(tasks)} skeletal FBX asset(s) into {DEST_ROOT}...")
    asset_tools.import_asset_tasks(tasks)

    for asset_name, dest_path in targets:
        skeleton = find_skeleton_in_folder(dest_path)
        if skeleton is None:
            unreal.log_warning(f"[DA Anim] No Skeleton found after importing {asset_name}")
            continue
        create_locomotion_blendspace(asset_tools, dest_path, asset_name, skeleton)
        create_anim_blueprint_shell(asset_tools, dest_path, asset_name, skeleton)

    unreal.EditorAssetLibrary.save_directory(DEST_ROOT, only_if_is_dirty=False, recursive=True)
    unreal.log("[DA Anim] Skeletal import and AnimBP/BlendSpace setup complete.")


if __name__ == "__main__":
    main()
