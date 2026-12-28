r"""UE 5.9 headless batch importer for local gothic textures, UI assets, 15+ unit
portraits (combined + split layers), OFL fonts, MD_UI materials, sculpted meshes,
and PBR materials for Devil Approaches.

Driven dynamically by data/manifests/unit_portraits.json for unit portraits.
Strict execution order:
  1. Import PBR textures, UI chrome, UI icons, 15+ combined IconsAnim, 15+ split Portraits, OFL Fonts
  2. Import sculpted .glb meshes & fix mesh material usage flags
  3. Build 6 MD_UI materials under /Game/DevilApproaches/UI/Materials/
  4. Build 8 terrain/heart PBR materials via create_all_materials()
  5. Invoke ue5_import_heart_materials.import_and_build_heart_assets(asset_tools, registry)
     (if module exists) AFTER create_all_materials() and BEFORE verify_all_assets()
  6. Verify every expected asset + strict C06/S39 provenance holds; fail non-zero on any error.

Run headlessly via:
  "C:/Users/Keith/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" ^
    "c:/Dev/DevilApproaches/unreal/DevilApproaches/DevilApproaches.uproject" ^
    -run=pythonscript -script="c:/Dev/DevilApproaches/tools/ue5_import_gothic_assets.py" ^
    -unattended -nopause -nosplash -nullrhi
"""
import json
import os
import sys
import unreal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(SCRIPT_DIR)
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

MANIFEST_PORTRAITS = os.path.join(REPO_ROOT, "data", "manifests", "unit_portraits.json")
GENERATED_ROOT = r"M:\DevilApproaches_Masters\generated_local"
TEX_SRC_DIR = os.path.join(GENERATED_ROOT, "textures")
CHROME_SRC_DIR = os.path.join(GENERATED_ROOT, "ui", "chrome")
ICONS_SRC_DIR = os.path.join(GENERATED_ROOT, "ui", "icons")
ANIM_SRC_DIR = os.path.join(GENERATED_ROOT, "ui", "icons_anim")
PORTRAITS_SRC_DIR = os.path.join(GENERATED_ROOT, "ui", "portraits")
FONTS_SRC_DIR = os.path.join(GENERATED_ROOT, "ui", "fonts")
MESH_SRC_DIR = os.path.join(GENERATED_ROOT, "meshes")

DEST_TEXTURES = "/Game/DevilApproaches/Textures"
DEST_UI_CHROME = "/Game/DevilApproaches/UI/Chrome"
DEST_HUD_REFERENCE = "/Game/DevilApproaches/UI/Reference"
HUD_REFERENCE_PARTS = (
    "Rail", "Drawer", "Objectives", "Plaque", "PlaqueActive", "Session", "SessionActive",
    "Menu", "Tiles", "Nameplate", "Gold", "Stone", "Ore", "Wood", "Food", "Water",
    "Essence", "Delver", "Ironclad", "Arbalest",
)
DEST_UI_ICONS = "/Game/DevilApproaches/UI/Icons"
DEST_UI_ANIM = "/Game/DevilApproaches/UI/IconsAnim"
DEST_UI_PORTRAITS = "/Game/DevilApproaches/UI/Portraits"
DEST_UI_FONTS = "/Game/DevilApproaches/UI/Fonts"
DEST_UI_MATERIALS = "/Game/DevilApproaches/UI/Materials"
DEST_MESHES_GOTHIC = "/Game/DevilApproaches/Meshes/Gothic"
DEST_MATERIALS = "/Game/DevilApproaches/Materials"

HELD_ASSET_IDS = (
    "CHR_C06_DEVIL_GATE_MASTER",
    "C06_DEVIL_GATE",
    "CIN_INTRO_S39_KF",
)

EXPECTED_PBR_TEXTURES = [
    "T_Floor_Claimed_D", "T_Floor_Claimed_N", "T_Floor_Claimed_R",
    "T_Floor_Unclaimed_D", "T_Floor_Unclaimed_N", "T_Floor_Unclaimed_R",
    "T_Floor_Enemy_D", "T_Floor_Enemy_N", "T_Floor_Enemy_R",
    "T_Wall_Basalt_D", "T_Wall_Basalt_N", "T_Wall_Basalt_R",
    "T_Wall_Fortified_D", "T_Wall_Fortified_N", "T_Wall_Fortified_R",
    "T_Heart_Flesh_D", "T_Heart_Flesh_N", "T_Heart_Flesh_R", "T_Heart_Flesh_E",
]

EXPECTED_UI_CHROME = [
    "UI_TopBar_Gothic",
    "UI_Panel_Frame",
    "UI_Button_Normal",
    "UI_Button_Hover",
    "UI_Button_Active",
    "UI_Sidebar_Clasp",
    "UI_BloodDrip_Sheet",
    "UI_BloodPool_Divider",
]

EXPECTED_UI_ICONS = [
    "ICO_Gold",
    "ICO_Stone",
    "ICO_Ore",
    "ICO_Wood",
    "ICO_Food",
    "ICO_Water",
    "ICO_Essence",
    "ICO_Crew",
]

EXPECTED_ROOM_ANIM = [
    "ICO_ANIM_Room_DungeonHeart",
    "ICO_ANIM_Room_Treasury",
    "ICO_ANIM_Room_Stockpile",
    "ICO_ANIM_Room_Lair",
    "ICO_ANIM_Room_AnimalPen",
    "ICO_ANIM_Room_FeedHall",
    "ICO_ANIM_Room_TrainingChamber",
    "ICO_ANIM_Room_Archive",
    "ICO_ANIM_Room_Forge",
    "ICO_ANIM_Room_Infirmary",
    "ICO_ANIM_Room_GuardPost",
    "ICO_ANIM_Room_RitualChamber",
    "ICO_ANIM_Room_Gatehouse",
    "ICO_ANIM_Room_RecruitmentPortal",
    "ICO_ANIM_Room_Prison",
]

EXPECTED_MESHES = [
    "ENV_HEART_SCULPTED",
    "ENV_WALL_DIRT_VAR_A",
    "ENV_WALL_DIRT_VAR_B",
    "ENV_WALL_FORTIFIED",
]

EXPECTED_MATERIALS = [
    "M_Floor_Claimed",
    "M_Floor_Unclaimed",
    "M_Floor_Enemy",
    "M_Wall_Basalt",
    "M_Wall_Fortified",
    "M_Heart_Veined",
    "M_Hover_Emissive",
    "M_QueueTick_Emissive",
]

EXPECTED_UI_MATERIALS = [
    "M_UI_ObsidianFrame",
    "M_UI_GoldGlimmer",
    "M_UI_BloodVial",
    "M_UI_BloodDrip",
    "M_UI_BuildPlaque",
    "M_UI_MedallionPortrait",
    "M_UI_MedallionMotion",
]

EXPECTED_UI_FONTS = [
    "F_GothicSerif",
    "F_GothicTabular",
    "F_HudSerif",
]


def load_unit_portrait_manifest():
    if not os.path.isfile(MANIFEST_PORTRAITS):
        raise FileNotFoundError(f"Missing unit_portraits manifest: {MANIFEST_PORTRAITS}")
    with open(MANIFEST_PORTRAITS, "r", encoding="utf-8") as f:
        doc = json.load(f)
    units = doc.get("units", [])
    if len(units) < 15:
        raise RuntimeError(f"Expected >= 15 units in {MANIFEST_PORTRAITS}, got {len(units)}")
    for u in units:
        serialized = json.dumps(u).upper()
        for held in HELD_ASSET_IDS:
            if held in serialized:
                raise RuntimeError(f"Provenance violation: {held} found in unit_portraits entry {u.get('species_id')}")
    return units


def _make_import_task(src_path, dest_dir, asset_name):
    task = unreal.AssetImportTask()
    task.filename = src_path
    task.destination_path = dest_dir
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = True
    task.save = True
    return task


def import_textures(asset_tools, src_dir, dest_dir, names, is_ui=False):
    tasks = []
    for name in names:
        src = os.path.join(src_dir, f"{name}.png")
        if not os.path.isfile(src):
            raise FileNotFoundError(f"Missing texture source: {src}")
        tasks.append(_make_import_task(src, dest_dir, name))

    unreal.log(f"[DA GothicImport] Importing {len(tasks)} texture(s) into {dest_dir}...")
    asset_tools.import_asset_tasks(tasks)

    for name in names:
        obj_path = f"{dest_dir}/{name}"
        tex = unreal.EditorAssetLibrary.load_asset(obj_path)
        if tex is None:
            raise RuntimeError(f"Failed to load imported texture: {obj_path}")
        if is_ui:
            tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            tex.set_editor_property("srgb", True)
            tex.set_editor_property("never_stream", True)
        elif name.endswith("_N"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
        elif name.endswith("_R"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
            tex.set_editor_property("srgb", False)
        else:
            tex.set_editor_property("srgb", True)
        unreal.EditorAssetLibrary.save_loaded_asset(tex)


def import_hud_reference(asset_tools):
    src_dir = os.path.join(REPO_ROOT, "docs", "design", "assets", "hud_reference")
    names = [f"HUD_Reference_{part}" for part in HUD_REFERENCE_PARTS]
    import_textures(asset_tools, src_dir, DEST_HUD_REFERENCE, names, is_ui=True)
    for name in names:
        tex = unreal.EditorAssetLibrary.load_asset(f"{DEST_HUD_REFERENCE}/{name}")
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        unreal.EditorAssetLibrary.save_loaded_asset(tex)


def import_ofl_fonts(asset_tools, reference_hud_only=False):
    eal = unreal.EditorAssetLibrary
    reference_font = (
        os.path.join(REPO_ROOT, "docs", "design", "assets", "fonts", "crimson-text", "CrimsonText-Regular.ttf"),
        "F_HudSerif",
    )
    font_specs = [
        (os.path.join(FONTS_SRC_DIR, "Cinzel[wght].ttf"), "F_GothicSerif"),
        (os.path.join(FONTS_SRC_DIR, "CascadiaMono.ttf"), "F_GothicTabular"),
        reference_font,
    ]
    if not reference_hud_only:
        for stale in ("F_GothicSerif_Face", "F_GothicSerif_Face_Font", "F_GothicTabular_Face", "F_GothicTabular_Face_Font"):
            stale_path = f"{DEST_UI_FONTS}/{stale}"
            if eal.does_asset_exist(stale_path):
                eal.delete_asset(stale_path)

    for src, font_name in ([reference_font] if reference_hud_only else font_specs):
        if not os.path.isfile(src):
            raise FileNotFoundError(f"Missing staged OFL font: {src}")
        face_name = f"{font_name}Face"
        auto_font_path = f"{DEST_UI_FONTS}/{face_name}_Font"
        target_font_path = f"{DEST_UI_FONTS}/{font_name}"
        face_path = f"{DEST_UI_FONTS}/{face_name}"

        for p in (auto_font_path,):
            if eal.does_asset_exist(p):
                eal.delete_asset(p)

        factory = unreal.FontFileImportFactory()
        factory.set_editor_property("batch_create_font_asset", unreal.BatchCreateFontAsset.YES)
        task = _make_import_task(src, DEST_UI_FONTS, face_name)
        task.factory = factory
        asset_tools.import_asset_tasks([task])

        if not eal.does_asset_exist(face_path):
            raise RuntimeError(f"Failed to import FontFace: {face_path}")
        if not eal.does_asset_exist(auto_font_path):
            raise RuntimeError(f"FontFileImportFactory did not create UFont asset: {auto_font_path}")

        auto_font = eal.load_asset(auto_font_path)
        if eal.does_asset_exist(target_font_path):
            font_obj = eal.load_asset(target_font_path)
            if font_obj is not None and auto_font is not None:
                font_obj.set_editor_property("composite_font", auto_font.get_editor_property("composite_font"))
                font_obj.set_editor_property("font_cache_type", auto_font.get_editor_property("font_cache_type"))
            eal.delete_asset(auto_font_path)
        else:
            eal.save_loaded_asset(auto_font)
            if not eal.rename_asset(auto_font_path, target_font_path):
                raise RuntimeError(f"Failed to rename {auto_font_path} -> {target_font_path}")
            font_obj = eal.load_asset(target_font_path)

        face_obj = eal.load_asset(face_path)
        if font_obj is None or face_obj is None:
            raise RuntimeError(f"Failed to load font assets {target_font_path} / {face_path}")
        eal.save_loaded_asset(face_obj)
        eal.save_loaded_asset(font_obj)
        unreal.log(f"[DA GothicImport] Imported OFL font {font_name} (from {os.path.basename(src)})")


def import_meshes(asset_tools):
    tasks = []
    for name in EXPECTED_MESHES:
        src = os.path.join(MESH_SRC_DIR, f"{name}.glb")
        if not os.path.isfile(src):
            raise FileNotFoundError(f"Missing mesh source: {src}")
        tasks.append(_make_import_task(src, f"{DEST_MESHES_GOTHIC}/{name}", name))

    unreal.log(f"[DA GothicImport] Importing {len(tasks)} sculpted .glb mesh(es) into {DEST_MESHES_GOTHIC}...")
    asset_tools.import_asset_tasks(tasks)
    unreal.EditorAssetLibrary.save_directory(DEST_MESHES_GOTHIC, only_if_is_dirty=False, recursive=True)


def resolve_imported_mesh_path(registry, name):
    canonical = f"{DEST_MESHES_GOTHIC}/{name}/{name}/StaticMeshes/{name}.{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(canonical):
        return canonical
    alt = f"{DEST_MESHES_GOTHIC}/{name}/StaticMeshes/{name}.{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(alt):
        return alt
    folder = f"{DEST_MESHES_GOTHIC}/{name}"
    assets = registry.get_assets_by_path(folder, recursive=True)
    for d in assets:
        if str(d.asset_class_path.asset_name) == "StaticMesh":
            return f"{d.package_name}.{d.asset_name}"
    raise RuntimeError(f"Could not locate imported StaticMesh under {folder}")


def _create_or_reset_material(asset_tools, dest_dir, mat_name):
    pkg_path = f"{dest_dir}/{mat_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(pkg_path):
        mat = unreal.EditorAssetLibrary.load_asset(pkg_path)
        unreal.MaterialEditingLibrary.delete_all_material_expressions(mat)
    else:
        factory = unreal.MaterialFactoryNew()
        mat = asset_tools.create_asset(mat_name, dest_dir, unreal.Material, factory)
    if mat is None:
        raise RuntimeError(f"Failed to create/load material: {pkg_path}")
    return mat


def _add_tex_sample(mat, tex_path, x, y, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, uv_expr=None):
    mel = unreal.MaterialEditingLibrary
    tex = unreal.EditorAssetLibrary.load_asset(tex_path)
    if tex is None:
        raise RuntimeError(f"Missing texture for material {mat.get_name()}: {tex_path}")
    node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, x, y)
    node.texture = tex
    node.sampler_type = sampler_type
    if uv_expr is not None:
        mel.connect_material_expressions(uv_expr, "", node, "UVs")
    return node


def _enable_mesh_usage_flags(mat, is_translucent=False):
    if not isinstance(mat, unreal.Material):
        return
    try:
        mat.set_editor_property("used_with_instanced_static_meshes", True)
    except Exception as exc:
        unreal.log_warning(f"[DA GothicImport] Could not set used_with_instanced_static_meshes on {mat.get_name()}: {exc}")
    if not is_translucent:
        try:
            mat.set_editor_property("used_with_nanite", True)
        except Exception as exc:
            unreal.log_warning(f"[DA GothicImport] Could not set used_with_nanite on {mat.get_name()}: {exc}")


def fix_imported_mesh_materials():
    eal = unreal.EditorAssetLibrary
    mesh_mats = eal.list_assets(DEST_MESHES_GOTHIC, recursive=True)
    fixed = 0
    for pkg_path in mesh_mats:
        asset = eal.load_asset(pkg_path)
        if isinstance(asset, unreal.Material):
            _enable_mesh_usage_flags(asset, is_translucent=False)
            eal.save_loaded_asset(asset)
            fixed += 1
    unreal.log(f"[DA GothicImport] Updated usage flags on {fixed} imported Gothic mesh material(s).")


def _compile_and_save_material(mat):
    mel = unreal.MaterialEditingLibrary
    try:
        mel.recompile_material(mat)
    except RuntimeError as exc:
        msg = str(exc)
        if "no renderer" in msg.lower() or "nullrhi" in msg.lower():
            unreal.log_warning(f"[DA GothicImport] Skipping shader recompile under -nullrhi for {mat.get_name()}: {exc}")
        else:
            raise
    unreal.EditorAssetLibrary.save_loaded_asset(mat)


def _add_custom_input(custom_node, name, input_type):
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", name)
    inputs = list(custom_node.get_editor_property("inputs"))
    inputs.append(ci)
    custom_node.set_editor_property("inputs", inputs)
    return custom_node


def _create_ui_custom_node(mat, x, y, output_type, code, input_exprs):
    """Create a MaterialExpressionCustom in MD_UI and connect named input expressions."""
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, x, y)
    node.set_editor_property("output_type", output_type)
    node.set_editor_property("code", code)
    ci_list = []
    for inp_name, _ in input_exprs:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", inp_name)
        ci_list.append(ci)
    node.set_editor_property("inputs", ci_list)
    for inp_name, expr_and_pin in input_exprs:
        expr, pin = expr_and_pin if isinstance(expr_and_pin, tuple) else (expr_and_pin, "")
        mel.connect_material_expressions(expr, pin, node, inp_name)
    return node


def _add_scalar_param(mat, name, default_val, x, y):
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionScalarParameter, x, y
    )
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", float(default_val))
    return node


def _add_vector_param(mat, name, color, x, y):
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionVectorParameter, x, y
    )
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", color)
    return node


def _add_tex_param(mat, name, tex_path, x, y):
    tex = unreal.EditorAssetLibrary.load_asset(tex_path)
    if tex is None:
        raise RuntimeError(f"Missing texture for UI parameter {name}: {tex_path}")
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y
    )
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("texture", tex)
    node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    return node


def build_ui_materials(asset_tools):
    mel = unreal.MaterialEditingLibrary
    unreal.log(f"[DA GothicImport] Building {len(EXPECTED_UI_MATERIALS)} MD_UI materials in {DEST_UI_MATERIALS}...")

    # 1. M_UI_ObsidianFrame: Obsidian fill (#0B0C10-#16171C), double bronze-gold hairline (#8F6B32/#C29140),
    #    diamond corner filigree & outer contact shadow.
    m_frame = _create_or_reset_material(asset_tools, DEST_UI_MATERIALS, "M_UI_ObsidianFrame")
    m_frame.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m_frame.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = mel.create_material_expression(m_frame, unreal.MaterialExpressionTextureCoordinate, -760, -160)
    fill_col = _add_vector_param(m_frame, "FrameTint", unreal.LinearColor(0.015, 0.017, 0.025, 1.0), -760, -40)
    rim_col = _add_vector_param(m_frame, "BorderColor", unreal.LinearColor(0.31, 0.18, 0.04, 1.0), -760, 120)
    hi_col = _add_vector_param(m_frame, "BorderHighlight", unreal.LinearColor(0.58, 0.34, 0.07, 1.0), -760, 280)
    bg_alpha = _add_scalar_param(m_frame, "BackgroundAlpha", 0.92, -760, 440)
    corner_on = _add_scalar_param(m_frame, "CornerAccent", 1.0, -760, 560)
    frame_grain = _add_tex_param(m_frame, "StoneTexture", f"{DEST_UI_CHROME}/UI_Panel_Frame", -760, 680)
    frame_grain_uv = _create_ui_custom_node(
        m_frame, -980, 700, unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        "return UV * float2(0.50, 0.29) + float2(0.22, 0.31);", [("UV", uv)],
    )
    mel.connect_material_expressions(frame_grain_uv, "", frame_grain, "UVs")
    code_frame = """
    float2 sizePx = rcp(max(float2(fwidth(UV.x), fwidth(UV.y)), 0.000001));
    float2 edge = min(UV, 1.0 - UV) * sizePx;
    float trim = max(min(sizePx.x, sizePx.y) * 0.031, 4.0);
    float d = min(min(edge.x, edge.y), (edge.x + edge.y - trim * 0.75) * 0.7071) / trim;
    float aa = max(fwidth(d), 0.025);
    float silhouette = smoothstep(-aa, aa, d);
    float bevel = 1.0 - smoothstep(0.22 - aa, 0.88 + aa, d);
    float outerLine = 1.0 - smoothstep(0.02, 0.16 + aa, abs(d - 0.26));
    float innerLine = 1.0 - smoothstep(0.02, 0.12 + aa, abs(d - 0.93));
    float2 corner = edge / trim;
    float cornerPlate = saturate(1.0 - smoothstep(1.22, 1.90, corner.x + corner.y)) * CornerOn;
    float stud = (1.0 - smoothstep(0.12, 0.29, length(corner - float2(0.64, 0.64)))) * CornerOn;
    float worn = 0.91 + 0.09 * sin(UV.x * 427.0 + UV.y * 593.0);
    float3 fill = FillCol.rgb * 0.55 + Grain.rgb * float3(0.19, 0.14, 0.105);
    float3 metal = lerp(RimCol.rgb * 0.17, HiCol.rgb * 0.44, saturate(outerLine * 0.72 + innerLine * 0.40 + stud));
    metal *= worn;
    float3 rgb = lerp(fill, metal, saturate(bevel + innerLine * 0.50 + cornerPlate));
    return float4(rgb, silhouette * max(BgAlpha, bevel));
    """
    cust_f = _create_ui_custom_node(
        m_frame, -360, 80, unreal.CustomMaterialOutputType.CMOT_FLOAT4, code_frame,
        [("UV", uv), ("FillCol", (fill_col, "RGB")), ("RimCol", (rim_col, "RGB")),
         ("HiCol", (hi_col, "RGB")), ("BgAlpha", bg_alpha), ("CornerOn", corner_on),
         ("Grain", (frame_grain, "RGB"))],
    )
    mask_rgb = mel.create_material_expression(m_frame, unreal.MaterialExpressionComponentMask, -120, 40)
    mask_rgb.set_editor_property("r", True); mask_rgb.set_editor_property("g", True)
    mask_rgb.set_editor_property("b", True); mask_rgb.set_editor_property("a", False)
    mask_a = mel.create_material_expression(m_frame, unreal.MaterialExpressionComponentMask, -120, 180)
    mask_a.set_editor_property("r", False); mask_a.set_editor_property("g", False)
    mask_a.set_editor_property("b", False); mask_a.set_editor_property("a", True)
    mel.connect_material_expressions(cust_f, "", mask_rgb, "")
    mel.connect_material_expressions(cust_f, "", mask_a, "")
    mel.connect_material_property(mask_rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(mask_a, "", unreal.MaterialProperty.MP_OPACITY)
    _compile_and_save_material(m_frame)

    # 2. M_UI_GoldGlimmer: Periodic diagonal specular sweep across ICO_Gold medallion
    m_gold = _create_or_reset_material(asset_tools, DEST_UI_MATERIALS, "M_UI_GoldGlimmer")
    m_gold.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m_gold.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = mel.create_material_expression(m_gold, unreal.MaterialExpressionTextureCoordinate, -760, -160)
    time_n = mel.create_material_expression(m_gold, unreal.MaterialExpressionTime, -760, -40)
    tex_p = _add_tex_param(m_gold, "IconTexture", f"{DEST_UI_ICONS}/ICO_Gold", -760, 100)
    mel.connect_material_expressions(uv, "", tex_p, "UVs")
    cyc = _add_scalar_param(m_gold, "CycleSec", 4.5, -760, 320)
    swp = _add_scalar_param(m_gold, "SweepSec", 0.45, -760, 440)
    glint_col = _add_vector_param(m_gold, "GlintColor", unreal.LinearColor(1.0, 0.94, 0.65, 1.0), -760, 560)
    code_gold = """
    float phase = frac(TimeSec / max(CycleSec, 0.1));
    float activeWindow = max(SweepSec / max(CycleSec, 0.1), 0.01);
    float sweepT = saturate(phase / activeWindow);
    float inSweep = step(phase, activeWindow);
    float diag = (UV.x * 0.72 + UV.y * 0.55);
    float pos = lerp(-0.25, 1.45, sweepT);
    float band = exp(-pow((diag - pos) / 0.075, 2.0)) * inSweep;
    float disc = 1.0 - smoothstep(0.45, 0.49, length(UV - 0.5));
    float3 col = BaseRGB + GlintCol * (band * disc * 1.45);
    return col;
    """
    cust_g = _create_ui_custom_node(
        m_gold, -320, 120, unreal.CustomMaterialOutputType.CMOT_FLOAT3, code_gold,
        [("UV", uv), ("TimeSec", time_n), ("BaseRGB", (tex_p, "RGB")),
         ("CycleSec", cyc), ("SweepSec", swp), ("GlintCol", (glint_col, "RGB"))],
    )
    mel.connect_material_property(cust_g, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(tex_p, "A", unreal.MaterialProperty.MP_OPACITY)
    _compile_and_save_material(m_gold)

    # 3. M_UI_BloodVial: Iron-capped beveled glass capsule with scrolling venous crimson pulse
    m_vial = _create_or_reset_material(asset_tools, DEST_UI_MATERIALS, "M_UI_BloodVial")
    m_vial.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m_vial.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = mel.create_material_expression(m_vial, unreal.MaterialExpressionTextureCoordinate, -760, -160)
    hp_r = _add_scalar_param(m_vial, "HealthRatio", 1.0, -760, -20)
    flow_p = _add_scalar_param(m_vial, "HeartFlowPhase", 0.0, -760, 100)
    pulse_p = _add_scalar_param(m_vial, "LubDubPulse", 0.0, -760, 220)
    code_vial = """
    float x = UV.x;
    float y = UV.y;
    float capMask = step(x, 0.045) + step(0.955, x);
    float innerX = saturate((x - 0.045) / 0.91);
    float capsuleY = smoothstep(0.05, 0.16, y) * (1.0 - smoothstep(0.84, 0.95, y));
    float border = (1.0 - capsuleY) * smoothstep(0.0, 0.07, y) * (1.0 - smoothstep(0.93, 1.0, y));
    float fillEdge = saturate(HealthRatio);
    float meniscus = 1.0 - smoothstep(fillEdge - 0.015, fillEdge + 0.006, innerX);
    float wavePhase = innerX * 2.6 - FlowPhase;
    float wave = 0.5 + 0.5 * sin(wavePhase * 6.28318 + sin(y * 8.0) * 0.45);
    float waveFront = pow(wave, 9.0);
    float3 darkGlass = float3(0.025, 0.018, 0.022);
    float3 bloodBase = lerp(float3(0.13, 0.006, 0.016), float3(0.80, 0.045, 0.06),
        saturate(0.18 + wave * 0.22 + waveFront * 0.42 + LubDubPulse * 0.25));
    float specular = exp(-pow((y - 0.28) / 0.065, 2.0)) * (0.11 + 0.19 * waveFront * meniscus);
    float3 ironCol = float3(0.11, 0.10, 0.12) + float3(0.18, 0.14, 0.09) * (1.0 - abs(y - 0.5) * 2.0);
    float3 rimBronze = float3(0.42, 0.26, 0.07);
    float3 interior = lerp(darkGlass, bloodBase, meniscus) + specular * capsuleY;
    float3 rgb = lerp(interior, rimBronze, saturate(border));
    rgb = lerp(rgb, ironCol, saturate(capMask));
    float alpha = saturate(capsuleY + border + capMask);
    return float4(rgb, alpha);
    """
    cust_v = _create_ui_custom_node(
        m_vial, -360, 40, unreal.CustomMaterialOutputType.CMOT_FLOAT4, code_vial,
        [("UV", uv), ("HealthRatio", hp_r), ("FlowPhase", flow_p), ("LubDubPulse", pulse_p)],
    )
    v_rgb = mel.create_material_expression(m_vial, unreal.MaterialExpressionComponentMask, -120, 0)
    v_rgb.set_editor_property("r", True); v_rgb.set_editor_property("g", True)
    v_rgb.set_editor_property("b", True); v_rgb.set_editor_property("a", False)
    v_a = mel.create_material_expression(m_vial, unreal.MaterialExpressionComponentMask, -120, 140)
    v_a.set_editor_property("r", False); v_a.set_editor_property("g", False)
    v_a.set_editor_property("b", False); v_a.set_editor_property("a", True)
    mel.connect_material_expressions(cust_v, "", v_rgb, "")
    mel.connect_material_expressions(cust_v, "", v_a, "")
    mel.connect_material_property(v_rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(v_a, "", unreal.MaterialProperty.MP_OPACITY)
    _compile_and_save_material(m_vial)

    # 4. M_UI_BloodDrip: Smooth glossy dark-crimson animated droplets
    m_drip = _create_or_reset_material(asset_tools, DEST_UI_MATERIALS, "M_UI_BloodDrip")
    m_drip.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m_drip.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = mel.create_material_expression(m_drip, unreal.MaterialExpressionTextureCoordinate, -760, -140)
    time_n = mel.create_material_expression(m_drip, unreal.MaterialExpressionTime, -760, -20)
    enabled_p = _add_scalar_param(m_drip, "BloodEnabled", 1.0, -760, 100)
    drops_p = _add_scalar_param(m_drip, "DropCount", 6.0, -760, 230)
    code_drip = """
    float mask = 0.0;
    float spec = 0.0;
    float aspect = fwidth(UV.y) / max(fwidth(UV.x), 0.000001);
    for (int i = 0; i < 6; i++) {
        float fi = (float)i;
        if (fi >= DropCount) break;
        float xPos = 0.065 + (fi + 0.45) / max(DropCount, 1.0) * 0.89 + 0.031 * sin(fi * 4.7);
        float speed = 0.22 + 0.06 * frac(sin(fi * 12.7) * 43758.5);
        float phase = frac(TimeSec * speed + fi * 0.27);
        float grow = saturate(phase / 0.72);
        float fall = saturate((phase - 0.72) / 0.28);
        float dropY = 0.045 + grow * (0.41 + 0.17 * sin(fi * 1.9)) + fall * fall * 0.72;
        float2 d = float2((UV.x - xPos) * 2.4 * aspect, (UV.y - dropY) * 2.4);
        float r = length(d);
        float blob = 1.0 - smoothstep(0.18, 0.28, r);
        float neck = (1.0 - smoothstep(0.06, 0.13, abs(d.x))) *
            (1.0 - smoothstep(dropY - 0.045, dropY, UV.y)) * (1.0 - smoothstep(0.69, 0.76, phase));
        float cur = saturate(blob + neck * 0.72) * smoothstep(0.0, 0.12, phase);
        mask = max(mask, cur);
        float sp = 1.0 - smoothstep(0.03, 0.09, length(d - float2(-0.07, -0.07)));
        spec = max(spec, sp * blob);
    }
    mask *= saturate(BloodEnabled);
    float3 col = lerp(float3(0.32, 0.012, 0.016), float3(0.85, 0.16, 0.16), spec * 0.75);
    return float4(col, mask * 0.92);
    """
    cust_d = _create_ui_custom_node(
        m_drip, -360, 20, unreal.CustomMaterialOutputType.CMOT_FLOAT4, code_drip,
        [("UV", uv), ("TimeSec", time_n), ("BloodEnabled", enabled_p), ("DropCount", drops_p)],
    )
    d_rgb = mel.create_material_expression(m_drip, unreal.MaterialExpressionComponentMask, -120, -20)
    d_rgb.set_editor_property("r", True); d_rgb.set_editor_property("g", True)
    d_rgb.set_editor_property("b", True); d_rgb.set_editor_property("a", False)
    d_a = mel.create_material_expression(m_drip, unreal.MaterialExpressionComponentMask, -120, 120)
    d_a.set_editor_property("r", False); d_a.set_editor_property("g", False)
    d_a.set_editor_property("b", False); d_a.set_editor_property("a", True)
    mel.connect_material_expressions(cust_d, "", d_rgb, "")
    mel.connect_material_expressions(cust_d, "", d_a, "")
    mel.connect_material_property(d_rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(d_a, "", unreal.MaterialProperty.MP_OPACITY)
    _compile_and_save_material(m_drip)

    # 5. M_UI_BuildPlaque: Chamfered obsidian/bronze plaque with State (0=Normal, 1=Hover, 2=Active ember glow)
    m_plaque = _create_or_reset_material(asset_tools, DEST_UI_MATERIALS, "M_UI_BuildPlaque")
    m_plaque.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m_plaque.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    state_p = _add_scalar_param(m_plaque, "State", 0.0, -760, 0)
    normal_art = _add_tex_param(m_plaque, "ReferenceNormal", f"{DEST_HUD_REFERENCE}/HUD_Reference_Plaque", -760, 200)
    active_art = _add_tex_param(m_plaque, "ReferenceActive", f"{DEST_HUD_REFERENCE}/HUD_Reference_PlaqueActive", -760, 440)
    code_plaque = """
    float hoverAmt = saturate(1.0 - abs(State - 1.0));
    float activeAmt = saturate(State - 1.0);
    float3 color = lerp(NormalRGB, ActiveRGB, activeAmt) * (1.0 + 0.16 * hoverAmt);
    return float4(color, lerp(NormalA, ActiveA, activeAmt));
    """
    cust_p = _create_ui_custom_node(
        m_plaque, -360, 0, unreal.CustomMaterialOutputType.CMOT_FLOAT4, code_plaque,
        [("State", state_p), ("NormalRGB", (normal_art, "RGB")), ("NormalA", (normal_art, "A")),
         ("ActiveRGB", (active_art, "RGB")), ("ActiveA", (active_art, "A"))],
    )
    p_rgb = mel.create_material_expression(m_plaque, unreal.MaterialExpressionComponentMask, -120, -20)
    p_rgb.set_editor_property("r", True); p_rgb.set_editor_property("g", True)
    p_rgb.set_editor_property("b", True); p_rgb.set_editor_property("a", False)
    p_a = mel.create_material_expression(m_plaque, unreal.MaterialExpressionComponentMask, -120, 120)
    p_a.set_editor_property("r", False); p_a.set_editor_property("g", False)
    p_a.set_editor_property("b", False); p_a.set_editor_property("a", True)
    mel.connect_material_expressions(cust_p, "", p_rgb, "")
    mel.connect_material_expressions(cust_p, "", p_a, "")
    mel.connect_material_property(p_rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(p_a, "", unreal.MaterialProperty.MP_OPACITY)
    _compile_and_save_material(m_plaque)

    # 6. M_UI_MedallionPortrait: Radial inner aperture clip (r <= 0.345) + subtle breath/hover highlight
    m_med = _create_or_reset_material(asset_tools, DEST_UI_MATERIALS, "M_UI_MedallionPortrait")
    m_med.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m_med.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = mel.create_material_expression(m_med, unreal.MaterialExpressionTextureCoordinate, -760, -140)
    tex_med = _add_tex_param(m_med, "PortraitTex", f"{DEST_UI_PORTRAITS}/PORTRAIT_INNER_Delver", -760, 20)
    mel.connect_material_expressions(uv, "", tex_med, "UVs")
    hover_glow = _add_scalar_param(m_med, "HoverGlow", 0.0, -760, 240)
    code_med = """
    float r = length(UV - 0.5);
    float aperture = 1.0 - smoothstep(0.325, 0.345, r);
    float rimWarm = smoothstep(0.24, 0.34, r) * aperture * HoverGlow * 0.35;
    float3 rgb = PortraitRGB + float3(0.95, 0.65, 0.22) * rimWarm;
    return float4(rgb, PortraitA * aperture);
    """
    cust_m = _create_ui_custom_node(
        m_med, -340, 20, unreal.CustomMaterialOutputType.CMOT_FLOAT4, code_med,
        [("UV", uv), ("PortraitRGB", (tex_med, "RGB")), ("PortraitA", (tex_med, "A")), ("HoverGlow", hover_glow)],
    )
    m_rgb = mel.create_material_expression(m_med, unreal.MaterialExpressionComponentMask, -120, -20)
    m_rgb.set_editor_property("r", True); m_rgb.set_editor_property("g", True)
    m_rgb.set_editor_property("b", True); m_rgb.set_editor_property("a", False)
    m_a = mel.create_material_expression(m_med, unreal.MaterialExpressionComponentMask, -120, 120)
    m_a.set_editor_property("r", False); m_a.set_editor_property("g", False)
    m_a.set_editor_property("b", False); m_a.set_editor_property("a", True)
    mel.connect_material_expressions(cust_m, "", m_rgb, "")
    mel.connect_material_expressions(cust_m, "", m_a, "")
    mel.connect_material_property(m_rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(m_a, "", unreal.MaterialProperty.MP_OPACITY)
    _compile_and_save_material(m_med)

    m_motion = _create_or_reset_material(asset_tools, DEST_UI_MATERIALS, "M_UI_MedallionMotion")
    m_motion.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m_motion.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = mel.create_material_expression(m_motion, unreal.MaterialExpressionTextureCoordinate, -760, -140)
    atlas = mel.create_material_expression(m_motion, unreal.MaterialExpressionTextureObjectParameter, -760, 0)
    atlas.set_editor_property("parameter_name", "Atlas")
    atlas.set_editor_property("texture", unreal.EditorAssetLibrary.load_asset(f"{DEST_UI_PORTRAITS}/PORTRAIT_BREAKOUT_Delver"))
    cell_a = _add_vector_param(m_motion, "CellA", unreal.LinearColor(0.0, 0.0, 1.0, 1.0), -760, 120)
    cell_b = _add_vector_param(m_motion, "CellB", unreal.LinearColor(0.0, 0.0, 1.0, 1.0), -760, 290)
    cell_size = _add_vector_param(m_motion, "CellSize", unreal.LinearColor(1.0, 1.0, 0.0, 0.0), -760, 450)
    blend = _add_scalar_param(m_motion, "FrameBlend", 0.0, -760, 610)
    code = """
    float2 inset = 0.5 * fwidth(UV);
    float2 localUV = clamp(UV, inset, 1.0 - inset);
    float4 a = Texture2DSample(Atlas, AtlasSampler, CellA.xy + localUV * CellSize.xy);
    float4 b = Texture2DSample(Atlas, AtlasSampler, CellB.xy + localUV * CellSize.xy);
    float alpha = lerp(a.a, b.a, FrameBlend);
    float3 premultiplied = lerp(a.rgb * a.a, b.rgb * b.a, FrameBlend);
    return float4(premultiplied / max(alpha, 0.0001), alpha * 0.58);
    """
    motion = _create_ui_custom_node(
        m_motion, -340, 0, unreal.CustomMaterialOutputType.CMOT_FLOAT4, code,
        [("UV", uv), ("Atlas", atlas), ("CellA", cell_a), ("CellB", cell_b),
         ("CellSize", cell_size), ("FrameBlend", blend)],
    )
    rgb = mel.create_material_expression(m_motion, unreal.MaterialExpressionComponentMask, -120, -20)
    rgb.set_editor_property("r", True); rgb.set_editor_property("g", True); rgb.set_editor_property("b", True)
    alpha = mel.create_material_expression(m_motion, unreal.MaterialExpressionComponentMask, -120, 120)
    alpha.set_editor_property("r", False); alpha.set_editor_property("g", False)
    alpha.set_editor_property("b", False); alpha.set_editor_property("a", True)
    mel.connect_material_expressions(motion, "", rgb, "")
    mel.connect_material_expressions(motion, "", alpha, "")
    mel.connect_material_property(rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
    _compile_and_save_material(m_motion)


def build_pbr_material(asset_tools, mat_name, tex_prefix, metallic_val=0.05, uv_scale_default=1.0, has_emissive=False):
    mel = unreal.MaterialEditingLibrary
    mat = _create_or_reset_material(asset_tools, DEST_MATERIALS, mat_name)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)

    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -760, -80)
    uv_scale = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -760, 60)
    uv_scale.set_editor_property("parameter_name", "UVScale")
    uv_scale.set_editor_property("default_value", uv_scale_default)
    uv_mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -560, -40)
    mel.connect_material_expressions(uv_node, "", uv_mul, "A")
    mel.connect_material_expressions(uv_scale, "", uv_mul, "B")

    d_node = _add_tex_sample(mat, f"{DEST_TEXTURES}/{tex_prefix}_D", -340, -240, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, uv_mul)
    mel.connect_material_property(d_node, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    n_node = _add_tex_sample(mat, f"{DEST_TEXTURES}/{tex_prefix}_N", -340, 20, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, uv_mul)
    mel.connect_material_property(n_node, "RGB", unreal.MaterialProperty.MP_NORMAL)

    lin_gray = getattr(
        unreal.MaterialSamplerType,
        "SAMPLERTYPE_LINEAR_GRAYSCALE",
        getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_GRAYSCALE", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
    )
    r_node = _add_tex_sample(mat, f"{DEST_TEXTURES}/{tex_prefix}_R", -340, 280, lin_gray, uv_mul)
    mel.connect_material_property(r_node, "R", unreal.MaterialProperty.MP_ROUGHNESS)

    m_const = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -180, 140)
    m_const.set_editor_property("r", metallic_val)
    mel.connect_material_property(m_const, "", unreal.MaterialProperty.MP_METALLIC)

    if has_emissive:
        e_node = _add_tex_sample(mat, f"{DEST_TEXTURES}/{tex_prefix}_E", -380, 540, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, uv_mul)
        pulse_param = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -380, 740)
        pulse_param.set_editor_property("parameter_name", "PulseEmissive")
        pulse_param.set_editor_property("default_value", 2.2)
        tint_param = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -380, 880)
        tint_param.set_editor_property("parameter_name", "EmissiveTint")
        tint_param.set_editor_property("default_value", unreal.LinearColor(1.0, 0.42, 0.16, 1.0))

        mul1 = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -140, 620)
        mel.connect_material_expressions(e_node, "RGB", mul1, "A")
        mel.connect_material_expressions(pulse_param, "", mul1, "B")

        mul2 = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 40, 680)
        mel.connect_material_expressions(mul1, "", mul2, "A")
        mel.connect_material_expressions(tint_param, "RGB", mul2, "B")
        mel.connect_material_property(mul2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    _enable_mesh_usage_flags(mat, is_translucent=False)
    _compile_and_save_material(mat)
    return mat


def build_emissive_overlay_material(asset_tools, mat_name, default_color, default_boost, translucent=False, default_opacity=1.0):
    mel = unreal.MaterialEditingLibrary
    mat = _create_or_reset_material(asset_tools, DEST_MATERIALS, mat_name)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    if translucent:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    else:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)

    col_param = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -360, -80)
    col_param.set_editor_property("parameter_name", "Color")
    col_param.set_editor_property("default_value", default_color)

    boost_param = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -360, 120)
    boost_param.set_editor_property("parameter_name", "EmissiveBoost")
    boost_param.set_editor_property("default_value", default_boost)

    mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -140, 0)
    mel.connect_material_expressions(col_param, "RGB", mul, "A")
    mel.connect_material_expressions(boost_param, "", mul, "B")
    mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    if translucent:
        op_param = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -180, 220)
        op_param.set_editor_property("parameter_name", "Opacity")
        op_param.set_editor_property("default_value", default_opacity)
        mel.connect_material_property(op_param, "", unreal.MaterialProperty.MP_OPACITY)

    _enable_mesh_usage_flags(mat, is_translucent=translucent)
    _compile_and_save_material(mat)
    return mat


def create_all_materials(asset_tools):
    unreal.log(f"[DA GothicImport] Building 8 gothic UMaterials in {DEST_MATERIALS}...")
    build_pbr_material(asset_tools, "M_Floor_Claimed", "T_Floor_Claimed", metallic_val=0.10, uv_scale_default=1.0)
    build_pbr_material(asset_tools, "M_Floor_Unclaimed", "T_Floor_Unclaimed", metallic_val=0.02, uv_scale_default=1.0)
    build_pbr_material(asset_tools, "M_Floor_Enemy", "T_Floor_Enemy", metallic_val=0.12, uv_scale_default=1.0)
    build_pbr_material(asset_tools, "M_Wall_Basalt", "T_Wall_Basalt", metallic_val=0.06, uv_scale_default=1.0)
    build_pbr_material(asset_tools, "M_Wall_Fortified", "T_Wall_Fortified", metallic_val=0.22, uv_scale_default=1.0)
    build_pbr_material(asset_tools, "M_Heart_Veined", "T_Heart_Flesh", metallic_val=0.14, uv_scale_default=1.0, has_emissive=True)
    build_emissive_overlay_material(
        asset_tools, "M_Hover_Emissive",
        unreal.LinearColor(1.0, 0.72, 0.18, 1.0), default_boost=2.4, translucent=True, default_opacity=0.65
    )
    build_emissive_overlay_material(
        asset_tools, "M_QueueTick_Emissive",
        unreal.LinearColor(0.85, 0.65, 0.18, 1.0), default_boost=2.0, translucent=False
    )


def verify_all_assets(registry, unit_assets, split_portrait_assets):
    eal = unreal.EditorAssetLibrary
    missing = []

    def check(path):
        if not eal.does_asset_exist(path):
            missing.append(path)

    for name in EXPECTED_PBR_TEXTURES:
        check(f"{DEST_TEXTURES}/{name}")
    for name in EXPECTED_UI_CHROME:
        check(f"{DEST_UI_CHROME}/{name}")
    for name in EXPECTED_UI_ICONS:
        check(f"{DEST_UI_ICONS}/{name}")
    for name in unit_assets + EXPECTED_ROOM_ANIM:
        check(f"{DEST_UI_ANIM}/{name}")
    for name in split_portrait_assets:
        check(f"{DEST_UI_PORTRAITS}/{name}")
    for name in EXPECTED_UI_FONTS:
        check(f"{DEST_UI_FONTS}/{name}")
    for name in EXPECTED_UI_MATERIALS:
        check(f"{DEST_UI_MATERIALS}/{name}")
    for name in EXPECTED_MATERIALS:
        check(f"{DEST_MATERIALS}/{name}")
    for name in ("MPC_DungeonHeart", "M_BloodChannel_Flow", "M_Floor_HeartChannel", "M_Floor_Claimed"):
        check(f"{DEST_MATERIALS}/{name}")

    dais_candidates = [
        f"{DEST_MESHES_GOTHIC}/ENV_HEART_SHRINE_DAIS/ENV_HEART_SHRINE_DAIS/StaticMeshes/ENV_HEART_SHRINE_DAIS.ENV_HEART_SHRINE_DAIS",
        f"{DEST_MESHES_GOTHIC}/ENV_HEART_SHRINE_DAIS/StaticMeshes/ENV_HEART_SHRINE_DAIS.ENV_HEART_SHRINE_DAIS",
        f"{DEST_MESHES_GOTHIC}/ENV_HEART_SHRINE_DAIS/ENV_HEART_SHRINE_DAIS",
    ]
    dais_path = next((p for p in dais_candidates if eal.does_asset_exist(p)), None)
    if dais_path is None:
        try:
            dais_path = resolve_imported_mesh_path(registry, "ENV_HEART_SHRINE_DAIS")
        except RuntimeError:
            dais_path = f"{DEST_MESHES_GOTHIC}/ENV_HEART_SHRINE_DAIS/ENV_HEART_SHRINE_DAIS"
    check(dais_path)

    mesh_paths = {}
    for name in EXPECTED_MESHES:
        mpath = resolve_imported_mesh_path(registry, name)
        check(mpath)
        mesh_obj = unreal.load_asset(mpath)
        bounds = mesh_obj.get_bounds()
        ext = bounds.box_extent
        mesh_paths[name] = (mpath, ext.x * 2.0, ext.y * 2.0, ext.z * 2.0, bounds.origin.z - ext.z)

    if missing:
        raise RuntimeError(f"[DA GothicImport] Missing expected UE5 asset(s): {missing}")

    # Strict provenance hold check across /Game/DevilApproaches/
    all_assets = registry.get_assets_by_path("/Game/DevilApproaches", recursive=True)
    held_found = [
        str(d.package_name)
        for d in all_assets
        if any(h in str(d.package_name).upper() or h in str(d.asset_name).upper() for h in HELD_ASSET_IDS)
    ]
    if held_found:
        raise RuntimeError(f"[DA GothicImport] VIOLATION: held asset(s) found under /Game/DevilApproaches/: {held_found}")

    unreal.log("[DA GothicImport] === VERIFIED UE5 ASSET PATHS ===")
    unreal.log(f"[DA GothicImport]   PBR Textures : {len(EXPECTED_PBR_TEXTURES)} verified under {DEST_TEXTURES}/")
    unreal.log(f"[DA GothicImport]   UI Chrome    : {len(EXPECTED_UI_CHROME)} verified under {DEST_UI_CHROME}/")
    unreal.log(f"[DA GothicImport]   UI Icons     : {len(EXPECTED_UI_ICONS)} verified under {DEST_UI_ICONS}/")
    unreal.log(f"[DA GothicImport]   UI AnimIcons : {len(unit_assets) + len(EXPECTED_ROOM_ANIM)} verified ({len(unit_assets)} units + {len(EXPECTED_ROOM_ANIM)} rooms) under {DEST_UI_ANIM}/")
    unreal.log(f"[DA GothicImport]   UI Portraits : {len(split_portrait_assets)} split layers verified under {DEST_UI_PORTRAITS}/")
    unreal.log(f"[DA GothicImport]   UI Fonts     : {len(EXPECTED_UI_FONTS)} verified under {DEST_UI_FONTS}/")
    unreal.log(f"[DA GothicImport]   UI Materials : {len(EXPECTED_UI_MATERIALS)} verified under {DEST_UI_MATERIALS}/")
    unreal.log(f"[DA GothicImport]   Materials    : {len(EXPECTED_MATERIALS)} verified under {DEST_MATERIALS}/")
    for mname, (mpath, sx, sy, sz, min_z) in mesh_paths.items():
        unreal.log(
            f"[DA GothicImport]   StaticMesh   : {mname} -> {mpath} "
            f"(size={sx:.1f}x{sy:.1f}x{sz:.1f}cm, minZ={min_z:.1f}cm)"
        )
    unreal.log("[DA GothicImport] Provenance check PASSED: zero C06/S39 assets under /Game/DevilApproaches/.")


def main():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    registry = unreal.AssetRegistryHelpers.get_asset_registry()

    units = load_unit_portrait_manifest()
    unit_anim_names = [u["portrait_asset"] for u in units]
    split_portrait_names = []
    for u in units:
        split_portrait_names.extend([u["inner_asset"], u["ring_asset"], u["breakout_asset"]])

    import_textures(asset_tools, TEX_SRC_DIR, DEST_TEXTURES, EXPECTED_PBR_TEXTURES, is_ui=False)
    import_textures(asset_tools, CHROME_SRC_DIR, DEST_UI_CHROME, EXPECTED_UI_CHROME, is_ui=True)
    import_hud_reference(asset_tools)
    import_textures(asset_tools, ICONS_SRC_DIR, DEST_UI_ICONS, EXPECTED_UI_ICONS, is_ui=True)
    import_textures(asset_tools, ANIM_SRC_DIR, DEST_UI_ANIM, unit_anim_names + EXPECTED_ROOM_ANIM, is_ui=True)
    import_textures(asset_tools, PORTRAITS_SRC_DIR, DEST_UI_PORTRAITS, split_portrait_names, is_ui=True)
    import_ofl_fonts(asset_tools)
    import_meshes(asset_tools)
    fix_imported_mesh_materials()
    build_ui_materials(asset_tools)
    create_all_materials(asset_tools)

    # Coordinate WS3 Dungeon Heart materials & dais import strictly AFTER create_all_materials() and BEFORE verify_all_assets()
    import ue5_import_heart_materials
    unreal.log("[DA GothicImport] Invoking ue5_import_heart_materials.import_and_build_heart_assets...")
    ue5_import_heart_materials.import_and_build_heart_assets(asset_tools, registry)

    verify_all_assets(registry, unit_anim_names, split_portrait_names)
    unreal.log("[DA GothicImport] All gothic assets imported, wired, and verified with 0 errors.")


if __name__ == "__main__":
    main()
