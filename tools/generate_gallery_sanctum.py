"""Sculpt high-detail Gothic Cathedral Sanctum & Octagonal Rune Dais meshes in Blender 5.3.

Uses tools/gothic_arch_kit.py for lathed profiles, beveled masonry, reusable
sub-assemblies, angle-based shading/UVs, and separated lighting hooks.

Outputs:
  M:/DevilApproaches_Masters/generated_local/meshes/ENV_GALLERY_DAIS.glb
  M:/DevilApproaches_Masters/generated_local/meshes/ENV_GALLERY_SANCTUM.glb
  M:/DevilApproaches_Masters/generated_local/meshes/gallery_lighting_hooks.json

Run headlessly:
  "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" --background --python c:\Dev\DevilApproaches\tools\generate_gallery_sanctum.py
"""
import math
import os
import sys
import bpy
import bmesh

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

import gothic_arch_kit as gak

OUT_DIR = r"M:\DevilApproaches_Masters\generated_local\meshes"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def ensure_materials():
    specs = [
        ("M_Sanctum_DarkStone", (0.08, 0.08, 0.09, 1.0), 0.0, 0.85),
        ("M_Sanctum_TrimStone", (0.16, 0.15, 0.17, 1.0), 0.05, 0.72),
        ("M_Sanctum_WroughtIron", (0.10, 0.10, 0.12, 1.0), 0.85, 0.42),
        ("M_Sanctum_EmberGlow", (1.00, 0.36, 0.08, 1.0), 0.0, 0.35),
        ("M_Sanctum_RuneInlay", (0.85, 0.14, 0.08, 1.0), 0.2, 0.30),
    ]
    mats = []
    for name, col, met, rough in specs:
        mat = bpy.data.materials.new(name=name)
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes.get("Principled BSDF")
        if bsdf:
            bsdf.inputs["Base Color"].default_value = col
            bsdf.inputs["Metallic"].default_value = met
            bsdf.inputs["Roughness"].default_value = rough
        mats.append(mat)
    return mats


def add_oct_ring(bm, z_bot, z_top, r_inner, r_outer, segs=8, mat_idx=0):
    ring_verts = []
    for i in range(segs):
        ang = (2.0 * math.pi * i) / segs + (math.pi / segs)
        ca, sa = math.cos(ang), math.sin(ang)
        v_ib = bm.verts.new((ca * r_inner, sa * r_inner, z_bot))
        v_ob = bm.verts.new((ca * r_outer, sa * r_outer, z_bot))
        v_ot = bm.verts.new((ca * r_outer, sa * r_outer, z_top))
        v_it = bm.verts.new((ca * r_inner, sa * r_inner, z_top))
        ring_verts.append((v_ib, v_ob, v_ot, v_it))

    for i in range(segs):
        a = ring_verts[i]
        b = ring_verts[(i + 1) % segs]
        for quad in [
            (a[0], a[1], b[1], b[0]),
            (a[1], a[2], b[2], b[1]),
            (a[2], a[3], b[3], b[2]),
            (a[3], a[0], b[0], b[3]),
        ]:
            try:
                f = bm.faces.new(quad)
                f.material_index = mat_idx
            except ValueError:
                pass


def finalize_and_export(bm, name, mats, filepath):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    gak.bevel_sharp_edges(bm, width=0.014, segments=2)
    gak.apply_shading_and_uvs(bm, uv_scale=0.5, smooth_angle_deg=38.0)

    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    for m in mats:
        obj.data.materials.append(m)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.gltf(
        filepath=filepath,
        export_format="GLB",
        export_apply=True,
        use_selection=True,
    )
    print(f"Exported {filepath}")


def build_dais(mats, hooks):
    bm = bmesh.new()
    # 3-tier stepped octagonal stone dais: top deck at Z = 0.24 m (24 cm)
    gak.add_cylinder(bm, (0.0, 0.0, 0.04), 2.35, 0.08, segs=8, mat_idx=0, rot_euler=(0.0, 0.0, math.pi / 8.0), smooth=False)
    add_oct_ring(bm, 0.0, 0.085, 2.26, 2.38, segs=8, mat_idx=1)

    gak.add_cylinder(bm, (0.0, 0.0, 0.12), 2.02, 0.08, segs=8, mat_idx=0, rot_euler=(0.0, 0.0, math.pi / 8.0), smooth=False)
    add_oct_ring(bm, 0.08, 0.165, 1.94, 2.05, segs=8, mat_idx=1)
    add_oct_ring(bm, 0.155, 0.168, 1.84, 1.91, segs=8, mat_idx=4)

    gak.add_cylinder(bm, (0.0, 0.0, 0.20), 1.72, 0.08, segs=8, mat_idx=0, rot_euler=(0.0, 0.0, math.pi / 8.0), smooth=False)
    add_oct_ring(bm, 0.16, 0.245, 1.64, 1.75, segs=8, mat_idx=1)
    add_oct_ring(bm, 0.235, 0.248, 1.44, 1.52, segs=8, mat_idx=4)

    # 8 forged-iron corner clamps + radiating floor wedges
    for i in range(8):
        ang = (2.0 * math.pi * i) / 8.0 + (math.pi / 8.0)
        ca, sa = math.cos(ang), math.sin(ang)
        gak.add_box(bm, (ca * 2.32, sa * 2.32, 0.055), (0.18, 0.14, 0.10), mat_idx=2, rot_euler=(0.0, 0.0, ang))
        gak.add_box(bm, (ca * 1.70, sa * 1.70, 0.205), (0.14, 0.11, 0.09), mat_idx=2, rot_euler=(0.0, 0.0, ang))
        gak.add_box(bm, (ca * 0.85, sa * 0.85, 0.242), (1.10, 0.06, 0.012), mat_idx=1, rot_euler=(0.0, 0.0, ang))

    # Recessed floor flagstones around the dais perimeter
    for i in range(16):
        ang = (2.0 * math.pi * i) / 16.0
        ca, sa = math.cos(ang), math.sin(ang)
        gak.add_box(bm, (ca * 2.85, sa * 2.85, 0.012), (0.68, 0.48, 0.024), mat_idx=0, rot_euler=(0.0, 0.0, ang))

    # 4 sculpted lathed wrought-iron corner braziers flanking the dais
    for idx, (bx, by) in enumerate(((-2.25, -2.25), (-2.25, 2.25), (2.25, -2.25), (2.25, 2.25))):
        hooks.append(gak.add_brazier_assembly(bm, bx, by, z_base=0.0, mat_stone=0, mat_iron=2, mat_ember=3, name=f"DaisBrazier_{idx}"))

    finalize_and_export(bm, "ENV_GALLERY_DAIS", mats, os.path.join(OUT_DIR, "ENV_GALLERY_DAIS.glb"))


def build_sanctum(mats, hooks):
    bm = bmesh.new()

    # 1. Grand Central Pointed Gothic Archway (X = +3.5 m)
    gak.add_clustered_pier_assembly(bm, 3.5, -1.95, 2.85)
    gak.add_clustered_pier_assembly(bm, 3.5, +1.95, 2.85)
    gak.add_molded_pointed_arch(bm, 3.45, 0.0, 1.95, 2.80, 5.15, depth=0.52, thickness=0.28, segs_per_side=14, mat_idx=1, add_voussoirs=True)
    gak.add_molded_pointed_arch(bm, 3.65, 0.0, 1.72, 2.75, 4.90, depth=0.38, thickness=0.22, segs_per_side=14, mat_idx=1)

    # 2. Deep Recessed Cathedral Apse & Backlit Rose Window (X = +4.9 m)
    gak.add_box(bm, (5.95, 0.0, 3.40), (0.40, 10.0, 7.20), mat_idx=0)
    gak.add_box(bm, (4.90, -2.55, 3.40), (0.45, 1.60, 7.00), mat_idx=0)
    gak.add_box(bm, (4.90, +2.55, 3.40), (0.45, 1.60, 7.00), mat_idx=0)
    gak.add_box(bm, (4.90, 0.0, 0.65), (0.50, 3.80, 1.30), mat_idx=0)
    gak.add_box(bm, (4.90, 0.0, 1.32), (0.60, 3.90, 0.14), mat_idx=1)

    # 3 Tall Lancet Frames + Mullions + Wrought-Iron Bars
    for ly in (-1.35, 0.0, +1.35):
        gak.add_molded_pointed_arch(bm, 4.82, ly, 0.45, 2.45, 3.15, depth=0.24, thickness=0.14, segs_per_side=6, mat_idx=1)
        for bx in (-0.20, 0.0, +0.20):
            gak.add_box(bm, (4.86, ly + bx, 2.05), (0.04, 0.04, 1.45), mat_idx=2)
    for my in (-0.68, +0.68):
        gak.add_box(bm, (4.82, my, 2.10), (0.26, 0.18, 1.60), mat_idx=1)

    # Grand Gothic Rose Window (X = +4.72 m, Y = 0, Z = 3.75 m)
    gak.add_rose_window_assembly(bm, 4.72, 0.0, 3.75, mat_trim=1, mat_iron=2)

    # 3. Flanking Pointed Blind Arcades (Y = +-3.8 m and +-6.4 m)
    for sy in (-1.0, 1.0):
        for ay in (3.8, 6.4):
            yc = sy * ay
            gak.add_box(bm, (3.65, yc, 3.40), (0.45, 2.50, 7.00), mat_idx=0)
            gak.add_box(bm, (3.42, yc, 0.65), (0.42, 2.55, 1.30), mat_idx=0)
            gak.add_box(bm, (3.36, yc, 1.32), (0.50, 2.60, 0.14), mat_idx=1)
            gak.add_clustered_pier_assembly(bm, 3.38, yc - sy * 1.15, 2.85)
            gak.add_molded_pointed_arch(bm, 3.35, yc, 1.05, 2.80, 4.45, depth=0.32, thickness=0.20, segs_per_side=8, mat_idx=1)
            for bar in (-0.45, 0.0, +0.45):
                gak.add_box(bm, (3.48, yc + bar, 2.25), (0.04, 0.04, 1.75), mat_idx=2)

    # 4. Side Cloister Walls (Y = +-8.0 m)
    for sy in (-1.0, 1.0):
        gak.add_box(bm, (0.50, sy * 8.0, 3.40), (0.50, 9.50, 7.00), mat_idx=0, rot_euler=(0.0, 0.0, math.pi * 0.5))
        for px in (-2.0, 0.5, 3.0):
            gak.add_clustered_pier_assembly(bm, px, sy * 7.65, 4.20)

    # 5. Ribbed Gothic Vaulting Overhead
    gak.add_box(bm, (0.80, 0.0, 6.60), (9.50, 16.50, 0.40), mat_idx=0)
    for vx in (-1.5, 1.0, 3.5):
        gak.add_molded_pointed_arch(bm, vx, 0.0, 5.20, 4.20, 6.45, depth=0.34, thickness=0.26, segs_per_side=10, mat_idx=1)

    # 6. Wrought-Iron Hanging Chains & Caged Lanterns
    for idx, (lx, ly, tz, bz) in enumerate((
        (2.20, -2.40, 5.60, 3.05),
        (2.20, +2.40, 5.60, 3.05),
        (1.00, -4.00, 5.60, 3.35),
        (1.00, +4.00, 5.60, 3.35),
    )):
        hooks.append(gak.add_hanging_lantern_assembly(bm, lx, ly, tz, bz, mat_iron=2, mat_ember=3, name=f"SanctumLantern_{idx}"))

    finalize_and_export(bm, "ENV_GALLERY_SANCTUM", mats, os.path.join(OUT_DIR, "ENV_GALLERY_SANCTUM.glb"))


def main():
    clear_scene()
    mats = ensure_materials()
    hooks = []
    build_dais(mats, hooks)
    build_sanctum(mats, hooks)
    gak.write_lighting_hooks(hooks, os.path.join(OUT_DIR, "gallery_lighting_hooks.json"))


if __name__ == "__main__":
    main()
