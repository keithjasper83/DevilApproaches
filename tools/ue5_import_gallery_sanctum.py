"""Headless UE 5.9 importer for ENV_GALLERY_DAIS.glb and ENV_GALLERY_SANCTUM.glb."""
import os
import unreal

MESH_SRC_DIR = r"M:\DevilApproaches_Masters\generated_local\meshes"
DEST_BASE = "/Game/DevilApproaches/Meshes/Gothic"

SLOT_MAT_MAP = {
    "DarkStone": "/Game/DevilApproaches/Materials/M_Wall_Basalt.M_Wall_Basalt",
    "TrimStone": "/Game/DevilApproaches/Materials/M_Wall_Fortified.M_Wall_Fortified",
    "WroughtIron": "/Game/DevilApproaches/Meshes/Gothic/ENV_WALL_FORTIFIED/ENV_WALL_FORTIFIED/Materials/M_Fortified_Iron.M_Fortified_Iron",
    "EmberGlow": "/Game/DevilApproaches/Materials/M_Heart_Veined.M_Heart_Veined",
    "RuneInlay": "/Game/DevilApproaches/Materials/M_BloodChannel_Flow.M_BloodChannel_Flow",
}


def import_and_bind(name):
    src = os.path.join(MESH_SRC_DIR, f"{name}.glb")
    if not os.path.isfile(src):
        raise FileNotFoundError(f"Missing GLB: {src}")

    dest_dir = f"{DEST_BASE}/{name}"
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest_dir
    task.destination_name = name
    task.replace_existing = True
    task.automated = True
    task.save = True

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset_tools.import_asset_tasks([task])

    eal = unreal.EditorAssetLibrary
    mesh = None
    for candidate in (
        f"{dest_dir}/{name}.{name}",
        f"{dest_dir}/StaticMeshes/{name}.{name}",
        f"{dest_dir}/{name}/StaticMeshes/{name}.{name}",
    ):
        if eal.does_asset_exist(candidate.split(".")[0]):
            mesh = eal.load_asset(candidate)
            if isinstance(mesh, unreal.StaticMesh):
                break
            mesh = None

    if mesh is None:
        # Fallback: search under dest_dir for any StaticMesh
        for asset_path in eal.list_assets(dest_dir, recursive=True, include_folder=False):
            loaded = eal.load_asset(asset_path)
            if isinstance(loaded, unreal.StaticMesh):
                mesh = loaded
                break

    if mesh is None:
        raise RuntimeError(f"Failed to locate imported StaticMesh under {dest_dir}")

    loaded_mats = {}
    for key, mat_path in SLOT_MAT_MAP.items():
        m = eal.load_asset(mat_path)
        if m:
            loaded_mats[key] = m

    static_mats = mesh.get_editor_property("static_materials")
    for idx, sm in enumerate(static_mats):
        slot_name = str(sm.get_editor_property("material_slot_name"))
        for key, mat_obj in loaded_mats.items():
            if key.lower() in slot_name.lower():
                mesh.set_material(idx, mat_obj)
                unreal.log(f"[GalleryImport] {name} slot[{idx}] '{slot_name}' -> {mat_obj.get_path_name()}")
                break

    configure_static_lods(mesh, name)
    eal.save_loaded_asset(mesh)
    unreal.log(f"[GalleryImport] Verified & saved {mesh.get_path_name()}")


def configure_static_lods(mesh, name):
    """Configure a 3-level LOD chain (LOD0=100% gallery/video, LOD1=55%, LOD2=25% game)."""
    try:
        subsys = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        if not subsys:
            return
        opts = unreal.StaticMeshReductionOptions()
        opts.auto_compute_lod_screen_size = True
        settings = []
        for pct, screen_sz in ((1.0, 1.0), (0.55, 0.35), (0.25, 0.12)):
            s = unreal.StaticMeshReductionSettings()
            s.percent_triangles = pct
            s.screen_size = screen_sz
            settings.append(s)
        opts.reduction_settings = settings
        subsys.set_lods_with_notification(mesh, opts, True)
        unreal.log(f"[GalleryImport] {name} configured 3-level LODs (100% / 55% / 25%)")
    except Exception as exc:
        unreal.log_warning(f"[GalleryImport] {name} LOD setup skipped: {exc}")


def main():
    for name in ("ENV_GALLERY_DAIS", "ENV_GALLERY_SANCTUM"):
        import_and_bind(name)


if __name__ == "__main__":
    main()
