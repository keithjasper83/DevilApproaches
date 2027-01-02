"""Reusable Gothic architectural geometry kit for Blender 5.3+ bmesh builders.

Provides:
  - Lathed 2D (radius, z) profiles for gothic plinths, torus/scotia moldings,
    capitals, brazier bowls, lantern caps, and vascular collars.
  - Beveled masonry boxes & sharp-edge beveling.
  - Reusable sub-assemblies: molded pointed arches with voussoirs, clustered piers,
    braziers, hanging lanterns, and rose windows.
  - Shading (angle-based smooth/flat) & box-projected UVs.
  - Separated lighting hook metadata export (JSON).
"""
import json
import math
import os
import bmesh
from mathutils import Euler, Matrix, Vector


def _tag_faces(bm, verts, mat_idx, smooth=False):
    vset = set(verts)
    for f in bm.faces:
        if all(v in vset for v in f.verts):
            f.material_index = mat_idx
            f.smooth = smooth


def add_box(bm, center, size, mat_idx=0, rot_euler=(0.0, 0.0, 0.0), smooth=False):
    sx, sy, sz = size
    mat = Matrix.Translation(Vector(center)) @ Euler(rot_euler, "XYZ").to_matrix().to_4x4() @ Matrix.Diagonal((sx, sy, sz, 1.0))
    ret = bmesh.ops.create_cube(bm, size=1.0, matrix=mat)
    _tag_faces(bm, ret["verts"], mat_idx, smooth=smooth)
    return ret["verts"]


def add_beveled_box(bm, center, size, mat_idx=0, rot_euler=(0.0, 0.0, 0.0), bevel_w=0.012, bevel_segs=2):
    verts = add_box(bm, center, size, mat_idx=mat_idx, rot_euler=rot_euler, smooth=False)
    vset = set(verts)
    edges = [e for e in bm.edges if e.verts[0] in vset and e.verts[1] in vset]
    if edges and bevel_w > 0.0:
        bmesh.ops.bevel(
            bm,
            geom=edges,
            offset=bevel_w,
            offset_type="OFFSET",
            segments=bevel_segs,
            profile=0.5,
            affect="EDGES",
            clamp_overlap=True,
        )
    return verts


def add_cylinder(bm, center, radius, depth, segs=16, mat_idx=0, rot_euler=(0.0, 0.0, 0.0), smooth=True):
    mat = Matrix.Translation(Vector(center)) @ Euler(rot_euler, "XYZ").to_matrix().to_4x4()
    ret = bmesh.ops.create_cone(
        bm,
        cap_ends=True,
        cap_tris=False,
        segments=segs,
        radius1=radius,
        radius2=radius,
        depth=depth,
        matrix=mat,
    )
    _tag_faces(bm, ret["verts"], mat_idx, smooth=smooth)
    return ret["verts"]


def add_lathed_profile(bm, center, profile_rz, segs=24, mat_idx=0, rot_euler=(0.0, 0.0, 0.0), smooth=True):
    """Revolve a 2D [(radius, z), ...] profile around local Z at `center`."""
    if len(profile_rz) < 2:
        return []
    xf = Matrix.Translation(Vector(center)) @ Euler(rot_euler, "XYZ").to_matrix().to_4x4()
    rings = []
    for r, z in profile_rz:
        if r <= 1e-5:
            v = bm.verts.new(xf @ Vector((0.0, 0.0, z)))
            rings.append([v])
        else:
            ring = []
            for i in range(segs):
                ang = (2.0 * math.pi * i) / segs
                ring.append(bm.verts.new(xf @ Vector((math.cos(ang) * r, math.sin(ang) * r, z))))
            rings.append(ring)

    all_verts = [v for r in rings for v in r]
    for idx in range(len(rings) - 1):
        r0 = rings[idx]
        r1 = rings[idx + 1]
        if len(r0) == 1 and len(r1) == 1:
            continue
        elif len(r0) == 1:
            c = r0[0]
            for i in range(segs):
                f = bm.faces.new((c, r1[i], r1[(i + 1) % segs]))
                f.material_index = mat_idx
                f.smooth = smooth
        elif len(r1) == 1:
            c = r1[0]
            for i in range(segs):
                f = bm.faces.new((r0[i], r0[(i + 1) % segs], c))
                f.material_index = mat_idx
                f.smooth = smooth
        else:
            for i in range(segs):
                ni = (i + 1) % segs
                f = bm.faces.new((r0[i], r0[ni], r1[ni], r1[i]))
                f.material_index = mat_idx
                f.smooth = smooth

    # Cap open ends if bottom/top radius > 0
    if len(rings[0]) > 1:
        f = bm.faces.new(list(reversed(rings[0])))
        f.material_index = mat_idx
        f.smooth = False
    if len(rings[-1]) > 1:
        f = bm.faces.new(rings[-1])
        f.material_index = mat_idx
        f.smooth = False
    return all_verts


def bevel_sharp_edges(bm, width=0.014, segments=2, angle_rad=0.45):
    sharp = [e for e in bm.edges if not e.is_boundary and e.calc_face_angle(0.0) > angle_rad]
    if sharp and width > 0.0:
        bmesh.ops.bevel(
            bm,
            geom=sharp,
            offset=width,
            offset_type="OFFSET",
            segments=segments,
            profile=0.5,
            affect="EDGES",
            clamp_overlap=True,
        )


def apply_shading_and_uvs(bm, uv_scale=0.5, smooth_angle_deg=38.0):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    cos_thresh = math.cos(math.radians(smooth_angle_deg))
    for f in bm.faces:
        # Smooth if any adjacent face meets at a shallow angle
        has_smooth_neighbor = False
        for e in f.edges:
            if len(e.link_faces) == 2:
                other = e.link_faces[0] if e.link_faces[1] == f else e.link_faces[1]
                if f.normal.dot(other.normal) >= cos_thresh:
                    has_smooth_neighbor = True
                    break
        f.smooth = has_smooth_neighbor

    uv_layer = bm.loops.layers.uv.verify()
    for face in bm.faces:
        n = face.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for loop in face.loops:
            co = loop.vert.co
            if az >= ax and az >= ay:
                u, v = co.x * uv_scale, co.y * uv_scale
            elif ax >= ay and ax >= az:
                u, v = co.y * uv_scale, co.z * uv_scale
            else:
                u, v = co.x * uv_scale, co.z * uv_scale
            loop[uv_layer].uv = (u, v)


def add_molded_pointed_arch(bm, x_pos, y_center, half_span, spring_z, apex_z, depth, thickness, segs_per_side=14, mat_idx=1, add_voussoirs=False):
    for side in (-1.0, 1.0):
        for i in range(segs_per_side):
            t0 = i / segs_per_side
            t1 = (i + 1) / segs_per_side
            y0 = y_center + side * half_span * (1.0 - t0)
            z0 = spring_z + (apex_z - spring_z) * math.sin(t0 * math.pi * 0.5)
            y1 = y_center + side * half_span * (1.0 - t1)
            z1 = spring_z + (apex_z - spring_z) * math.sin(t1 * math.pi * 0.5)
            ym = 0.5 * (y0 + y1)
            zm = 0.5 * (z0 + z1)
            seg_len = math.hypot(y1 - y0, z1 - z0) * 1.06
            ang = math.atan2(z1 - z0, y1 - y0)
            add_box(bm, (x_pos, ym, zm), (depth, seg_len, thickness), mat_idx=mat_idx, rot_euler=(ang, 0.0, 0.0))
            if add_voussoirs and i % 2 == 1:
                add_box(bm, (x_pos - 0.03, ym, zm), (depth + 0.08, seg_len * 0.34, thickness + 0.08), mat_idx=mat_idx, rot_euler=(ang, 0.0, 0.0))
    # Sculpted keystone
    add_box(bm, (x_pos - 0.04, y_center, apex_z + 0.06), (depth + 0.14, 0.30, 0.36), mat_idx=mat_idx)


def add_clustered_pier_assembly(bm, x_pos, y_pos, height, mat_trim=1, mat_dark=0):
    # Lathed octagonal gothic plinth & torus/scotia base
    plinth_prof = [
        (0.46, 0.00), (0.46, 0.24), (0.42, 0.28), (0.40, 0.42),
        (0.43, 0.47), (0.37, 0.52), (0.34, 0.58), (0.00, 0.58),
    ]
    add_lathed_profile(bm, (x_pos, y_pos, 0.0), plinth_prof, segs=8, mat_idx=mat_dark, smooth=False)
    # 3 smooth colonnette shafts
    for dy in (-0.18, 0.0, 0.18):
        add_cylinder(bm, (x_pos - 0.16, y_pos + dy, height * 0.5), 0.09, height - 0.62, segs=16, mat_idx=mat_trim, smooth=True)
    # Lathed bell capital & abacus
    cap_prof = [
        (0.32, height - 0.38), (0.35, height - 0.30), (0.44, height - 0.18),
        (0.48, height - 0.10), (0.48, height), (0.00, height),
    ]
    add_lathed_profile(bm, (x_pos, y_pos, 0.0), cap_prof, segs=8, mat_idx=mat_trim, smooth=False)


def add_brazier_assembly(bm, x_pos, y_pos, z_base=0.0, mat_stone=0, mat_iron=2, mat_ember=3, name="Brazier"):
    stone_prof = [(0.28, 0.0), (0.28, 0.08), (0.22, 0.14), (0.0, 0.14)]
    add_lathed_profile(bm, (x_pos, y_pos, z_base), stone_prof, segs=12, mat_idx=mat_stone, smooth=False)
    iron_prof = [
        (0.14, 0.14), (0.08, 0.22), (0.06, 0.68), (0.14, 0.76),
        (0.26, 0.84), (0.28, 0.92), (0.22, 0.92), (0.16, 0.82), (0.0, 0.82),
    ]
    add_lathed_profile(bm, (x_pos, y_pos, z_base), iron_prof, segs=16, mat_idx=mat_iron, smooth=True)
    ember_prof = [(0.0, 0.83), (0.18, 0.86), (0.14, 0.93), (0.0, 0.96)]
    add_lathed_profile(bm, (x_pos, y_pos, z_base), ember_prof, segs=12, mat_idx=mat_ember, smooth=True)
    return {
        "name": name,
        "type": "PointLight",
        "location": [round(x_pos, 3), round(y_pos, 3), round(z_base + 1.05, 3)],
        "color": [1.0, 0.42, 0.12],
        "radius": 4.5,
    }


def add_hanging_lantern_assembly(bm, x_pos, y_pos, top_z, bot_z, mat_iron=2, mat_ember=3, name="Lantern"):
    z = top_z
    flip = False
    while z > bot_z + 0.45:
        rot = (0.0, 0.0, math.pi * 0.5) if flip else (0.0, 0.0, 0.0)
        add_box(bm, (x_pos, y_pos, z - 0.10), (0.04, 0.10, 0.22), mat_idx=mat_iron, rot_euler=rot)
        z -= 0.18
        flip = not flip
    cap_prof = [(0.0, 0.54), (0.08, 0.46), (0.24, 0.38), (0.24, 0.34), (0.0, 0.34)]
    add_lathed_profile(bm, (x_pos, y_pos, bot_z), cap_prof, segs=8, mat_idx=mat_iron, smooth=False)
    bot_prof = [(0.0, 0.0), (0.18, 0.04), (0.22, 0.08), (0.0, 0.08)]
    add_lathed_profile(bm, (x_pos, y_pos, bot_z), bot_prof, segs=8, mat_idx=mat_iron, smooth=False)
    add_cylinder(bm, (x_pos, y_pos, bot_z + 0.21), 0.12, 0.24, segs=12, mat_idx=mat_ember, smooth=True)
    for i in range(8):
        ang = (2.0 * math.pi * i) / 8.0
        add_box(bm, (x_pos + math.cos(ang) * 0.18, y_pos + math.sin(ang) * 0.18, bot_z + 0.21), (0.03, 0.03, 0.28), mat_idx=mat_iron)
    return {
        "name": name,
        "type": "PointLight",
        "location": [round(x_pos, 3), round(y_pos, 3), round(bot_z + 0.21, 3)],
        "color": [1.0, 0.52, 0.18],
        "radius": 5.5,
    }


def add_rose_window_assembly(bm, x_pos, y_center, z_center, mat_trim=1, mat_iron=2):
    for seg in range(32):
        ang = (2.0 * math.pi * seg) / 32.0
        ca, sa = math.cos(ang), math.sin(ang)
        add_box(bm, (x_pos, y_center + ca * 1.18, z_center + sa * 1.18), (0.24, 0.28, 0.14), mat_idx=mat_trim, rot_euler=(ang + math.pi * 0.5, 0.0, 0.0))
        add_box(bm, (x_pos + 0.02, y_center + ca * 0.58, z_center + sa * 0.58), (0.16, 0.15, 0.09), mat_idx=mat_iron, rot_euler=(ang + math.pi * 0.5, 0.0, 0.0))
        if seg % 2 == 0:
            add_box(bm, (x_pos + 0.01, y_center + ca * 0.90, z_center + sa * 0.90), (0.14, 0.12, 0.12), mat_idx=mat_trim, rot_euler=(ang + math.pi * 0.25, 0.0, 0.0))
    for spoke in range(12):
        ang = (2.0 * math.pi * spoke) / 12.0
        ca, sa = math.cos(ang), math.sin(ang)
        add_box(bm, (x_pos + 0.01, y_center + ca * 0.60, z_center + sa * 0.60), (0.12, 1.12, 0.07), mat_idx=mat_trim, rot_euler=(ang, 0.0, 0.0))
    # Lathed central oculus
    oculus_prof = [(0.18, -0.08), (0.22, 0.0), (0.18, 0.08), (0.0, 0.08)]
    add_lathed_profile(bm, (x_pos, y_center, z_center), oculus_prof, segs=16, mat_idx=mat_trim, rot_euler=(0.0, math.pi * 0.5, 0.0), smooth=True)


def write_lighting_hooks(hooks, out_json_path):
    os.makedirs(os.path.dirname(out_json_path), exist_ok=True)
    with open(out_json_path, "w", encoding="utf-8") as f:
        json.dump({"lighting_hooks": hooks}, f, indent=2)
