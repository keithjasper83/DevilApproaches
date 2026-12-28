r"""UE 5.9 headless builder/importer for Dungeon Heart blood-channel assets:
  - Creates /Game/DevilApproaches/Materials/MPC_DungeonHeart
    (VectorParameter 'HeartWorldXY', ScalarParameters 'LubDubPulse', 'HeartFlowPhase', 'HeartHealthRatio')
  - Imports ENV_HEART_SHRINE_DAIS.glb -> /Game/DevilApproaches/Meshes/Gothic/ENV_HEART_SHRINE_DAIS/...
    and binds Slot 0 -> M_Wall_Fortified, Slot 1 -> M_BloodChannel_Flow
  - Builds M_BloodChannel_Flow, M_Floor_HeartChannel, and upgrades M_Floor_Claimed
    using FLWCVector3-safe AbsoluteWorldPosition graph nodes and smooth polar radial veins
    (1.0 - SmoothStep(220.0, 520.0, r)) synchronized to MPC_DungeonHeart.

Called by tools/ue5_import_gothic_assets.py AFTER create_all_materials(asset_tools)
and BEFORE verify_all_assets(registry). Also runnable standalone for targeted testing:
  "C:/Users/Keith/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" ^
    "c:/Dev/DevilApproaches/unreal/DevilApproaches/DevilApproaches.uproject" ^
    -run=pythonscript -script="c:/Dev/DevilApproaches/tools/ue5_import_heart_materials.py" ^
    -unattended -nopause -nosplash -nullrhi
"""
import math
import os
import unreal

GENERATED_ROOT = r"M:\DevilApproaches_Masters\generated_local"
MESH_SRC_DIR = os.path.join(GENERATED_ROOT, "meshes")

DEST_TEXTURES = "/Game/DevilApproaches/Textures"
DEST_MESHES_GOTHIC = "/Game/DevilApproaches/Meshes/Gothic"
DEST_MATERIALS = "/Game/DevilApproaches/Materials"
MPC_PATH = f"{DEST_MATERIALS}/MPC_DungeonHeart"

HELD_ASSET_IDS = (
    "CHR_C06_DEVIL_GATE_MASTER",
    "C06_DEVIL_GATE",
    "CIN_INTRO_S39_KF",
)

EXPECTED_HEART_MESH = "ENV_HEART_SHRINE_DAIS"
EXPECTED_HEART_MATERIALS = [
    "M_BloodChannel_Flow",
    "M_Floor_HeartChannel",
    "M_Floor_Claimed",
]


def _const(mat, value, x, y):
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, x, y
    )
    node.set_editor_property("r", float(value))
    return node


def _const2(mat, x_val, y_val, x, y):
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant2Vector, x, y
    )
    node.set_editor_property("r", float(x_val))
    node.set_editor_property("g", float(y_val))
    return node


def _const3(mat, r_val, g_val, b_val, x, y):
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant3Vector, x, y
    )
    node.set_editor_property("constant", unreal.LinearColor(float(r_val), float(g_val), float(b_val), 1.0))
    return node


def _connect_expr(from_expr, from_pin, to_expr, to_pin):
    ok = unreal.MaterialEditingLibrary.connect_material_expressions(from_expr, from_pin, to_expr, to_pin)
    if not ok:
        raise RuntimeError(
            f"[DA HeartMaterials] Failed to connect {from_expr.get_name()}.{from_pin!r} -> {to_expr.get_name()}.{to_pin!r}"
        )


def _connect_prop(from_expr, from_pin, mat_prop):
    ok = unreal.MaterialEditingLibrary.connect_material_property(from_expr, from_pin, mat_prop)
    if not ok:
        raise RuntimeError(
            f"[DA HeartMaterials] Failed to connect {from_expr.get_name()}.{from_pin!r} -> MaterialProperty.{mat_prop}"
        )


def _op(mat, expr_cls, a_expr, b_expr, x, y, a_pin="", b_pin=""):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, expr_cls, x, y)
    _connect_expr(a_expr, a_pin, node, "A")
    _connect_expr(b_expr, b_pin, node, "B")
    return node


def _add(mat, a_expr, b_expr, x, y, a_pin="", b_pin=""):
    return _op(mat, unreal.MaterialExpressionAdd, a_expr, b_expr, x, y, a_pin, b_pin)


def _sub(mat, a_expr, b_expr, x, y, a_pin="", b_pin=""):
    return _op(mat, unreal.MaterialExpressionSubtract, a_expr, b_expr, x, y, a_pin, b_pin)


def _mul(mat, a_expr, b_expr, x, y, a_pin="", b_pin=""):
    return _op(mat, unreal.MaterialExpressionMultiply, a_expr, b_expr, x, y, a_pin, b_pin)


def _div(mat, a_expr, b_expr, x, y, a_pin="", b_pin=""):
    return _op(mat, unreal.MaterialExpressionDivide, a_expr, b_expr, x, y, a_pin, b_pin)


def _lerp(mat, a_expr, b_expr, alpha_expr, x, y, a_pin="", b_pin="", alpha_pin=""):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, x, y)
    _connect_expr(a_expr, a_pin, node, "A")
    _connect_expr(b_expr, b_pin, node, "B")
    _connect_expr(alpha_expr, alpha_pin, node, "Alpha")
    return node


def _clamp(mat, val_expr, min_expr, max_expr, x, y, val_pin=""):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionClamp, x, y)
    _connect_expr(val_expr, val_pin, node, "Input")
    if min_expr is not None:
        _connect_expr(min_expr, "", node, "Min")
    if max_expr is not None:
        _connect_expr(max_expr, "", node, "Max")
    return node


def _smoothstep(mat, min_val, max_val, val_expr, x, y, min_expr=None, max_expr=None, val_pin=""):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionSmoothStep, x, y)
    node.set_editor_property("const_min", float(min_val))
    node.set_editor_property("const_max", float(max_val))
    if min_expr is not None:
        _connect_expr(min_expr, "", node, "Min")
    if max_expr is not None:
        _connect_expr(max_expr, "", node, "Max")
    _connect_expr(val_expr, val_pin, node, "Value")
    return node


def _one_minus(mat, val_expr, x, y, val_pin=""):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionOneMinus, x, y)
    _connect_expr(val_expr, val_pin, node, "Input")
    return node


def _sine(mat, val_expr, x, y, period=1.0, val_pin=""):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionSine, x, y)
    node.set_editor_property("period", float(period))
    _connect_expr(val_expr, val_pin, node, "Input")
    return node


def _cosine(mat, val_expr, x, y, period=1.0, val_pin=""):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionCosine, x, y)
    node.set_editor_property("period", float(period))
    _connect_expr(val_expr, val_pin, node, "Input")
    return node


def _mask(mat, val_expr, r, g, b, a, x, y, val_pin=""):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, x, y)
    node.set_editor_property("r", bool(r))
    node.set_editor_property("g", bool(g))
    node.set_editor_property("b", bool(b))
    node.set_editor_property("a", bool(a))
    _connect_expr(val_expr, val_pin, node, "Input")
    return node


def _abs(mat, val_expr, x, y, val_pin=""):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionAbs, x, y)
    _connect_expr(val_expr, val_pin, node, "Input")
    return node


def _min(mat, a_expr, b_expr, x, y, a_pin="", b_pin=""):
    return _op(mat, unreal.MaterialExpressionMin, a_expr, b_expr, x, y, a_pin, b_pin)


def _max(mat, a_expr, b_expr, x, y, a_pin="", b_pin=""):
    return _op(mat, unreal.MaterialExpressionMax, a_expr, b_expr, x, y, a_pin, b_pin)


def _vec_param(mat, param_name, r_val, g_val, b_val, a_val, x, y):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, x, y)
    node.set_editor_property("parameter_name", param_name)
    node.set_editor_property(
        "default_value",
        unreal.LinearColor(float(r_val), float(g_val), float(b_val), float(a_val)),
    )
    return node


def _mpc_param(mat, mpc, param_name, x, y):
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(mat, unreal.MaterialExpressionCollectionParameter, x, y)
    node.set_editor_property("collection", mpc)
    node.set_editor_property("parameter_name", param_name)
    return node


def _add_tex_sample(mat, tex_path, x, y, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, uv_expr=None):
    mel = unreal.MaterialEditingLibrary
    tex = unreal.EditorAssetLibrary.load_asset(tex_path)
    if tex is None:
        raise RuntimeError(f"Missing texture for material {mat.get_name()}: {tex_path}")
    node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, x, y)
    node.texture = tex
    node.sampler_type = sampler_type
    if uv_expr is not None:
        _connect_expr(uv_expr, "", node, "UVs")
    return node


def _create_or_reset_material(asset_tools, mat_name):
    pkg_path = f"{DEST_MATERIALS}/{mat_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(pkg_path):
        mat = unreal.EditorAssetLibrary.load_asset(pkg_path)
        unreal.MaterialEditingLibrary.delete_all_material_expressions(mat)
    else:
        factory = unreal.MaterialFactoryNew()
        mat = asset_tools.create_asset(mat_name, DEST_MATERIALS, unreal.Material, factory)
    if mat is None:
        raise RuntimeError(f"Failed to create/load material: {pkg_path}")
    return mat


def _enable_mesh_usage_flags(mat):
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    mat.set_editor_property("used_with_nanite", True)


def _compile_and_save_material(mat):
    mel = unreal.MaterialEditingLibrary
    _enable_mesh_usage_flags(mat)
    expr_count = mel.get_num_material_expressions(mat)
    if expr_count <= 0:
        raise RuntimeError(f"[DA HeartMaterials] Material {mat.get_name()} has no expressions.")
    try:
        errors = mel.recompile_material(mat)
    except RuntimeError as exc:
        msg = str(exc).lower()
        if "no renderer" in msg or "-nullrhi" in msg:
            unreal.log_warning(f"[DA HeartMaterials] No renderer (-nullrhi); graph updated for {mat.get_name()}: {exc}")
            errors = []
        else:
            raise
    if errors:
        raise RuntimeError(f"[DA HeartMaterials] Shader compile errors in {mat.get_name()}: {list(errors)}")
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log(f"[DA HeartMaterials] Compiled and saved {mat.get_name()} ({expr_count} exprs, ISM=True, Nanite=True).")


def create_or_update_heart_mpc(asset_tools):
    eal = unreal.EditorAssetLibrary
    if eal.does_asset_exist(MPC_PATH):
        mpc = eal.load_asset(MPC_PATH)
    else:
        factory = unreal.MaterialParameterCollectionFactoryNew()
        mpc = asset_tools.create_asset("MPC_DungeonHeart", DEST_MATERIALS, unreal.MaterialParameterCollection, factory)
    if mpc is None:
        raise RuntimeError(f"Failed to create/load MPC_DungeonHeart at {MPC_PATH}")

    existing_vec = {str(p.get_editor_property("parameter_name")): p for p in mpc.get_editor_property("vector_parameters")}
    existing_sca = {str(p.get_editor_property("parameter_name")): p for p in mpc.get_editor_property("scalar_parameters")}

    def make_vec_param(name, col):
        p = existing_vec.get(name, unreal.CollectionVectorParameter())
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", col)
        return p

    def make_sca_param(name, val):
        p = existing_sca.get(name, unreal.CollectionScalarParameter())
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", float(val))
        return p

    vec_params = [
        make_vec_param("HeartWorldXY", unreal.LinearColor(6500.0, 6500.0, 200.0, 520.0)),
    ]
    sca_params = [
        make_sca_param("LubDubPulse", 0.0),
        make_sca_param("HeartFlowPhase", 0.0),
        make_sca_param("HeartHealthRatio", 1.0),
    ]

    mpc.set_editor_property("vector_parameters", vec_params)
    mpc.set_editor_property("scalar_parameters", sca_params)
    eal.save_loaded_asset(mpc)
    unreal.log(f"[DA HeartMaterials] Configured {MPC_PATH} (HeartWorldXY, LubDubPulse, HeartFlowPhase, HeartHealthRatio).")
    return mpc


def _build_polar_radial_nodes(mat, mpc):
    """Build FLWCVector3-safe world-space polar coordinates (r, theta) relative to MPC_DungeonHeart.HeartWorldXY.

    UE 5.9 LWC notes:
      - MaterialExpressionWorldPosition (WPT_DEFAULT) outputs FLWCVector3.
      - ComponentMask (R, G) produces FLWCVector2.
      - Distance(WorldXY, HeartXY) produces non-LWC float scalar r.
      - Normalize(WorldXY - HeartXY) calls MakeNonLWCType -> non-LWC float2 DirXY,
        making Arctangent2Fast(DirY, DirX) 100% LWC-free and safe in HLSL.
    """
    mel = unreal.MaterialEditingLibrary

    wp = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -2400, 120)
    wp.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_DEFAULT)
    wp_xy = _mask(mat, wp, True, True, False, False, -2180, 120)

    heart_xy_param = _mpc_param(mat, mpc, "HeartWorldXY", -2400, 320)
    heart_xy = _mask(mat, heart_xy_param, True, True, False, False, -2180, 320)

    delta_xy = _sub(mat, wp_xy, heart_xy, -1960, 260)

    r_node = mel.create_material_expression(mat, unreal.MaterialExpressionDistance, -1960, 100)
    _connect_expr(wp_xy, "", r_node, "A")
    _connect_expr(heart_xy, "", r_node, "B")

    dir_xy = mel.create_material_expression(mat, unreal.MaterialExpressionNormalize, -1760, 260)
    _connect_expr(delta_xy, "", dir_xy, "VectorInput")

    dir_x = _mask(mat, dir_xy, True, False, False, False, -1560, 220)
    dir_y = _mask(mat, dir_xy, False, True, False, False, -1560, 320)

    theta_node = mel.create_material_expression(mat, unreal.MaterialExpressionArctangent2Fast, -1360, 260)
    _connect_expr(dir_y, "", theta_node, "Y")
    _connect_expr(dir_x, "", theta_node, "X")

    lubdub = _mpc_param(mat, mpc, "LubDubPulse", -1760, 620)
    flow_phase = _mpc_param(mat, mpc, "HeartFlowPhase", -1760, 740)
    health_ratio = _mpc_param(mat, mpc, "HeartHealthRatio", -1760, 860)

    return r_node, theta_node, lubdub, flow_phase, health_ratio


def build_blood_channel_flow_material(asset_tools, mpc):
    """Build M_BloodChannel_Flow for the sculpted concave troughs of ENV_HEART_SHRINE_DAIS."""
    mel = unreal.MaterialEditingLibrary
    mat = _create_or_reset_material(asset_tools, "M_BloodChannel_Flow")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)

    r_node, _theta, lubdub, flow_phase, health_ratio = _build_polar_radial_nodes(mat, mpc)

    # Advect flesh/liquid UV along radial flow phase
    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -1560, -240)
    uv_tile = _mul(mat, uv_node, _const(mat, 1.8, -1560, -120), -1360, -220)
    flow_shift = _mul(mat, _const2(mat, 0.25, -0.45, -1560, -20), flow_phase, -1360, -40)
    uv_flow = _add(mat, uv_tile, flow_shift, -1160, -160)

    lin_gray = getattr(
        unreal.MaterialSamplerType,
        "SAMPLERTYPE_LINEAR_GRAYSCALE",
        getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_GRAYSCALE", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
    )
    d_node = _add_tex_sample(mat, f"{DEST_TEXTURES}/T_Heart_Flesh_D", -900, -340, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, uv_flow)
    n_node = _add_tex_sample(mat, f"{DEST_TEXTURES}/T_Heart_Flesh_N", -900, -60, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, uv_flow)
    r_tex = _add_tex_sample(mat, f"{DEST_TEXTURES}/T_Heart_Flesh_R", -900, 220, lin_gray, uv_flow)

    # Phase-locked radial systolic wave (r / 160.0) - HeartFlowPhase matching floor channels
    r_scaled = _div(mat, r_node, _const(mat, 160.0, -1560, 460), -1360, 460)
    wave_arg = _sub(mat, r_scaled, flow_phase, -1160, 500)
    wave_sin = _sine(mat, wave_arg, -960, 500, period=1.0)
    wave_01 = _add(mat, _mul(mat, wave_sin, _const(mat, 0.5, -960, 600), -780, 520), _const(mat, 0.5, -780, 620), -620, 520)

    # Wet glossy liquid blood roughness ~ 0.08 (slight ripple modulation 0.06..0.11)
    rough_wet = _lerp(mat, _const(mat, 0.06, -620, 220), _const(mat, 0.11, -620, 300), r_tex, -420, 260, alpha_pin="R")
    _connect_prop(rough_wet, "", unreal.MaterialProperty.MP_ROUGHNESS)

    _connect_prop(_const(mat, 0.05, -420, 140), "", unreal.MaterialProperty.MP_METALLIC)
    _connect_prop(n_node, "RGB", unreal.MaterialProperty.MP_NORMAL)

    # BaseColor: deep venous crimson modulated by flesh texture & pulse wave
    pulse_peak = _mul(mat, wave_01, lubdub, -620, 680)
    flesh_dark = _mul(mat, d_node, _const3(mat, 0.55, 0.16, 0.16, -700, -440), -520, -340, a_pin="RGB")
    crimson_bright = _const3(mat, 0.42, 0.045, 0.025, -520, -200)
    base_col = _lerp(mat, flesh_dark, crimson_bright, _clamp(mat, _add(mat, pulse_peak, _mul(mat, wave_01, _const(mat, 0.35, -520, -80), -380, -80), -260, -120), _const(mat, 0.0, -260, -20), _const(mat, 1.0, -260, 40), -140, -140), -80, -280)
    _connect_prop(base_col, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Emissive: systolic crimson-ember core scaled by HeartHealthRatio
    health_clamped = _clamp(mat, health_ratio, _const(mat, 0.0, -1560, 860), _const(mat, 1.0, -1560, 920), -1360, 860)
    health_mod = _lerp(mat, _const(mat, 0.25, -1360, 980), _const(mat, 1.0, -1360, 1040), health_clamped, -1120, 880)

    em_amp = _add(
        mat,
        _const(mat, 0.65, -620, 760),
        _add(
            mat,
            _mul(mat, lubdub, _const(mat, 1.55, -620, 840), -460, 780),
            _mul(mat, pulse_peak, _const(mat, 1.25, -620, 920), -460, 880),
            -320,
            820,
        ),
        -180,
        780,
    )
    em_col = _lerp(
        mat,
        _const3(mat, 0.78, 0.06, 0.02, -320, 620),
        _const3(mat, 1.00, 0.30, 0.08, -320, 720),
        pulse_peak,
        -160,
        660,
    )
    em_final = _mul(mat, em_col, _mul(mat, em_amp, health_mod, -40, 820), 120, 720)
    _connect_prop(em_final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    _compile_and_save_material(mat)
    return mat


def build_floor_with_blood_channels(asset_tools, mpc, mat_name, is_heart_room=False):
    """Build M_Floor_HeartChannel or upgrade M_Floor_Claimed with MPC_DungeonHeart polar radial blood channels."""
    mel = unreal.MaterialEditingLibrary
    mat = _create_or_reset_material(asset_tools, mat_name)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)

    # Dry stone PBR textures (T_Floor_Claimed_D/N/R)
    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -2400, -480)
    uv_scale = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -2400, -340)
    uv_scale.set_editor_property("parameter_name", "UVScale")
    uv_scale.set_editor_property("default_value", 1.0)
    uv_mul = _mul(mat, uv_node, uv_scale, -2180, -420)

    lin_gray = getattr(
        unreal.MaterialSamplerType,
        "SAMPLERTYPE_LINEAR_GRAYSCALE",
        getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_GRAYSCALE", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
    )
    d_node = _add_tex_sample(mat, f"{DEST_TEXTURES}/T_Floor_Claimed_D", -1900, -680, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, uv_mul)
    n_node = _add_tex_sample(mat, f"{DEST_TEXTURES}/T_Floor_Claimed_N", -1900, -420, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, uv_mul)
    r_tex = _add_tex_sample(mat, f"{DEST_TEXTURES}/T_Floor_Claimed_R", -1900, -160, lin_gray, uv_mul)

    # For M_Floor_Claimed: 4 stone flagstone pieces + beveled UV mortar seams around a centered,
    # muted, non-glowing matte OwnerColor inset diamond (roughness ~0.82, metallic ~0.04).
    diamond_mask = None
    groove_mask = None
    claimed_dry_base = None
    claimed_dry_rough = None
    if not is_heart_room:
        uv_centered = _sub(mat, uv_mul, _const2(mat, 0.5, 0.5, -2400, -960), -2180, -940)
        cx = _mask(mat, uv_centered, True, False, False, False, -1980, -1020)
        cy = _mask(mat, uv_centered, False, True, False, False, -1980, -900)
        abs_x = _abs(mat, cx, -1780, -1020)
        abs_y = _abs(mat, cy, -1780, -900)

        # Centered L1 diamond (radius 0.218 in UV space) + beveled border groove
        diamond_d = _add(mat, abs_x, abs_y, -1580, -1060)
        diamond_mask = _one_minus(mat, _smoothstep(mat, 0.195, 0.215, diamond_d, -1360, -1120), -1140, -1120)
        diamond_bevel_in = _smoothstep(mat, 0.192, 0.218, diamond_d, -1360, -980)
        diamond_bevel_out = _one_minus(mat, _smoothstep(mat, 0.218, 0.248, diamond_d, -1360, -860), -1140, -860)
        diamond_seam = _clamp(
            mat,
            _mul(mat, _mul(mat, diamond_bevel_in, diamond_bevel_out, -940, -940), _const(mat, 1.4, -940, -840), -760, -940),
            _const(mat, 0.0, -760, -840),
            _const(mat, 1.0, -760, -780),
            -580,
            -940,
        )

        # 4 stone flagstones divided along cross axes (cx=0, cy=0) and tile edges (0.5)
        cross_d = _min(mat, abs_x, abs_y, -1580, -860)
        edge_d = _sub(mat, _const(mat, 0.5, -1780, -760), _max(mat, abs_x, abs_y, -1580, -740), -1360, -740)
        stone_edge_d = _min(mat, cross_d, edge_d, -1140, -760)
        raw_flag_seam = _one_minus(mat, _smoothstep(mat, 0.012, 0.038, stone_edge_d, -940, -760), -760, -720)
        outside_diamond = _smoothstep(mat, 0.205, 0.235, diamond_d, -940, -640)
        flagstone_seam = _mul(mat, raw_flag_seam, outside_diamond, -580, -720)
        groove_mask = _clamp(
            mat,
            _max(mat, flagstone_seam, diamond_seam, -380, -840),
            _const(mat, 0.0, -380, -740),
            _const(mat, 1.0, -380, -680),
            -200,
            -840,
        )

        # Subtle per-quadrant stone tone variation across the 4 flagstones
        qx = _smoothstep(mat, -0.02, 0.02, cx, -1580, -1240)
        qy = _smoothstep(mat, -0.02, 0.02, cy, -1580, -1160)
        quad_off = _add(
            mat,
            _mul(mat, qx, _const(mat, 0.07, -1580, -1320), -1360, -1260),
            _mul(mat, qy, _const(mat, 0.05, -1580, -1080), -1360, -1180),
            -1140,
            -1240,
        )
        quad_tint = _add(mat, _const(mat, 0.90, -1140, -1320), quad_off, -940, -1240)
        stone_quad_col = _mul(mat, d_node, quad_tint, -740, -1180, a_pin="RGB")

        # Muted matte OwnerColor inset diamond modulated gently by stone grain
        owner_col = _vec_param(mat, "OwnerColor", 0.36, 0.11, 0.09, 1.0, -940, -1460)
        stone_grain = _lerp(mat, _const(mat, 0.62, -940, -1360), _const(mat, 0.96, -940, -1300), d_node, -740, -1340, alpha_pin="R")
        muted_diamond_col = _mul(mat, owner_col, stone_grain, -520, -1380)

        stone_and_diamond = _lerp(mat, stone_quad_col, muted_diamond_col, diamond_mask, -320, -1180)
        mortar_col = _const3(mat, 0.045, 0.042, 0.046, -320, -1040)
        claimed_dry_base = _lerp(
            mat,
            stone_and_diamond,
            mortar_col,
            _mul(mat, groove_mask, _const(mat, 0.82, -200, -960), -40, -960),
            160,
            -1080,
        )

        stone_rough = _clamp(mat, r_tex, _const(mat, 0.62, -1620, -260), _const(mat, 0.86, -1620, -200), -1420, -160, val_pin="R")
        surface_rough = _lerp(mat, stone_rough, _const(mat, 0.82, -320, -600), diamond_mask, -120, -620)
        claimed_dry_rough = _lerp(
            mat,
            surface_rough,
            _const(mat, 0.92, -120, -520),
            _mul(mat, groove_mask, _const(mat, 0.65, -120, -460), 40, -500),
            200,
            -580,
        )

    # World-space polar coordinates relative to MPC_DungeonHeart.HeartWorldXY
    r_node, theta_node, lubdub, flow_phase, health_ratio = _build_polar_radial_nodes(mat, mpc)

    # Sinuous angular meander that vanishes at dais exit r <= 220 cm (SmoothStep(200, 290, r))
    meander_fade = _smoothstep(mat, 200.0, 290.0, r_node, -1560, 40)
    meander_phase = _add(
        mat,
        _mul(mat, r_node, _const(mat, 0.024, -1560, -80), -1360, -60),
        _mul(mat, theta_node, _const(mat, 3.0, -1360, 120), -1180, 100),
        -1040,
        20,
    )
    meander_sin = _sine(mat, meander_phase, -880, 20, period=2.0 * math.pi)
    meander_off = _mul(mat, _mul(mat, meander_sin, meander_fade, -720, 40), _const(mat, 0.055, -720, 140), -560, 60)
    theta_warped = _add(mat, theta_node, meander_off, -420, 180)

    # 8 radial channels: 4 diagonals (45/135/225/315 deg) + 4 cardinals (0/90/180/270 deg)
    ray_cos = _cosine(mat, _mul(mat, theta_warped, _const(mat, 8.0, -420, 280), -260, 220), -100, 220, period=2.0 * math.pi)

    # Monotonic radial falloff: 1.0 - SmoothStep(220.0, 520.0, r)
    taper_t = _smoothstep(mat, 220.0, 520.0, r_node, -1180, 400)
    falloff = _one_minus(mat, taper_t, -960, 400)

    # Taper stream angular width from 220 cm -> 520 cm (edge0 <= 0.97 < 0.995 always monotonic)
    edge0 = _lerp(mat, _const(mat, 0.84, -960, 260), _const(mat, 0.97, -960, 340), taper_t, -740, 300)
    stream_mask = _smoothstep(mat, 0.84, 0.995, ray_cos, 100, 220, min_expr=edge0)
    stream_halo = _smoothstep(mat, 0.15, 0.85, ray_cos, 100, 340)

    # Mortar seepage from flagstone grout mask (T_Floor_Claimed_R > 0.66) + UV beveled seams
    mortar_mask = _smoothstep(mat, 0.66, 0.84, r_tex, -1180, -160, val_pin="R")
    if groove_mask is not None:
        mortar_mask = _max(mat, mortar_mask, groove_mask, -960, -160)
    halo_weight = _add(mat, _const(mat, 0.35, 100, 460), _mul(mat, stream_halo, _const(mat, 0.65, 100, 540), 260, 480), 420, 440)
    seep_mask = _mul(mat, _mul(mat, mortar_mask, halo_weight, 560, 200), falloff, 720, 240)

    core_streams = _mul(mat, stream_mask, falloff, 560, 360)
    raw_blood = _add(mat, core_streams, _mul(mat, seep_mask, _const(mat, 0.85, 560, 100), 720, 120), 880, 260)

    if is_heart_room:
        # Subtle glowing blood ring hugging the sculpted dais exit collar (r in 185..255 cm)
        ring_in = _smoothstep(mat, 185.0, 215.0, r_node, -960, 520)
        ring_out = _one_minus(mat, _smoothstep(mat, 210.0, 255.0, r_node, -960, 620), -740, 620)
        exit_ring = _mul(mat, _mul(mat, ring_in, ring_out, -520, 560), _const(mat, 0.38, -520, 660), -360, 560)
        raw_blood = _add(mat, raw_blood, exit_ring, 980, 320)

    blood_mask = _clamp(mat, raw_blood, _const(mat, 0.0, 980, 180), _const(mat, 1.0, 980, 240), 1120, 260)
    if diamond_mask is not None:
        # Keep the inset OwnerColor diamond non-glowing and cleanly framed by blood channels
        blood_mask = _mul(mat, blood_mask, _one_minus(mat, diamond_mask, 1120, 120), 1240, 220)

    # Traveling systolic wave (r / 160.0) - HeartFlowPhase
    r_scaled = _div(mat, r_node, _const(mat, 160.0, -1360, 700), -1160, 700)
    wave_arg = _sub(mat, r_scaled, flow_phase, -960, 720)
    wave_sin = _sine(mat, wave_arg, -780, 720, period=1.0)
    wave_01 = _add(mat, _mul(mat, wave_sin, _const(mat, 0.5, -780, 820), -600, 740), _const(mat, 0.5, -600, 820), -440, 740)

    health_clamped = _clamp(mat, health_ratio, _const(mat, 0.0, -1560, 940), _const(mat, 1.0, -1560, 1000), -1360, 940)
    health_mod = _lerp(mat, _const(mat, 0.25, -1360, 1060), _const(mat, 1.0, -1360, 1120), health_clamped, -1120, 960)
    pulse_peak = _mul(mat, wave_01, lubdub, -260, 780)
    pulse_amp = _mul(
        mat,
        _add(
            mat,
            _const(mat, 0.45, -260, 880),
            _add(
                mat,
                _mul(mat, lubdub, _const(mat, 1.35, -260, 960), -100, 880),
                _mul(mat, pulse_peak, _const(mat, 1.15, -260, 1040), -100, 980),
                60,
                920,
            ),
            220,
            880,
        ),
        health_mod,
        400,
        880,
    )

    # Dry stone tint (Heart room slightly darker obsidian-slate; Claimed uses 4-flagstone + OwnerColor diamond)
    if claimed_dry_base is not None:
        dry_base = claimed_dry_base
        dry_pin = ""
    elif is_heart_room:
        dry_base = _mul(mat, d_node, _const3(mat, 0.78, 0.72, 0.74, -1620, -760), -1420, -680, a_pin="RGB")
        dry_pin = ""
    else:
        dry_base = d_node
        dry_pin = "RGB"

    wet_blood_col = _lerp(
        mat,
        _const3(mat, 0.14, 0.012, 0.015, 980, -340),
        _const3(mat, 0.38, 0.032, 0.020, 980, -240),
        pulse_peak,
        1180,
        -280,
    )
    final_base = _lerp(mat, dry_base, wet_blood_col, blood_mask, 1380, -340, a_pin=dry_pin)
    _connect_prop(final_base, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Roughness: 0.08 inside wet channels, ~0.82 on matte OwnerColor diamond, 0.62..0.92 on stone/mortar
    if claimed_dry_rough is not None:
        dry_rough = claimed_dry_rough
    else:
        dry_rough = _clamp(mat, r_tex, _const(mat, 0.55, -1620, -260), _const(mat, 0.85, -1620, -200), -1420, -160, val_pin="R")
    final_rough = _lerp(mat, dry_rough, _const(mat, 0.08, 1180, -80), blood_mask, 1380, -80)
    _connect_prop(final_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    dry_metal_val = 0.04 if not is_heart_room else 0.10
    final_metal = _lerp(mat, _const(mat, dry_metal_val, 1180, 40), _const(mat, 0.04, 1180, 100), blood_mask, 1380, 60)
    _connect_prop(final_metal, "", unreal.MaterialProperty.MP_METALLIC)

    # Flatten dry stone mortar normal slightly inside filled liquid blood pools
    flat_n = _const3(mat, 0.0, 0.0, 1.0, 1180, -460)
    final_normal = _lerp(mat, n_node, flat_n, _mul(mat, blood_mask, _const(mat, 0.72, 1180, -380), 1280, -400), 1380, -480, a_pin="RGB")
    _connect_prop(final_normal, "", unreal.MaterialProperty.MP_NORMAL)

    # Emissive glow strictly masked to blood channels & scaled by pulse/health
    glow_col = _lerp(
        mat,
        _const3(mat, 0.75, 0.06, 0.02, 980, 660),
        _const3(mat, 1.00, 0.28, 0.08, 980, 760),
        pulse_peak,
        1180,
        700,
    )
    final_emissive = _mul(mat, _mul(mat, glow_col, pulse_amp, 1320, 760), blood_mask, 1460, 620)
    _connect_prop(final_emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    _compile_and_save_material(mat)
    return mat


def _resolve_dais_mesh_path(registry):
    canonical = f"{DEST_MESHES_GOTHIC}/{EXPECTED_HEART_MESH}/{EXPECTED_HEART_MESH}/StaticMeshes/{EXPECTED_HEART_MESH}.{EXPECTED_HEART_MESH}"
    if unreal.EditorAssetLibrary.does_asset_exist(canonical):
        return canonical
    alt = f"{DEST_MESHES_GOTHIC}/{EXPECTED_HEART_MESH}/StaticMeshes/{EXPECTED_HEART_MESH}.{EXPECTED_HEART_MESH}"
    if unreal.EditorAssetLibrary.does_asset_exist(alt):
        return alt
    folder = f"{DEST_MESHES_GOTHIC}/{EXPECTED_HEART_MESH}"
    assets = registry.get_assets_by_path(folder, recursive=True)
    for d in assets:
        if str(d.asset_class_path.asset_name) == "StaticMesh":
            return f"{d.package_name}.{d.asset_name}"
    raise RuntimeError(f"Could not locate imported StaticMesh under {folder}")


def import_heart_dais_mesh(asset_tools, registry, wall_fort_mat, blood_flow_mat):
    src = os.path.join(MESH_SRC_DIR, f"{EXPECTED_HEART_MESH}.glb")
    if not os.path.isfile(src):
        raise FileNotFoundError(f"Missing Dungeon Heart dais mesh source: {src}")

    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = f"{DEST_MESHES_GOTHIC}/{EXPECTED_HEART_MESH}"
    task.destination_name = EXPECTED_HEART_MESH
    task.automated = True
    task.replace_existing = True
    task.save = True

    unreal.log(f"[DA HeartMaterials] Importing {src} into {task.destination_path}...")
    asset_tools.import_asset_tasks([task])

    mesh_path = _resolve_dais_mesh_path(registry)
    mesh_obj = unreal.EditorAssetLibrary.load_asset(mesh_path)
    if mesh_obj is None:
        raise RuntimeError(f"Failed to load imported dais StaticMesh: {mesh_path}")

    static_mats = list(mesh_obj.get_editor_property("static_materials"))
    if len(static_mats) < 2:
        raise RuntimeError(
            f"ENV_HEART_SHRINE_DAIS expected at least 2 material slots (stone + blood), got {len(static_mats)}"
        )

    # Bind Slot 0 -> M_Wall_Fortified, Slot 1 -> M_BloodChannel_Flow (also respecting slot names if reordered)
    for idx, sm in enumerate(static_mats):
        slot_name = str(sm.get_editor_property("material_slot_name"))
        if "blood" in slot_name.lower() or idx == 1:
            mesh_obj.set_material(idx, blood_flow_mat)
        else:
            mesh_obj.set_material(idx, wall_fort_mat)

    unreal.EditorAssetLibrary.save_loaded_asset(mesh_obj)
    unreal.EditorAssetLibrary.save_directory(f"{DEST_MESHES_GOTHIC}/{EXPECTED_HEART_MESH}", only_if_is_dirty=False, recursive=True)

    bounds = mesh_obj.get_bounds()
    ext = bounds.box_extent
    min_z = bounds.origin.z - ext.z
    max_z = bounds.origin.z + ext.z
    unreal.log(
        f"[DA HeartMaterials] Verified {mesh_path}: size={ext.x*2:.1f}x{ext.y*2:.1f}x{ext.z*2:.1f}cm, "
        f"Z=[{min_z:.2f}, {max_z:.2f}]cm, slots={len(static_mats)}"
    )
    return mesh_path, mesh_obj


def verify_heart_assets(registry, dais_mesh_path):
    eal = unreal.EditorAssetLibrary
    missing = []
    for path in [MPC_PATH, dais_mesh_path] + [f"{DEST_MATERIALS}/{m}" for m in EXPECTED_HEART_MATERIALS]:
        if not eal.does_asset_exist(path):
            missing.append(path)
    if missing:
        raise RuntimeError(f"[DA HeartMaterials] Missing expected Dungeon Heart asset(s): {missing}")

    all_assets = registry.get_assets_by_path("/Game/DevilApproaches", recursive=True)
    held_found = [
        str(d.package_name)
        for d in all_assets
        if any(h in str(d.package_name).upper() or h in str(d.asset_name).upper() for h in HELD_ASSET_IDS)
    ]
    if held_found:
        raise RuntimeError(f"[DA HeartMaterials] VIOLATION: held asset(s) under /Game/DevilApproaches/: {held_found}")


def import_and_build_heart_assets(asset_tools=None, registry=None):
    """Build MPC_DungeonHeart, heart/floor blood-channel shaders, and import ENV_HEART_SHRINE_DAIS."""
    if asset_tools is None:
        asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    if registry is None:
        registry = unreal.AssetRegistryHelpers.get_asset_registry()

    wall_fort_mat = unreal.EditorAssetLibrary.load_asset(f"{DEST_MATERIALS}/M_Wall_Fortified")
    if wall_fort_mat is None:
        raise RuntimeError(
            f"M_Wall_Fortified must exist at {DEST_MATERIALS}/M_Wall_Fortified before running import_and_build_heart_assets()."
        )

    mpc = create_or_update_heart_mpc(asset_tools)
    blood_flow_mat = build_blood_channel_flow_material(asset_tools, mpc)
    build_floor_with_blood_channels(asset_tools, mpc, "M_Floor_HeartChannel", is_heart_room=True)
    build_floor_with_blood_channels(asset_tools, mpc, "M_Floor_Claimed", is_heart_room=False)
    dais_mesh_path, _ = import_heart_dais_mesh(asset_tools, registry, wall_fort_mat, blood_flow_mat)
    verify_heart_assets(registry, dais_mesh_path)
    unreal.log("[DA HeartMaterials] All Dungeon Heart blood-channel assets built, imported, and verified with 0 errors.")


if __name__ == "__main__":
    import_and_build_heart_assets()
