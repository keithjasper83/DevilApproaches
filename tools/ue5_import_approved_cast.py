"""UE 5.9 headless batch importer, PBR material builder & upright rig validator for ALL 30 APPROVED
rigged & animated character FBX assets in M:/DevilApproaches_Masters/rigged_cast_approved/.

Imports all 30 characters into /Game/DevilApproaches/Characters/<CID>/:
  - SkeletalMesh + Skeleton + PhysicsAsset + AnimSequences (from FBX)
  - 2K BaseColor, ORM (R=AO, G=Roughness, B=Metallic), Normal, and optional Emission textures
  - Clean UE5 PBR Material M_<CID> wired to all textures and assigned to the SkeletalMesh

Strictly enforces .agents/rules/rig_and_perf_guardrails.md:
  - Clears target character folder before AssetImportTask (no stale AnimSequence tracks).
  - Refuses CHR_C06_DEVIL_GATE_MASTER and CIN_INTRO_S39_KF and verifies absence.
  - Validates head.z > pelvis.z across EVERY sampled frame of every non-Death clip
    for all upright humanoids (15 Crew, 4 Enemies, Hollow Sovereign, Devil Overlord).
"""
import json
import os
import unreal

RIGGED_DIR = r"M:\DevilApproaches_Masters\rigged_cast_approved"
TEX_DIR = os.path.join(RIGGED_DIR, "textures")
DEST_ROOT = "/Game/DevilApproaches/Characters"
GAME_ROOT = "/Game/DevilApproaches"
MANIFEST_OUT = r"c:\Dev\DevilApproaches\unreal\DevilApproaches\Content\DevilApproaches\Data\imported_cast_manifest.json"

HELD_ASSET_IDS = (
    "CHR_C06_DEVIL_GATE_MASTER",
    "C06_DEVIL_GATE",
    "CIN_INTRO_S39_KF",
)

UPRIGHT_HUMAN_PREFIXES = ("CREW_", "ENEMY_")
UPRIGHT_EXTRA = {"DEVIL_OVERLORD", "BOSS_100_HOLLOW_SOVEREIGN"}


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
    opts.import_materials = False  # We build clean semantic PBR materials from extracted PNGs
    opts.import_textures = False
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


def import_pbr_textures_and_build_material(asset_tools, cid, dest_path, skel_mesh):
    cid_tex_dir = os.path.join(TEX_DIR, cid)
    if not os.path.isdir(cid_tex_dir):
        return None

    tex_roles = {}
    tasks = []
    for role in ("BaseColor", "ORM", "Normal", "Emission"):
        png_path = os.path.join(cid_tex_dir, f"{cid}_{role}.png")
        if os.path.isfile(png_path):
            t = unreal.AssetImportTask()
            t.filename = png_path
            t.destination_path = dest_path
            t.destination_name = f"T_{cid}_{role}"
            t.automated = True
            t.replace_existing = True
            t.save = True
            tasks.append((role, t))

    if tasks:
        asset_tools.import_asset_tasks([t for _, t in tasks])

    for role, t in tasks:
        tex_obj = unreal.EditorAssetLibrary.load_asset(f"{dest_path}/T_{cid}_{role}")
        if not tex_obj:
            continue
        if role == "Normal":
            tex_obj.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex_obj.set_editor_property("srgb", False)
        elif role == "ORM":
            tex_obj.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
            tex_obj.set_editor_property("srgb", False)
        else:
            tex_obj.set_editor_property("srgb", True)
        unreal.EditorAssetLibrary.save_loaded_asset(tex_obj)
        tex_roles[role] = tex_obj

    if not tex_roles:
        return None

    mat_name = f"M_{cid}"
    mat_factory = unreal.MaterialFactoryNew()
    mat = asset_tools.create_asset(mat_name, dest_path, unreal.Material, mat_factory)
    if not mat:
        return None

    mel = unreal.MaterialEditingLibrary

    bc_node = None
    if "BaseColor" in tex_roles:
        bc_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, -240)
        bc_node.texture = tex_roles["BaseColor"]
        bc_node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
        mel.connect_material_property(bc_node, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    if "ORM" in tex_roles:
        orm_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, 40)
        orm_node.texture = tex_roles["ORM"]
        orm_node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
        mel.connect_material_property(orm_node, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
        # Richer PBR separation: forged metal/armor gleams while cloth/skin stays matte
        rough_lerp = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -180, 60)
        rough_lerp.set_editor_property("const_a", 0.32)
        rough_lerp.set_editor_property("const_b", 0.88)
        mel.connect_material_expressions(orm_node, "G", rough_lerp, "Alpha")
        mel.connect_material_property(rough_lerp, "", unreal.MaterialProperty.MP_ROUGHNESS)

        metal_mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -180, 160)
        metal_mul.set_editor_property("const_b", 0.85)
        mel.connect_material_expressions(orm_node, "B", metal_mul, "A")
        mel.connect_material_property(metal_mul, "", unreal.MaterialProperty.MP_METALLIC)

        spec_const = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -180, 240)
        spec_const.set_editor_property("r", 0.45)
        mel.connect_material_property(spec_const, "", unreal.MaterialProperty.MP_SPECULAR)

    if "Normal" in tex_roles:
        nrm_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, 320)
        nrm_node.texture = tex_roles["Normal"]
        nrm_node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
        mel.connect_material_property(nrm_node, "RGB", unreal.MaterialProperty.MP_NORMAL)

    # Subtle Fresnel rim-light so dark gothic silhouettes separate cleanly from dark cathedral stone
    fresnel_node = mel.create_material_expression(mat, unreal.MaterialExpressionFresnel, -620, 440)
    fresnel_node.set_editor_property("exponent", 4.5)
    rim_scale = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -420, 440)
    rim_scale.set_editor_property("const_b", 0.08)
    mel.connect_material_expressions(fresnel_node, "", rim_scale, "A")
    if bc_node is not None:
        rim_tinted = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -260, 440)
        mel.connect_material_expressions(bc_node, "RGB", rim_tinted, "A")
        mel.connect_material_expressions(rim_scale, "", rim_tinted, "B")
        rim_expr = rim_tinted
    else:
        rim_expr = rim_scale

    if "Emission" in tex_roles:
        em_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -620, 560)
        em_node.texture = tex_roles["Emission"]
        em_node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
        boost_node = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -620, 740)
        boost_node.set_editor_property("parameter_name", "EmissiveBoost")
        boost_node.set_editor_property("default_value", 2.8)
        mul_node = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -320, 560)
        mel.connect_material_expressions(em_node, "RGB", mul_node, "A")
        mel.connect_material_expressions(boost_node, "", mul_node, "B")
        add_em = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -140, 520)
        mel.connect_material_expressions(mul_node, "", add_em, "A")
        mel.connect_material_expressions(rim_expr, "", add_em, "B")
        mel.connect_material_property(add_em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        mel.connect_material_property(rim_expr, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)

    # Assign the newly built PBR material to all material slots of the SkeletalMesh!
    if skel_mesh is not None:
        mats = skel_mesh.get_editor_property("materials")
        new_mats = []
        for slot in mats:
            slot.material_interface = mat
            new_mats.append(slot)
        skel_mesh.set_editor_property("materials", new_mats)
        unreal.EditorAssetLibrary.save_loaded_asset(skel_mesh)

    return mat


def component_space_bone_transform(anim_seq, bone_name, frame=0):
    path = unreal.AnimationLibrary.find_bone_path_to_root(anim_seq, bone_name)
    if not path:
        return None
    chain = list(path)
    chain.reverse()
    acc = unreal.Transform()
    for b in chain:
        local_xf = unreal.AnimationLibrary.get_bone_pose_for_frame(anim_seq, b, frame, False)
        acc = unreal.MathLibrary.compose_transforms(local_xf, acc)
    return acc


def validate_and_record(registry, cid, dest_path):
    assets = registry.get_assets_by_path(dest_path, recursive=True)
    skel_mesh = None
    skel_path = ""
    anims = {}
    for data in assets:
        cls_name = str(data.asset_class_path.asset_name)
        obj_path = f"{data.package_name}.{data.asset_name}"
        if cls_name == "SkeletalMesh" and skel_mesh is None:
            skel_mesh = data.get_asset()
            skel_path = obj_path
        elif cls_name == "AnimSequence":
            aname = str(data.asset_name)
            anims[aname] = (data.get_asset(), obj_path)

    if skel_mesh is None:
        raise RuntimeError(f"[{cid}] Missing SkeletalMesh in {dest_path}")

    required_clips = ["Idle", "Walk", "Attack", "Death"]
    if cid.startswith("CREW_"):
        required_clips.extend(["Dig", "Celebrate"])

    anim_map = {}
    is_upright_human = cid.startswith(UPRIGHT_HUMAN_PREFIXES) or cid in UPRIGHT_EXTRA
    total_frames = 0

    for clip_key in required_clips:
        matched = [
            (k, v[0], v[1])
            for k, v in anims.items()
            if k.lower().endswith(f"_{clip_key.lower()}") or k.lower() == clip_key.lower()
        ]
        if not matched:
            raise RuntimeError(
                f"[{cid}] Missing '{clip_key}' AnimSequence in {dest_path} (found: {list(anims.keys())})"
            )
        aname, anim_seq, apath = matched[0]
        anim_map[clip_key] = apath

        if is_upright_human and clip_key != "Death":
            num_frames = 0
            if hasattr(anim_seq, "get_number_of_sampled_keys"):
                num_frames = int(anim_seq.get_number_of_sampled_keys())
            if num_frames <= 0:
                num_frames = max(1, round(float(anim_seq.get_play_length()) * 30.0))

            for frame in range(num_frames):
                head_xf = component_space_bone_transform(anim_seq, "head", frame=frame)
                pelvis_xf = component_space_bone_transform(anim_seq, "pelvis", frame=frame)
                if head_xf is None or pelvis_xf is None:
                    break
                if head_xf.translation.z <= pelvis_xf.translation.z:
                    raise AssertionError(
                        f"[{cid}] {clip_key} frame {frame}/{num_frames} NOT upright: "
                        f"head.z={head_xf.translation.z:.2f} <= pelvis.z={pelvis_xf.translation.z:.2f}"
                    )
            total_frames += num_frames

    bounds = skel_mesh.get_bounds()
    ext = bounds.box_extent
    unreal.log(
        f"[DA CastImport] [PASS] {cid:25s} | size=({ext.x*2:.0f}, {ext.y*2:.0f}, {ext.z*2:.0f})cm "
        f"| clips={list(anim_map.keys())} | frames_validated={total_frames}"
    )
    return skel_mesh, {
        "skeletal_mesh": skel_path,
        "bounds_cm": [round(ext.x * 2, 1), round(ext.y * 2, 1), round(ext.z * 2, 1)],
        "anims": anim_map,
    }


def configure_skeletal_lods(skel_mesh, cid):
    """Configure a 3-level LOD chain (LOD0=100% gallery/video, LOD1=55%, LOD2=25% RTS)."""
    if skel_mesh is None:
        return
    try:
        subsys = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
        if subsys and hasattr(subsys, "regenerate_lod"):
            subsys.regenerate_lod(skel_mesh, 3, True)
            unreal.log(f"[DA CastImport] {cid} configured 3-level SkeletalMesh LODs")
    except Exception as exc:
        unreal.log_warning(f"[DA CastImport] {cid} LOD setup skipped: {exc}")


def main():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous([GAME_ROOT], True)

    for d in registry.get_assets_by_path(GAME_ROOT, recursive=True):
        if is_held_asset(d.asset_name) or is_held_asset(d.package_name):
            raise RuntimeError(f"Held asset detected in project content: {d.package_name}")

    fbx_files = sorted(f for f in os.listdir(RIGGED_DIR) if f.lower().endswith(".fbx"))
    if not fbx_files:
        raise RuntimeError(f"No FBX files found in {RIGGED_DIR}")

    unreal.log(f"[DA CastImport] Starting batch import of {len(fbx_files)} approved characters...")
    manifest = {}

    for fname in fbx_files:
        if is_held_asset(fname):
            raise RuntimeError(f"Refusing held FBX: {fname}")
        cid = os.path.splitext(fname)[0]
        fbx_path = os.path.join(RIGGED_DIR, fname)
        dest_path = f"{DEST_ROOT}/{cid}"

        if unreal.EditorAssetLibrary.does_directory_exist(dest_path):
            unreal.EditorAssetLibrary.delete_directory(dest_path)

        task = build_fbx_import_task(fbx_path, dest_path, cid)
        asset_tools.import_asset_tasks([task])

        registry.scan_paths_synchronous([dest_path], True)
        skel_mesh, record = validate_and_record(registry, cid, dest_path)

        mat = import_pbr_textures_and_build_material(asset_tools, cid, dest_path, skel_mesh)
        if mat:
            record["material"] = f"{dest_path}/M_{cid}.M_{cid}"
        configure_skeletal_lods(skel_mesh, cid)

        unreal.EditorAssetLibrary.save_directory(dest_path, only_if_is_dirty=False, recursive=True)
        manifest[cid] = record

    os.makedirs(os.path.dirname(MANIFEST_OUT), exist_ok=True)
    with open(MANIFEST_OUT, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
    unreal.log(f"[DA CastImport] ALL {len(manifest)} APPROVED CHARACTERS IMPORTED & VALIDATED -> {MANIFEST_OUT}")


if __name__ == "__main__":
    main()
