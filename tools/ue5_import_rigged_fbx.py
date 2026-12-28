"""UE 5.9 headless batch importer & upright rig validator for cleared rigged character FBX assets.

Imports the 4 cleared rigged characters (C02, C03, C04, C05) from
M:/DevilApproaches_Masters/rigged/ into /Game/DevilApproaches/Characters/<ID>/
as SkeletalMesh + Skeleton + PhysicsAsset + AnimSequences.

Explicitly REFUSES CHR_C06_DEVIL_GATE_MASTER and CIN_INTRO_S39_KF, and verifies
their absence across /Game/DevilApproaches/.

Post-import validation asserts:
  1. SkeletalMesh bounds Z > X and Z > Y (upright character proportions).
  2. Frame-0 component-space head bone Z > pelvis bone Z in Idle & Walk.
  3. Logs measured forward direction & ForwardYawOffsetDeg for UE5 controller alignment.

Run headlessly via:
  "C:/Users/Keith/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" ^
    "c:/Dev/DevilApproaches/unreal/DevilApproaches/DevilApproaches.uproject" ^
    -run=pythonscript -script="c:/Dev/DevilApproaches/tools/ue5_import_rigged_fbx.py" ^
    -unattended -nopause -nosplash -nullrhi
"""
import math
import os
import sys
import unreal

RIGGED_DIR = r"M:\DevilApproaches_Masters\rigged"
DEST_ROOT = "/Game/DevilApproaches/Characters"
GAME_ROOT = "/Game/DevilApproaches"

HELD_ASSET_IDS = (
    "CHR_C06_DEVIL_GATE_MASTER",
    "C06_DEVIL_GATE",
    "CIN_INTRO_S39_KF",
)

CLEARED_ASSETS = [
    "CHR_C02_COMMANDER_MASTER.fbx",
    "CHR_C03_ARCHIVIST_MASTER.fbx",
    "CHR_C04_OVERSEER_MASTER.fbx",
    "CHR_C05_ENVOY_MASTER.fbx",
    # CHR_C06_DEVIL_GATE_MASTER.fbx STRICTLY EXCLUDED (HELD provenance review)
]


def is_held_asset(name_or_path):
    upper = str(name_or_path).upper()
    return any(held in upper for held in HELD_ASSET_IDS)


def _try_set_prop(obj, attr_name, value):
    if hasattr(obj, attr_name):
        setattr(obj, attr_name, value)
        return True
    try:
        obj.set_editor_property(attr_name, value)
        return True
    except Exception:
        unreal.log_warning(
            f"[DA RigImport] Property '{attr_name}' not available on {type(obj).__name__}; skipping."
        )
        return False


def build_fbx_import_task(fbx_path, dest_path, asset_name):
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
    _try_set_prop(sk_data, "import_morph_targets", False)
    _try_set_prop(sk_data, "convert_scene", True)
    _try_set_prop(sk_data, "force_front_x_axis", True)
    _try_set_prop(sk_data, "update_skeleton_reference_pose", False)

    anim_data = opts.anim_sequence_import_data
    _try_set_prop(
        anim_data,
        "animation_length",
        unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME,
    )
    _try_set_prop(anim_data, "use_default_sample_rate", True)
    _try_set_prop(anim_data, "import_bone_tracks", True)
    _try_set_prop(anim_data, "remove_redundant_keys", False)

    task.options = opts
    return task


def summarize_folder(registry, folder_path):
    assets = registry.get_assets_by_path(folder_path, recursive=True)
    counts = {}
    for data in assets:
        cls_name = str(data.asset_class_path.asset_name)
        counts[cls_name] = counts.get(cls_name, 0) + 1
    return counts, len(assets)


def component_space_bone_transform(anim_seq, bone_name, frame=0):
    """Accumulate local bone poses from root down to bone_name at the given frame."""
    path = unreal.AnimationLibrary.find_bone_path_to_root(anim_seq, bone_name)
    if not path:
        raise RuntimeError(f"Bone '{bone_name}' not found in {anim_seq.get_name()}")
    chain = list(path)
    chain.reverse()  # find_bone_path_to_root returns [bone, ..., armature_root]; reverse to root -> bone

    acc = unreal.Transform()
    for b in chain:
        local_xf = unreal.AnimationLibrary.get_bone_pose_for_frame(anim_seq, b, frame, False)
        acc = unreal.MathLibrary.compose_transforms(local_xf, acc)
    return acc


UPRIGHT_CLIPS = ("Idle", "Walk", "Dig", "Attack", "HitReact", "Celebrate", "Annoyed")


def validate_character_folder(registry, asset_name, dest_path):
    assets = registry.get_assets_by_path(dest_path, recursive=True)
    skel_mesh = None
    anims = {}
    for data in assets:
        cls_name = str(data.asset_class_path.asset_name)
        if cls_name == "SkeletalMesh" and skel_mesh is None:
            skel_mesh = data.get_asset()
        elif cls_name == "AnimSequence":
            aname = str(data.asset_name)
            anims[aname] = data.get_asset()

    if skel_mesh is None:
        raise RuntimeError(f"[{asset_name}] Missing SkeletalMesh in {dest_path}")

    bounds = skel_mesh.get_bounds()
    ext = bounds.box_extent
    if not (ext.z > ext.x and ext.z > ext.y):
        raise AssertionError(
            f"[{asset_name}] SkeletalMesh bounds NOT upright: extent=({ext.x:.2f}, {ext.y:.2f}, {ext.z:.2f})"
        )
    unreal.log(
        f"[DA RigImport] [PASS] {asset_name} SkeletalMesh bounds upright: "
        f"X={ext.x*2:.1f}cm, Y={ext.y*2:.1f}cm, Z={ext.z*2:.1f}cm"
    )

    total_frames_checked = 0
    for clip_key in UPRIGHT_CLIPS:
        matched = [v for k, v in anims.items() if k.lower().endswith(f"_{clip_key.lower()}")]
        if not matched:
            raise RuntimeError(f"[{asset_name}] Missing '{clip_key}' AnimSequence in {dest_path} (found: {list(anims.keys())})")
        anim_seq = matched[0]
        num_frames = 0
        if hasattr(anim_seq, "get_number_of_sampled_keys"):
            num_frames = int(anim_seq.get_number_of_sampled_keys())
        if num_frames <= 0:
            num_frames = max(1, round(float(anim_seq.get_play_length()) * 30.0))

        min_delta = float("inf")
        f0_head_z = 0.0
        f0_pelvis_z = 0.0
        for frame in range(num_frames):
            head_xf = component_space_bone_transform(anim_seq, "head", frame=frame)
            pelvis_xf = component_space_bone_transform(anim_seq, "pelvis", frame=frame)
            head_z = head_xf.translation.z
            pelvis_z = pelvis_xf.translation.z
            if frame == 0:
                f0_head_z = head_z
                f0_pelvis_z = pelvis_z
            if not (head_z > pelvis_z):
                raise AssertionError(
                    f"[{asset_name}] {clip_key} frame {frame}/{num_frames} NOT upright: "
                    f"head.z={head_z:.2f} <= pelvis.z={pelvis_z:.2f}"
                )
            if clip_key == "Idle" and (head_z - pelvis_z) < 30.0:
                raise AssertionError(
                    f"[{asset_name}] {clip_key} frame {frame}/{num_frames} leaning/lying down: "
                    f"head.z - pelvis.z={head_z - pelvis_z:.2f}cm < 30.0cm"
                )
            min_delta = min(min_delta, head_z - pelvis_z)
        total_frames_checked += num_frames

        extra = ""
        if clip_key in ("Idle", "Walk"):
            # Measure character forward direction in UE component space using foot->ball toe vector
            foot_xf = component_space_bone_transform(anim_seq, "foot_l", frame=0)
            ball_xf = component_space_bone_transform(anim_seq, "ball_l", frame=0)
            fwd_vec = unreal.Vector(
                ball_xf.translation.x - foot_xf.translation.x,
                ball_xf.translation.y - foot_xf.translation.y,
                0.0,
            )
            fwd_len = math.hypot(fwd_vec.x, fwd_vec.y)
            if fwd_len > 1e-4:
                facing_deg = math.degrees(math.atan2(fwd_vec.y, fwd_vec.x))
                yaw_offset_deg = -facing_deg
            else:
                yaw_offset_deg = 0.0
            extra = (
                f" | f0 head.z={f0_head_z:.2f} > pelvis.z={f0_pelvis_z:.2f}"
                f" | toe_dir=({fwd_vec.x:.2f}, {fwd_vec.y:.2f})"
                f" | ForwardYawOffsetDeg={yaw_offset_deg:.1f}"
            )

        unreal.log(
            f"[DA RigImport] [PASS] {asset_name} {clip_key} all {num_frames} frames upright "
            f"(min head.z - pelvis.z = {min_delta:.2f}cm){extra}"
        )

    unreal.log(
        f"[DA RigImport] [PASS] {asset_name} validated {total_frames_checked} total frames "
        f"across {len(UPRIGHT_CLIPS)} upright clips."
    )


def main():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    tasks = []
    targets = []

    for fname in CLEARED_ASSETS:
        if is_held_asset(fname):
            unreal.log_error(
                f"[DA RigImport] REFUSING held asset '{fname}' "
                "(CHR_C06_DEVIL_GATE_MASTER is strictly excluded)."
            )
            continue

        src = os.path.join(RIGGED_DIR, fname)
        if is_held_asset(src):
            unreal.log_error(f"[DA RigImport] REFUSING held path '{src}'.")
            continue

        if not os.path.isfile(src):
            unreal.log_warning(f"[DA RigImport] Missing rigged FBX: {src}")
            continue

        asset_name = os.path.splitext(fname)[0]
        dest_path = f"{DEST_ROOT}/{asset_name}"
        if unreal.EditorAssetLibrary.does_directory_exist(dest_path):
            unreal.log(f"[DA RigImport] Clearing existing directory before Interchange re-import: {dest_path}")
            unreal.EditorAssetLibrary.delete_directory(dest_path)
        size_bytes = os.path.getsize(src)
        unreal.log(f"[DA RigImport] Queueing {asset_name} ({size_bytes} bytes) -> {dest_path}")
        tasks.append(build_fbx_import_task(src, dest_path, asset_name))
        targets.append((asset_name, dest_path))

    if not tasks:
        unreal.log_error("[DA RigImport] No cleared rigged FBX tasks queued.")
        sys.exit(1)

    unreal.log(f"[DA RigImport] Importing {len(tasks)} cleared rigged FBX asset(s) into {DEST_ROOT}...")
    asset_tools.import_asset_tasks(tasks)

    unreal.log(f"[DA RigImport] Saving directory {DEST_ROOT}...")
    unreal.EditorAssetLibrary.save_directory(DEST_ROOT, only_if_is_dirty=False, recursive=True)

    # Refresh registry view and report counts + upright validation per character
    total_assets = 0
    total_skeletal = 0
    total_anims = 0
    unreal.log("[DA RigImport] === IMPORT & UPRIGHT VALIDATION SUMMARY ===")
    for asset_name, dest_path in targets:
        counts, total = summarize_folder(registry, dest_path)
        total_assets += total
        total_skeletal += counts.get("SkeletalMesh", 0)
        total_anims += counts.get("AnimSequence", 0)
        unreal.log(f"[DA RigImport]   {asset_name}: total={total} breakdown={counts}")
        validate_character_folder(registry, asset_name, dest_path)

    unreal.log(
        f"[DA RigImport] TOTALS: assets={total_assets}, "
        f"SkeletalMesh={total_skeletal}, AnimSequence={total_anims}"
    )

    # Defensive check: confirm no C06 or CIN_INTRO_S39_KF assets exist anywhere under /Game/DevilApproaches/
    all_game_assets = registry.get_assets_by_path(GAME_ROOT, recursive=True)
    held_found = [
        str(d.package_name)
        for d in all_game_assets
        if is_held_asset(str(d.package_name)) or is_held_asset(str(d.asset_name))
    ]
    if held_found:
        raise RuntimeError(
            f"[DA RigImport] VIOLATION: held asset(s) found under {GAME_ROOT}: {held_found}"
        )
    unreal.log(f"[DA RigImport] Provenance check PASSED: no C06/S39 assets in {GAME_ROOT}.")


if __name__ == "__main__":
    main()
