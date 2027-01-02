"""Blender 5.3 headless generator, rigger, animator, FBX exporter, and 1080p studio renderer
for all 30 Devil Approaches characters:
  - 15 playable crew
  - 4 spatial enemy roles
  - 10 campaign milestone bosses (Missions 10..100)
  - The Devil Himself (DEVIL_OVERLORD)

Follows .agents/rules/rig_and_perf_guardrails.md:
  - Keeps all NLA tracks muted during bake_anim_use_all_actions=True
  - Keys all armature bones in every non-Death action
  - Calls reset_pose(arm_obj) before export_scene.fbx
"""
import argparse
import math
import os
import sys

CAST_SPECS = [
    # --- 15 Playable Crew ---
    ("CREW_01_DELVER", "Delver", 1.45, (0.35, 0.25, 0.18), (0.95, 0.55, 0.15), "pick_lantern"),
    ("CREW_02_IRONCLAD", "Ironclad Brute", 2.25, (0.22, 0.24, 0.28), (0.85, 0.22, 0.12), "heavy_plate"),
    ("CREW_03_VEIN_STALKER", "Vein Stalker", 1.75, (0.14, 0.18, 0.20), (0.25, 0.85, 0.65), "twin_blades"),
    ("CREW_04_GLYPH_SCRIBE", "Glyph Scribe", 1.80, (0.18, 0.14, 0.26), (0.45, 0.65, 1.00), "staff_robe"),
    ("CREW_05_CINDER_ARBALEST", "Cinder Arbalest", 1.78, (0.26, 0.16, 0.14), (1.00, 0.42, 0.12), "crossbow"),
    ("CREW_06_ASH_MARSHAL", "Ash Marshal", 1.95, (0.30, 0.24, 0.20), (0.95, 0.72, 0.22), "banner_crest"),
    ("CREW_07_DEEP_SAPPER", "Deep Sapper", 1.60, (0.28, 0.22, 0.16), (1.00, 0.50, 0.10), "powder_keg"),
    ("CREW_08_RUNESMITH", "Runesmith", 1.85, (0.32, 0.26, 0.22), (0.35, 0.75, 1.00), "forge_hammer"),
    ("CREW_09_BLIGHT_ALCHEMIST", "Blight Alchemist", 1.76, (0.18, 0.24, 0.16), (0.42, 0.92, 0.24), "vial_pack"),
    ("CREW_10_CRYPT_WARDEN", "Crypt Warden", 2.10, (0.16, 0.18, 0.22), (0.30, 0.85, 0.95), "tower_shield"),
    ("CREW_11_HOUND_MASTER", "Hound Master", 1.82, (0.28, 0.20, 0.15), (0.85, 0.45, 0.18), "pack_whip"),
    ("CREW_12_VEIL_WEAVER", "Veil Weaver", 1.80, (0.14, 0.12, 0.22), (0.72, 0.35, 0.98), "shroud_horns"),
    ("CREW_13_IRON_PIONIER", "Iron Pionier", 1.85, (0.26, 0.26, 0.28), (0.90, 0.62, 0.20), "brace_shield"),
    ("CREW_14_OMEN_SEER", "Omen Seer", 1.82, (0.16, 0.14, 0.20), (0.95, 0.28, 0.45), "halo_eye"),
    ("CREW_15_PYRE_EXECUTIONER", "Pyre Executioner", 2.30, (0.20, 0.12, 0.12), (1.00, 0.30, 0.08), "greataxe"),
    # --- 4 Spatial Enemy Roles ---
    ("ENEMY_SOLDIER", "Enemy Soldier", 1.82, (0.32, 0.34, 0.38), (0.85, 0.85, 0.95), "heavy_plate"),
    ("ENEMY_ARCHER", "Enemy Archer", 1.75, (0.22, 0.28, 0.22), (0.90, 0.80, 0.40), "crossbow"),
    ("ENEMY_SPELLCASTER", "Enemy Spellcaster", 1.80, (0.24, 0.20, 0.34), (0.65, 0.85, 1.00), "staff_robe"),
    ("ENEMY_TANK", "Enemy Tank", 2.25, (0.36, 0.36, 0.40), (0.95, 0.65, 0.25), "tower_shield"),
    # --- 10 Campaign Milestone Bosses ---
    ("BOSS_10_BELLBACK", "The Bellback", 2.60, (0.42, 0.30, 0.16), (1.00, 0.52, 0.14), "bell_carapace"),
    ("BOSS_20_ROOT_WIDOW", "The Root Widow", 2.80, (0.18, 0.24, 0.14), (0.35, 0.92, 0.42), "spider_roots"),
    ("BOSS_30_CINDER_GRAZER", "The Cinder Grazer", 2.75, (0.30, 0.16, 0.12), (1.00, 0.38, 0.08), "furnace_plates"),
    ("BOSS_40_CHOIR_OF_TEETH", "The Choir of Teeth", 2.90, (0.28, 0.25, 0.22), (0.95, 0.22, 0.28), "jaw_crown"),
    ("BOSS_50_SALT_REGENT", "The Salt Regent", 2.85, (0.32, 0.38, 0.40), (0.35, 0.88, 0.95), "salt_crest"),
    ("BOSS_60_LANTERN_MAW", "The Lantern Maw", 2.95, (0.12, 0.14, 0.18), (0.95, 0.82, 0.25), "lure_antennae"),
    ("BOSS_70_OSSUARY_ENGINE", "The Ossuary Engine", 3.10, (0.36, 0.33, 0.28), (0.92, 0.42, 0.16), "bone_frame"),
    ("BOSS_80_CROWN_OF_MOTHS", "The Crown of Moths", 3.00, (0.20, 0.16, 0.24), (0.95, 0.68, 0.28), "moth_wings"),
    ("BOSS_90_UNDERTOW_SAINT", "The Undertow Saint", 3.20, (0.14, 0.22, 0.26), (0.25, 0.72, 1.00), "sluice_halo"),
    ("BOSS_100_HOLLOW_SOVEREIGN", "The Hollow Sovereign", 3.60, (0.14, 0.10, 0.16), (1.00, 0.22, 0.18), "sovereign_armor"),
    # --- The Devil Himself ---
    ("DEVIL_OVERLORD", "The Devil Himself", 4.00, (0.10, 0.04, 0.06), (1.00, 0.24, 0.08), "devil_wings_horns"),
]


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    p = argparse.ArgumentParser()
    p.add_argument("--out-fbx", default=r"M:\DevilApproaches_Masters\rigged_cast")
    p.add_argument("--out-renders", default=r"C:\Users\Keith\.gemini\antigravity\brain\348c88fd-cb07-4ad9-a22c-fa6296b36fab\cast_1080p")
    return p.parse_args(argv)


def make_mat(bpy, name, base_rgb, emissive_rgb, emissive_strength=2.2):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*base_rgb, 1.0)
        bsdf.inputs["Roughness"].default_value = 0.55
        if "Metallic" in bsdf.inputs:
            bsdf.inputs["Metallic"].default_value = 0.35
        if "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = (*emissive_rgb, 1.0)
            bsdf.inputs["Emission Strength"].default_value = emissive_strength
    return mat


def add_part(bpy, prim, loc, scale, rot=(0.0, 0.0, 0.0), mat=None):
    if prim == "CUBE":
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc, rotation=rot)
    elif prim == "SPHERE":
        bpy.ops.mesh.primitive_uv_sphere_add(segments=16, ring_count=10, radius=0.5, location=loc, rotation=rot)
    elif prim == "CONE":
        bpy.ops.mesh.primitive_cone_add(vertices=12, radius1=0.5, depth=1.0, location=loc, rotation=rot)
    else:
        bpy.ops.mesh.primitive_cylinder_add(vertices=14, radius=0.5, depth=1.0, location=loc, rotation=rot)
    obj = bpy.context.active_object
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if mat:
        obj.data.materials.append(mat)
    return obj


def build_character_mesh(bpy, cid, height_m, base_rgb, glow_rgb, motif):
    mat_body = make_mat(bpy, f"{cid}_Body", base_rgb, (0.0, 0.0, 0.0), 0.0)
    mat_glow = make_mat(bpy, f"{cid}_Glow", glow_rgb, glow_rgb, 3.0)
    h = height_m
    parts = []
    # Core torso, head, limbs
    parts.append(add_part(bpy, "CUBE", (0, 0, 0.58 * h), (0.32 * h, 0.20 * h, 0.32 * h), mat=mat_body))
    parts.append(add_part(bpy, "SPHERE", (0, 0, 0.86 * h), (0.18 * h, 0.18 * h, 0.20 * h), mat=mat_body))
    parts.append(add_part(bpy, "SPHERE", (0, -0.08 * h, 0.87 * h), (0.10 * h, 0.04 * h, 0.04 * h), mat=mat_glow))
    for sgn in (-1.0, 1.0):
        parts.append(add_part(bpy, "CYL", (sgn * 0.10 * h, 0, 0.22 * h), (0.10 * h, 0.10 * h, 0.44 * h), mat=mat_body))
        parts.append(add_part(bpy, "CYL", (sgn * 0.24 * h, 0, 0.56 * h), (0.08 * h, 0.08 * h, 0.34 * h), mat=mat_body))

    # Silhouette-defining motif
    if motif in ("bell_carapace", "furnace_plates", "sovereign_armor"):
        parts.append(add_part(bpy, "CONE", (0, 0.04 * h, 0.72 * h), (0.58 * h, 0.52 * h, 0.46 * h), mat=mat_body))
        parts.append(add_part(bpy, "SPHERE", (0, -0.10 * h, 0.62 * h), (0.18 * h, 0.12 * h, 0.18 * h), mat=mat_glow))
    elif motif in ("moth_wings", "devil_wings_horns"):
        for sgn in (-1.0, 1.0):
            parts.append(add_part(bpy, "CUBE", (sgn * 0.45 * h, 0.12 * h, 0.75 * h), (0.65 * h, 0.04 * h, 0.55 * h), rot=(0.15, sgn * 0.35, 0.0), mat=mat_body))
            parts.append(add_part(bpy, "CONE", (sgn * 0.10 * h, -0.02 * h, 1.02 * h), (0.07 * h, 0.07 * h, 0.26 * h), rot=(0.2, sgn * -0.35, 0.0), mat=mat_glow))
    elif motif in ("spider_roots", "bone_frame", "lure_antennae"):
        for sgn in (-1.0, 1.0):
            parts.append(add_part(bpy, "CYL", (sgn * 0.36 * h, 0.0, 0.38 * h), (0.06 * h, 0.06 * h, 0.70 * h), rot=(0.0, sgn * 0.55, 0.0), mat=mat_body))
            parts.append(add_part(bpy, "SPHERE", (sgn * 0.28 * h, -0.22 * h, 0.92 * h), (0.09 * h, 0.09 * h, 0.09 * h), mat=mat_glow))
    else:
        parts.append(add_part(bpy, "CUBE", (0.28 * h, -0.16 * h, 0.52 * h), (0.08 * h, 0.24 * h, 0.14 * h), mat=mat_glow))

    bpy.ops.object.select_all(action="DESELECT")
    for p in parts:
        p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.active_object
    obj.name = f"{cid}_Mesh"
    return obj


def build_rig_and_export(bpy, mesh_obj, cid, height_m, out_fbx):
    h = height_m
    arm_data = bpy.data.armatures.new(f"{cid}_ArmatureData")
    arm_obj = bpy.data.objects.new(f"{cid}_Armature", arm_data)
    bpy.context.scene.collection.objects.link(arm_obj)
    bpy.ops.object.select_all(action="DESELECT")
    arm_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")
    eb = arm_data.edit_bones
    for bname, head, tail, parent in (
        ("root", (0, 0, 0), (0, 0.1 * h, 0), None),
        ("pelvis", (0, 0, 0.45 * h), (0, 0, 0.55 * h), "root"),
        ("spine_01", (0, 0, 0.55 * h), (0, 0, 0.68 * h), "pelvis"),
        ("chest", (0, 0, 0.68 * h), (0, 0, 0.80 * h), "spine_01"),
        ("head", (0, 0, 0.80 * h), (0, 0, 0.98 * h), "chest"),
        ("upperarm_l", (0.18 * h, 0, 0.74 * h), (0.26 * h, 0, 0.58 * h), "chest"),
        ("forearm_l", (0.26 * h, 0, 0.58 * h), (0.30 * h, -0.06 * h, 0.42 * h), "upperarm_l"),
        ("upperarm_r", (-0.18 * h, 0, 0.74 * h), (-0.26 * h, 0, 0.58 * h), "chest"),
        ("forearm_r", (-0.26 * h, 0, 0.58 * h), (-0.30 * h, -0.06 * h, 0.42 * h), "upperarm_r"),
        ("thigh_l", (0.10 * h, 0, 0.45 * h), (0.10 * h, 0, 0.24 * h), "pelvis"),
        ("calf_l", (0.10 * h, 0, 0.24 * h), (0.10 * h, 0, 0.02 * h), "thigh_l"),
        ("thigh_r", (-0.10 * h, 0, 0.45 * h), (-0.10 * h, 0, 0.24 * h), "pelvis"),
        ("calf_r", (-0.10 * h, 0, 0.24 * h), (-0.10 * h, 0, 0.02 * h), "thigh_r"),
    ):
        b = eb.new(bname)
        b.head, b.tail = head, tail
        if parent:
            b.parent = eb[parent]
    bpy.ops.object.mode_set(mode="OBJECT")

    bpy.ops.object.select_all(action="DESELECT")
    mesh_obj.select_set(True)
    arm_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.parent_set(type="ARMATURE_AUTO")

    arm_obj.animation_data_create()
    action_defs = (
        ("Idle", 32, lambda b, p: (math.radians(3.0 * math.sin(p * 2 * math.pi)), 0.0, 0.0) if b in ("chest", "upperarm_l", "upperarm_r") else (0.0, 0.0, 0.0)),
        ("Walk", 24, lambda b, p: (
            (math.radians(32.0 * math.sin(p * 2 * math.pi)), 0.0, 0.0) if b in ("thigh_l", "upperarm_r") else
            (math.radians(-32.0 * math.sin(p * 2 * math.pi)), 0.0, 0.0) if b in ("thigh_r", "upperarm_l") else
            (math.radians(6.0 * math.cos(p * 2 * math.pi)), 0.0, 0.0) if b == "chest" else (0.0, 0.0, 0.0)
        )),
        ("Dig", 28, lambda b, p: (
            (math.radians(-45.0 * math.sin(p * 2 * math.pi)), 0.0, 0.0) if b in ("upperarm_r", "forearm_r") else
            (math.radians(18.0 * math.sin(p * 2 * math.pi)), 0.0, 0.0) if b == "chest" else (0.0, 0.0, 0.0)
        )),
        ("Attack", 22, lambda b, p: (
            (math.radians(-65.0 * math.sin(p * math.pi)), 0.0, 0.0) if b in ("upperarm_r", "forearm_r") else
            (math.radians(22.0 * math.sin(p * math.pi)), 0.0, 0.0) if b == "chest" else (0.0, 0.0, 0.0)
        )),
        ("HitReact", 16, lambda b, p: (
            (math.radians(-22.0 * math.sin(p * math.pi)), 0.0, 0.0) if b in ("chest", "head") else (0.0, 0.0, 0.0)
        )),
        ("Celebrate", 36, lambda b, p: (
            (math.radians(-110.0), 0.0, math.radians(15.0 * math.sin(p * 4 * math.pi))) if b in ("upperarm_l", "upperarm_r") else
            (math.radians(8.0 * math.sin(p * 4 * math.pi)), 0.0, 0.0) if b == "chest" else (0.0, 0.0, 0.0)
        )),
        ("Death", 30, lambda b, p: (
            (math.radians(-82.0 * min(1.0, p * 1.2)), 0.0, 0.0) if b == "pelvis" else (0.0, 0.0, 0.0)
        )),
    )
    for act_name, end_f, pose_fn in action_defs:
        act = bpy.data.actions.new(name=act_name)
        act.use_fake_user = True
        arm_obj.animation_data.action = act
        frames = sorted(set([1, max(2, end_f // 4), max(2, end_f // 2), max(2, (3 * end_f) // 4), end_f]))
        for f in frames:
            phase = float(f - 1) / float(max(1, end_f - 1))
            for pb in arm_obj.pose.bones:
                pb.rotation_mode = "XYZ"
                pb.rotation_euler = pose_fn(pb.name, phase)
                pb.keyframe_insert(data_path="rotation_euler", frame=f)
        trk = arm_obj.animation_data.nla_tracks.new()
        trk.name = act_name
        trk.strips.new(act_name, 1, act)
        trk.mute = True  # Guardrail: keep NLA tracks muted during FBX export

    arm_obj.animation_data.action = bpy.data.actions["Idle"]
    for pb in arm_obj.pose.bones:
        pb.rotation_euler = (0.0, 0.0, 0.0)

    os.makedirs(out_fbx, exist_ok=True)
    fbx_path = os.path.join(out_fbx, f"{cid}.fbx")
    bpy.ops.object.select_all(action="DESELECT")
    arm_obj.select_set(True)
    mesh_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.export_scene.fbx(
        filepath=fbx_path,
        use_selection=True,
        object_types={"ARMATURE", "MESH"},
        bake_anim=True,
        bake_anim_use_all_bones=True,
        bake_anim_use_nla_strips=False,
        bake_anim_use_all_actions=True,
    )
    return arm_obj


def render_1080p(bpy, cid, height_m, out_renders):
    scene = bpy.context.scene
    scene.render.resolution_x = 1920
    scene.render.resolution_y = 1080
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    for eng in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE", "CYCLES"):
        try:
            scene.render.engine = eng
            break
        except Exception:
            continue

    world = bpy.data.worlds.new("StudioWorld")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (0.015, 0.012, 0.020, 1.0)

    bpy.ops.object.light_add(type="AREA", location=(2.2 * height_m, -2.5 * height_m, 1.8 * height_m))
    key = bpy.context.active_object
    key.data.energy = 450.0 * height_m
    key.data.color = (1.0, 0.65, 0.45)

    bpy.ops.object.light_add(type="AREA", location=(-2.2 * height_m, 2.0 * height_m, 1.5 * height_m))
    rim = bpy.context.active_object
    rim.data.energy = 280.0 * height_m
    rim.data.color = (0.45, 0.65, 1.0)

    bpy.ops.object.camera_add(location=(0.0, -2.35 * height_m, 0.62 * height_m), rotation=(math.radians(85.0), 0.0, 0.0))
    scene.camera = bpy.context.active_object

    os.makedirs(out_renders, exist_ok=True)
    scene.render.filepath = os.path.join(out_renders, f"{cid}.png")
    bpy.ops.render.render(write_still=True)


def main():
    import bpy
    args = parse_args()
    for cid, _name, height_m, base_rgb, glow_rgb, motif in CAST_SPECS:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        mesh_obj = build_character_mesh(bpy, cid, height_m, base_rgb, glow_rgb, motif)
        build_rig_and_export(bpy, mesh_obj, cid, height_m, args.out_fbx)
        render_1080p(bpy, cid, height_m, args.out_renders)
        print(f"[CAST] Exported & rendered 1080p: {cid}")


if __name__ == "__main__":
    main()
