"""Build Variant C 2.5D frame-breaking portrait flipbooks, split runtime medallion layers,
circular-masked resource icons, painted gothic UI chrome, and staged OFL fonts
for Devil Approaches (UE 5.9 + HTML Style Sheet).

Driven dynamically by data/manifests/unit_portraits.json (15+ species).
Outputs identically to:
  - M:\\DevilApproaches_Masters\\generated_local\\ui\\{chrome,icons,icons_anim,portraits,fonts}\\
  - c:\\Dev\\DevilApproaches\\docs\\design\\assets\\

Never touches M:\\DevilApproaches_Masters\\meshes\\ or held assets (C06 / S39).
"""
import argparse
import json
import math
import os
import random
import shutil
import subprocess
import sys
import tempfile
import urllib.request
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter

REPO_ROOT = r"c:\Dev\DevilApproaches"
MANIFEST_PORTRAITS = os.path.join(REPO_ROOT, "data", "manifests", "unit_portraits.json")
ASSETS_DIR = os.path.join(REPO_ROOT, "docs", "design", "assets")
VAR_C_DIR = os.path.join(ASSETS_DIR, "variant_c")
SPLIT_DIR = os.path.join(VAR_C_DIR, "split")
ARCHER_MP4 = os.path.join(VAR_C_DIR, "archer_firing.mp4")
TMP_ARCHER_DIR = os.path.join(VAR_C_DIR, "_tmp_archer")

BLENDER_EXE = r"C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
RIGGED_ROOT = r"M:\DevilApproaches_Masters\rigged"
MESHES_ROOT = r"M:\DevilApproaches_Masters\meshes"

GEN_UI_ROOT = r"M:\DevilApproaches_Masters\generated_local\ui"
OUT_CHROME = os.path.join(GEN_UI_ROOT, "chrome")
OUT_ICONS = os.path.join(GEN_UI_ROOT, "icons")
OUT_ANIM = os.path.join(GEN_UI_ROOT, "icons_anim")
OUT_PORTRAITS = os.path.join(GEN_UI_ROOT, "portraits")
OUT_FONTS = os.path.join(GEN_UI_ROOT, "fonts")
BUST_CACHE_DIR = os.path.join(OUT_PORTRAITS, "_blender_busts")

CINZEL_URL = "https://raw.githubusercontent.com/google/fonts/main/ofl/cinzel/Cinzel%5Bwght%5D.ttf"
FALLBACK_SERIF_CANDIDATES = (
    r"C:\Users\Keith\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf",
    os.path.join(REPO_ROOT, "OpenSans-Regular.ttf"),
)
CASCADIA_MONO_SRC = r"C:\Windows\Fonts\CascadiaMono.ttf"

HELD_ASSET_IDS = (
    "CHR_C06_DEVIL_GATE_MASTER",
    "C06_DEVIL_GATE",
    "CIN_INTRO_S39_KF",
)

TILE_SIZE = 256
NUM_FRAMES = 4
RING_DRAW_SIZE = 210  # ~82% of 256 -> ~23px transparent Z-overhang margin (~18%) per side
RING_OFFSET = (TILE_SIZE - RING_DRAW_SIZE) // 2


def ensure_dirs():
    for d in (OUT_CHROME, OUT_ICONS, OUT_ANIM, OUT_PORTRAITS, OUT_FONTS, BUST_CACHE_DIR, ASSETS_DIR, TMP_ARCHER_DIR):
        os.makedirs(d, exist_ok=True)


def save_dual(img, filename, gen_dir):
    dst_gen = os.path.join(gen_dir, filename)
    dst_docs = os.path.join(ASSETS_DIR, filename)
    img.save(dst_gen, "PNG")
    img.save(dst_docs, "PNG")
    print(f"  [OK] {filename} {img.size} {img.mode}")


def hex_to_rgb(hex_str, default=(240, 192, 72)):
    s = (hex_str or "").strip().lstrip("#")
    if len(s) == 6:
        try:
            return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16))
        except ValueError:
            pass
    return default


def _is_valid_font_bytes(data):
    return len(data) > 4096 and (data[:4] in (b"\x00\x01\x00\x00", b"OTTO", b"ttcf", b"true"))


def stage_ofl_fonts():
    print("[0/4] Staging OFL fonts into M:\\DevilApproaches_Masters\\generated_local\\ui\\fonts\\...")
    os.makedirs(OUT_FONTS, exist_ok=True)

    # 1. Cinzel[wght].ttf (OFL Gothic Serif) with deterministic offline fallback to UE5 Roboto-Bold / OpenSans
    cinzel_dst = os.path.join(OUT_FONTS, "Cinzel[wght].ttf")
    if not (os.path.isfile(cinzel_dst) and os.path.getsize(cinzel_dst) > 4096):
        fetched = False
        try:
            req = urllib.request.Request(CINZEL_URL, headers={"User-Agent": "DevilApproaches-AssetStage/1.0"})
            with urllib.request.urlopen(req, timeout=10.0) as resp:
                data = resp.read()
                if _is_valid_font_bytes(data):
                    with open(cinzel_dst, "wb") as f:
                        f.write(data)
                    fetched = True
                    print(f"  [OK] Fetched OFL Cinzel[wght].ttf ({len(data)} bytes)")
        except Exception as exc:
            print(f"  [WARN] Could not fetch Cinzel[wght].ttf online ({exc}); using deterministic OFL fallback")

        if not fetched:
            for cand in FALLBACK_SERIF_CANDIDATES:
                if os.path.isfile(cand):
                    shutil.copy2(cand, cinzel_dst)
                    print(f"  [OK] Staged fallback OFL serif -> {cinzel_dst} (from {cand})")
                    fetched = True
                    break
            if not fetched:
                raise FileNotFoundError("No OFL serif font or fallback available to stage Cinzel[wght].ttf")
    else:
        print(f"  [OK] Staged Cinzel[wght].ttf ({os.path.getsize(cinzel_dst)} bytes)")

    # 2. CascadiaMono.ttf (OFL Tabular Numerals)
    cascadia_dst = os.path.join(OUT_FONTS, "CascadiaMono.ttf")
    if os.path.isfile(CASCADIA_MONO_SRC):
        shutil.copy2(CASCADIA_MONO_SRC, cascadia_dst)
        print(f"  [OK] Staged OFL CascadiaMono.ttf ({os.path.getsize(cascadia_dst)} bytes)")
    else:
        fallback_tab = os.path.join(REPO_ROOT, "OpenSans-Regular.ttf")
        if os.path.isfile(fallback_tab):
            shutil.copy2(fallback_tab, cascadia_dst)
            print(f"  [OK] Staged fallback OFL tabular font -> {cascadia_dst}")
        else:
            raise FileNotFoundError(f"Missing tabular OFL font {CASCADIA_MONO_SRC}")


def remove_outer_black_bg(img, threshold=18, feather=22):
    """Turn pure-black background pixels outside the ring/spikes smoothly transparent."""
    rgba = img.convert("RGBA")
    rgb = rgba.convert("RGB")
    r, g, b = rgb.split()
    lum = ImageChops.lighter(ImageChops.lighter(r, g), b)

    def ramp(p):
        if p <= threshold:
            return 0
        if p >= threshold + feather:
            return 255
        return int(255 * (p - threshold) / feather)

    key_alpha = lum.point(ramp)
    w, h = rgba.size
    inner_keep = Image.new("L", (w, h), 0)
    cx, cy = w * 0.5, h * 0.5
    rad = min(w, h) * 0.330
    ImageDraw.Draw(inner_keep).ellipse((cx - rad, cy - rad, cx + rad, cy + rad), fill=255)
    inner_keep = inner_keep.filter(ImageFilter.GaussianBlur(2.0))
    combined = ImageChops.lighter(key_alpha, inner_keep)
    orig_a = rgba.split()[3]
    final_a = ImageChops.darker(orig_a, combined)
    rgba.putalpha(final_a)
    return rgba


def circular_medallion_icon(src_path, out_size=128, crop_frac=0.90):
    im = Image.open(src_path).convert("RGBA")
    w, h = im.size
    cw, ch = int(w * crop_frac), int(h * crop_frac)
    x0, y0 = (w - cw) // 2, (h - ch) // 2
    cropped = im.crop((x0, y0, x0 + cw, y0 + ch))

    ss = out_size * 2
    resized = cropped.resize((ss, ss), Image.Resampling.LANCZOS)
    mask = Image.new("L", (ss, ss), 0)
    pad = 4
    ImageDraw.Draw(mask).ellipse((pad, pad, ss - pad, ss - pad), fill=255)
    resized.putalpha(mask)
    return resized.resize((out_size, out_size), Image.Resampling.LANCZOS)


def build_chrome():
    print("[1/4] Building Variant C UI Chrome & Resource Icons...")
    topbar_src = os.path.join(ASSETS_DIR, "UI_TopBar_Gothic_Painted.png")
    tb = Image.open(topbar_src).convert("RGBA")
    tb = tb.crop((0, 0, tb.width, 430))
    rgb = tb.convert("RGB")
    r, g, b = rgb.split()
    lum = ImageChops.lighter(ImageChops.lighter(r, g), b)

    def skirt_ramp(p):
        if p <= 16:
            return 0
        if p >= 42:
            return 255
        return int(255 * (p - 16) / 26)

    alpha_key = lum.point(skirt_ramp)
    solid_top = Image.new("L", tb.size, 0)
    ImageDraw.Draw(solid_top).rectangle((0, 0, tb.width, int(tb.height * 0.72)), fill=255)
    tb.putalpha(ImageChops.lighter(alpha_key, solid_top))
    tb_out = tb.resize((1920, 64), Image.Resampling.LANCZOS)
    save_dual(tb_out, "UI_TopBar_Gothic.png", OUT_CHROME)

    panel = Image.open(os.path.join(VAR_C_DIR, "UI_Panel_Blood_C.png")).convert("RGBA")
    panel_out = panel.resize((512, 256), Image.Resampling.LANCZOS)
    save_dual(panel_out, "UI_Panel_Frame.png", OUT_CHROME)

    for dst_name, src_name in (
        ("UI_Button_Normal.png", "UI_Btn_Normal_C.png"),
        ("UI_Button_Hover.png", "UI_Btn_Hover_C.png"),
        ("UI_Button_Active.png", "UI_Btn_Active_C.png"),
    ):
        btn = Image.open(os.path.join(VAR_C_DIR, src_name)).convert("RGBA")
        btn_out = btn.resize((256, 64), Image.Resampling.LANCZOS)
        save_dual(btn_out, dst_name, OUT_CHROME)

    icon_map = [
        ("ICO_Gold.png", "ICO_Gold_C.png", 0.80, (4, 0)),
        ("ICO_Stone.png", "ICO_Stone_C.png", 0.82, (0, 0)),
        ("ICO_Ore.png", "ICO_Ore_C.png", 0.82, (0, 0)),
        ("ICO_Wood.png", "ICO_Wood_C.png", 0.82, (0, 0)),
        ("ICO_Food.png", "ICO_Food_C.png", 0.82, (0, 0)),
        ("ICO_Water.png", "ICO_Water_C.png", 0.82, (0, 0)),
        ("ICO_Essence.png", "ICO_Essence_C.png", 0.82, (0, 0)),
    ]
    for dst_name, src_name, cf, off in icon_map:
        src_p = os.path.join(VAR_C_DIR, src_name)
        im_tmp = Image.open(src_p).convert("RGBA")
        w, h = im_tmp.size
        cw, ch = int(w * cf), int(h * cf)
        x0 = max(0, min(w - cw, (w - cw) // 2 + off[0]))
        y0 = max(0, min(h - ch, (h - ch) // 2 + off[1]))
        cropped = im_tmp.crop((x0, y0, x0 + cw, y0 + ch))
        ss = 256
        rs = cropped.resize((ss, ss), Image.Resampling.LANCZOS)
        mask = Image.new("L", (ss, ss), 0)
        ImageDraw.Draw(mask).ellipse((4, 4, ss - 4, ss - 4), fill=255)
        rs.putalpha(mask)
        save_dual(rs.resize((128, 128), Image.Resampling.LANCZOS), dst_name, OUT_ICONS)

    crew_ico = circular_medallion_icon(
        os.path.join(VAR_C_DIR, "PORTRAIT_Brute_Hero_C.png"),
        out_size=128,
        crop_frac=0.72,
    )
    save_dual(crew_ico, "ICO_Crew.png", OUT_ICONS)


def extract_archer_frames():
    """Extract 4 evenly-spaced action frames from archer_firing.mp4 via WSL ffmpeg."""
    frame_indices = [0, 22, 42, 60]
    wsl_mp4 = "/mnt/c/Dev/DevilApproaches/docs/design/assets/variant_c/archer_firing.mp4"
    wsl_dir = "/mnt/c/Dev/DevilApproaches/docs/design/assets/variant_c/_tmp_archer"
    subprocess.run(
        ["wsl", "ffmpeg", "-y", "-loglevel", "error", "-i", wsl_mp4, f"{wsl_dir}/f_%03d.png"],
        check=True,
    )
    out_paths = []
    for i, fidx in enumerate(frame_indices):
        src = os.path.join(TMP_ARCHER_DIR, f"f_{fidx + 1:03d}.png")
        dst = os.path.join(TMP_ARCHER_DIR, f"archer_{i}.png")
        if not os.path.isfile(src):
            raise FileNotFoundError(f"Missing extracted frame: {src}")
        shutil.copy2(src, dst)
        out_paths.append(dst)
    print(f"  [OK] Extracted {len(out_paths)} key frames from archer_firing.mp4")
    return out_paths


def make_inner_mask(size, radius_frac=0.345):
    ss = size * 2
    m = Image.new("L", (ss, ss), 0)
    cx = cy = ss * 0.5
    r = ss * radius_frac
    ImageDraw.Draw(m).ellipse((cx - r, cy - r, cx + r, cy + r), fill=255)
    return m.resize((size, size), Image.Resampling.LANCZOS)


def make_inner_layer(inner_img, inner_radius_frac=0.345, inner_zoom=1.0, inner_shift=(0, 0)):
    """Create 256x256 RGBA inner medallion portrait clipped strictly inside circular aperture."""
    out = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
    iw = int(RING_DRAW_SIZE * inner_zoom)
    inner_rs = inner_img.convert("RGBA").resize((iw, iw), Image.Resampling.LANCZOS)
    inner_canvas = Image.new("RGBA", (RING_DRAW_SIZE, RING_DRAW_SIZE), (0, 0, 0, 0))
    px = (RING_DRAW_SIZE - iw) // 2 + inner_shift[0]
    py = (RING_DRAW_SIZE - iw) // 2 + inner_shift[1]
    inner_canvas.alpha_composite(inner_rs, (px, py))
    mask = make_inner_mask(RING_DRAW_SIZE, radius_frac=inner_radius_frac)
    inner_canvas.putalpha(ImageChops.darker(inner_canvas.split()[3], mask))
    out.alpha_composite(inner_canvas, (RING_OFFSET, RING_OFFSET))
    return out


def make_ring_layer(ring_img):
    """Create 256x256 RGBA stationary barbed-wire ring with grounded contact shadow."""
    out = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
    ring_clean = remove_outer_black_bg(ring_img, threshold=18, feather=22).resize(
        (RING_DRAW_SIZE, RING_DRAW_SIZE), Image.Resampling.LANCZOS
    )
    shadow = ring_clean.split()[3].filter(ImageFilter.GaussianBlur(4.0))
    shadow_layer = Image.new("RGBA", (RING_DRAW_SIZE, RING_DRAW_SIZE), (0, 0, 0, 175))
    shadow_layer.putalpha(shadow)
    out.alpha_composite(shadow_layer, (RING_OFFSET, RING_OFFSET + 3))
    out.alpha_composite(ring_clean, (RING_OFFSET, RING_OFFSET))
    return out


def compose_base_tile(inner_img, ring_img, inner_radius_frac=0.345, inner_zoom=1.0, inner_shift=(0, 0)):
    tile = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
    inner_layer = make_inner_layer(inner_img, inner_radius_frac, inner_zoom, inner_shift)
    ring_layer = make_ring_layer(ring_img)
    tile.alpha_composite(inner_layer)
    tile.alpha_composite(ring_layer)
    return tile


def draw_glow_line(tile, pts, color, width=3, glow_radius=5):
    glow = Image.new("RGBA", tile.size, (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.line(pts, fill=color + (210,), width=width + 2, joint="curve")
    glow = glow.filter(ImageFilter.GaussianBlur(glow_radius))
    tile.alpha_composite(glow)
    core = Image.new("RGBA", tile.size, (0, 0, 0, 0))
    cd = ImageDraw.Draw(core)
    cd.line(pts, fill=(255, 250, 235, 255), width=max(1, width - 1), joint="curve")
    tile.alpha_composite(core)


def draw_spark(tile, x, y, r, color):
    sp = Image.new("RGBA", tile.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(sp)
    d.ellipse((x - r * 2.2, y - r * 2.2, x + r * 2.2, y + r * 2.2), fill=color + (170,))
    sp = sp.filter(ImageFilter.GaussianBlur(2.5))
    tile.alpha_composite(sp)
    cd = ImageDraw.Draw(tile)
    cd.ellipse((x - r * 0.7, y - r * 0.7, x + r * 0.7, y + r * 0.7), fill=(255, 252, 238, 255))


def draw_arrow_breakout(tile, x0, y0, x1, y1, intensity=1.0):
    sh = Image.new("RGBA", tile.size, (0, 0, 0, 0))
    sd = ImageDraw.Draw(sh)
    sd.line([(x0, y0 + 5), (x1, y1 + 5)], fill=(0, 0, 0, int(185 * intensity)), width=6)
    sh = sh.filter(ImageFilter.GaussianBlur(2.5))
    tile.alpha_composite(sh)

    draw_glow_line(tile, [(x0, y0), (x1, y1)], (255, 165, 42), width=4, glow_radius=5)

    dx, dy = x1 - x0, y1 - y0
    ang = math.atan2(dy, dx)
    hl = 14
    hw = 6
    tip = (x1 + math.cos(ang) * 4, y1 + math.sin(ang) * 4)
    left = (x1 - math.cos(ang) * hl + math.sin(ang) * hw, y1 - math.sin(ang) * hl - math.cos(ang) * hw)
    right = (x1 - math.cos(ang) * hl - math.sin(ang) * hw, y1 - math.sin(ang) * hl + math.cos(ang) * hw)
    ad = ImageDraw.Draw(tile)
    ad.polygon([tip, left, right], fill=(255, 224, 128, 255), outline=(145, 76, 18, 255))


def _render_blender_busts(jobs):
    """Render deterministic 512x512 gothic bust portraits via Blender 5.3 from cleared CHR_C02..C05 FBXs."""
    if not jobs:
        return
    if not os.path.isfile(BLENDER_EXE):
        raise FileNotFoundError(f"Blender 5.3 executable not found at {BLENDER_EXE}")

    for j in jobs:
        fbx_upper = j["fbx_path"].upper()
        for held in HELD_ASSET_IDS:
            if held in fbx_upper:
                raise RuntimeError(f"Provenance violation: held asset {held} in portrait render job")
        if not os.path.isfile(j["fbx_path"]):
            raise FileNotFoundError(f"Cleared FBX missing for portrait render: {j['fbx_path']}")

    blender_script = r'''
import json, math, os, sys
import bpy
import mathutils

argv = sys.argv[sys.argv.index("--") + 1:]
with open(argv[0], "r", encoding="utf-8") as f:
    jobs = json.load(f)

# Group by FBX so we only import each cleared rig once
by_fbx = {}
for j in jobs:
    by_fbx.setdefault(j["fbx_path"], []).append(j)

for fbx_path, fbx_jobs in by_fbx.items():
    bpy.ops.wm.read_factory_settings(use_empty=True)

    # Load packed PBR textures/material from cleared GLB first (meshes/<rig>.glb), if available
    glb_path = fbx_jobs[0].get("glb_path", "")
    glb_mat = None
    if glb_path and os.path.isfile(glb_path):
        bpy.ops.import_scene.gltf(filepath=glb_path)
        glb_meshes = [o for o in bpy.data.objects if o.type == "MESH"]
        for gm in glb_meshes:
            if gm.data.materials:
                glb_mat = gm.data.materials[0]
                break
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o, do_unlink=True)

    bpy.ops.import_scene.fbx(filepath=fbx_path)

    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x = 512
    scene.render.resolution_y = 512
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.film_transparent = False
    scene.view_settings.view_transform = "AgX" if hasattr(scene.view_settings, "view_transform") else "Standard"

    # Deep obsidian crypt background
    world = bpy.data.worlds.new("PortraitWorld")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (0.012, 0.012, 0.016, 1.0)
        bg.inputs[1].default_value = 1.0

    # Measure bounds & bind GLB PBR material onto FBX mesh so packed textures render cleanly
    meshes = [o for o in bpy.data.objects if o.type == "MESH"]
    armatures = [o for o in bpy.data.objects if o.type == "ARMATURE"]
    if glb_mat is not None:
        for m in meshes:
            m.data.materials.clear()
            m.data.materials.append(glb_mat)

    max_z = 1.82
    for m in meshes:
        for c in m.bound_box:
            wc = m.matrix_world @ mathutils.Vector(c)
            max_z = max(max_z, wc.z)

    # Create a subtle class-accent emission/rim node if using Principled BSDF
    bsdf_ref = None
    if glb_mat is not None and glb_mat.use_nodes:
        bsdf_ref = glb_mat.node_tree.nodes.get("Principled BSDF")

    # Create camera + target + 3-point gothic lighting
    cam_data = bpy.data.cameras.new("PortraitCam")
    cam_data.lens = 55.0
    cam_obj = bpy.data.objects.new("PortraitCam", cam_data)
    scene.collection.objects.link(cam_obj)
    scene.camera = cam_obj

    target = bpy.data.objects.new("PortraitTarget", None)
    scene.collection.objects.link(target)
    cst = cam_obj.constraints.new(type="TRACK_TO")
    cst.target = target
    cst.track_axis = "TRACK_NEGATIVE_Z"
    cst.up_axis = "UP_Y"

    def add_area(name, loc, energy, color, size=1.2):
        ld = bpy.data.lights.new(name, type="AREA")
        ld.energy = energy
        ld.color = color
        ld.size = size
        lo = bpy.data.objects.new(name, ld)
        lo.location = loc
        scene.collection.objects.link(lo)
        c = lo.constraints.new(type="TRACK_TO")
        c.target = target
        c.track_axis = "TRACK_NEGATIVE_Z"
        c.up_axis = "UP_Y"
        return ld, lo

    key_l, key_o = add_area("KeyLight", (-0.85, -1.45, max_z + 0.25), 72.0, (1.0, 0.72, 0.42), 0.9)
    fill_l, fill_o = add_area("FillLight", (1.05, -1.20, max_z - 0.15), 14.0, (0.42, 0.55, 0.78), 1.4)
    rim_l, rim_o = add_area("RimLight", (0.65, 1.05, max_z + 0.25), 220.0, (1.0, 0.55, 0.20), 0.9)
    rim2_l, rim2_o = add_area("RimLight2", (-0.75, 0.95, max_z + 0.10), 95.0, (0.85, 0.35, 0.25), 0.9)

    for j in fbx_jobs:
        idx = j["species_enum"]
        rgb = j["accent_rgb"]
        r_f, g_f, b_f = rgb[0] / 255.0, rgb[1] / 255.0, rgb[2] / 255.0

        # Pose character using distinct action + frame if available
        if armatures:
            arm = armatures[0]
            if arm.animation_data is None:
                arm.animation_data_create()
            action_pref = j.get("pose_action", "Idle")
            chosen_act = None
            for act in bpy.data.actions:
                if act.name.endswith("|" + action_pref) or act.name.endswith("_" + action_pref):
                    chosen_act = act
                    break
            if chosen_act is None and bpy.data.actions:
                chosen_act = bpy.data.actions[0]
            if chosen_act is not None:
                arm.animation_data.action = chosen_act
                scene.frame_set(int(j.get("pose_frame", 1)))
                bpy.context.view_layer.update()

        if bsdf_ref is not None and "Emission Color" in bsdf_ref.inputs:
            bsdf_ref.inputs["Emission Color"].default_value = (r_f, g_f, b_f, 1.0)
            bsdf_ref.inputs["Emission Strength"].default_value = 0.08

        # Distinct dark gothic background tint + dramatic rim light accent
        if bg:
            bg.inputs[0].default_value = (0.010 + r_f * 0.04, 0.009 + g_f * 0.03, 0.012 + b_f * 0.04, 1.0)
        rim_l.color = (r_f, g_f, b_f)
        rim_l.energy = 260.0
        rim2_l.color = (min(1.0, r_f * 0.7 + 0.3), min(1.0, g_f * 0.7 + 0.2), min(1.0, b_f * 0.7 + 0.2))

        # Deterministic camera yaw & bust framing anchored to posed head bone (if present)
        head_z = max_z - 0.16
        if armatures:
            for b in armatures[0].pose.bones:
                if "head" in b.name.lower():
                    head_z = (armatures[0].matrix_world @ b.head).z
                    break
        yaw = ((idx % 5) - 2) * 0.16
        dist = 1.38 + (idx % 3) * 0.05
        focus_z = head_z - 0.08
        cam_z = head_z - 0.02
        target.location = (0.0, 0.0, focus_z)
        cam_obj.location = (math.sin(yaw) * dist, -math.cos(yaw) * dist, cam_z)

        scene.render.filepath = j["out_png"]
        bpy.ops.render.render(write_still=True)
'''

    with tempfile.TemporaryDirectory(prefix="da_busts_") as td:
        jobs_json = os.path.join(td, "jobs.json")
        script_py = os.path.join(td, "render_busts.py")
        with open(jobs_json, "w", encoding="utf-8") as f:
            json.dump(jobs, f, indent=2)
        with open(script_py, "w", encoding="utf-8") as f:
            f.write(blender_script)
        print(f"  [Blender 5.3] Rendering {len(jobs)} deterministic 512x512 unit bust(s)...")
        subprocess.run(
            [BLENDER_EXE, "-b", "--python", script_py, "--", jobs_json],
            check=True,
        )


def draw_breakout_fx_for_style(tile, frame_idx, style, accent_rgb, seed_base):
    """Draw deterministic 2.5D frame-breaking VFX within +-18% medallion envelope."""
    i = frame_idx
    rng = random.Random(seed_base + i)

    if style == "sapper_detonator_embers":
        # Orange-gold detonator sparks + fuse arc breaking upper-right & lower-left spikes
        if i >= 1:
            draw_glow_line(tile, [(168, 92), (196, 68), (228, 44)], (255, 142, 42), width=3, glow_radius=5)
            draw_glow_line(tile, [(88, 178), (62, 202), (38, 224)], (255, 118, 32), width=2, glow_radius=4)
        for _ in range(5 + i * 2):
            ang = rng.uniform(-0.85, 0.45) if rng.random() > 0.35 else rng.uniform(2.2, 3.6)
            rad = rng.uniform(86, 118)
            draw_spark(tile, 128 + math.cos(ang) * rad, 128 + math.sin(ang) * rad, rng.uniform(2.0, 4.0), (255, 160, 52))

    elif style == "runic_anvil_arcs":
        # Molten gold & cyan forge rune arcs around upper rim + hammer sparks
        arc_pts = [
            [(104, 52), (128, 32), (156, 48)],
            [(176, 86), (212, 64), (236, 42)],
            [(80, 84), (48, 62), (26, 44)],
            [(182, 164), (214, 186), (236, 206)],
        ]
        for idx in (i % 4, (i + 2) % 4):
            draw_glow_line(tile, arc_pts[idx], (255, 198, 72), width=3, glow_radius=5)
            draw_spark(tile, arc_pts[idx][-1][0], arc_pts[idx][-1][1], 3.8, (255, 225, 130))
        for _ in range(5):
            sx = 128 + rng.choice([-1, 1]) * rng.randint(78, 114)
            sy = rng.randint(44, 196)
            draw_spark(tile, sx, sy, rng.uniform(1.8, 3.2), accent_rgb)

    elif style == "alchemical_toxic_wisps":
        # Acid-emerald bubbling wisps spiraling up past left/right spikes
        for side in (-1, 1):
            pts = [
                (128 + side * 78, 168 - i * 12),
                (128 + side * 98, 134 - i * 14),
                (128 + side * 112, 96 - i * 14),
            ]
            draw_glow_line(tile, pts, (124, 230, 80), width=3, glow_radius=5)
        for _ in range(7):
            side = rng.choice([-1, 1])
            sx = 128 + side * rng.randint(76, 116)
            sy = rng.randint(42, 192)
            draw_spark(tile, sx, sy, rng.uniform(2.0, 3.8), (156, 255, 108))

    elif style == "bone_shield_shockwaves":
        # Steel-blue bastion ward arcs & rune sparks breaking top & sides
        for k in range(2):
            ang = (i * 0.78 + k * math.pi)
            p0 = (128 + math.cos(ang - 0.35) * 98, 128 + math.sin(ang - 0.35) * 98)
            p1 = (128 + math.cos(ang) * 114, 128 + math.sin(ang) * 114)
            p2 = (128 + math.cos(ang + 0.35) * 98, 128 + math.sin(ang + 0.35) * 98)
            draw_glow_line(tile, [p0, p1, p2], (140, 178, 228), width=3, glow_radius=5)
        for _ in range(5):
            ang = rng.uniform(0, math.tau)
            rad = rng.uniform(92, 116)
            draw_spark(tile, 128 + math.cos(ang) * rad, 128 + math.sin(ang) * rad, rng.uniform(2.0, 3.4), (170, 210, 255))

    elif style == "hound_chain_sparks":
        # Fiery iron-chain sparks snapping outward diagonally
        chains = [
            [(76, 178), (48, 204), (24, 228)],
            [(180, 178), (208, 204), (232, 228)],
            [(184, 82), (212, 56), (234, 34)],
            [(72, 82), (44, 56), (22, 34)],
        ]
        for idx in (i % 4, (i + 1) % 4):
            draw_glow_line(tile, chains[idx], (238, 128, 56), width=3, glow_radius=4)
            draw_spark(tile, chains[idx][-1][0], chains[idx][-1][1], 4.0, (255, 188, 92))
        for _ in range(5):
            draw_spark(tile, rng.randint(28, 228), rng.randint(28, 228), rng.uniform(1.6, 2.8), (255, 140, 62))

    elif style == "veil_lightning":
        # Abyssal violet lightning bolts cracking past barbed-wire rim
        bolts = [
            [(116, 154), (92, 122), (66, 94), (36, 56)],
            [(142, 152), (168, 118), (196, 86), (226, 48)],
            [(128, 144), (120, 104), (134, 64), (124, 22)],
            [(146, 162), (184, 150), (214, 134), (240, 108)],
        ]
        for idx in (i % 4, (i + 2) % 4):
            draw_glow_line(tile, bolts[idx], (185, 123, 255), width=3, glow_radius=5)
            draw_spark(tile, bolts[idx][-1][0], bolts[idx][-1][1], 3.5, (218, 172, 255))

    elif style == "pionier_drill_glint":
        # Brass-gold auger glint streaks & masonry dust sparks breaking right rim
        draw_glow_line(tile, [(162, 128 - i * 10), (206, 118 - i * 12), (240, 106 - i * 12)], (232, 192, 98), width=3, glow_radius=5)
        draw_glow_line(tile, [(168, 144 + i * 6), (208, 150 + i * 6), (236, 156 + i * 6)], (255, 224, 142), width=2, glow_radius=4)
        for _ in range(6):
            draw_spark(tile, rng.randint(182, 240), rng.randint(68, 188), rng.uniform(2.0, 3.6), (255, 212, 112))

    elif style == "omen_astral_arcs":
        # Cold celestial blue-cyan sigil rays breaking all 4 corners
        rays = [
            [(86, 86), (52, 52), (24, 24)],
            [(170, 86), (204, 52), (232, 24)],
            [(86, 170), (52, 204), (24, 232)],
            [(170, 170), (204, 204), (232, 232)],
        ]
        for idx in (i % 4, (i + 1) % 4, (i + 2) % 4):
            draw_glow_line(tile, rays[idx], (104, 194, 255), width=2, glow_radius=5)
            draw_spark(tile, rays[idx][-1][0], rays[idx][-1][1], 3.4, (170, 232, 255))

    else:
        # pyre_flames / fallback: volcanic crimson-orange flame tongues rising around/outside the spikes
        flame_arcs = [
            [(56, 152), (42, 108), (34, 58)],
            [(200, 152), (214, 108), (222, 58)],
            [(78, 72), (60, 46), (48, 24)],
            [(178, 72), (196, 46), (208, 24)],
        ]
        for idx in (i % 4, (i + 1) % 4, (i + 2) % 4):
            pts = flame_arcs[idx]
            draw_glow_line(tile, pts, (255, 78, 26), width=3, glow_radius=5)
            draw_spark(tile, pts[-1][0], pts[-1][1], 3.4, (255, 192, 68))
        for _ in range(7):
            ang = rng.uniform(0, math.tau)
            rad = rng.uniform(86, 118)
            draw_spark(tile, 128 + math.cos(ang) * rad, 128 + math.sin(ang) * rad, rng.uniform(2.0, 3.6), (255, 125, 38))


def build_unit_sheets_and_layers(skip_blender=False):
    with open(MANIFEST_PORTRAITS, "r", encoding="utf-8") as f:
        manifest = json.load(f)
    units = manifest["units"]
    print(f"[2/4] Building {len(units)}x 2.5D frame-breaking sheets + split layers from unit_portraits.json...")

    archer_frames = extract_archer_frames()

    # Existing Variant C split masters for #1-#6
    master_inner_paths = {
        "sp_delver": os.path.join(SPLIT_DIR, "INNER_PORTRAIT_Delver_C.png"),
        "sp_ironclad": os.path.join(SPLIT_DIR, "INNER_PORTRAIT_Brute_Hero_C.png"),
        "sp_scourge_scribe": os.path.join(SPLIT_DIR, "INNER_PORTRAIT_Scribe_Hero_C.png"),
        "sp_nightrunner": os.path.join(SPLIT_DIR, "INNER_PORTRAIT_VeinStalker_Hero_C.png"),
        "sp_war_marshal": os.path.join(SPLIT_DIR, "INNER_PORTRAIT_AshMarshal_Hero_C.png"),
    }

    # Prepare brute helm overlay once for sp_ironclad
    brute_full = Image.open(os.path.join(VAR_C_DIR, "PORTRAIT_Brute_Hero_C.png")).convert("RGBA")
    helm_crop = brute_full.crop((285, 210, 740, 560))
    helm_key = remove_outer_black_bg(helm_crop, threshold=24, feather=26)
    hk_w, hk_h = helm_key.size
    grad = Image.new("L", (hk_w, hk_h), 255)
    gd = ImageDraw.Draw(grad)
    fade_start = int(hk_h * 0.68)
    for gy in range(fade_start, hk_h):
        val = int(255 * (1.0 - (gy - fade_start) / max(1, hk_h - fade_start)))
        gd.line([(0, gy), (hk_w, gy)], fill=val)
    helm_key.putalpha(ImageChops.darker(helm_key.split()[3], grad))

    # Determine which units need Blender 5.3 bust rendering (keep Idle/Walk poses so arms never obscure face)
    pose_actions = ("Idle", "Walk")
    blender_jobs = []
    unit_inner_sources = {}
    for u in units:
        sid = u["species_id"]
        if sid in master_inner_paths and os.path.isfile(master_inner_paths[sid]):
            unit_inner_sources[sid] = master_inner_paths[sid]
            continue
        if sid == "sp_bolt_hunter":
            unit_inner_sources[sid] = archer_frames[0]
            continue
        # Check optional Alfred portrait override in variant_c/
        short_id = u["portrait_asset"].replace("ICO_ANIM_Unit_", "")
        alfred_override = os.path.join(VAR_C_DIR, f"PORTRAIT_{short_id}_C.png")
        split_override = os.path.join(SPLIT_DIR, f"INNER_PORTRAIT_{short_id}_C.png")
        if os.path.isfile(split_override):
            unit_inner_sources[sid] = split_override
            continue
        if os.path.isfile(alfred_override):
            unit_inner_sources[sid] = alfred_override
            continue

        bust_out = os.path.join(BUST_CACHE_DIR, f"BUST_{short_id}.png")
        unit_inner_sources[sid] = bust_out
        if not skip_blender:
            rig_folder = u["rig_folder"]
            fbx_path = os.path.join(RIGGED_ROOT, f"{rig_folder}.fbx")
            glb_path = os.path.join(MESHES_ROOT, f"{rig_folder}.glb")
            enum_idx = int(u["species_enum"])
            blender_jobs.append({
                "species_id": sid,
                "species_enum": enum_idx,
                "fbx_path": fbx_path,
                "glb_path": glb_path,
                "out_png": bust_out,
                "accent_rgb": list(hex_to_rgb(u.get("accent_color", "#F2C74D"))),
                "pose_action": pose_actions[enum_idx % len(pose_actions)],
                "pose_frame": 4 + (enum_idx * 5) % 24,
            })

    if blender_jobs:
        _render_blender_busts(blender_jobs)

    # Process every unit in unit_portraits.json
    for u in units:
        sid = u["species_id"]
        enum_idx = int(u["species_enum"])
        ring_path = os.path.join(SPLIT_DIR, u["ring_template"])
        if not os.path.isfile(ring_path):
            raise FileNotFoundError(f"Missing ring_template {ring_path} for {sid}")
        ring_img = Image.open(ring_path).convert("RGBA")

        portrait_name = u["portrait_asset"]
        inner_name = u["inner_asset"]
        ring_name = u["ring_asset"]
        breakout_name = u["breakout_asset"]

        sheet = Image.new("RGBA", (TILE_SIZE * NUM_FRAMES, TILE_SIZE), (0, 0, 0, 0))
        breakout_sheet = Image.new("RGBA", (TILE_SIZE * NUM_FRAMES, TILE_SIZE), (0, 0, 0, 0))

        # Static Ring layer (shared across all 4 frames)
        ring_layer = make_ring_layer(ring_img)
        save_dual(ring_layer, f"{ring_name}.png", OUT_PORTRAITS)

        if sid == "sp_bolt_hunter":
            # Static inner fallback from frame 0
            vf0 = Image.open(archer_frames[0]).convert("RGBA")
            vw, vh = vf0.size
            side = int(vh * 0.86)
            vx0, vy0 = int((vw - side) * 0.44), int((vh - side) * 0.46)
            inner_static = make_inner_layer(vf0.crop((vx0, vy0, vx0 + side, vy0 + side)), 0.345, 1.08)
            save_dual(inner_static, f"{inner_name}.png", OUT_PORTRAITS)

            for i in range(NUM_FRAMES):
                vf = Image.open(archer_frames[i]).convert("RGBA")
                vw, vh = vf.size
                side = int(vh * 0.86)
                vx0, vy0 = int((vw - side) * 0.44), int((vh - side) * 0.46)
                vf_sq = vf.crop((vx0, vy0, vx0 + side, vy0 + side))
                tile = compose_base_tile(vf_sq, ring_img, inner_radius_frac=0.345, inner_zoom=1.08)
                fx_tile = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
                if i == 1:
                    draw_spark(fx_tile, 186, 152, 4.0, (255, 195, 70))
                elif i == 2:
                    draw_arrow_breakout(fx_tile, 118, 134, 232, 160, intensity=1.0)
                    draw_spark(fx_tile, 236, 161, 4.5, (255, 215, 100))
                elif i == 3:
                    draw_arrow_breakout(fx_tile, 170, 146, 248, 164, intensity=0.85)
                    draw_spark(fx_tile, 192, 152, 3.0, (255, 145, 38))
                    draw_spark(fx_tile, 210, 158, 2.5, (255, 215, 110))
                tile.alpha_composite(fx_tile)
                sheet.alpha_composite(tile, (i * TILE_SIZE, 0))
                breakout_sheet.alpha_composite(fx_tile, (i * TILE_SIZE, 0))

        elif sid == "sp_delver":
            inner_src = Image.open(unit_inner_sources[sid]).convert("RGBA")
            save_dual(make_inner_layer(inner_src, 0.345, 1.02), f"{inner_name}.png", OUT_PORTRAITS)
            for i in range(NUM_FRAMES):
                sx, sy = (0, 1, 2, 1)[i], (0, -1, -2, -1)[i]
                tile = compose_base_tile(inner_src, ring_img, 0.345, 1.02, (sx, sy))
                fx_tile = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
                if i == 1:
                    draw_glow_line(fx_tile, [(164, 72), (186, 56), (208, 48)], (220, 238, 255), width=2, glow_radius=4)
                    draw_spark(fx_tile, 198, 52, 3.6, (255, 224, 130))
                elif i == 2:
                    draw_glow_line(fx_tile, [(158, 78), (184, 58), (218, 42)], (255, 214, 108), width=3, glow_radius=5)
                    draw_glow_line(fx_tile, [(176, 86), (206, 80), (236, 72)], (255, 168, 54), width=2, glow_radius=4)
                    draw_spark(fx_tile, 216, 42, 4.6, (255, 228, 135))
                    draw_spark(fx_tile, 234, 72, 3.5, (255, 178, 65))
                    draw_spark(fx_tile, 198, 30, 2.8, (220, 240, 255))
                    draw_spark(fx_tile, 224, 96, 2.4, (255, 198, 86))
                elif i == 3:
                    draw_spark(fx_tile, 222, 54, 3.4, (255, 195, 86))
                    draw_spark(fx_tile, 238, 66, 2.4, (255, 145, 48))
                    draw_spark(fx_tile, 206, 98, 2.0, (255, 224, 140))
                tile.alpha_composite(fx_tile)
                sheet.alpha_composite(tile, (i * TILE_SIZE, 0))
                breakout_sheet.alpha_composite(fx_tile, (i * TILE_SIZE, 0))

        elif sid == "sp_ironclad":
            inner_src = Image.open(unit_inner_sources[sid]).convert("RGBA")
            save_dual(make_inner_layer(inner_src, 0.335, 1.0), f"{inner_name}.png", OUT_PORTRAITS)
            for i in range(NUM_FRAMES):
                tile = compose_base_tile(inner_src, ring_img, 0.335, 1.0)
                fx_tile = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
                z_scale = (1.00, 1.04, 1.09, 1.04)[i]
                hw, hh = int(96 * z_scale), int(74 * z_scale)
                hm = helm_key.resize((hw, hh), Image.Resampling.LANCZOS)
                hx = (TILE_SIZE - hw) // 2
                hy = 66 - int((z_scale - 1.0) * 90)
                sh = Image.new("RGBA", (hw, hh), (0, 0, 0, 165))
                sh.putalpha(hm.split()[3].filter(ImageFilter.GaussianBlur(3.0)))
                fx_tile.alpha_composite(sh, (hx, hy + 4))
                fx_tile.alpha_composite(hm, (hx, hy))
                eye_r = (2.4, 3.2, 4.4, 3.3)[i]
                draw_spark(fx_tile, 114, 112, eye_r, (255, 42, 36))
                draw_spark(fx_tile, 142, 112, eye_r, (255, 42, 36))
                if i >= 1:
                    rng = random.Random(300 + i)
                    for _ in range(3 + i):
                        draw_spark(fx_tile, rng.randint(60, 196), rng.randint(18, 86), rng.uniform(1.8, 3.2), (255, 110, 35))
                tile.alpha_composite(fx_tile)
                sheet.alpha_composite(tile, (i * TILE_SIZE, 0))
                breakout_sheet.alpha_composite(fx_tile, (i * TILE_SIZE, 0))

        elif sid == "sp_scourge_scribe":
            inner_src = Image.open(unit_inner_sources[sid]).convert("RGBA")
            save_dual(make_inner_layer(inner_src, 0.345, 1.0), f"{inner_name}.png", OUT_PORTRAITS)
            bolt_defs = [
                ([(118, 158), (105, 142), (108, 128), (88, 112), (76, 94), (56, 78), (34, 58)], (105, 218, 255)),
                ([(138, 156), (150, 138), (146, 120), (170, 102), (182, 82), (208, 62), (230, 38)], (196, 134, 255)),
                ([(128, 152), (118, 130), (132, 110), (116, 86), (130, 62), (118, 38), (124, 14)], (100, 228, 255)),
                ([(134, 162), (156, 154), (168, 142), (190, 138), (206, 124), (226, 116), (244, 98)], (184, 122, 255)),
            ]
            fork_defs = [
                [(88, 112), (72, 116), (52, 108)],
                [(170, 102), (188, 108), (210, 100)],
                [(116, 86), (98, 76), (86, 62)],
                [(190, 138), (198, 154), (218, 162)],
            ]
            for i in range(NUM_FRAMES):
                tile = compose_base_tile(inner_src, ring_img, 0.345, 1.0)
                fx_tile = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
                indices = [i % 4, (i + 1) % 4]
                if i % 2 == 0:
                    indices.append((i + 2) % 4)
                for idx in indices:
                    pts, col = bolt_defs[idx]
                    draw_glow_line(fx_tile, pts, col, width=3, glow_radius=5)
                    draw_glow_line(fx_tile, fork_defs[idx], col, width=2, glow_radius=3)
                    draw_spark(fx_tile, pts[-1][0], pts[-1][1], 3.2, col)
                draw_spark(fx_tile, 128, 156, 5.0 + (i % 2) * 1.4, (118, 198, 255))
                tile.alpha_composite(fx_tile)
                sheet.alpha_composite(tile, (i * TILE_SIZE, 0))
                breakout_sheet.alpha_composite(fx_tile, (i * TILE_SIZE, 0))

        elif sid == "sp_nightrunner":
            inner_src = Image.open(unit_inner_sources[sid]).convert("RGBA")
            save_dual(make_inner_layer(inner_src, 0.335, 1.0), f"{inner_name}.png", OUT_PORTRAITS)
            for i in range(NUM_FRAMES):
                tile = compose_base_tile(inner_src, ring_img, 0.335, 1.0)
                fx_tile = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
                rng = random.Random(500 + i)
                left_wisp = [(78, 148 - i * 8), (52, 126 - i * 9), (26, 104 - i * 10)]
                right_wisp = [(178, 148 - i * 8), (204, 124 - i * 9), (232, 102 - i * 10)]
                draw_glow_line(fx_tile, left_wisp, (158, 245, 92), width=2, glow_radius=4)
                draw_glow_line(fx_tile, right_wisp, (190, 250, 98), width=2, glow_radius=4)
                for _ in range(6):
                    side = rng.choice([-1, 1])
                    draw_spark(fx_tile, 128 + side * rng.randint(76, 114), rng.randint(68, 178), rng.uniform(1.8, 3.2), (175, 255, 102))
                if i == 1:
                    draw_spark(fx_tile, 82, 106, 4.2, (235, 255, 190))
                elif i == 3:
                    draw_spark(fx_tile, 174, 106, 4.2, (235, 255, 190))
                tile.alpha_composite(fx_tile)
                sheet.alpha_composite(tile, (i * TILE_SIZE, 0))
                breakout_sheet.alpha_composite(fx_tile, (i * TILE_SIZE, 0))

        elif sid == "sp_war_marshal":
            inner_src = Image.open(unit_inner_sources[sid]).convert("RGBA")
            save_dual(make_inner_layer(inner_src, 0.345, 1.0), f"{inner_name}.png", OUT_PORTRAITS)
            for i in range(NUM_FRAMES):
                tile = compose_base_tile(inner_src, ring_img, 0.345, 1.0)
                fx_tile = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
                flare_r = (3.4, 4.8, 3.8, 5.4)[i]
                draw_spark(fx_tile, 128, 112, flare_r, (255, 188, 52))
                rng = random.Random(600 + i)
                for k in range(8):
                    ex = 48 + (k * 23 + i * 11) % 162
                    ey = 196 - ((k * 27 + i * 38) % 176)
                    draw_spark(fx_tile, ex, ey, rng.uniform(1.8, 3.5), (255, 145, 36))
                tile.alpha_composite(fx_tile)
                sheet.alpha_composite(tile, (i * TILE_SIZE, 0))
                breakout_sheet.alpha_composite(fx_tile, (i * TILE_SIZE, 0))

        else:
            # Units #7..#15+ (Blender 5.3 bust + cleared ring + dedicated breakout_fx_style)
            src_path = unit_inner_sources[sid]
            if not os.path.isfile(src_path):
                raise FileNotFoundError(f"Missing portrait bust {src_path} for {sid}")
            inner_src = Image.open(src_path).convert("RGBA")
            inner_src = ImageEnhance.Contrast(inner_src).enhance(1.16)
            save_dual(make_inner_layer(inner_src, 0.345, 1.08), f"{inner_name}.png", OUT_PORTRAITS)

            accent_rgb = hex_to_rgb(u.get("accent_color", "#F2C74D"))
            fx_style = u.get("breakout_fx_style", "pyre_flames")
            for i in range(NUM_FRAMES):
                sx = (0, 1, 0, -1)[i]
                sy = (0, -1, -2, -1)[i]
                tile = compose_base_tile(inner_src, ring_img, 0.345, 1.08, (sx, sy))
                fx_tile = Image.new("RGBA", (TILE_SIZE, TILE_SIZE), (0, 0, 0, 0))
                draw_breakout_fx_for_style(fx_tile, i, fx_style, accent_rgb, 1000 + enum_idx * 100)
                tile.alpha_composite(fx_tile)
                sheet.alpha_composite(tile, (i * TILE_SIZE, 0))
                breakout_sheet.alpha_composite(fx_tile, (i * TILE_SIZE, 0))

        save_dual(sheet, f"{portrait_name}.png", OUT_ANIM)
        save_dual(breakout_sheet, f"{breakout_name}.png", OUT_PORTRAITS)


def cleanup_temp():
    if os.path.isdir(TMP_ARCHER_DIR):
        shutil.rmtree(TMP_ARCHER_DIR, ignore_errors=True)
    print("[3/4] Cleaned up temporary extracted frames.")


def main():
    parser = argparse.ArgumentParser(description="Build Variant C 2.5D UI assets for all 15+ units.")
    parser.add_argument("--skip-blender", action="store_true", help="Reuse cached Blender busts instead of re-rendering")
    args = parser.parse_args()

    ensure_dirs()
    stage_ofl_fonts()
    build_chrome()
    build_unit_sheets_and_layers(skip_blender=args.skip_blender)
    cleanup_temp()
    print("[4/4] === VARIANT C 2.5D ASSET BUILD COMPLETE ===")


if __name__ == "__main__":
    main()
