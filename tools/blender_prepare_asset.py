"""Blender 5.3 headless asset prep template for Devil Approaches.

Run on Windows once Alfred outputs a high-poly master mesh:
  "C:\\Program Files\\Blender Foundation\\Blender 5.3\\blender.exe" --background --python tools/blender_prepare_asset.py -- --in master.glb --out runtime.fbx --target-tris 8000 --height-cm 200
"""
import sys
import argparse


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    p = argparse.ArgumentParser()
    p.add_argument("--in", dest="inp", required=True)
    p.add_argument("--out", dest="out", required=True)
    p.add_argument("--target-tris", type=int, default=8000)
    p.add_argument("--height-cm", type=float, default=200.0)
    return p.parse_args(argv)


def main():
    args = parse_args()
    import bpy  # Available only inside Blender runtime

    bpy.ops.wm.read_factory_settings(use_empty=True)
    if args.inp.lower().endswith((".glb", ".gltf")):
        bpy.ops.import_scene.gltf(filepath=args.inp)
    elif args.inp.lower().endswith(".obj"):
        bpy.ops.wm.obj_import(filepath=args.inp)
    elif args.inp.lower().endswith(".fbx"):
        bpy.ops.import_scene.fbx(filepath=args.inp)

    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if not meshes:
        raise RuntimeError("No meshes imported")

    # Join, center bottom pivot at origin, scale to UE cm
    bpy.ops.object.select_all(action="DESELECT")
    for m in meshes:
        m.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    obj = bpy.context.active_object

    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    dims_m = obj.dimensions
    if dims_m.z > 0:
        scale_factor = (args.height_cm / 100.0) / dims_m.z
        obj.scale = (scale_factor, scale_factor, scale_factor)
        bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)

    # Decimate safely toward runtime budget (retain master separately)
    mod = obj.modifiers.new(name="RuntimeDecimate", type="DECIMATE")
    tris = sum(max(0, len(p.vertices) - 2) for p in obj.data.polygons)
    if tris > args.target_tris and tris > 0:
        mod.ratio = max(0.05, args.target_tris / float(tris))
        bpy.ops.object.modifier_apply(modifier=mod.name)

    bpy.ops.export_scene.fbx(filepath=args.out, use_selection=True, axis_forward="X", axis_up="Z", global_scale=100.0)
    print(f"Exported cleaned asset to {args.out}")


if __name__ == "__main__":
    main()
