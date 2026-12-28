"""Blender 5.3.1 headless rigging & animation prep for Devil Approaches.

Loads a cleared character GLB (EXPLICITLY REFUSING CHR_C06_DEVIL_GATE_MASTER),
normalizes scale (1.82m humanoid / 1.95m brute) with bottom pivot at Z=0,
optionally decimates for reliable skinning, builds a UE5-friendly humanoid
armature, binds with automatic weights (with deterministic proximity fallback),
authors 8 procedural keyframed Actions at 30 FPS, and exports an FBX with
skeletal mesh + all animation takes.

Usage (Windows):
  "C:\\Program Files\\Blender Foundation\\Blender 5.3\\blender.exe" --background ^
    --python tools/blender_prepare_rig.py -- ^
    --in M:\\DevilApproaches_Masters\\meshes\\CHR_C04_OVERSEER_MASTER.glb ^
    --out M:\\DevilApproaches_Masters\\rigged\\CHR_C04_OVERSEER_MASTER.fbx ^
    --profile humanoid
"""
import argparse
import math
import os
import sys

HELD_ASSET_IDS = (
    "CHR_C06_DEVIL_GATE_MASTER",
)

PROFILE_HEIGHTS_M = {
    "humanoid": 1.82,
    "brute": 1.95,
}

FPS = 30

# Canonical action frame ranges (start, end, loop)
ACTION_SPECS = {
    "Idle": (1, 60, True),
    "Walk": (1, 32, True),
    "Dig": (1, 36, True),
    "Attack": (1, 28, False),
    "HitReact": (1, 16, False),
    "Death": (1, 42, False),
    "Celebrate": (1, 48, True),
    "Annoyed": (1, 40, False),
}


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    parser = argparse.ArgumentParser(description="Rig and animate a cleared character GLB for UE 5.9.")
    parser.add_argument("--in", dest="inp", required=True, help="Input character GLB/GLTF/FBX/OBJ path")
    parser.add_argument(
        "--out",
        dest="out",
        default=None,
        help="Output FBX path (default: M:\\DevilApproaches_Masters\\rigged\\<ASSET_ID>.fbx)",
    )
    parser.add_argument(
        "--profile",
        choices=tuple(PROFILE_HEIGHTS_M.keys()),
        default="humanoid",
        help="Height profile: humanoid (1.82m) or brute (1.95m)",
    )
    parser.add_argument(
        "--height-m",
        type=float,
        default=None,
        help="Explicit target height in meters (overrides --profile)",
    )
    parser.add_argument(
        "--target-tris",
        type=int,
        default=25000,
        help="Target triangle cap before automatic weighting (0 disables decimation)",
    )
    return parser.parse_args(argv)


def check_not_held(input_path):
    upper = os.path.abspath(input_path).upper()
    basename = os.path.basename(input_path).upper()
    for held in HELD_ASSET_IDS:
        if held in basename or held in upper:
            print(
                f"[ERROR] Refusing to process held asset '{held}': {input_path}\n"
                "        CHR_C06_DEVIL_GATE_MASTER is HELD per provenance review "
                "(REF_VISUAL_DIR_GATE_COLOSSUS).",
                file=sys.stderr,
            )
            raise SystemExit(2)


def import_source_meshes(bpy, input_path):
    ext = os.path.splitext(input_path)[1].lower()
    if ext in (".glb", ".gltf"):
        bpy.ops.import_scene.gltf(filepath=input_path)
    elif ext == ".obj":
        bpy.ops.wm.obj_import(filepath=input_path)
    elif ext == ".fbx":
        bpy.ops.import_scene.fbx(filepath=input_path)
    else:
        raise ValueError(f"Unsupported input format: {ext}")

    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if not meshes:
        raise RuntimeError(f"No meshes imported from {input_path}")

    bpy.ops.object.select_all(action="DESELECT")
    for m in meshes:
        m.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()

    obj = bpy.context.active_object
    # Remove any imported empty parents while preserving world transform
    if obj.parent is not None:
        mat = obj.matrix_world.copy()
        obj.parent = None
        obj.matrix_world = mat

    for o in list(bpy.context.scene.objects):
        if o != obj and o.type in ("EMPTY", "ARMATURE", "CAMERA", "LIGHT"):
            bpy.data.objects.remove(o, do_unlink=True)

    return obj


def world_bbox(obj):
    from mathutils import Vector

    corners = [obj.matrix_world @ Vector(c) for c in obj.bound_box]
    xs = [c.x for c in corners]
    ys = [c.y for c in corners]
    zs = [c.z for c in corners]
    return Vector((min(xs), min(ys), min(zs))), Vector((max(xs), max(ys), max(zs)))


def normalize_mesh(bpy, obj, target_height_m):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)

    bmin, bmax = world_bbox(obj)
    cur_h = bmax.z - bmin.z
    if cur_h <= 1e-6:
        raise RuntimeError(f"Degenerate mesh height: {cur_h}")

    scale_factor = target_height_m / cur_h
    obj.scale = (scale_factor, scale_factor, scale_factor)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)

    # Center X/Y at origin, place bottom at Z=0
    bmin, bmax = world_bbox(obj)
    cx = 0.5 * (bmin.x + bmax.x)
    cy = 0.5 * (bmin.y + bmax.y)
    obj.location.x -= cx
    obj.location.y -= cy
    obj.location.z -= bmin.z
    bpy.ops.object.transform_apply(location=True, rotation=False, scale=False)

    # Set origin to world origin (0,0,0)
    bpy.context.scene.cursor.location = (0.0, 0.0, 0.0)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")

    bmin, bmax = world_bbox(obj)
    return bmin, bmax


def tri_count(obj):
    return sum(max(0, len(p.vertices) - 2) for p in obj.data.polygons)


def decimate_if_needed(bpy, obj, target_tris):
    tris_before = tri_count(obj)
    if target_tris <= 0 or tris_before <= target_tris:
        return tris_before, tris_before

    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    mod = obj.modifiers.new(name="RigPrepDecimate", type="DECIMATE")
    mod.ratio = max(0.02, float(target_tris) / float(tris_before))
    bpy.ops.object.modifier_apply(modifier=mod.name)
    tris_after = tri_count(obj)
    return tris_before, tris_after


def build_humanoid_armature(bpy, name, bmin, bmax):
    h = bmax.z - bmin.z
    half_w = max(0.18 * h, 0.5 * (bmax.x - bmin.x))
    shoulder_x = min(0.115 * h, 0.42 * half_w)
    elbow_x = min(0.24 * h, 0.72 * half_w)
    wrist_x = min(0.35 * h, 0.90 * half_w)
    hand_tip_x = min(0.41 * h, 0.98 * half_w)
    hip_x = 0.062 * h

    arm_data = bpy.data.armatures.new(f"{name}_ArmatureData")
    arm_obj = bpy.data.objects.new(name, arm_data)
    bpy.context.scene.collection.objects.link(arm_obj)

    bpy.ops.object.select_all(action="DESELECT")
    arm_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")
    eb = arm_data.edit_bones

    def add_bone(bname, head, tail, parent=None, connect=False):
        b = eb.new(bname)
        b.head = head
        b.tail = tail
        if parent is not None:
            b.parent = eb[parent]
            b.use_connect = connect
        return b

    # Root & Spine
    add_bone("root", (0.0, 0.0, 0.0), (0.0, 0.10 * h, 0.0))
    add_bone("pelvis", (0.0, 0.0, 0.50 * h), (0.0, 0.0, 0.57 * h), "root", False)
    add_bone("spine_01", (0.0, 0.0, 0.57 * h), (0.0, 0.0, 0.65 * h), "pelvis", True)
    add_bone("spine_02", (0.0, 0.0, 0.65 * h), (0.0, 0.0, 0.73 * h), "spine_01", True)
    add_bone("spine_03", (0.0, 0.0, 0.73 * h), (0.0, 0.0, 0.81 * h), "spine_02", True)
    add_bone("neck_01", (0.0, 0.0, 0.81 * h), (0.0, 0.0, 0.865 * h), "spine_03", True)
    add_bone("head", (0.0, 0.0, 0.865 * h), (0.0, 0.0, 0.985 * h), "neck_01", True)

    # Arms (A-pose friendly slight downward slope)
    for side, sgn in (("l", 1.0), ("r", -1.0)):
        add_bone(
            f"clavicle_{side}",
            (sgn * 0.025 * h, 0.0, 0.79 * h),
            (sgn * shoulder_x, 0.0, 0.79 * h),
            "spine_03",
            False,
        )
        add_bone(
            f"upperarm_{side}",
            (sgn * shoulder_x, 0.0, 0.79 * h),
            (sgn * elbow_x, 0.01 * h, 0.67 * h),
            f"clavicle_{side}",
            True,
        )
        add_bone(
            f"lowerarm_{side}",
            (sgn * elbow_x, 0.01 * h, 0.67 * h),
            (sgn * wrist_x, -0.01 * h, 0.56 * h),
            f"upperarm_{side}",
            True,
        )
        add_bone(
            f"hand_{side}",
            (sgn * wrist_x, -0.01 * h, 0.56 * h),
            (sgn * hand_tip_x, -0.015 * h, 0.52 * h),
            f"lowerarm_{side}",
            True,
        )

    # Legs
    for side, sgn in (("l", 1.0), ("r", -1.0)):
        add_bone(
            f"thigh_{side}",
            (sgn * hip_x, 0.0, 0.50 * h),
            (sgn * hip_x, -0.01 * h, 0.275 * h),
            "pelvis",
            False,
        )
        add_bone(
            f"calf_{side}",
            (sgn * hip_x, -0.01 * h, 0.275 * h),
            (sgn * hip_x, 0.015 * h, 0.06 * h),
            f"thigh_{side}",
            True,
        )
        add_bone(
            f"foot_{side}",
            (sgn * hip_x, 0.015 * h, 0.06 * h),
            (sgn * hip_x, -0.075 * h, 0.015 * h),
            f"calf_{side}",
            True,
        )
        add_bone(
            f"ball_{side}",
            (sgn * hip_x, -0.075 * h, 0.015 * h),
            (sgn * hip_x, -0.125 * h, 0.015 * h),
            f"foot_{side}",
            True,
        )

    # Root bone does not deform geometry
    eb["root"].use_deform = False

    bpy.ops.object.mode_set(mode="OBJECT")
    return arm_obj


def assign_proximity_weights(mesh_obj, arm_obj):
    """Deterministic fallback skinning using nearest deform-bone segments."""
    from mathutils import Vector

    deform_bones = [b for b in arm_obj.data.bones if b.use_deform]
    # Ensure vertex groups exist
    vgroups = {}
    for b in deform_bones:
        vg = mesh_obj.vertex_groups.get(b.name)
        if vg is None:
            vg = mesh_obj.vertex_groups.new(name=b.name)
        vgroups[b.name] = vg

    segments = []
    arm_mw = arm_obj.matrix_world
    for b in deform_bones:
        p0 = arm_mw @ b.head_local
        p1 = arm_mw @ b.tail_local
        seg = p1 - p0
        seg_len_sq = max(seg.length_squared, 1e-8)
        segments.append((b.name, p0, seg, seg_len_sq))

    mesh_mw = mesh_obj.matrix_world
    for v in mesh_obj.data.vertices:
        p = mesh_mw @ v.co
        dists = []
        for bname, p0, seg, seg_len_sq in segments:
            t = max(0.0, min(1.0, (p - p0).dot(seg) / seg_len_sq))
            proj = p0 + seg * t
            d = (p - proj).length
            dists.append((d, bname))
        dists.sort(key=lambda x: x[0])
        top = dists[:3]
        inv_w = [(1.0 / max(d, 0.015) ** 2, bname) for d, bname in top]
        total = sum(w for w, _ in inv_w)
        for w, bname in inv_w:
            vgroups[bname].add([v.index], w / total, "REPLACE")

    # Add armature modifier if missing
    has_mod = any(m.type == "ARMATURE" and m.object == arm_obj for m in mesh_obj.modifiers)
    if not has_mod:
        mod = mesh_obj.modifiers.new(name="Armature", type="ARMATURE")
        mod.object = arm_obj
    mesh_obj.parent = arm_obj
    mesh_obj.matrix_parent_inverse = arm_obj.matrix_world.inverted()


def count_weighted_verts(mesh_obj):
    return sum(1 for v in mesh_obj.data.vertices if len(v.groups) > 0)


def bind_mesh_to_armature(bpy, mesh_obj, arm_obj):
    bpy.ops.object.select_all(action="DESELECT")
    mesh_obj.select_set(True)
    arm_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj

    method = "ARMATURE_AUTO"
    try:
        bpy.ops.object.parent_set(type="ARMATURE_AUTO")
    except RuntimeError as exc:
        print(f"[WARN] ARMATURE_AUTO failed ({exc}); using proximity weights fallback.")
        method = "PROXIMITY_FALLBACK"

    total_verts = len(mesh_obj.data.vertices)
    weighted = count_weighted_verts(mesh_obj)
    if method == "ARMATURE_AUTO" and (weighted == 0 or weighted < int(0.5 * total_verts)):
        print(
            f"[WARN] ARMATURE_AUTO weighted only {weighted}/{total_verts} verts; "
            "switching to proximity weights fallback."
        )
        mesh_obj.vertex_groups.clear()
        assign_proximity_weights(mesh_obj, arm_obj)
        method = "PROXIMITY_FALLBACK"
        weighted = count_weighted_verts(mesh_obj)

    return method, weighted, total_verts


def reset_pose(arm_obj):
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "XYZ"
        pb.location = (0.0, 0.0, 0.0)
        pb.rotation_euler = (0.0, 0.0, 0.0)
        pb.scale = (1.0, 1.0, 1.0)


def key_pose(arm_obj, frame, pose_rot_deg=None, pelvis_loc=None, key_all_bones=True):
    """Insert Euler rotation and pelvis/root location keyframes across the rig."""
    pose_rot_deg = pose_rot_deg or {}
    if "root" in arm_obj.pose.bones:
        rb = arm_obj.pose.bones["root"]
        rb.location = (0.0, 0.0, 0.0)
        rb.keyframe_insert(data_path="location", frame=frame)
    if "pelvis" in arm_obj.pose.bones and (pelvis_loc is not None or key_all_bones):
        pb = arm_obj.pose.bones["pelvis"]
        pb.location = pelvis_loc if pelvis_loc is not None else (0.0, 0.0, 0.0)
        pb.keyframe_insert(data_path="location", frame=frame)
    if key_all_bones:
        for pb in arm_obj.pose.bones:
            deg_xyz = pose_rot_deg.get(pb.name, (0.0, 0.0, 0.0))
            pb.rotation_mode = "XYZ"
            pb.rotation_euler = tuple(math.radians(a) for a in deg_xyz)
            pb.keyframe_insert(data_path="rotation_euler", frame=frame)
    else:
        for bname, deg_xyz in pose_rot_deg.items():
            if bname not in arm_obj.pose.bones:
                continue
            pb = arm_obj.pose.bones[bname]
            pb.rotation_mode = "XYZ"
            pb.rotation_euler = tuple(math.radians(a) for a in deg_xyz)
            pb.keyframe_insert(data_path="rotation_euler", frame=frame)


def author_action(bpy, arm_obj, action_name, start, end, key_fn):
    action = bpy.data.actions.new(name=action_name)
    action.use_fake_user = True
    arm_obj.animation_data.action = action
    reset_pose(arm_obj)
    key_fn(arm_obj, start, end)

    # Keep NLA tracks muted so FBX bake_anim_use_all_actions exports isolated actions
    track = arm_obj.animation_data.nla_tracks.new()
    track.name = action_name
    strip = track.strips.new(action_name, start, action)
    strip.frame_end = end
    track.mute = True
    return action


def build_actions(bpy, arm_obj):
    arm_obj.animation_data_create()
    created = []

    def idle_fn(a, s, e):
        # 60 frames @ 30 FPS: grounded upright pelvis every frame, subtle breathing,
        # arms crossed across chest, and an occasional subtle right foot-tap (frames 36..54).
        idle_frames = [
            # (frame, pelvis_z, spine_pitch, head_pitch, head_yaw, foot_r_rx, ball_r_rx)
            (s,   0.000, 0.0,  0.0,  0.0,   0.0,  0.0),
            (15,  0.008, 1.5, -1.0,  0.0,   0.0,  0.0),
            (30,  0.000, 0.0,  0.0,  0.0,   0.0,  0.0),
            (36, -0.004, -0.8, 0.5,  2.5,   0.0,  0.0),
            (41, -0.006, -0.8, 0.5,  2.5, -16.0, 10.0),
            (45, -0.008, -1.0, 0.6,  2.0,   0.0,  0.0),
            (49, -0.006, -0.8, 0.5,  1.5, -14.0,  9.0),
            (54, -0.002, -0.3, 0.2,  0.0,   0.0,  0.0),
            (e,   0.000, 0.0,  0.0,  0.0,   0.0,  0.0),
        ]
        for f, z, pitch, hpitch, hyaw, foot_rx, ball_rx in idle_frames:
            breath_arm = z * 180.0  # subtle +/-1.4 deg shoulder lift with breath
            key_pose(
                a,
                f,
                pelvis_loc=(0.0, 0.0, z),
                pose_rot_deg={
                    "pelvis": (0.0, 0.0, 0.0),
                    "spine_01": (pitch * 0.6, 0.0, 0.0),
                    "spine_02": (pitch * 0.8, 0.0, 0.0),
                    "spine_03": (pitch * 0.5, 0.0, 0.0),
                    "neck_01": (hpitch * 0.4, hyaw * 0.3, 0.0),
                    "head": (hpitch, hyaw, 0.0),
                    "clavicle_l": (0.0, 0.0, 3.0 + breath_arm * 0.5),
                    "upperarm_l": (-28.0 + breath_arm, 12.0, 26.0),
                    "lowerarm_l": (-72.0, 18.0, 44.0),
                    "hand_l": (-8.0, 0.0, 8.0),
                    "clavicle_r": (0.0, 0.0, -3.0 - breath_arm * 0.5),
                    "upperarm_r": (-24.0 + breath_arm, -12.0, -28.0),
                    "lowerarm_r": (-66.0, -16.0, -48.0),
                    "hand_r": (-8.0, 0.0, -8.0),
                    "foot_r": (foot_rx, 0.0, 0.0),
                    "ball_r": (ball_rx, 0.0, 0.0),
                },
                key_all_bones=True,
            )

    def walk_fn(a, s, e):
        q1, mid, q3 = 9, 17, 25
        for f, leg, arm, bob, twist in (
            (s, 26, 22, 0.0, 6),
            (q1, 0, 0, 0.035, 0),
            (mid, -26, -22, 0.0, -6),
            (q3, 0, 0, 0.035, 0),
            (e, 26, 22, 0.0, 6),
        ):
            key_pose(
                a,
                f,
                pelvis_loc=(0.0, 0.0, bob),
                pose_rot_deg={
                    "pelvis": (0.0, twist, 0.0),
                    "spine_02": (3.0, -twist, 0.0),
                    "thigh_l": (leg, 0.0, 0.0),
                    "thigh_r": (-leg, 0.0, 0.0),
                    "calf_l": (max(0.0, -leg * 0.6), 0.0, 0.0),
                    "calf_r": (max(0.0, leg * 0.6), 0.0, 0.0),
                    "upperarm_l": (-arm, 0.0, -3.0),
                    "upperarm_r": (arm, 0.0, 3.0),
                    "lowerarm_l": (12.0, 0.0, 0.0),
                    "lowerarm_r": (12.0, 0.0, 0.0),
                },
            )

    def dig_fn(a, s, e):
        # Wind up -> strike down -> follow-through -> recover
        keys = [
            (s, 0.0, 5.0, -10.0, -15.0, 10.0),
            (12, 0.02, -18.0, -68.0, -55.0, -25.0),
            (20, -0.05, 34.0, 48.0, 42.0, 28.0),
            (28, -0.03, 24.0, 30.0, 28.0, 18.0),
            (e, 0.0, 5.0, -10.0, -15.0, 10.0),
        ]
        for f, z, spine, uarm_r, uarm_l, elbow in keys:
            key_pose(
                a,
                f,
                pelvis_loc=(0.0, 0.0, z),
                pose_rot_deg={
                    "spine_01": (spine * 0.6, 0.0, 0.0),
                    "spine_02": (spine * 0.5, -10.0 if f == 12 else 0.0, 0.0),
                    "head": (-spine * 0.3, 0.0, 0.0),
                    "upperarm_r": (uarm_r, 0.0, 10.0),
                    "lowerarm_r": (elbow, 0.0, 0.0),
                    "upperarm_l": (uarm_l, 0.0, -10.0),
                    "lowerarm_l": (elbow, 0.0, 0.0),
                },
            )

    def attack_fn(a, s, e):
        keys = [
            (s, 0.0, 0.0, 0.0, 0.0, 0.0),
            (8, 0.02, -26.0, -12.0, -78.0, -35.0),
            (14, -0.03, 30.0, 24.0, 62.0, 20.0),
            (21, -0.01, 14.0, 12.0, 32.0, 10.0),
            (e, 0.0, 0.0, 0.0, 0.0, 0.0),
        ]
        for f, z, twist, pitch, arm_r, elbow_r in keys:
            key_pose(
                a,
                f,
                pelvis_loc=(0.0, 0.0, z),
                pose_rot_deg={
                    "spine_01": (pitch * 0.5, twist * 0.5, 0.0),
                    "spine_02": (pitch * 0.6, twist * 0.7, 0.0),
                    "upperarm_r": (arm_r, -12.0, 15.0),
                    "lowerarm_r": (elbow_r, 0.0, 0.0),
                    "upperarm_l": (16.0, 0.0, -14.0),
                    "thigh_l": (12.0 if f == 14 else 0.0, 0.0, 0.0),
                    "thigh_r": (-14.0 if f == 14 else 0.0, 0.0, 0.0),
                },
            )

    def hit_react_fn(a, s, e):
        keys = [
            (s, 0.0, 0.0, 0.0),
            (5, -0.02, -24.0, -18.0),
            (10, -0.01, -12.0, -8.0),
            (e, 0.0, 0.0, 0.0),
        ]
        for f, z, spine_p, head_p in keys:
            key_pose(
                a,
                f,
                pelvis_loc=(0.0, 0.0, z),
                pose_rot_deg={
                    "spine_01": (spine_p * 0.6, 0.0, 0.0),
                    "spine_02": (spine_p * 0.6, 0.0, 0.0),
                    "head": (head_p, 0.0, 8.0 if f == 5 else 0.0),
                    "upperarm_l": (-22.0 if f == 5 else 0.0, 0.0, -18.0 if f == 5 else -4.0),
                    "upperarm_r": (-22.0 if f == 5 else 0.0, 0.0, 18.0 if f == 5 else 4.0),
                },
            )

    def death_fn(a, s, e):
        keys = [
            (s, 0.0, 0.0, 0.0, 0.0),
            (12, -0.08, -18.0, 18.0, 12.0),
            (26, -0.35, -52.0, 32.0, -28.0),
            (e, -0.58, -86.0, 10.0, -48.0),
        ]
        for f, z, pelvis_rx, knee, arm in keys:
            key_pose(
                a,
                f,
                pelvis_loc=(0.0, 0.0, z),
                pose_rot_deg={
                    "pelvis": (pelvis_rx, 0.0, 0.0),
                    "spine_02": (-10.0 if f > s else 0.0, 0.0, 6.0 if f == e else 0.0),
                    "calf_l": (knee, 0.0, 0.0),
                    "calf_r": (knee * 0.8, 0.0, 0.0),
                    "upperarm_l": (arm, 0.0, -30.0 if f == e else -5.0),
                    "upperarm_r": (arm * 0.9, 0.0, 36.0 if f == e else 5.0),
                },
            )

    def celebrate_fn(a, s, e):
        keys = [
            (s, 0.0, 0.0, -20.0),
            (12, 0.08, -8.0, -135.0),
            (24, 0.02, 0.0, -110.0),
            (36, 0.08, -8.0, -135.0),
            (e, 0.0, 0.0, -20.0),
        ]
        for f, z, spine_p, arm_x in keys:
            key_pose(
                a,
                f,
                pelvis_loc=(0.0, 0.0, z),
                pose_rot_deg={
                    "spine_02": (spine_p, 0.0, 0.0),
                    "head": (spine_p * 0.8, 0.0, 0.0),
                    "upperarm_l": (arm_x, 0.0, -18.0),
                    "upperarm_r": (arm_x, 0.0, 18.0),
                    "lowerarm_l": (-18.0, 0.0, 0.0),
                    "lowerarm_r": (-18.0, 0.0, 0.0),
                },
            )

    def annoyed_fn(a, s, e):
        keys = [
            (s, 0.0, 0.0, 0.0),
            (10, 0.0, -24.0, 10.0),
            (20, 0.0, 24.0, 10.0),
            (30, 0.0, -18.0, 12.0),
            (e, 0.0, 0.0, 0.0),
        ]
        for f, z, head_yaw, spine_p in keys:
            key_pose(
                a,
                f,
                pelvis_loc=(0.0, 0.0, z),
                pose_rot_deg={
                    "spine_02": (spine_p, 0.0, 0.0),
                    "head": (6.0 if f not in (s, e) else 0.0, head_yaw, 0.0),
                    "upperarm_l": (12.0, 0.0, -28.0 if f not in (s, e) else -4.0),
                    "upperarm_r": (12.0, 0.0, 28.0 if f not in (s, e) else 4.0),
                    "lowerarm_l": (-55.0 if f not in (s, e) else 0.0, 0.0, 0.0),
                    "lowerarm_r": (-55.0 if f not in (s, e) else 0.0, 0.0, 0.0),
                },
            )

    generators = {
        "Idle": idle_fn,
        "Walk": walk_fn,
        "Dig": dig_fn,
        "Attack": attack_fn,
        "HitReact": hit_react_fn,
        "Death": death_fn,
        "Celebrate": celebrate_fn,
        "Annoyed": annoyed_fn,
    }

    for act_name, (start, end, _loop) in ACTION_SPECS.items():
        act = author_action(bpy, arm_obj, act_name, start, end, generators[act_name])
        created.append((act.name, start, end))

    # Keep all NLA tracks muted so bake_anim_use_all_actions exports isolated actions without bleed
    for track in arm_obj.animation_data.nla_tracks:
        track.mute = True
    arm_obj.animation_data.action = bpy.data.actions["Idle"]
    reset_pose(arm_obj)
    return created


def main():
    args = parse_args()
    check_not_held(args.inp)

    if not os.path.isfile(args.inp):
        print(f"[ERROR] Input file not found: {args.inp}", file=sys.stderr)
        raise SystemExit(1)

    asset_id = os.path.splitext(os.path.basename(args.inp))[0]
    out_path = args.out or os.path.join(r"M:\DevilApproaches_Masters\rigged", f"{asset_id}.fbx")
    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)

    target_height_m = args.height_m if args.height_m is not None else PROFILE_HEIGHTS_M[args.profile]

    import bpy

    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 1.0
    bpy.context.scene.render.fps = FPS

    mesh_obj = import_source_meshes(bpy, args.inp)
    mesh_obj.name = f"{asset_id}_Mesh"

    bmin, bmax = normalize_mesh(bpy, mesh_obj, target_height_m)
    tris_before, tris_after = decimate_if_needed(bpy, mesh_obj, args.target_tris)

    arm_obj = build_humanoid_armature(bpy, f"{asset_id}_Armature", bmin, bmax)
    bind_method, weighted_verts, total_verts = bind_mesh_to_armature(bpy, mesh_obj, arm_obj)
    actions = build_actions(bpy, arm_obj)

    bpy.context.scene.frame_start = 1
    bpy.context.scene.frame_end = 60

    reset_pose(arm_obj)
    bpy.ops.object.select_all(action="DESELECT")
    arm_obj.select_set(True)
    mesh_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj

    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        object_types={"ARMATURE", "MESH"},
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_ALL",
        global_scale=1.0,
        axis_forward="-Y",
        axis_up="Z",
        primary_bone_axis="Y",
        secondary_bone_axis="X",
        armature_nodetype="NULL",
        add_leaf_bones=False,
        bake_anim=True,
        bake_anim_use_all_bones=True,
        bake_anim_use_nla_strips=False,
        bake_anim_use_all_actions=True,
        bake_anim_force_startend_keying=True,
        bake_anim_step=1.0,
        bake_anim_simplify_factor=0.0,
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
    )

    fbx_size = os.path.getsize(out_path) if os.path.isfile(out_path) else 0
    print(f"=== RIG PREP COMPLETE: {asset_id} ===")
    print(f"  Profile/Height : {args.profile} ({bmax.z - bmin.z:.3f} m, Z min={bmin.z:.4f})")
    print(f"  Triangles      : {tris_before} -> {tris_after}")
    print(f"  Bones          : {len(arm_obj.data.bones)}")
    print(f"  Skinning       : {bind_method} ({weighted_verts}/{total_verts} verts weighted)")
    print(f"  Actions ({len(actions)})    : " + ", ".join(f"{n}[{s}-{e}]" for n, s, e in actions))
    print(f"  Exported FBX   : {out_path} ({fbx_size} bytes)")


if __name__ == "__main__":
    main()
