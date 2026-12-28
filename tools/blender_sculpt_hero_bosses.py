"""ZBrush-style Voxel-Fused & Hard-Surface Gothic Sculptor, Rigger, Animator,
FBX Exporter, and 1920x1080 Cycles Studio Renderer for Blender 5.3.

Regenerates ONLY the two requested hero characters to AAA dark-gothic standard:
  1. BOSS_10_BELLBACK  — The Bellback (First Campaign Boss, Mission 10)
  2. DEVIL_OVERLORD    — The Devil Himself (4.0m Arch-Fiend Sovereign of the Deephold)

Key architectural upgrades over primitive blockouts:
  - Continuous Voxel-Remeshed (0.013m-0.015m) + Corrective-Smoothed anatomical musculature
    with 3D Voronoi/Musgrave dermal hide & muscle-striation displacement (zero floating balls/tubes)
  - Boolean-chiseled battle cracks, raised gothic ribs, rivet bands, forged iron chains,
    and beveled blackened-steel / aged-verdigris-bronze armor plates
  - Zero waxy SSS blowout; dark volcanic charcoal-crimson & slate-basalt PBR materials
    matching M:\\DevilApproaches_Masters\\concepts\\CHR_C02_COMMANDER_MASTER.png
  - Exact camera frustum vertex-projection solver so each character fills ~84% of 1920x1080
    with zero head/horn/wing cropping
  - Full armature skinning + muted-NLA Idle/Walk/Attack/Death actions (zero Death bleed)
  - 100% original procedural geometry (C06 and S39 provenance holds strictly enforced)
"""
import argparse
import math
import os
import sys


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    p = argparse.ArgumentParser()
    p.add_argument("--out-fbx", default=r"M:\DevilApproaches_Masters\rigged_cast")
    p.add_argument(
        "--out-renders",
        default=r"C:\Users\Keith\.gemini\antigravity\brain\348c88fd-cb07-4ad9-a22c-fa6296b36fab\cast_1080p",
    )
    return p.parse_args(argv)


# ==============================================================================
# DARK-GOTHIC PBR MATERIAL LIBRARY (CYCLES + FBX SAFE, ZERO WAXY SSS)
# ==============================================================================


def build_pbr_material(
    bpy,
    name,
    base_rgb,
    edge_rgb,
    cavity_rgb,
    metallic=0.0,
    roughness=0.52,
    bump_scale=24.0,
    bump_strength=0.40,
    voronoi_weight=0.35,
    pointiness_low=0.495,
    pointiness_high=0.61,
    emissive_rgb=None,
    emissive_strength=0.0,
):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    mat.diffuse_color = (*base_rgb, 1.0)
    mat.metallic = metallic
    mat.roughness = roughness

    nt = mat.node_tree
    nodes = nt.nodes
    links = nt.links
    nodes.clear()

    out = nodes.new("ShaderNodeOutputMaterial")
    out.location = (820, 0)

    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.location = (480, 0)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    if "IOR" in bsdf.inputs:
        bsdf.inputs["IOR"].default_value = 1.48
    links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])

    if emissive_rgb is not None and emissive_strength > 0.0:
        bsdf.inputs["Base Color"].default_value = (*base_rgb, 1.0)
        if "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = (*emissive_rgb, 1.0)
            bsdf.inputs["Emission Strength"].default_value = emissive_strength
        return mat

    tex_coord = nodes.new("ShaderNodeTexCoord")
    tex_coord.location = (-900, 0)

    # Fine micro-grain noise + scratch/scale Voronoi
    noise = nodes.new("ShaderNodeTexNoise")
    noise.location = (-620, 160)
    noise.inputs["Scale"].default_value = bump_scale
    noise.inputs["Detail"].default_value = 12.0
    noise.inputs["Roughness"].default_value = 0.68
    links.new(tex_coord.outputs["Object"], noise.inputs["Vector"])

    noise_macro = nodes.new("ShaderNodeTexNoise")
    noise_macro.location = (-620, -340)
    noise_macro.inputs["Scale"].default_value = bump_scale * 0.22
    noise_macro.inputs["Detail"].default_value = 5.0
    noise_macro.inputs["Roughness"].default_value = 0.55
    links.new(tex_coord.outputs["Object"], noise_macro.inputs["Vector"])

    vor = nodes.new("ShaderNodeTexVoronoi")
    vor.location = (-620, -90)
    vor.inputs["Scale"].default_value = bump_scale * 1.45
    links.new(tex_coord.outputs["Object"], vor.inputs["Vector"])

    mix_h = nodes.new("ShaderNodeMix")
    mix_h.data_type = "FLOAT"
    mix_h.location = (-340, -20)
    mix_h.inputs["Factor"].default_value = voronoi_weight
    links.new(noise.outputs["Fac"], mix_h.inputs[2])
    links.new(vor.outputs["Distance"], mix_h.inputs[3])

    geom = nodes.new("ShaderNodeNewGeometry")
    geom.location = (-620, 400)

    ao = nodes.new("ShaderNodeAmbientOcclusion")
    ao.location = (-620, 580)
    ao.samples = 8
    ao.inputs["Distance"].default_value = 0.28

    # Deep gothic crevice darkening / verdigris pooling
    ramp_ao = nodes.new("ShaderNodeValToRGB")
    ramp_ao.location = (-320, 540)
    ramp_ao.color_ramp.elements[0].position = 0.20
    ramp_ao.color_ramp.elements[0].color = (*cavity_rgb, 1.0)
    ramp_ao.color_ramp.elements[1].position = 0.80
    ramp_ao.color_ramp.elements[1].color = (*base_rgb, 1.0)
    links.new(ao.outputs["AO"], ramp_ao.inputs["Fac"])

    # Macro mottling between cavity and base so flat surfaces still have rich tonal variation
    mix_macro = nodes.new("ShaderNodeMix")
    mix_macro.data_type = "RGBA"
    mix_macro.location = (-60, 480)
    mix_macro.inputs["Factor"].default_value = 0.24
    links.new(ramp_ao.outputs["Color"], mix_macro.inputs[6])
    mix_macro.inputs[7].default_value = (
        base_rgb[0] * 0.65 + cavity_rgb[0] * 0.35,
        base_rgb[1] * 0.65 + cavity_rgb[1] * 0.35,
        base_rgb[2] * 0.65 + cavity_rgb[2] * 0.35,
        1.0,
    )
    links.new(noise_macro.outputs["Fac"], mix_macro.inputs["Factor"])

    # Crisp worn metallic / dry-brushed ridge highlight via Pointiness
    ramp_pt = nodes.new("ShaderNodeValToRGB")
    ramp_pt.location = (-320, 310)
    ramp_pt.color_ramp.elements[0].position = pointiness_low
    ramp_pt.color_ramp.elements[0].color = (0.0, 0.0, 0.0, 1.0)
    ramp_pt.color_ramp.elements[1].position = pointiness_high
    ramp_pt.color_ramp.elements[1].color = (1.0, 1.0, 1.0, 1.0)
    links.new(geom.outputs["Pointiness"], ramp_pt.inputs["Fac"])

    mix_col = nodes.new("ShaderNodeMix")
    mix_col.data_type = "RGBA"
    mix_col.location = (180, 360)
    links.new(ramp_pt.outputs["Color"], mix_col.inputs["Factor"])
    links.new(mix_macro.outputs[2], mix_col.inputs[6])
    mix_col.inputs[7].default_value = (*edge_rgb, 1.0)
    links.new(mix_col.outputs[2], bsdf.inputs["Base Color"])

    # Roughness variation (worn edges slightly shinier, cavities rougher)
    map_r = nodes.new("ShaderNodeMapRange")
    map_r.location = (160, 80)
    map_r.inputs["From Min"].default_value = 0.0
    map_r.inputs["From Max"].default_value = 1.0
    map_r.inputs["To Min"].default_value = max(0.10, roughness - 0.16)
    map_r.inputs["To Max"].default_value = min(0.95, roughness + 0.16)
    links.new(mix_h.outputs[0], map_r.inputs["Value"])
    links.new(map_r.outputs["Result"], bsdf.inputs["Roughness"])

    bump = nodes.new("ShaderNodeBump")
    bump.location = (180, -140)
    bump.inputs["Strength"].default_value = bump_strength
    bump.inputs["Distance"].default_value = 0.025
    links.new(mix_h.outputs[0], bump.inputs["Height"])
    links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])

    return mat


# ==============================================================================
# SCULPTURAL BUILDING BLOCKS (ANATOMY MASSES -> VOXEL REMESH FUSION + HARD ARMOR)
# ==============================================================================


def add_muscle_mass(bpy, name, center, radii, rot_deg=(0, 0, 0), taper_z=0.0, flatten_back=0.0, subdiv=3):
    """Create an oriented anatomical muscle mass (supports flat slab pecs, tapered deltoids, jaws)."""
    import bmesh
    from mathutils import Euler, Vector

    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=subdiv, radius=1.0)
    eul = Euler(tuple(math.radians(a) for a in rot_deg), "XYZ")
    c_vec = Vector(center)
    rx, ry, rz = radii

    for v in bm.verts:
        nx, ny, nz = v.co.x, v.co.y, v.co.z
        # Optional vertical taper (e.g. wider at top or bottom)
        tz = 1.0 + taper_z * nz
        px = nx * rx * tz
        py = ny * ry * tz
        if flatten_back > 0.0 and ny > 0.0:
            py *= 1.0 - flatten_back
        pz = nz * rz
        p = Vector((px, py, pz))
        p.rotate(eul)
        v.co = c_vec + p

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def make_lofted_tube(
    bpy,
    name,
    points_radii,
    segs_u=20,
    mat=None,
    cap_ends=True,
    ridge_amp=0.0,
    ridge_freq=6,
    annular_amp=0.0,
    annular_freq=18.0,
):
    """Create an organic lofted limb/horn/spine mesh with parallel-transport frames (zero twist)."""
    import bmesh
    from mathutils import Vector

    bm = bmesh.new()
    rings = []
    n = len(points_radii)

    prev_t = None
    prev_side = None
    for i, item in enumerate(points_radii):
        x, y, z = item[0], item[1], item[2]
        rx = item[3]
        ry = item[4] if len(item) > 4 else rx
        p = Vector((x, y, z))
        if i == 0:
            tangent = Vector(points_radii[1][:3]) - p
        elif i == n - 1:
            tangent = p - Vector(points_radii[i - 1][:3])
        else:
            tangent = Vector(points_radii[i + 1][:3]) - Vector(points_radii[i - 1][:3])
        if tangent.length < 1e-6:
            tangent = Vector((0, 0, 1))
        tangent.normalize()

        if prev_side is None:
            up_ref = Vector((0, 1, 0)) if abs(tangent.y) < 0.88 else Vector((1, 0, 0))
            side = tangent.cross(up_ref).normalized()
        else:
            # Parallel transport previous side vector so sweeping 3D horns never twist/pinch!
            rot_q = prev_t.rotation_difference(tangent)
            side = (rot_q @ prev_side).normalized()
            side = (side - tangent * side.dot(tangent)).normalized()
        bnorm = side.cross(tangent).normalized()
        prev_t = tangent
        prev_side = side

        t_frac = i / max(1, n - 1)
        ann = 1.0 + annular_amp * math.sin(t_frac * math.tau * annular_freq) * (1.0 - 0.55 * t_frac)

        ring = []
        for j in range(segs_u):
            ang = (j / segs_u) * math.tau
            r_mod = ann * (1.0 + ridge_amp * math.cos(ang * ridge_freq))
            v_pos = p + side * (math.cos(ang) * rx * r_mod) + bnorm * (math.sin(ang) * ry * r_mod)
            ring.append(bm.verts.new(v_pos))
        rings.append(ring)

    for i in range(n - 1):
        r0, r1 = rings[i], rings[i + 1]
        for j in range(segs_u):
            jn = (j + 1) % segs_u
            bm.faces.new([r0[j], r0[jn], r1[jn], r1[j]])

    if cap_ends and n >= 2:
        c0 = bm.verts.new(Vector(points_radii[0][:3]))
        for j in range(segs_u):
            jn = (j + 1) % segs_u
            bm.faces.new([rings[0][jn], rings[0][j], c0])
        c1 = bm.verts.new(Vector(points_radii[-1][:3]))
        for j in range(segs_u):
            jn = (j + 1) % segs_u
            bm.faces.new([rings[-1][j], rings[-1][jn], c1])

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for poly in mesh.polygons:
        poly.use_smooth = True

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    if mat:
        obj.data.materials.append(mat)
    return obj


def voxel_fuse_and_sculpt_skin(
    bpy,
    name,
    flesh_objs,
    cutout_objs,
    voxel_size,
    smooth_iters,
    skin_mat,
    disp_amp=0.008,
    disp_freq=9.5,
    decimate_ratio=0.45,
):
    """Join overlapping anatomical muscles into one manifold mesh, voxel-remesh to fuse
    every seam, carve eye/mouth/sternum sockets via Boolean Difference, corrective-smooth
    into realistic tendon/muscle transitions, and displace organic dermal detail!
    """
    import bmesh
    from mathutils import Vector, noise

    bpy.ops.object.select_all(action="DESELECT")
    for o in flesh_objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = flesh_objs[0]
    bpy.ops.object.join()
    body = bpy.context.active_object
    body.name = name

    # 1. Voxel Remesh fuses all muscle masses into a single watertight ZBrush-like clay skin!
    rem = body.modifiers.new("VoxelFuse", "REMESH")
    rem.mode = "VOXEL"
    rem.voxel_size = voxel_size
    rem.use_smooth_shade = True
    bpy.ops.object.modifier_apply(modifier=rem.name)

    # 2. Carve deep eye sockets, snarling mouth cavity, and sternum fissure before smoothing
    for idx, cutter in enumerate(cutout_objs):
        b_mod = body.modifiers.new(f"Carve_{idx}", "BOOLEAN")
        b_mod.operation = "DIFFERENCE"
        b_mod.solver = "FLOAT" if hasattr(b_mod, "solver") else "FAST"
        try:
            b_mod.solver = "EXACT"
        except Exception:
            pass
        b_mod.object = cutter
        bpy.context.view_layer.objects.active = body
        bpy.ops.object.modifier_apply(modifier=b_mod.name)
        bpy.data.objects.remove(cutter, do_unlink=True)

    # Second fine voxel pass + Corrective Smooth so carved sockets have crisp organic rims
    rem2 = body.modifiers.new("VoxelRefine", "REMESH")
    rem2.mode = "VOXEL"
    rem2.voxel_size = voxel_size * 0.92
    rem2.use_smooth_shade = True
    bpy.ops.object.modifier_apply(modifier=rem2.name)

    cs = body.modifiers.new("MuscleBlend", "CORRECTIVE_SMOOTH")
    cs.iterations = smooth_iters
    cs.factor = 0.65
    bpy.ops.object.modifier_apply(modifier=cs.name)

    # 3. Sculpt 3D dermal hide wrinkles, muscle striations, and craggy skin detail along vertex normals
    body.data.calc_loop_triangles()
    bm = bmesh.new()
    bm.from_mesh(body.data)
    bm.verts.ensure_lookup_table()
    bm.normal_update()
    for v in bm.verts:
        p = v.co * disp_freq
        # Ridge-like cellular + turbulent skin displacement
        n1 = noise.noise(p)
        n2 = 1.0 - abs(noise.noise(p * 2.15 + Vector((4.1, 1.7, 2.9))))
        striation = 0.35 * math.sin(v.co.z * 38.0 + n1 * 3.5)
        disp = (n1 * 0.45 + (n2 - 0.65) * 0.55 + striation * 0.25) * disp_amp
        v.co += v.normal * disp
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(body.data)
    bm.free()

    # 4. Optimize triangle count while preserving crisp anatomical curvature for real-time UE5 skinning
    if decimate_ratio < 0.99:
        dec = body.modifiers.new("SkinOpt", "DECIMATE")
        dec.ratio = decimate_ratio
        bpy.ops.object.modifier_apply(modifier=dec.name)

    for poly in body.data.polygons:
        poly.use_smooth = True
    body.data.materials.clear()
    body.data.materials.append(skin_mat)
    return body


def make_gothic_armor_plate(
    bpy,
    name,
    center,
    size_xyz,
    rot_deg=(0, 0, 0),
    arch_bend=0.26,
    point_taper=0.28,
    central_ridge=0.025,
    plate_mat=None,
    trim_mat=None,
    add_rivets=True,
):
    """Build a curved gothic plate with central spine ridge, raised forged trim border, and rivets!"""
    import bmesh
    from mathutils import Euler, Vector

    eul = Euler(tuple(math.radians(a) for a in rot_deg), "XYZ")
    c_vec = Vector(center)
    sx, sy, sz = size_xyz
    nx, ny = 12, 8

    def plate_point(u_t, v_t):
        # Taper toward bottom (v_t = -0.5) into a gothic pointed tip
        bot_factor = max(0.0, 0.5 - v_t)  # 0 at top, 1 at bottom
        w_scale = 1.0 - point_taper * (bot_factor ** 1.4)
        tip_drop = -0.14 * sy * (1.0 - min(1.0, abs(u_t) * 2.0)) ** 1.8 * (bot_factor ** 2.0)
        px = u_t * sx * w_scale
        # Arch curve around limb + crisp central gothic keel ridge!
        ridge = -central_ridge * max(0.0, 1.0 - abs(u_t) * 5.0)
        py = -arch_bend * (4.0 * u_t * u_t) * sx + ridge
        pz = v_t * sy + tip_drop
        return Vector((px, py, pz))

    bm = bmesh.new()
    grid = [[plate_point((ix / nx) - 0.5, (iy / ny) - 0.5) for ix in range(nx + 1)] for iy in range(ny + 1)]
    top_v = [[bm.verts.new(p + Vector((0, -sz * 0.5, 0))) for p in row] for row in grid]
    bot_v = [[bm.verts.new(p + Vector((0, sz * 0.5, 0))) for p in row] for row in grid]

    for iy in range(ny):
        for ix in range(nx):
            bm.faces.new([top_v[iy][ix], top_v[iy][ix + 1], top_v[iy + 1][ix + 1], top_v[iy + 1][ix]])
            bm.faces.new([bot_v[iy][ix], bot_v[iy + 1][ix], bot_v[iy + 1][ix + 1], bot_v[iy][ix + 1]])
    for ix in range(nx):
        bm.faces.new([top_v[0][ix], bot_v[0][ix], bot_v[0][ix + 1], top_v[0][ix + 1]])
        bm.faces.new([top_v[ny][ix], top_v[ny][ix + 1], bot_v[ny][ix + 1], bot_v[ny][ix]])
    for iy in range(ny):
        bm.faces.new([top_v[iy][0], top_v[iy + 1][0], bot_v[iy + 1][0], bot_v[iy][0]])
        bm.faces.new([top_v[iy][nx], bot_v[iy][nx], bot_v[iy + 1][nx], top_v[iy + 1][nx]])

    for v in bm.verts:
        p = v.co.copy()
        p.rotate(eul)
        v.co = c_vec + p
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for poly in mesh.polygons:
        poly.use_smooth = True

    plate_obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(plate_obj)
    bev = plate_obj.modifiers.new("Bevel", "BEVEL")
    bev.width = min(0.010, sz * 0.35)
    bev.segments = 2
    if plate_mat:
        plate_obj.data.materials.append(plate_mat)

    out_objs = [plate_obj]

    # Raised bronze/iron border trim rim around perimeter + corner rivets
    if trim_mat is not None:
        perim_uv = (
            [(-0.5 + i / nx, 0.5) for i in range(nx)]
            + [(0.5, 0.5 - i / ny) for i in range(ny)]
            + [(0.5 - i / nx, -0.5) for i in range(nx)]
            + [(-0.5, -0.5 + i / ny) for i in range(ny)]
        )
        perim_uv.append(perim_uv[0])
        trim_pts = []
        for u_t, v_t in perim_uv:
            lp = plate_point(u_t * 0.96, v_t * 0.95) + Vector((0, -sz * 0.55, 0))
            lp.rotate(eul)
            wp = c_vec + lp
            trim_pts.append((wp.x, wp.y, wp.z, sz * 0.42))
        out_objs.append(make_lofted_tube(bpy, f"{name}_Trim", trim_pts, segs_u=8, mat=trim_mat, cap_ends=True))

        if add_rivets:
            for ru, rv in ((-0.38, 0.38), (0.38, 0.38), (-0.34, -0.28), (0.34, -0.28), (0.0, 0.40)):
                rp = plate_point(ru, rv) + Vector((0, -sz * 0.72, 0))
                rp.rotate(eul)
                riv = add_muscle_mass(bpy, f"{name}_Riv_{ru}_{rv}", c_vec + rp, (sz * 0.55, sz * 0.45, sz * 0.55), subdiv=1)
                for poly in riv.data.polygons:
                    poly.use_smooth = True
                riv.data.materials.append(trim_mat)
                out_objs.append(riv)

    return out_objs


def make_chain_span(bpy, name_prefix, p_start, p_end, sag_z, n_links, link_r, wire_r, mat):
    """Drape realistic alternating 90-degree forged-iron chain links along a catenary curve."""
    from mathutils import Vector

    objs = []
    pa, pb = Vector(p_start), Vector(p_end)
    for i in range(n_links):
        t = i / max(1, n_links - 1)
        pos = pa.lerp(pb, t)
        pos.z -= sag_z * math.sin(t * math.pi)
        t_next = min(1.0, t + 1.0 / max(1, n_links - 1))
        t_prev = max(0.0, t - 1.0 / max(1, n_links - 1))
        p_n = pa.lerp(pb, t_next)
        p_n.z -= sag_z * math.sin(t_next * math.pi)
        p_p = pa.lerp(pb, t_prev)
        p_p.z -= sag_z * math.sin(t_prev * math.pi)
        tan = (p_n - p_p).normalized() if (p_n - p_p).length > 1e-5 else Vector((0, 0, 1))
        quat = tan.to_track_quat("X", "Z")
        eul = quat.to_euler()

        bpy.ops.mesh.primitive_torus_add(
            major_radius=link_r,
            minor_radius=wire_r,
            major_segments=16,
            minor_segments=8,
            location=pos,
        )
        lk = bpy.context.active_object
        lk.name = f"{name_prefix}_{i}"
        lk.scale = (1.42, 0.82, 1.0)
        bpy.ops.object.transform_apply(scale=True)
        lk.rotation_euler = eul
        if i % 2 == 1:
            lk.rotation_euler.rotate_axis("X", math.radians(90.0))
        for poly in lk.data.polygons:
            poly.use_smooth = True
        lk.data.materials.append(mat)
        objs.append(lk)
    return objs


# ==============================================================================
# MODEL 1: BOSS_10_BELLBACK — THE BELLBACK (MISSION 10 FIRST BOSS)
# ==============================================================================


def build_bellback(bpy):
    """Sculpt The Bellback: massive dark-slate pachyderm/gorilla siege beast fused with
    an ancient, battle-cracked, verdigris-patinated cast-bronze cathedral sanctuary bell,
    crossed iron harness chains, battering-ram war-chamfron, goring bull horns, fangs,
    iron digging claws, and suspended iron bell-clapper.
    """
    import bmesh
    from mathutils import Euler, Vector, noise

    m_bronze = build_pbr_material(
        bpy,
        "M_Bellback_AgedBronze",
        base_rgb=(0.24, 0.155, 0.072),
        edge_rgb=(0.64, 0.46, 0.22),
        cavity_rgb=(0.042, 0.115, 0.092),  # Oxidized verdigris + dark soot in bell reliefs!
        metallic=0.88,
        roughness=0.38,
        bump_scale=26.0,
        bump_strength=0.42,
        voronoi_weight=0.35,
        pointiness_low=0.50,
        pointiness_high=0.60,
    )
    m_iron = build_pbr_material(
        bpy,
        "M_Bellback_ForgedIron",
        base_rgb=(0.065, 0.068, 0.075),
        edge_rgb=(0.34, 0.35, 0.38),
        cavity_rgb=(0.015, 0.015, 0.020),
        metallic=0.92,
        roughness=0.38,
        bump_scale=28.0,
        bump_strength=0.32,
    )
    m_hide = build_pbr_material(
        bpy,
        "M_Bellback_BasaltHide",
        base_rgb=(0.062, 0.058, 0.056),  # Dark volcanic basalt/rhino hide — zero peach/pink!
        edge_rgb=(0.155, 0.145, 0.138),
        cavity_rgb=(0.014, 0.013, 0.015),
        metallic=0.04,
        roughness=0.72,
        bump_scale=34.0,
        bump_strength=0.58,
        voronoi_weight=0.68,
    )
    m_horn = build_pbr_material(
        bpy,
        "M_Bellback_HornBone",
        base_rgb=(0.12, 0.10, 0.082),
        edge_rgb=(0.38, 0.33, 0.26),
        cavity_rgb=(0.025, 0.020, 0.018),
        metallic=0.08,
        roughness=0.44,
        bump_scale=26.0,
        bump_strength=0.44,
    )
    m_ember = build_pbr_material(
        bpy,
        "M_Bellback_DeepEmber",
        base_rgb=(0.85, 0.18, 0.03),
        edge_rgb=(1.0, 0.45, 0.08),
        cavity_rgb=(0.5, 0.05, 0.01),
        emissive_rgb=(1.0, 0.24, 0.04),
        emissive_strength=9.5,
    )

    flesh_masses = []
    flesh_cutters = []
    hard_parts = []

    # --- A. ANATOMICAL SIEGE-BEAST MUSCULATURE (TO BE VOXEL-FUSED INTO ONE CONTINUOUS HIDE) ---
    # Hunched spine, broad ribcage, massive gorilla/rhino shoulder hump, thick bull neck
    flesh_masses.append(
        make_lofted_tube(
            bpy,
            "BB_SpineCore",
            [
                (0.0, 0.85, 0.72, 0.36, 0.34),
                (0.0, 0.42, 0.88, 0.56, 0.48),
                (0.0, -0.10, 0.98, 0.68, 0.56),
                (0.0, -0.58, 0.96, 0.64, 0.54),
                (0.0, -0.98, 0.86, 0.46, 0.42),
                (0.0, -1.24, 0.80, 0.34, 0.32),
            ],
            segs_u=20,
        )
    )
    # Scapular hump & heavy chest keel
    flesh_masses.append(add_muscle_mass(bpy, "BB_ShoulderHump", (0.0, -0.52, 1.12), (0.58, 0.48, 0.34)))
    flesh_masses.append(add_muscle_mass(bpy, "BB_SternumKeel", (0.0, -0.76, 0.68), (0.42, 0.44, 0.26)))

    # Angular War-Rhino / Gargoyle Skull, Zygomatic Cheeks, Brow Ridges, Snout & Open Snarling Mandible
    flesh_masses.append(add_muscle_mass(bpy, "BB_Cranium", (0.0, -1.36, 0.86), (0.31, 0.34, 0.24), rot_deg=(12, 0, 0), taper_z=-0.18))
    flesh_masses.append(add_muscle_mass(bpy, "BB_Muzzle", (0.0, -1.62, 0.80), (0.23, 0.26, 0.17), rot_deg=(16, 0, 0), taper_z=-0.15))
    flesh_masses.append(add_muscle_mass(bpy, "BB_Mandible", (0.0, -1.54, 0.60), (0.21, 0.28, 0.11), rot_deg=(-14, 0, 0)))

    # Carve snarling mouth maw & deep sunken eye sockets!
    flesh_cutters.append(add_muscle_mass(bpy, "BB_MawCut", (0.0, -1.68, 0.70), (0.18, 0.22, 0.075), rot_deg=(4, 0, 0)))

    for sgn in (-1.0, 1.0):
        # Heavy furrowed supraorbital brow ridge & cheekbone
        flesh_masses.append(add_muscle_mass(bpy, f"BB_Brow_{sgn}", (sgn * 0.22, -1.46, 0.93), (0.13, 0.15, 0.065), rot_deg=(15, sgn * -22, sgn * 18)))
        flesh_masses.append(add_muscle_mass(bpy, f"BB_Cheek_{sgn}", (sgn * 0.26, -1.42, 0.78), (0.11, 0.18, 0.09), rot_deg=(8, sgn * 12, 0)))
        flesh_cutters.append(add_muscle_mass(bpy, f"BB_EyeCut_{sgn}", (sgn * 0.24, -1.48, 0.86), (0.075, 0.085, 0.055)))

        # Massive Gorilla/Siege Forelimbs: scapula -> deltoid -> tricep/bicep -> bulging forearm -> broad knuckle fist
        flesh_masses.append(add_muscle_mass(bpy, f"BB_Deltoid_{sgn}", (sgn * 0.68, -0.54, 0.94), (0.28, 0.30, 0.30), rot_deg=(10, sgn * -16, 0), taper_z=0.18))
        flesh_masses.append(add_muscle_mass(bpy, f"BB_UpperArm_{sgn}", (sgn * 0.82, -0.54, 0.66), (0.22, 0.24, 0.26), rot_deg=(-12, sgn * -10, 0)))
        flesh_masses.append(add_muscle_mass(bpy, f"BB_Elbow_{sgn}", (sgn * 0.84, -0.44, 0.52), (0.17, 0.19, 0.16)))
        flesh_masses.append(add_muscle_mass(bpy, f"BB_Forearm_{sgn}", (sgn * 0.80, -0.68, 0.34), (0.21, 0.23, 0.25), rot_deg=(24, 0, 0), taper_z=0.15))
        flesh_masses.append(add_muscle_mass(bpy, f"BB_ForePaw_{sgn}", (sgn * 0.78, -0.84, 0.11), (0.25, 0.28, 0.13)))
        # Knuckle ridges
        for k_i in range(4):
            u_k = (k_i - 1.5) * 0.105
            flesh_masses.append(add_muscle_mass(bpy, f"BB_Knuckle_{sgn}_{k_i}", (sgn * 0.78 + u_k, -1.00, 0.09), (0.065, 0.10, 0.075)))

        # Braced Pachyderm Hindquarters: glute/haunch -> thigh -> hock -> thick pillar foot
        flesh_masses.append(add_muscle_mass(bpy, f"BB_Haunch_{sgn}", (sgn * 0.52, 0.52, 0.82), (0.27, 0.32, 0.30), rot_deg=(-14, sgn * -10, 0)))
        flesh_masses.append(add_muscle_mass(bpy, f"BB_HindLeg_{sgn}", (sgn * 0.62, 0.68, 0.48), (0.20, 0.22, 0.26), rot_deg=(18, 0, 0)))
        flesh_masses.append(add_muscle_mass(bpy, f"BB_HindFoot_{sgn}", (sgn * 0.60, 0.56, 0.14), (0.21, 0.26, 0.15)))

    # Fuse ALL beast anatomy into a single sculpted volcanic-hide creature!
    beast_body = voxel_fuse_and_sculpt_skin(
        bpy,
        "Bellback_FusedBeast",
        flesh_masses,
        flesh_cutters,
        voxel_size=0.016,
        smooth_iters=14,
        skin_mat=m_hide,
        disp_amp=0.011,
        disp_freq=8.5,
        decimate_ratio=0.38,
    )
    hard_parts.append(beast_body)

    # Recessed glowing ember eyes deep inside carved sockets + interlocking fangs, boar tusks & goring bull horns
    for sgn in (-1.0, 1.0):
        eye = add_muscle_mass(bpy, f"BB_EyeGlow_{sgn}", (sgn * 0.21, -1.46, 0.86), (0.032, 0.038, 0.022), subdiv=2)
        eye.data.materials.append(m_ember)
        hard_parts.append(eye)

        # Sweeping Corrugated Bull/Ram Goring Horns
        horn_pts = []
        for s in range(24):
            t = s / 23.0
            hx = sgn * (0.26 + 0.62 * math.sin(t * 1.55) - 0.10 * (t ** 2.4))
            hy = -1.32 - 0.64 * (t ** 1.35) + 0.16 * math.sin(t * 2.1)
            hz = 0.94 - 0.12 * math.sin(t * 2.2) + 0.42 * (t ** 1.85)
            hr = 0.12 * ((1.0 - t * 0.90) ** 0.82)
            horn_pts.append((hx, hy, hz, hr))
        hard_parts.append(
            make_lofted_tube(
                bpy,
                f"BB_GoreHorn_{sgn}",
                horn_pts,
                segs_u=18,
                mat=m_horn,
                ridge_amp=0.06,
                ridge_freq=7,
                annular_amp=0.08,
                annular_freq=22.0,
            )
        )

        # Upward-curving lower war-boar tusks + jaw fangs
        tusk_pts = [
            (sgn * 0.16, -1.58, 0.60, 0.048),
            (sgn * 0.23, -1.74, 0.68, 0.036),
            (sgn * 0.25, -1.84, 0.83, 0.008),
        ]
        hard_parts.append(make_lofted_tube(bpy, f"BB_Tusk_{sgn}", tusk_pts, segs_u=12, mat=m_horn))
        for f_i in range(3):
            fx = sgn * (0.05 + f_i * 0.045)
            hard_parts.append(
                make_lofted_tube(
                    bpy,
                    f"BB_UpperFang_{sgn}_{f_i}",
                    [(fx, -1.72 + f_i * 0.03, 0.74, 0.020), (fx, -1.74 + f_i * 0.03, 0.66, 0.004)],
                    segs_u=8,
                    mat=m_horn,
                )
            )

        # 4 Heavy Forged-Iron Digging Claws per Forepaw & 3 per Hindpaw
        for c_i in range(4):
            u_c = (c_i - 1.5) * 0.105
            hard_parts.append(
                make_lofted_tube(
                    bpy,
                    f"BB_ForeClaw_{sgn}_{c_i}",
                    [
                        (sgn * 0.78 + u_c, -1.04, 0.10, 0.048, 0.042),
                        (sgn * 0.78 + u_c * 1.12, -1.18, 0.055, 0.034, 0.030),
                        (sgn * 0.78 + u_c * 1.20, -1.28, 0.005, 0.008, 0.008),
                    ],
                    segs_u=10,
                    mat=m_iron,
                )
            )
        for c_i in range(3):
            u_c = (c_i - 1.0) * 0.105
            hard_parts.append(
                make_lofted_tube(
                    bpy,
                    f"BB_HindClaw_{sgn}_{c_i}",
                    [
                        (sgn * 0.60 + u_c, 0.36, 0.09, 0.042),
                        (sgn * 0.60 + u_c * 1.08, 0.23, 0.04, 0.028),
                        (sgn * 0.60 + u_c * 1.14, 0.15, 0.005, 0.008),
                    ],
                    segs_u=10,
                    mat=m_iron,
                )
            )

        # Layered Riveted Bronze Siege-Barding on Forelimbs (Shoulder + Forearm Vambrace)
        hard_parts.extend(
            make_gothic_armor_plate(
                bpy,
                f"BB_ShoulderPlate_{sgn}",
                center=(sgn * 0.94, -0.54, 0.88),
                size_xyz=(0.48, 0.50, 0.042),
                rot_deg=(10, sgn * -24, sgn * -82),
                arch_bend=0.30,
                plate_mat=m_bronze,
                trim_mat=m_iron,
            )
        )
        hard_parts.extend(
            make_gothic_armor_plate(
                bpy,
                f"BB_VambracePlate_{sgn}",
                center=(sgn * 0.92, -0.72, 0.42),
                size_xyz=(0.40, 0.44, 0.038),
                rot_deg=(22, sgn * -10, sgn * -75),
                arch_bend=0.32,
                plate_mat=m_bronze,
                trim_mat=m_iron,
            )
        )

    # Heavy Cast-Bronze Battering-Ram Chamfron (Skull War-Shield) + Wedge Axe-Ram Crest!
    hard_parts.extend(
        make_gothic_armor_plate(
            bpy,
            "BB_Chamfron",
            center=(0.0, -1.52, 0.97),
            size_xyz=(0.48, 0.56, 0.045),
            rot_deg=(64, 0, 0),
            arch_bend=0.28,
            central_ridge=0.045,
            plate_mat=m_bronze,
            trim_mat=m_iron,
        )
    )
    hard_parts.append(
        make_lofted_tube(
            bpy,
            "BB_BatteringRamHorn",
            [
                (0.0, -1.66, 0.86, 0.09, 0.11),
                (0.0, -1.86, 0.94, 0.065, 0.095),
                (0.0, -2.02, 1.09, 0.012, 0.025),
            ],
            segs_u=8,
            mat=m_iron,
        )
    )

    # --- B. SCULPTED & BOOLEAN-CRACKED CATHEDRAL SANCTUARY BELL CARAPACE ---
    bm = bmesh.new()
    n_u, n_v = 96, 44
    bell_center = Vector((0.0, 0.10, 0.86))
    bell_tilt = Euler((math.radians(16.0), 0.0, 0.0), "XYZ")

    def bell_radius(tv):
        if tv < 0.20:
            flare = 1.28 - 0.32 * ((tv / 0.20) ** 0.72)
        elif tv < 0.78:
            wt = (tv - 0.20) / 0.58
            flare = 0.96 - 0.21 * math.sin(wt * math.pi * 0.68)
        else:
            dt = (tv - 0.78) / 0.22
            flare = 0.76 * math.sqrt(max(0.0, 1.0 - dt * dt * 0.97))
        # Crisp cast-bronze fillet moulding rings along sound-bow, waist, and inscription shoulder
        fillets = (
            0.042 * math.exp(-((tv - 0.045) / 0.016) ** 2)
            + 0.026 * math.exp(-((tv - 0.13) / 0.012) ** 2)
            + 0.022 * math.exp(-((tv - 0.18) / 0.010) ** 2)
            + 0.028 * math.exp(-((tv - 0.66) / 0.013) ** 2)
            + 0.024 * math.exp(-((tv - 0.74) / 0.012) ** 2)
        )
        return flare + fillets

    outer_rings, inner_rings = [], []
    for iv in range(n_v + 1):
        tv = iv / n_v
        r_base = bell_radius(tv)
        z_local = tv * 1.48
        o_ring, i_ring = [], []
        for iu in range(n_u):
            ang = (iu / n_u) * math.tau
            # 12 gothic vertical lancet ribs on the waist (tv in 0.20..0.64)
            in_waist = max(0.0, math.sin(max(0.0, min(1.0, (tv - 0.19) / 0.46)) * math.pi))
            rib = 0.030 * (max(0.0, math.cos(ang * 12.0)) ** 4) * in_waist
            # Deep chiseled fracture crack indented INTO the bronze bell on the front-left flank!
            crack_ang = math.radians(-128.0)
            d_ang = abs(((ang - crack_ang + math.pi) % math.tau) - math.pi)
            zig = 0.045 * math.sin(tv * 26.0)
            d_crack = abs(((ang - (crack_ang + zig) + math.pi) % math.tau) - math.pi)
            crack_indent = -0.085 * math.exp(-((d_crack / 0.035) ** 2)) * (1.0 if tv < 0.62 else 0.0)

            # Front arch cutout (-Y) for neck/shoulders & rear arch cutout (+Y) for clapper
            front_align = max(0.0, -math.sin(ang))
            rear_align = max(0.0, math.sin(ang))
            arch_lift = 0.36 * (front_align ** 2.6) * max(0.0, 1.0 - tv * 2.1)
            rear_lift = 0.20 * (rear_align ** 3.0) * max(0.0, 1.0 - tv * 2.4)

            p_s = Vector((math.cos(ang) * 2.4, math.sin(ang) * 2.4, tv * 3.5))
            hammer_dent = 0.012 * noise.noise(p_s * 3.2)
            r_out = max(0.05, r_base + rib + hammer_dent + crack_indent)

            ox = math.cos(ang) * r_out * 1.02
            oy = math.sin(ang) * r_out * 1.12
            oz = z_local + arch_lift + rear_lift

            thick = 0.105 if tv < 0.84 else 0.055
            ir = max(0.02, r_base - thick)
            ix = math.cos(ang) * ir * 1.02
            iy = math.sin(ang) * ir * 1.12
            iz = oz + (0.015 if tv == 0 else -0.015)

            vo, vi = Vector((ox, oy, oz)), Vector((ix, iy, iz))
            vo.rotate(bell_tilt)
            vi.rotate(bell_tilt)
            o_ring.append(bm.verts.new(bell_center + vo))
            i_ring.append(bm.verts.new(bell_center + vi))
        outer_rings.append(o_ring)
        inner_rings.append(i_ring)

    for iv in range(n_v):
        for iu in range(n_u):
            iun = (iu + 1) % n_u
            bm.faces.new([outer_rings[iv][iu], outer_rings[iv][iun], outer_rings[iv + 1][iun], outer_rings[iv + 1][iu]])
            bm.faces.new([inner_rings[iv][iu], inner_rings[iv + 1][iu], inner_rings[iv + 1][iun], inner_rings[iv][iun]])
    for iu in range(n_u):
        iun = (iu + 1) % n_u
        bm.faces.new([outer_rings[0][iu], inner_rings[0][iu], inner_rings[0][iun], outer_rings[0][iun]])

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bell_mesh = bpy.data.meshes.new("Bellback_SanctuaryBell")
    bm.to_mesh(bell_mesh)
    bm.free()
    for poly in bell_mesh.polygons:
        poly.use_smooth = True
    bell_obj = bpy.data.objects.new("Bellback_SanctuaryBell", bell_mesh)
    bpy.context.scene.collection.objects.link(bell_obj)
    bell_obj.data.materials.append(m_bronze)
    hard_parts.append(bell_obj)

    # Subtle recessed ember core tucked *deep* inside the chiseled crack & under-bell furnace cavity
    ember_heart = add_muscle_mass(bpy, "BB_InnerFurnaceCore", (0.0, 0.15, 1.38), (0.38, 0.42, 0.25), subdiv=2)
    ember_heart.data.materials.append(m_ember)
    hard_parts.append(ember_heart)

    # Rivet studs around inscription bands
    for tv_band, n_studs in ((0.13, 28), (0.66, 22)):
        rb = bell_radius(tv_band)
        for k in range(n_studs):
            ang = (k / n_studs) * math.tau
            if -math.sin(ang) > 0.72 and tv_band < 0.25:
                continue
            p = Vector((math.cos(ang) * rb * 1.03, math.sin(ang) * rb * 1.13, tv_band * 1.48))
            p.rotate(bell_tilt)
            stud = add_muscle_mass(bpy, f"BB_Stud_{tv_band}_{k}", bell_center + p, (0.030, 0.030, 0.030), subdiv=1)
            for poly in stud.data.polygons:
                poly.use_smooth = True
            stud.data.materials.append(m_bronze)
            hard_parts.append(stud)

    # Cast-Bronze 6-Loop Cathedral Bell Canon Crown + Heavy Broken Suspension Chain!
    crown_top = bell_center + Vector((0.0, -0.41, 1.40))
    for k in range(3):
        ang_deg = k * 60.0
        ca, sa = math.cos(math.radians(ang_deg)), math.sin(math.radians(ang_deg))
        arch_pts = []
        for s in range(13):
            t = (s / 12.0) * math.pi
            lx = math.cos(t) * 0.26
            lz = math.sin(t) * 0.28
            arch_pts.append((crown_top.x + lx * ca, crown_top.y + lx * sa, crown_top.z + lz, 0.052))
        hard_parts.append(make_lofted_tube(bpy, f"BB_CanonArch_{k}", arch_pts, segs_u=12, mat=m_bronze))

    # Heavy forged-iron suspension shackle + trailing broken chain links draped down over the bell shoulder!
    hard_parts.extend(
        make_chain_span(
            bpy,
            "BB_TopChain",
            (crown_top.x, crown_top.y, crown_top.z + 0.30),
            (crown_top.x - 0.52, crown_top.y + 0.18, crown_top.z - 0.12),
            sag_z=-0.12,
            n_links=7,
            link_r=0.095,
            wire_r=0.028,
            mat=m_iron,
        )
    )

    # Crossed Wrought-Iron Harness Chains binding the Bell Skirt tightly across the Beast's Chest & Haunches!
    for sgn in (-1.0, 1.0):
        hard_parts.extend(
            make_chain_span(
                bpy,
                f"BB_ChestHarness_{sgn}",
                (sgn * 0.96, -0.46, 1.08),
                (0.0, -0.96, 0.66),
                sag_z=0.08,
                n_links=8,
                link_r=0.068,
                wire_r=0.020,
                mat=m_iron,
            )
        )
        hard_parts.extend(
            make_chain_span(
                bpy,
                f"BB_FlankHarness_{sgn}",
                (sgn * 1.04, 0.28, 0.92),
                (sgn * 0.52, 0.62, 0.64),
                sag_z=0.06,
                n_links=6,
                link_r=0.065,
                wire_r=0.019,
                mat=m_iron,
            )
        )

    # Heavy Forged-Iron Pendulum Bell-Clapper hanging under the rear arch
    hard_parts.append(
        make_lofted_tube(
            bpy,
            "BB_ClapperShaft",
            [(0.0, 0.42, 1.42, 0.052), (0.0, 0.72, 0.92, 0.058), (0.0, 0.92, 0.52, 0.075)],
            segs_u=12,
            mat=m_iron,
        )
    )
    clapper_ball = add_muscle_mass(bpy, "BB_ClapperBall", (0.0, 0.94, 0.44), (0.19, 0.19, 0.21), subdiv=3)
    for poly in clapper_ball.data.polygons:
        poly.use_smooth = True
    clapper_ball.data.materials.append(m_iron)
    hard_parts.append(clapper_ball)

    # Apply modifiers & join cleanly
    for obj in hard_parts:
        if obj.modifiers:
            bpy.context.view_layer.objects.active = obj
            for mod in list(obj.modifiers):
                bpy.ops.object.modifier_apply(modifier=mod.name)

    bpy.ops.object.select_all(action="DESELECT")
    for p in hard_parts:
        p.select_set(True)
    bpy.context.view_layer.objects.active = hard_parts[0]
    bpy.ops.object.join()
    mesh_obj = bpy.context.active_object
    mesh_obj.name = "BOSS_10_BELLBACK_Mesh"

    # Ground exact bottom of claws at Z = 0.0
    min_z = min(v.co.z for v in mesh_obj.data.vertices)
    for v in mesh_obj.data.vertices:
        v.co.z -= min_z

    bones_spec = [
        ("root", (0, 0, 0), (0, -0.25, 0), None),
        ("pelvis", (0, 0.45, 0.86), (0, 0.08, 0.94), "root"),
        ("spine_01", (0, 0.08, 0.94), (0, -0.48, 0.98), "pelvis"),
        ("bell_shell", (0, 0.05, 1.12), (0, -0.22, 2.15), "spine_01"),
        ("neck_01", (0, -0.48, 0.98), (0, -1.14, 0.86), "spine_01"),
        ("head", (0, -1.14, 0.86), (0, -1.85, 0.84), "neck_01"),
        ("tail_clapper", (0, 0.52, 1.35), (0, 0.94, 0.44), "pelvis"),
        ("upperarm_l", (0.68, -0.54, 0.94), (0.84, -0.48, 0.54), "spine_01"),
        ("lowerarm_l", (0.84, -0.48, 0.54), (0.78, -0.88, 0.08), "upperarm_l"),
        ("upperarm_r", (-0.68, -0.54, 0.94), (-0.84, -0.48, 0.54), "spine_01"),
        ("lowerarm_r", (-0.84, -0.48, 0.54), (-0.78, -0.88, 0.08), "upperarm_r"),
        ("thigh_l", (0.52, 0.52, 0.82), (0.62, 0.68, 0.42), "pelvis"),
        ("calf_l", (0.62, 0.68, 0.42), (0.60, 0.52, 0.05), "thigh_l"),
        ("thigh_r", (-0.52, 0.52, 0.82), (-0.62, 0.68, 0.42), "pelvis"),
        ("calf_r", (-0.62, 0.68, 0.42), (-0.60, 0.52, 0.05), "thigh_r"),
    ]
    return mesh_obj, bones_spec


# ==============================================================================
# MODEL 2: DEVIL_OVERLORD — THE DEVIL HIMSELF (4.0M ARCH-FIEND SOVEREIGN)
# ==============================================================================


def build_devil_overlord(bpy):
    """Sculpt The Devil Himself (4.0m tall): Voxel-fused heroic/terrifying demonic anatomy
    (flat slab pectorals, serratus, V-lats, muscular arms/talons, digitigrade cloven hooves,
    fierce horned demon skull with recessed burning eyes), blackened-steel & aged-bronze
    gothic war armor (multi-tiered pauldrons, chest chains, vambraces, war-girdle, tassets,
    greaves, tattered oxblood war-kilt), twin corrugated great-horns, iron crown, barbed tail,
    and 4.6m veined dark-crimson bat/dragon great-wings.
    """
    import bmesh
    from mathutils import Vector

    m_flesh = build_pbr_material(
        bpy,
        "M_Devil_ObsidianCrimsonFlesh",
        base_rgb=(0.088, 0.028, 0.026),  # Charred volcanic obsidian-crimson demon hide (zero pink wax!)
        edge_rgb=(0.20, 0.068, 0.058),
        cavity_rgb=(0.014, 0.004, 0.006),
        metallic=0.06,
        roughness=0.54,
        bump_scale=30.0,
        bump_strength=0.42,
        voronoi_weight=0.42,
    )
    m_wing = build_pbr_material(
        bpy,
        "M_Devil_LeatheryWing",
        base_rgb=(0.105, 0.022, 0.024),
        edge_rgb=(0.24, 0.058, 0.048),
        cavity_rgb=(0.018, 0.004, 0.006),
        metallic=0.04,
        roughness=0.60,
        bump_scale=36.0,
        bump_strength=0.38,
        voronoi_weight=0.72,
    )
    m_steel = build_pbr_material(
        bpy,
        "M_Devil_BlackenedSteel",
        base_rgb=(0.052, 0.054, 0.062),
        edge_rgb=(0.36, 0.35, 0.34),
        cavity_rgb=(0.010, 0.010, 0.014),
        metallic=0.92,
        roughness=0.32,
        bump_scale=28.0,
        bump_strength=0.30,
    )
    m_bronze = build_pbr_material(
        bpy,
        "M_Devil_AgedBronzeTrim",
        base_rgb=(0.28, 0.18, 0.075),
        edge_rgb=(0.68, 0.48, 0.22),
        cavity_rgb=(0.05, 0.03, 0.015),
        metallic=0.92,
        roughness=0.34,
        bump_scale=22.0,
        bump_strength=0.26,
    )
    m_horn = build_pbr_material(
        bpy,
        "M_Devil_BlackKeratin",
        base_rgb=(0.075, 0.065, 0.058),
        edge_rgb=(0.30, 0.25, 0.20),
        cavity_rgb=(0.015, 0.012, 0.012),
        metallic=0.10,
        roughness=0.40,
        bump_scale=30.0,
        bump_strength=0.46,
    )
    m_cloth = build_pbr_material(
        bpy,
        "M_Devil_OxbloodWarCloth",
        base_rgb=(0.17, 0.020, 0.026),
        edge_rgb=(0.32, 0.048, 0.052),
        cavity_rgb=(0.025, 0.003, 0.005),
        metallic=0.0,
        roughness=0.88,
        bump_scale=46.0,
        bump_strength=0.45,
    )
    m_ember = build_pbr_material(
        bpy,
        "M_Devil_HeartCore",
        base_rgb=(0.95, 0.20, 0.03),
        edge_rgb=(1.0, 0.55, 0.10),
        cavity_rgb=(0.6, 0.06, 0.01),
        emissive_rgb=(1.0, 0.24, 0.04),
        emissive_strength=13.0,
    )

    flesh_masses = []
    flesh_cutters = []
    hard_parts = []

    # --- A. HEROIC 4.0M ARCH-FIEND ANATOMY (VOXEL-FUSED INTO ONE SEAMLESS MUSCULAR BODY) ---
    # Axial torso core: pelvis -> athletic waist -> broad ribcage -> traps -> thick corded neck
    flesh_masses.append(
        make_lofted_tube(
            bpy,
            "DV_TorsoCore",
            [
                (0.0, 0.03, 1.82, 0.30, 0.20),
                (0.0, 0.01, 2.12, 0.26, 0.18),
                (0.0, -0.01, 2.46, 0.38, 0.24),
                (0.0, -0.02, 2.82, 0.48, 0.27),
                (0.0, 0.02, 3.06, 0.32, 0.21),
                (0.0, -0.01, 3.30, 0.17, 0.16),
            ],
            segs_u=24,
        )
    )
    # Upper trapezius yoke
    flesh_masses.append(add_muscle_mass(bpy, "DV_Traps", (0.0, 0.05, 3.06), (0.38, 0.20, 0.14)))

    # Fierce Sculpted Arch-Fiend Head (proportioned 0.46m tall head on 3.55m body = heroic 7.8 heads!)
    flesh_masses.append(add_muscle_mass(bpy, "DV_Cranium", (0.0, -0.03, 3.48), (0.20, 0.24, 0.23), rot_deg=(6, 0, 0), taper_z=0.10))
    flesh_masses.append(add_muscle_mass(bpy, "DV_MuzzleBridge", (0.0, -0.22, 3.43), (0.085, 0.11, 0.10), rot_deg=(14, 0, 0)))
    flesh_masses.append(add_muscle_mass(bpy, "DV_Jaw", (0.0, -0.14, 3.29), (0.145, 0.18, 0.12), rot_deg=(10, 0, 0), taper_z=0.18))
    flesh_masses.append(add_muscle_mass(bpy, "DV_ChinSpur", (0.0, -0.25, 3.21), (0.075, 0.09, 0.065), rot_deg=(24, 0, 0)))

    # Carve snarling mouth & deep vertical Dungeon-Heart sternum fissure!
    flesh_cutters.append(add_muscle_mass(bpy, "DV_MouthCut", (0.0, -0.27, 3.32), (0.095, 0.09, 0.036)))
    flesh_cutters.append(add_muscle_mass(bpy, "DV_SternumCut", (0.0, -0.27, 2.74), (0.068, 0.11, 0.21)))

    for sgn in (-1.0, 1.0):
        # Scowling demon brow ridge, sharp cheekbone, and carved eye socket!
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Brow_{sgn}", (sgn * 0.10, -0.23, 3.52), (0.105, 0.075, 0.042), rot_deg=(8, sgn * -20, sgn * 16)))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Cheek_{sgn}", (sgn * 0.145, -0.19, 3.40), (0.075, 0.095, 0.068), rot_deg=(0, sgn * 14, 0)))
        flesh_cutters.append(add_muscle_mass(bpy, f"DV_EyeSocket_{sgn}", (sgn * 0.095, -0.24, 3.47), (0.048, 0.055, 0.028), rot_deg=(0, sgn * -14, sgn * 8)))

        # FLAT POLYGONAL SLAB PECTORALS (thin ry=0.085, broad rx=0.23, tall rz=0.17, swept into deltoid — NEVER round balls!)
        flesh_masses.append(
            add_muscle_mass(
                bpy,
                f"DV_PecSlab_{sgn}",
                (sgn * 0.21, -0.21, 2.81),
                (0.23, 0.085, 0.165),
                rot_deg=(10, sgn * 14, sgn * -12),
                flatten_back=0.35,
            )
        )
        # Latissimus dorsi V-wings, serratus ribs, and flat abdominal/oblique slabs
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Lat_{sgn}", (sgn * 0.37, 0.06, 2.64), (0.15, 0.18, 0.28), rot_deg=(0, sgn * -18, 0)))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Oblique_{sgn}", (sgn * 0.24, -0.06, 2.20), (0.09, 0.14, 0.18)))
        for ab_i, (ab_z, ab_w) in enumerate(((2.52, 0.095), (2.37, 0.090), (2.22, 0.082))):
            flesh_masses.append(add_muscle_mass(bpy, f"DV_Ab_{sgn}_{ab_i}", (sgn * 0.088, -0.185, ab_z), (ab_w, 0.042, 0.068)))

        # Anatomical Arms: 3-head Deltoid -> Bicep/Tricep -> Brachioradialis Forearm -> Muscular Hand
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Delt_{sgn}", (sgn * 0.54, 0.00, 2.92), (0.19, 0.18, 0.21), rot_deg=(0, sgn * -24, 0), taper_z=0.20))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_UpperArm_{sgn}", (sgn * 0.72, 0.02, 2.62), (0.145, 0.155, 0.24), rot_deg=(4, sgn * -28, 0)))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_BicepPeak_{sgn}", (sgn * 0.70, -0.08, 2.62), (0.095, 0.095, 0.15), rot_deg=(6, sgn * -28, 0)))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Forearm_{sgn}", (sgn * 0.92, -0.14, 2.18), (0.135, 0.135, 0.27), rot_deg=(28, sgn * -20, 0), taper_z=0.24))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Hand_{sgn}", (sgn * 1.05, -0.32, 1.84), (0.095, 0.065, 0.11), rot_deg=(24, sgn * -12, sgn * -18)))

        # Powerful Digitigrade Legs: Glute -> Teardrop Quad/Hamstring -> Knee -> Muscular Calf -> Elevated Hock -> Cannon -> Fetlock
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Glute_{sgn}", (sgn * 0.21, 0.13, 1.84), (0.18, 0.17, 0.20)))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Thigh_{sgn}", (sgn * 0.29, -0.04, 1.44), (0.20, 0.22, 0.36), rot_deg=(-12, sgn * -7, 0), taper_z=0.16))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Vastus_{sgn}", (sgn * 0.26, -0.16, 1.24), (0.11, 0.11, 0.18), rot_deg=(-10, 0, 0)))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_CalfUpper_{sgn}", (sgn * 0.35, 0.06, 0.84), (0.14, 0.16, 0.26), rot_deg=(28, sgn * -3, 0), taper_z=0.20))
        flesh_masses.append(add_muscle_mass(bpy, f"DV_Hock_{sgn}", (sgn * 0.36, 0.22, 0.58), (0.10, 0.12, 0.11)))
        flesh_masses.append(
            make_lofted_tube(
                bpy,
                f"DV_Cannon_{sgn}",
                [
                    (sgn * 0.36, 0.20, 0.58, 0.095, 0.11),
                    (sgn * 0.36, 0.02, 0.24, 0.085, 0.095),
                    (sgn * 0.36, -0.06, 0.09, 0.105, 0.12),
                ],
                segs_u=16,
            )
        )

    # Dynamic S-Curved Muscular Tail rooted smoothly into sacrum
    tail_pts = []
    for s in range(26):
        t = s / 25.0
        tx = 0.62 * math.sin(t * 3.1) * (t ** 0.85)
        ty = 0.16 + 1.02 * t
        tz = 1.82 - 1.52 * (t ** 0.82) + 0.32 * math.sin(t * 4.4) * t
        tr = 0.12 * ((1.0 - t * 0.82) ** 0.75)
        tail_pts.append((tx, ty, tz, tr))
    flesh_masses.append(make_lofted_tube(bpy, "DV_TailFlesh", tail_pts, segs_u=16, ridge_amp=0.06, ridge_freq=6))

    # Wing-Shoulder Muscular Roots on Upper Back
    for sgn in (-1.0, 1.0):
        flesh_masses.append(
            make_lofted_tube(
                bpy,
                f"DV_WingRoot_{sgn}",
                [
                    (sgn * 0.18, 0.15, 2.86, 0.135),
                    (sgn * 0.72, 0.40, 3.30, 0.098),
                    (sgn * 1.42, 0.34, 3.80, 0.075),
                ],
                segs_u=16,
            )
        )

    # Voxel-Fuse ALL Arch-Fiend Musculature into ONE Seamless Sculpted Body!
    devil_body = voxel_fuse_and_sculpt_skin(
        bpy,
        "Devil_FusedAnatomy",
        flesh_masses,
        flesh_cutters,
        voxel_size=0.014,
        smooth_iters=16,
        skin_mat=m_flesh,
        disp_amp=0.0065,
        disp_freq=10.5,
        decimate_ratio=0.40,
    )
    hard_parts.append(devil_body)

    # --- B. HORNS, CLOVEN HOOVES, TALONS, FANGS & MOLTEN HEART STERNUM CORE ---
    # Recessed Molten Dungeon-Heart Core inside the carved sternum cleft + Forged-Steel Rib-Cage Claws!
    core_gem = add_muscle_mass(bpy, "DV_SternumEmber", (0.0, -0.21, 2.74), (0.055, 0.045, 0.19), subdiv=3)
    core_gem.data.materials.append(m_ember)
    hard_parts.append(core_gem)

    for sgn in (-1.0, 1.0):
        for r_i, rz in enumerate((2.86, 2.74, 2.62)):
            hard_parts.append(
                make_lofted_tube(
                    bpy,
                    f"DV_SternumCage_{sgn}_{r_i}",
                    [
                        (sgn * 0.16, -0.22, rz + 0.015, 0.024),
                        (sgn * 0.09, -0.27, rz, 0.019),
                        (sgn * 0.03, -0.26, rz - 0.015, 0.008),
                    ],
                    segs_u=10,
                    mat=m_steel,
                )
            )

        # Recessed burning slit eyes inside shadowed eye sockets
        eye = add_muscle_mass(bpy, f"DV_EyeEmber_{sgn}", (sgn * 0.088, -0.225, 3.47), (0.024, 0.020, 0.011), rot_deg=(0, sgn * -14, sgn * 8), subdiv=2)
        eye.data.materials.append(m_ember)
        hard_parts.append(eye)

        # Sweeping Corrugated Ram/Bull Great-Horns (parallel-transported, zero twist, 30 annular ridges!)
        horn_pts = []
        for s in range(32):
            t = s / 31.0
            hx = sgn * (0.13 + 0.68 * math.sin(t * 1.62) - 0.14 * (t ** 2.5))
            hy = -0.04 + 0.30 * math.sin(t * 2.0) - 0.28 * (t ** 2.15)
            hz = 3.58 + 0.14 * math.sin(t * 1.1) + 0.66 * (t ** 1.68)
            hr = 0.105 * ((1.0 - t * 0.91) ** 0.80)
            horn_pts.append((hx, hy, hz, hr))
        hard_parts.append(
            make_lofted_tube(
                bpy,
                f"DV_GreatHorn_{sgn}",
                horn_pts,
                segs_u=20,
                mat=m_horn,
                ridge_amp=0.055,
                ridge_freq=7,
                annular_amp=0.085,
                annular_freq=28.0,
            )
        )

        # Secondary temple/jaw horn spurs
        hard_parts.append(
            make_lofted_tube(
                bpy,
                f"DV_JawHorn_{sgn}",
                [
                    (sgn * 0.15, -0.08, 3.32, 0.032),
                    (sgn * 0.24, -0.02, 3.36, 0.020),
                    (sgn * 0.30, 0.04, 3.44, 0.005),
                ],
                segs_u=10,
                mat=m_horn,
            )
        )

        # 5 Articulated Wicked Talons per Hand
        for f_i in range(5):
            is_thumb = f_i == 0
            u_f = (f_i - 2.0) * 0.034
            bx = sgn * (1.06 + (0.0 if not is_thumb else -0.07))
            by = -0.35 + (u_f * 0.45 if not is_thumb else -0.05)
            bz = 1.77 + (0.05 if is_thumb else 0.0)
            hard_parts.append(
                make_lofted_tube(
                    bpy,
                    f"DV_Talon_{sgn}_{f_i}",
                    [
                        (bx, by, bz, 0.024),
                        (bx + sgn * 0.045, by - 0.08, bz - 0.09, 0.017),
                        (bx + sgn * 0.020, by - 0.13, bz - 0.18, 0.004),
                    ],
                    segs_u=10,
                    mat=m_horn,
                )
            )

        # Heavy Split Cloven Obsidian Hooves + Rear Fetlock Spur!
        for cleft in (-1.0, 1.0):
            hard_parts.append(
                make_lofted_tube(
                    bpy,
                    f"DV_ClovenHoof_{sgn}_{cleft}",
                    [
                        (sgn * 0.36 + cleft * 0.056, -0.06, 0.13, 0.055, 0.080),
                        (sgn * 0.36 + cleft * 0.064, -0.15, 0.05, 0.064, 0.105),
                        (sgn * 0.36 + cleft * 0.066, -0.18, 0.00, 0.066, 0.115),
                    ],
                    segs_u=12,
                    mat=m_horn,
                )
            )
        hard_parts.append(
            make_lofted_tube(
                bpy,
                f"DV_FetlockSpur_{sgn}",
                [
                    (sgn * 0.36, 0.04, 0.16, 0.032),
                    (sgn * 0.36, 0.13, 0.11, 0.020),
                    (sgn * 0.36, 0.19, 0.06, 0.005),
                ],
                segs_u=8,
                mat=m_horn,
            )
        )

    # Forged Blackened-Steel Sovereign Crown Circlet + Gothic Lancet Spires
    bpy.ops.mesh.primitive_torus_add(major_radius=0.205, minor_radius=0.022, location=(0.0, -0.04, 3.55))
    circlet = bpy.context.active_object
    circlet.scale = (1.02, 1.18, 1.45)
    bpy.ops.object.transform_apply(scale=True)
    circlet.rotation_euler = (math.radians(8.0), 0.0, 0.0)
    for poly in circlet.data.polygons:
        poly.use_smooth = True
    circlet.data.materials.append(m_steel)
    hard_parts.append(circlet)

    for k in range(7):
        ang = math.radians(-78 + k * 26)
        cx = math.sin(ang) * 0.21
        cy = -0.04 - math.cos(ang) * 0.245
        sh = 0.26 if k == 3 else (0.18 if k in (1, 5) else 0.12)
        hard_parts.append(
            make_lofted_tube(
                bpy,
                f"DV_CrownSpire_{k}",
                [
                    (cx, cy, 3.56, 0.026, 0.018),
                    (cx * 1.05, cy * 1.03, 3.56 + sh * 0.6, 0.017, 0.012),
                    (cx * 1.08, cy * 1.05, 3.56 + sh, 0.004, 0.004),
                ],
                segs_u=8,
                mat=m_bronze if k == 3 else m_steel,
            )
        )

    # Forged Halberd-Spade Barb at Tail Tip
    hard_parts.extend(
        make_gothic_armor_plate(
            bpy,
            "DV_TailSpade",
            center=(tail_pts[-1][0], tail_pts[-1][1] + 0.08, tail_pts[-1][2]),
            size_xyz=(0.24, 0.30, 0.022),
            rot_deg=(78, 15, 25),
            arch_bend=0.08,
            point_taper=0.55,
            plate_mat=m_steel,
            trim_mat=m_bronze,
            add_rivets=False,
        )
    )

    # --- C. BLACKENED-STEEL & AGED-BRONZE GOTHIC WAR PANOPLY + OXBLOOD WAR-KILT ---
    for sgn in (-1.0, 1.0):
        # 3-Tiered Gothic Spiked Pauldrons with Bronze Trim & Rivets!
        for tier, (px, pz, sx, sy, ry_deg) in enumerate(
            (
                (0.56, 3.07, 0.46, 0.38, -22),
                (0.66, 2.94, 0.42, 0.34, -34),
                (0.73, 2.80, 0.36, 0.28, -44),
            )
        ):
            hard_parts.extend(
                make_gothic_armor_plate(
                    bpy,
                    f"DV_Pauldron_{sgn}_{tier}",
                    center=(sgn * px, 0.00, pz),
                    size_xyz=(sx, sy, 0.032),
                    rot_deg=(0, sgn * ry_deg, sgn * -86),
                    arch_bend=0.30,
                    plate_mat=m_steel,
                    trim_mat=m_bronze,
                )
            )
        # Pauldron horn-crest spike
        hard_parts.append(
            make_lofted_tube(
                bpy,
                f"DV_PauldronCrest_{sgn}",
                [
                    (sgn * 0.60, 0.00, 3.12, 0.040),
                    (sgn * 0.75, 0.03, 3.27, 0.025),
                    (sgn * 0.86, 0.06, 3.45, 0.005),
                ],
                segs_u=10,
                mat=m_bronze,
            )
        )

        # Gothic Vambraces on Forearms
        hard_parts.extend(
            make_gothic_armor_plate(
                bpy,
                f"DV_Vambrace_{sgn}",
                center=(sgn * 0.98, -0.15, 2.18),
                size_xyz=(0.28, 0.40, 0.028),
                rot_deg=(28, sgn * -18, sgn * -72),
                arch_bend=0.34,
                plate_mat=m_steel,
                trim_mat=m_bronze,
            )
        )

        # Layered Hip Tassets (Faulds) & Spiked Poleyn/Shin Greaves
        for t_i, (fx, fz, fsx, fsy) in enumerate(((0.34, 1.84, 0.34, 0.34), (0.37, 1.64, 0.30, 0.30))):
            hard_parts.extend(
                make_gothic_armor_plate(
                    bpy,
                    f"DV_Tasset_{sgn}_{t_i}",
                    center=(sgn * fx, -0.02, fz),
                    size_xyz=(fsx, fsy, 0.026),
                    rot_deg=(0, sgn * -15, sgn * -84),
                    arch_bend=0.24,
                    plate_mat=m_steel,
                    trim_mat=m_bronze,
                )
            )
        hard_parts.extend(
            make_gothic_armor_plate(
                bpy,
                f"DV_KneeGreave_{sgn}",
                center=(sgn * 0.32, -0.23, 1.12),
                size_xyz=(0.26, 0.46, 0.030),
                rot_deg=(-12, 0, 0),
                arch_bend=0.30,
                plate_mat=m_steel,
                trim_mat=m_bronze,
            )
        )

        # Draped Iron Chains from Pauldrons to Chest & across War-Girdle (matching Commander Master motif!)
        hard_parts.extend(
            make_chain_span(
                bpy,
                f"DV_ChestChain_{sgn}",
                (sgn * 0.44, -0.18, 2.98),
                (sgn * 0.12, -0.25, 2.82),
                sag_z=0.06,
                n_links=6,
                link_r=0.036,
                wire_r=0.011,
                mat=m_iron if "m_iron" in locals() else m_steel,
            )
        )

    # Heavy Forged War-Girdle Belt + Gothic Central Buckle Shield + Belt Chain Swag
    hard_parts.extend(
        make_gothic_armor_plate(
            bpy,
            "DV_WarBuckle",
            center=(0.0, -0.23, 1.98),
            size_xyz=(0.28, 0.28, 0.032),
            rot_deg=(0, 0, 0),
            arch_bend=0.18,
            point_taper=0.45,
            plate_mat=m_steel,
            trim_mat=m_bronze,
        )
    )
    bpy.ops.mesh.primitive_torus_add(major_radius=0.285, minor_radius=0.044, location=(0.0, 0.0, 2.00))
    girdle = bpy.context.active_object
    girdle.scale = (1.12, 0.78, 1.45)
    bpy.ops.object.transform_apply(scale=True)
    for poly in girdle.data.polygons:
        poly.use_smooth = True
    girdle.data.materials.append(m_steel)
    hard_parts.append(girdle)

    hard_parts.extend(
        make_chain_span(
            bpy,
            "DV_BeltChainSwag",
            (-0.24, -0.21, 1.96),
            (0.24, -0.21, 1.96),
            sag_z=0.13,
            n_links=9,
            link_r=0.036,
            wire_r=0.011,
            mat=m_bronze,
        )
    )

    # Multi-Layered Tattered Oxblood Crimson War-Tabard / Kilt (front & back panels with deep pleats!)
    for panel_name, y_off, w_top, len_z in (("Front", -0.21, 0.34, 1.24), ("Back", 0.23, 0.42, 1.32)):
        bm_c = bmesh.new()
        cw, ch = 16, 18
        c_grid = []
        for iy in range(ch + 1):
            vt = iy / ch
            row = []
            for ix in range(cw + 1):
                ut = (ix / cw) - 0.5
                tatter = 0.20 * (abs(math.sin(ut * math.pi * 6.0 + (0.4 if panel_name == "Back" else 0.0))) ** 1.4) * (vt ** 2.6)
                pleat = 0.028 * math.sin(ut * math.pi * 8.0) * (0.3 + 0.7 * vt)
                px = ut * (w_top + 0.16 * vt)
                sgn_y = -1.0 if y_off < 0 else 1.0
                py = y_off + sgn_y * (0.04 * math.sin(vt * math.pi) + pleat)
                pz = 1.95 - vt * len_z + tatter
                row.append(bm_c.verts.new((px, py, pz)))
            c_grid.append(row)
        for iy in range(ch):
            for ix in range(cw):
                if y_off < 0:
                    bm_c.faces.new([c_grid[iy][ix], c_grid[iy][ix + 1], c_grid[iy + 1][ix + 1], c_grid[iy + 1][ix]])
                else:
                    bm_c.faces.new([c_grid[iy][ix], c_grid[iy + 1][ix], c_grid[iy + 1][ix + 1], c_grid[iy][ix + 1]])
        bmesh.ops.recalc_face_normals(bm_c, faces=bm_c.faces)
        cm = bpy.data.meshes.new(f"DV_WarKilt_{panel_name}")
        bm_c.to_mesh(cm)
        bm_c.free()
        for poly in cm.polygons:
            poly.use_smooth = True
        co = bpy.data.objects.new(f"DV_WarKilt_{panel_name}", cm)
        bpy.context.scene.collection.objects.link(co)
        sol = co.modifiers.new("Solid", "SOLIDIFY")
        sol.thickness = 0.016
        co.data.materials.append(m_cloth)
        hard_parts.append(co)

    # --- D. MONUMENTAL ARTICULATED BAT / DRAGON GREAT-WINGS (4.6M SPAN, VEINED LEATHERY MEMBRANES) ---
    for sgn in (-1.0, 1.0):
        w_root = Vector((sgn * 0.18, 0.18, 2.86))
        w_wrist = Vector((sgn * 1.42, 0.34, 3.80))
        # Wicked curved alula thumb-claw at wing apex
        hard_parts.append(
            make_lofted_tube(
                bpy,
                f"DV_WingThumbClaw_{sgn}",
                [
                    (w_wrist.x, w_wrist.y, w_wrist.z, 0.055),
                    (w_wrist.x + sgn * 0.10, w_wrist.y - 0.08, w_wrist.z + 0.18, 0.032),
                    (w_wrist.x + sgn * 0.15, w_wrist.y - 0.15, w_wrist.z + 0.34, 0.006),
                ],
                segs_u=10,
                mat=m_horn,
            )
        )

        finger_tips = [
            Vector((sgn * 2.34, 0.26, 3.52)),
            Vector((sgn * 2.20, 0.40, 2.62)),
            Vector((sgn * 1.72, 0.48, 1.82)),
            Vector((sgn * 1.04, 0.46, 1.44)),
        ]
        finger_curves = []
        for f_i, tip in enumerate(finger_tips):
            c_pts = []
            for s in range(14):
                t = s / 13.0
                bow = Vector((sgn * 0.18 * math.sin(t * math.pi), 0.14 * math.sin(t * math.pi), 0.11 * math.sin(t * math.pi)))
                c_pts.append(w_wrist.lerp(tip, t) + bow)
            finger_curves.append(c_pts)
            hard_parts.append(
                make_lofted_tube(
                    bpy,
                    f"DV_WingPhalange_{sgn}_{f_i}",
                    [(p.x, p.y, p.z, 0.044 * (1.0 - 0.80 * (idx / 13.0))) for idx, p in enumerate(c_pts)],
                    segs_u=10,
                    mat=m_horn,
                )
            )

        inner_anchor = [w_root.lerp(Vector((sgn * 0.32, 0.22, 1.92)), s / 13.0) for s in range(14)]
        all_ribs = finger_curves + [inner_anchor]

        for m_i in range(len(all_ribs) - 1):
            rib_a, rib_b = all_ribs[m_i], all_ribs[m_i + 1]
            bm_w = bmesh.new()
            nu_w, nv_w = 14, len(rib_a)
            w_grid = []
            for iv in range(nv_w):
                tv = iv / (nv_w - 1)
                pa, pb = rib_a[iv], rib_b[iv]
                row = []
                for iu in range(nu_w + 1):
                    tu = iu / nu_w
                    p = pa.lerp(pb, tu)
                    scallop_z = 0.25 * math.sin(tu * math.pi) * (tv ** 1.85)
                    billow_y = 0.13 * math.sin(tu * math.pi) * math.sin(tv * math.pi)
                    # Raised vascular membrane veins radiating through wing web
                    vein = 0.010 * math.sin(tu * math.pi * 5.0 + tv * 6.0) * math.sin(tu * math.pi)
                    row.append(bm_w.verts.new((p.x, p.y + billow_y + vein, p.z + scallop_z)))
                w_grid.append(row)
            for iv in range(nv_w - 1):
                for iu in range(nu_w):
                    bm_w.faces.new([w_grid[iv][iu], w_grid[iv][iu + 1], w_grid[iv + 1][iu + 1], w_grid[iv + 1][iu]])
            bmesh.ops.recalc_face_normals(bm_w, faces=bm_w.faces)
            wm = bpy.data.meshes.new(f"DV_WingMembrane_{sgn}_{m_i}")
            bm_w.to_mesh(wm)
            bm_w.free()
            for poly in wm.polygons:
                poly.use_smooth = True
            wo = bpy.data.objects.new(f"DV_WingMembrane_{sgn}_{m_i}", wm)
            bpy.context.scene.collection.objects.link(wo)
            sol_w = wo.modifiers.new("Solid", "SOLIDIFY")
            sol_w.thickness = 0.014
            wo.data.materials.append(m_wing)
            hard_parts.append(wo)

    # Apply modifiers & join cleanly
    for obj in hard_parts:
        if obj.modifiers:
            bpy.context.view_layer.objects.active = obj
            for mod in list(obj.modifiers):
                bpy.ops.object.modifier_apply(modifier=mod.name)

    bpy.ops.object.select_all(action="DESELECT")
    for p in hard_parts:
        p.select_set(True)
    bpy.context.view_layer.objects.active = hard_parts[0]
    bpy.ops.object.join()
    mesh_obj = bpy.context.active_object
    mesh_obj.name = "DEVIL_OVERLORD_Mesh"

    min_z = min(v.co.z for v in mesh_obj.data.vertices)
    for v in mesh_obj.data.vertices:
        v.co.z -= min_z

    bones_spec = [
        ("root", (0, 0, 0), (0, -0.35, 0), None),
        ("pelvis", (0, 0.03, 1.82), (0, 0.01, 2.12), "root"),
        ("spine_01", (0, 0.01, 2.12), (0, -0.01, 2.50), "pelvis"),
        ("spine_02", (0, -0.01, 2.50), (0, -0.01, 2.95), "spine_01"),
        ("neck_01", (0, 0.00, 3.04), (0, -0.02, 3.30), "spine_02"),
        ("head", (0, -0.02, 3.30), (0, -0.04, 3.66), "neck_01"),
        ("clavicle_l", (0.12, 0.0, 2.96), (0.54, 0.0, 2.92), "spine_02"),
        ("upperarm_l", (0.54, 0.0, 2.92), (0.86, -0.06, 2.34), "clavicle_l"),
        ("lowerarm_l", (0.86, -0.06, 2.34), (1.05, -0.32, 1.84), "upperarm_l"),
        ("hand_l", (1.05, -0.32, 1.84), (1.08, -0.46, 1.62), "lowerarm_l"),
        ("clavicle_r", (-0.12, 0.0, 2.96), (-0.54, 0.0, 2.92), "spine_02"),
        ("upperarm_r", (-0.54, 0.0, 2.92), (-0.86, -0.06, 2.34), "clavicle_r"),
        ("lowerarm_r", (-0.86, -0.06, 2.34), (-1.05, -0.32, 1.84), "upperarm_r"),
        ("hand_r", (-1.05, -0.32, 1.84), (-1.08, -0.46, 1.62), "lowerarm_r"),
        ("wing_inner_l", (0.18, 0.18, 2.86), (1.42, 0.34, 3.80), "spine_02"),
        ("wing_outer_l", (1.42, 0.34, 3.80), (2.26, 0.34, 3.05), "wing_inner_l"),
        ("wing_inner_r", (-0.18, 0.18, 2.86), (-1.42, 0.34, 3.80), "spine_02"),
        ("wing_outer_r", (-1.42, 0.34, 3.80), (-2.26, 0.34, 3.05), "wing_inner_r"),
        ("thigh_l", (0.24, 0.02, 1.82), (0.32, -0.14, 1.08), "pelvis"),
        ("calf_l", (0.32, -0.14, 1.08), (0.36, 0.20, 0.58), "thigh_l"),
        ("foot_l", (0.36, 0.20, 0.58), (0.36, -0.14, 0.02), "calf_l"),
        ("thigh_r", (-0.24, 0.02, 1.82), (-0.32, -0.14, 1.08), "pelvis"),
        ("calf_r", (-0.32, -0.14, 1.08), (-0.36, 0.20, 0.58), "thigh_r"),
        ("foot_r", (-0.36, 0.20, 0.58), (-0.36, -0.14, 0.02), "calf_r"),
        ("tail_01", (0.0, 0.18, 1.82), (0.25, 1.18, 0.38), "pelvis"),
    ]
    return mesh_obj, bones_spec


# ==============================================================================
# ARMATURE SKINNING, FULL-BONE-KEYED MUTED-NLA ACTIONS & FBX EXPORT
# ==============================================================================


def assign_smooth_proximity_weights(mesh_obj, arm_obj):
    mesh_obj.vertex_groups.clear()
    deform_bones = [b for b in arm_obj.data.bones if b.name != "root"]
    vgroups = {b.name: mesh_obj.vertex_groups.new(name=b.name) for b in deform_bones}

    bone_segs = []
    for b in deform_bones:
        h = arm_obj.matrix_world @ b.head_local
        t = arm_obj.matrix_world @ b.tail_local
        seg = t - h
        bone_segs.append((b.name, h, seg, max(seg.length_squared, 1e-8)))

    mw = mesh_obj.matrix_world
    for v in mesh_obj.data.vertices:
        vp = mw @ v.co
        d0, b0 = 1e9, None
        d1, b1 = 1e9, None
        d2, b2 = 1e9, None
        for bname, h, seg, seg_len2 in bone_segs:
            proj = (vp - h).dot(seg) / seg_len2
            if proj < 0.0:
                proj = 0.0
            elif proj > 1.0:
                proj = 1.0
            d = (vp - (h + seg * proj)).length
            if d < d0:
                d2, b2 = d1, b1
                d1, b1 = d0, b0
                d0, b0 = d, bname
            elif d < d1:
                d2, b2 = d1, b1
                d1, b1 = d, bname
            elif d < d2:
                d2, b2 = d, bname
        top = [(d0, b0), (d1, b1), (d2, b2)]
        weights = [1.0 / ((d + 0.055) ** 2.5) for d, b in top if b is not None]
        w_sum = sum(weights)
        for (d, bname), w in zip([x for x in top if x[1] is not None], weights):
            nw = w / w_sum
            if nw > 0.01:
                vgroups[bname].add([v.index], nw, "REPLACE")


def reset_pose(arm_obj):
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "XYZ"
        pb.location = (0.0, 0.0, 0.0)
        pb.rotation_euler = (0.0, 0.0, 0.0)
        pb.scale = (1.0, 1.0, 1.0)


def rig_animate_and_export(bpy, cid, mesh_obj, bones_spec, out_fbx_dir):
    arm_data = bpy.data.armatures.new(f"{cid}_ArmatureData")
    arm_obj = bpy.data.objects.new(f"{cid}_Armature", arm_data)
    bpy.context.scene.collection.objects.link(arm_obj)

    bpy.ops.object.select_all(action="DESELECT")
    arm_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")
    eb = arm_data.edit_bones
    for bname, head, tail, parent in bones_spec:
        b = eb.new(bname)
        b.head, b.tail = head, tail
        if parent and parent in eb:
            b.parent = eb[parent]
    bpy.ops.object.mode_set(mode="OBJECT")

    mesh_obj.parent = arm_obj
    arm_mod = mesh_obj.modifiers.new(name="Armature", type="ARMATURE")
    arm_mod.object = arm_obj
    assign_smooth_proximity_weights(mesh_obj, arm_obj)

    arm_obj.animation_data_create()
    clips = {
        "Idle": (
            1,
            48,
            [
                (1, (0, 0, 0), {}),
                (24, (0, 0, 0.03), {"spine_01": (3.0, 0, 0), "head": (-2.5, 0, 0), "wing_inner_l": (4, 0, 5), "wing_inner_r": (4, 0, -5), "tail_clapper": (8, 0, 0), "tail_01": (0, 0, 10)}),
                (48, (0, 0, 0), {}),
            ],
        ),
        "Walk": (
            1,
            32,
            [
                (1, (0, 0, 0), {"thigh_l": (22, 0, 0), "thigh_r": (-22, 0, 0), "upperarm_l": (-16, 0, 0), "upperarm_r": (16, 0, 0)}),
                (9, (0, 0, 0.04), {}),
                (17, (0, 0, 0), {"thigh_l": (-22, 0, 0), "thigh_r": (22, 0, 0), "upperarm_l": (16, 0, 0), "upperarm_r": (-16, 0, 0)}),
                (25, (0, 0, 0.04), {}),
                (32, (0, 0, 0), {"thigh_l": (22, 0, 0), "thigh_r": (-22, 0, 0), "upperarm_l": (-16, 0, 0), "upperarm_r": (16, 0, 0)}),
            ],
        ),
        "Attack": (
            1,
            28,
            [
                (1, (0, 0, 0), {}),
                (10, (0, 0.05, 0.04), {"spine_01": (-16, 0, 0), "head": (-12, 0, 0), "upperarm_l": (-48, 0, -15), "upperarm_r": (-48, 0, 15), "wing_inner_l": (-12, 0, 18), "wing_inner_r": (-12, 0, -18)}),
                (16, (0, -0.14, -0.05), {"spine_01": (24, 0, 0), "head": (18, 0, 0), "upperarm_l": (38, 0, 10), "upperarm_r": (38, 0, -10)}),
                (28, (0, 0, 0), {}),
            ],
        ),
        "Death": (
            1,
            36,
            [
                (1, (0, 0, 0), {}),
                (16, (0, 0, -0.22), {"pelvis": (-32, 0, 0), "head": (22, 0, 0)}),
                (36, (0, 0, -0.68), {"pelvis": (-82, 0, 0), "head": (15, 0, 0)}),
            ],
        ),
    }

    for act_name, (f_start, f_end, keyframes) in clips.items():
        act = bpy.data.actions.new(name=act_name)
        act.use_fake_user = True
        arm_obj.animation_data.action = act
        for frame_idx, pel_loc, rot_map in keyframes:
            reset_pose(arm_obj)
            if "pelvis" in arm_obj.pose.bones:
                arm_obj.pose.bones["pelvis"].location = pel_loc
            for bname, deg_xyz in rot_map.items():
                if bname in arm_obj.pose.bones:
                    arm_obj.pose.bones[bname].rotation_euler = tuple(math.radians(a) for a in deg_xyz)
            for pb in arm_obj.pose.bones:
                pb.keyframe_insert(data_path="location", frame=frame_idx)
                pb.keyframe_insert(data_path="rotation_euler", frame=frame_idx)
                pb.keyframe_insert(data_path="scale", frame=frame_idx)

        trk = arm_obj.animation_data.nla_tracks.new()
        trk.name = act_name
        strip = trk.strips.new(act_name, f_start, act)
        strip.frame_end = f_end
        trk.mute = True  # Guardrail: keep ALL NLA tracks muted!

    arm_obj.animation_data.action = bpy.data.actions["Idle"]
    bpy.context.scene.frame_set(1)
    reset_pose(arm_obj)

    os.makedirs(out_fbx_dir, exist_ok=True)
    fbx_path = os.path.join(out_fbx_dir, f"{cid}.fbx")
    bpy.ops.object.select_all(action="DESELECT")
    arm_obj.select_set(True)
    mesh_obj.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.export_scene.fbx(
        filepath=fbx_path,
        use_selection=True,
        object_types={"ARMATURE", "MESH"},
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_ALL",
        axis_forward="-Y",
        axis_up="Z",
        add_leaf_bones=False,
        bake_anim=True,
        bake_anim_use_all_bones=True,
        bake_anim_use_nla_strips=False,
        bake_anim_use_all_actions=True,
        bake_anim_force_startend_keying=True,
        bake_anim_simplify_factor=0.0,
    )
    tris = sum(max(0, len(p.vertices) - 2) for p in mesh_obj.data.polygons)
    print(f"[HERO] Exported {fbx_path} ({os.path.getsize(fbx_path)} bytes, {tris} tris, {len(arm_obj.data.bones)} bones)")
    return arm_obj


# ==============================================================================
# 1920x1080 CYCLES STUDIO RENDERER WITH EXACT PROJECTED-FRUSTUM TIGHT FRAMING
# ==============================================================================


def render_hero_studio_1080p(bpy, cid, mesh_obj, out_renders_dir, yaw_deg=26.0, pitch_deg=7.5):
    from bpy_extras.object_utils import world_to_camera_view
    from mathutils import Vector

    scene = bpy.context.scene
    scene.render.resolution_x = 1920
    scene.render.resolution_y = 1080
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"

    scene.render.engine = "CYCLES"
    scene.cycles.samples = 128
    scene.cycles.use_denoising = True
    try:
        prefs = bpy.context.preferences.addons["cycles"].preferences
        for dev_type in ("OPTIX", "CUDA", "HIP"):
            try:
                prefs.compute_device_type = dev_type
                if hasattr(prefs, "refresh_devices"):
                    prefs.refresh_devices()
                else:
                    prefs.get_devices()
                gpu_devs = [d for d in prefs.devices if d.type != "CPU"]
                if gpu_devs:
                    for d in prefs.devices:
                        d.use = d.type != "CPU"
                    scene.cycles.device = "GPU"
                    break
            except Exception:
                continue
    except Exception:
        pass

    try:
        scene.view_settings.exposure = 0.35
    except Exception:
        pass

    bpy.context.view_layer.update()
    mw = mesh_obj.matrix_world
    # Stride-sample vertices for fast exact camera-space framing
    step = max(1, len(mesh_obj.data.vertices) // 4000)
    sample_pts = [mw @ mesh_obj.data.vertices[i].co for i in range(0, len(mesh_obj.data.vertices), step)]
    xs = [p.x for p in sample_pts]
    ys = [p.y for p in sample_pts]
    zs = [p.z for p in sample_pts]
    bmin = Vector((min(xs), min(ys), min(zs)))
    bmax = Vector((max(xs), max(ys), max(zs)))
    center = 0.5 * (bmin + bmax)
    span_z = bmax.z - bmin.z
    max_horiz = max(bmax.x - bmin.x, bmax.y - bmin.y)

    # Compact, subtle sculpted dark-basalt plinth right beneath feet/claws (not a giant empty tray!)
    foot_pts = [p for p in sample_pts if p.z < bmin.z + 0.22 * span_z]
    if foot_pts:
        foot_cx = 0.5 * (min(p.x for p in foot_pts) + max(p.x for p in foot_pts))
        foot_cy = 0.5 * (min(p.y for p in foot_pts) + max(p.y for p in foot_pts))
        foot_r = max(math.hypot(p.x - foot_cx, p.y - foot_cy) for p in foot_pts) * 1.24
    else:
        foot_cx, foot_cy, foot_r = center.x, center.y, max_horiz * 0.38

    m_plinth = build_pbr_material(
        bpy,
        f"{cid}_BasaltPlinth",
        base_rgb=(0.042, 0.044, 0.050),
        edge_rgb=(0.12, 0.125, 0.14),
        cavity_rgb=(0.010, 0.010, 0.014),
        metallic=0.08,
        roughness=0.72,
        bump_scale=22.0,
        bump_strength=0.38,
    )
    plinth_h = 0.10
    bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=foot_r, depth=plinth_h, location=(foot_cx, foot_cy, -plinth_h * 0.5))
    plinth = bpy.context.active_object
    for poly in plinth.data.polygons:
        poly.use_smooth = True
    bev = plinth.modifiers.new("Bevel", "BEVEL")
    bev.width = 0.020
    bev.segments = 3
    plinth.data.materials.append(m_plinth)

    # Include plinth perimeter in framing points so nothing is clipped
    for k in range(16):
        a = (k / 16.0) * math.tau
        sample_pts.append(Vector((foot_cx + math.cos(a) * foot_r, foot_cy + math.sin(a) * foot_r, -plinth_h)))

    # Neutral dark-charcoal studio world matching CHR_C02_COMMANDER_MASTER.png
    world = bpy.data.worlds.new(f"{cid}_World")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (0.032, 0.032, 0.036, 1.0)
        bg.inputs[1].default_value = 0.85

    # Create 65mm portrait telephoto camera and solve exact distance + target centering so character fills 84% of frame!
    yaw_rad = math.radians(yaw_deg)
    pitch_rad = math.radians(pitch_deg)
    cam_dir = Vector(
        (
            -math.sin(yaw_rad) * math.cos(pitch_rad),
            -math.cos(yaw_rad) * math.cos(pitch_rad),
            math.sin(pitch_rad),
        )
    ).normalized()

    target = Vector((center.x, center.y, 0.5 * (-plinth_h + bmax.z)))
    bpy.ops.object.camera_add(location=target + cam_dir * 6.0)
    cam = bpy.context.active_object
    cam.data.lens = 65.0
    cam.data.sensor_fit = "HORIZONTAL"
    cam.data.sensor_width = 36.0
    scene.camera = cam

    # Iterative exact camera-view NDC framing solver (centers projected bounds at (0.5, 0.5) & fills 84% max span)
    cam_dist = max(span_z, max_horiz) * 2.2
    for _ in range(10):
        cam.location = target + cam_dir * cam_dist
        cam.rotation_euler = (target - cam.location).normalized().to_track_quat("-Z", "Y").to_euler()
        bpy.context.view_layer.update()

        ndc = [world_to_camera_view(scene, cam, p) for p in sample_pts]
        u_min, u_max = min(c.x for c in ndc), max(c.x for c in ndc)
        v_min, v_max = min(c.y for c in ndc), max(c.y for c in ndc)
        u_span = max(1e-4, u_max - u_min)
        v_span = max(1e-4, v_max - v_min)

        # Shift target in camera right/up plane to center u_mid=0.50, v_mid=0.50
        cam_right = cam.matrix_world.to_3x3() @ Vector((1, 0, 0))
        cam_up = cam.matrix_world.to_3x3() @ Vector((0, 1, 0))
        fov_h = 2.0 * math.atan(36.0 / (2.0 * 65.0))
        fov_v = 2.0 * math.atan((36.0 * 9.0 / 16.0) / (2.0 * 65.0))
        world_w = 2.0 * cam_dist * math.tan(fov_h * 0.5)
        world_h = 2.0 * cam_dist * math.tan(fov_v * 0.5)

        target += cam_right * (((u_min + u_max) * 0.5 - 0.5) * world_w)
        target += cam_up * (((v_min + v_max) * 0.5 - 0.5) * world_h)

        # Scale distance so max(v_span / 0.85, u_span / 0.86) == 1.0 (fills 85% height / 86% width, zero crop!)
        fill_ratio = max(v_span / 0.85, u_span / 0.86)
        cam_dist *= fill_ratio

    cam.location = target + cam_dir * cam_dist
    cam.rotation_euler = (target - cam.location).normalized().to_track_quat("-Z", "Y").to_euler()
    bpy.context.view_layer.update()

    # Studio Chiaroscuro 4-Light Softbox Rig (neutral key + cool slate fill + dual rim lights)
    s_scale = max(span_z, max_horiz)

    def add_area_light(lname, pos, energy, color, size):
        bpy.ops.object.light_add(type="AREA", location=pos)
        lt = bpy.context.active_object
        lt.name = lname
        lt.data.energy = energy
        lt.data.color = color
        lt.data.size = size
        lt.rotation_euler = (target - Vector(pos)).normalized().to_track_quat("-Z", "Y").to_euler()
        return lt

    # 1. Crisp Neutral-Warm Studio Key Softbox (reveals true bronze, blackened steel, and obsidian hide without salmon tint)
    add_area_light(
        "KeySoftbox",
        target + Vector((-0.78 * cam_dist, -0.75 * cam_dist, 0.65 * s_scale)),
        energy=155.0 * (s_scale ** 2),
        color=(1.0, 0.94, 0.88),
        size=0.95 * s_scale,
    )
    # 2. Cool Subterranean Slate Fill Softbox
    add_area_light(
        "SlateFill",
        target + Vector((0.88 * cam_dist, -0.68 * cam_dist, 0.22 * s_scale)),
        energy=68.0 * (s_scale ** 2),
        color=(0.76, 0.84, 0.96),
        size=1.35 * s_scale,
    )
    # 3. High Cold Steel Back-Rim (carves horns, bell crown, and wing top edges)
    add_area_light(
        "RimHighRight",
        target + Vector((0.62 * cam_dist, 0.82 * cam_dist, 0.82 * s_scale)),
        energy=195.0 * (s_scale ** 2),
        color=(0.72, 0.85, 1.0),
        size=0.75 * s_scale,
    )
    # 4. Left Forge-Ember Rim Kick (subtle warm rim edge on left silhouette without flooding face)
    add_area_light(
        "RimLeftEmber",
        target + Vector((-0.72 * cam_dist, 0.72 * cam_dist, 0.35 * s_scale)),
        energy=95.0 * (s_scale ** 2),
        color=(1.0, 0.52, 0.24),
        size=0.65 * s_scale,
    )

    os.makedirs(out_renders_dir, exist_ok=True)
    out_png = os.path.join(out_renders_dir, f"{cid}.png")
    scene.render.filepath = out_png
    bpy.ops.render.render(write_still=True)
    print(f"[RENDER] Saved tight-framed 1920x1080 studio portrait: {out_png}")


def main():
    import bpy

    args = parse_args()

    # 1. Regenerate BOSS_10_BELLBACK (The Bellback — Mission 10 First Boss)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bell_mesh, bell_bones = build_bellback(bpy)
    rig_animate_and_export(bpy, "BOSS_10_BELLBACK", bell_mesh, bell_bones, args.out_fbx)
    render_hero_studio_1080p(bpy, "BOSS_10_BELLBACK", bell_mesh, args.out_renders, yaw_deg=32.0, pitch_deg=11.0)

    # 2. Regenerate DEVIL_OVERLORD (The Devil Himself)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    devil_mesh, devil_bones = build_devil_overlord(bpy)
    rig_animate_and_export(bpy, "DEVIL_OVERLORD", devil_mesh, devil_bones, args.out_fbx)
    render_hero_studio_1080p(bpy, "DEVIL_OVERLORD", devil_mesh, args.out_renders, yaw_deg=18.0, pitch_deg=6.5)


if __name__ == "__main__":
    main()
