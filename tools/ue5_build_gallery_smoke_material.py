"""Headless UE 5.9 builder for /Game/DevilApproaches/Materials/M_Gallery_VolumetricSmoke (MD_Volume)."""
import unreal

DEST_DIR = "/Game/DevilApproaches/Materials"
MAT_NAME = "M_Gallery_VolumetricSmoke"
MAT_PATH = f"{DEST_DIR}/{MAT_NAME}"


def _connect(from_expr, from_pin, to_expr, to_pin):
    ok = unreal.MaterialEditingLibrary.connect_material_expressions(from_expr, from_pin, to_expr, to_pin)
    if not ok:
        raise RuntimeError(f"Failed to connect {from_expr.get_name()}.{from_pin!r} -> {to_expr.get_name()}.{to_pin!r}")


def _connect_prop(from_expr, from_pin, mat_prop):
    ok = unreal.MaterialEditingLibrary.connect_material_property(from_expr, from_pin, mat_prop)
    if not ok:
        raise RuntimeError(f"Failed to connect {from_expr.get_name()}.{from_pin!r} -> {mat_prop}")


def main():
    eal = unreal.EditorAssetLibrary
    mel = unreal.MaterialEditingLibrary
    if eal.does_asset_exist(MAT_PATH):
        eal.delete_asset(MAT_PATH)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = asset_tools.create_asset(MAT_NAME, DEST_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError(f"Failed to create material {MAT_PATH}")

    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_VOLUME)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)

    # Soft 3D radial falloff
    world_pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -900, -200)
    obj_pos = mel.create_material_expression(mat, unreal.MaterialExpressionObjectPositionWS, -900, -40)
    dist = mel.create_material_expression(mat, unreal.MaterialExpressionDistance, -680, -140)
    _connect(world_pos, "", dist, "A")
    _connect(obj_pos, "", dist, "B")

    obj_rad = mel.create_material_expression(mat, unreal.MaterialExpressionObjectRadius, -680, 20)
    div = mel.create_material_expression(mat, unreal.MaterialExpressionDivide, -500, -60)
    _connect(dist, "", div, "A")
    _connect(obj_rad, "", div, "B")

    one = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -500, -180)
    one.set_editor_property("r", 1.0)
    sub_fall = mel.create_material_expression(mat, unreal.MaterialExpressionSubtract, -340, -120)
    _connect(one, "", sub_fall, "A")
    _connect(div, "", sub_fall, "B")

    sat_fall = mel.create_material_expression(mat, unreal.MaterialExpressionSaturate, -180, -120)
    _connect(sub_fall, "", sat_fall, "")

    soft_fall = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -40, -120)
    _connect(sat_fall, "", soft_fall, "A")
    _connect(sat_fall, "", soft_fall, "B")

    # Animated 3D billowing smoke noise
    time_node = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -900, 180)
    drift_vec = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -900, 280)
    drift_vec.set_editor_property("constant", unreal.LinearColor(18.0, 26.0, -45.0, 1.0))

    drift = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -700, 220)
    _connect(time_node, "", drift, "A")
    _connect(drift_vec, "", drift, "B")

    noise_pos = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -540, 180)
    _connect(world_pos, "", noise_pos, "A")
    _connect(drift, "", noise_pos, "B")

    noise = mel.create_material_expression(mat, unreal.MaterialExpressionNoise, -380, 180)
    noise.set_editor_property("scale", 0.011)
    noise.set_editor_property("levels", 4)
    noise.set_editor_property("output_min", 0.0)
    noise.set_editor_property("output_max", 1.0)
    _connect(noise_pos, "", noise, "")

    bias = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -380, 320)
    bias.set_editor_property("r", 0.25)
    sub_noise = mel.create_material_expression(mat, unreal.MaterialExpressionSubtract, -200, 200)
    _connect(noise, "", sub_noise, "A")
    _connect(bias, "", sub_noise, "B")

    gain = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -200, 320)
    gain.set_editor_property("r", 2.4)
    mul_noise = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -60, 200)
    _connect(sub_noise, "", mul_noise, "A")
    _connect(gain, "", mul_noise, "B")

    wisps = mel.create_material_expression(mat, unreal.MaterialExpressionSaturate, 80, 200)
    _connect(mul_noise, "", wisps, "")

    # Combine falloff * wisps * SmokeDensity -> Extinction (MP_SUBSURFACE_COLOR in MD_Volume)
    shape = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 200, 40)
    _connect(soft_fall, "", shape, "A")
    _connect(wisps, "", shape, "B")

    density = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, 200, 180)
    density.set_editor_property("parameter_name", "SmokeDensity")
    density.set_editor_property("default_value", 0.055)

    extinction = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 360, 80)
    _connect(shape, "", extinction, "A")
    _connect(density, "", extinction, "B")
    _connect_prop(extinction, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)

    albedo = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, 360, -120)
    albedo.set_editor_property("parameter_name", "SmokeAlbedo")
    albedo.set_editor_property("default_value", unreal.LinearColor(0.82, 0.78, 0.76, 1.0))
    _connect_prop(albedo, "", unreal.MaterialProperty.MP_BASE_COLOR)

    emissive_tint = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, 360, 240)
    emissive_tint.set_editor_property("constant", unreal.LinearColor(0.08, 0.06, 0.06, 1.0))
    emissive = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 520, 160)
    _connect(extinction, "", emissive, "A")
    _connect(emissive_tint, "", emissive, "B")
    _connect_prop(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log(f"[GallerySmoke] Built & saved {MAT_PATH}")


if __name__ == "__main__":
    main()
