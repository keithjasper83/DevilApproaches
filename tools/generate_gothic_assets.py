r"""Generate dark-gothic PBR textures, UI chrome, 8 resource icons, 21 2D animated
sprite sheets (6 units + 15 rooms), and 4 sculpted .glb meshes for Devil Approaches.

Entrypoint runs under system Python 3.11 (which has PIL):
  python c:\Dev\DevilApproaches\tools\generate_gothic_assets.py

Options:
  --pil-only     Generate all PIL textures, UI chrome, icons, and sprite sheets,
                 and copy web-ready UI assets into docs/design/assets/ without
                 invoking Blender.
  --meshes-only  Internal/Blender-side mode: run inside Blender 5.3.1 to sculpt
                 and export ENV_HEART_SCULPTED.glb, ENV_WALL_DIRT_VAR_A.glb,
                 ENV_WALL_DIRT_VAR_B.glb, and ENV_WALL_FORTIFIED.glb.
"""

import argparse
import math
import os
import random
import shutil
import subprocess
import sys

SCRIPT_PATH = os.path.abspath(__file__)
REPO_ROOT = os.path.dirname(os.path.dirname(SCRIPT_PATH))
BLENDER_EXE = r"C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"

GENERATED_ROOT = r"M:\DevilApproaches_Masters\generated_local"
TEX_DIR = os.path.join(GENERATED_ROOT, "textures")
UI_CHROME_DIR = os.path.join(GENERATED_ROOT, "ui", "chrome")
UI_ICONS_DIR = os.path.join(GENERATED_ROOT, "ui", "icons")
UI_ANIM_DIR = os.path.join(GENERATED_ROOT, "ui", "icons_anim")
MESH_DIR = os.path.join(GENERATED_ROOT, "meshes")
DESIGN_ASSETS_DIR = os.path.join(REPO_ROOT, "docs", "design", "assets")

# ==============================================================================
# PART 1: PIL PROCEDURAL TEXTURES, UI CHROME, ICONS & 2D ANIMATED SPRITE SHEETS
# ==============================================================================


def _clamp_u8(v):
    if v < 0:
        return 0
    if v > 255:
        return 255
    return int(v)


def _lerp(a, b, t):
    return a + (b - a) * t


def _lerp_rgb(c0, c1, t):
    return (
        _clamp_u8(_lerp(c0[0], c1[0], t)),
        _clamp_u8(_lerp(c0[1], c1[1], t)),
        _clamp_u8(_lerp(c0[2], c1[2], t)),
    )


def _make_tileable_noise_grid(size, octaves, seed):
    """Return a seamless float array [0..1] of length size*size using periodic PIL upsampling."""
    from PIL import Image

    rng = random.Random(seed)
    acc = [0.0] * (size * size)
    weight_sum = 0.0
    for freq, amp in octaves:
        grid = [rng.random() * 255.0 for _ in range(freq * freq)]
        # Pad 1px periodically around border (3x3 tile) so bicubic filtering is 100% seamless
        pad = Image.new("L", (freq * 3, freq * 3))
        tile_img = Image.new("L", (freq, freq))
        tile_img.putdata([int(v) for v in grid])
        for ty in range(3):
            for tx in range(3):
                pad.paste(tile_img, (tx * freq, ty * freq))
        up = pad.resize((size * 3, size * 3), Image.Resampling.BICUBIC)
        crop = up.crop((size, size, size * 2, size * 2))
        data = crop.tobytes()
        for i in range(size * size):
            acc[i] += (data[i] / 255.0) * amp
        weight_sum += amp
    inv = 1.0 / max(weight_sum, 1e-6)
    return [v * inv for v in acc]


def _height_to_normal_rgb(heights, size, strength=3.0):
    """Compute seamless tangent-space normal map RGB bytes from a periodic height buffer."""
    out = bytearray(size * size * 3)
    idx = 0
    for y in range(size):
        ym = (y - 1) % size
        yp = (y + 1) % size
        row_m = ym * size
        row_0 = y * size
        row_p = yp * size
        for x in range(size):
            xm = (x - 1) % size
            xp = (x + 1) % size
            tl = heights[row_m + xm]
            t = heights[row_m + x]
            tr = heights[row_m + xp]
            l = heights[row_0 + xm]
            r = heights[row_0 + xp]
            bl = heights[row_p + xm]
            b = heights[row_p + x]
            br = heights[row_p + xp]

            dx = (tr + 2.0 * r + br) - (tl + 2.0 * l + bl)
            dy = (bl + 2.0 * b + br) - (tl + 2.0 * t + tr)
            nx = -dx * strength
            ny = -dy * strength
            nz = 1.0
            inv_len = 1.0 / math.sqrt(nx * nx + ny * ny + nz * nz)
            out[idx] = _clamp_u8((nx * inv_len * 0.5 + 0.5) * 255.0)
            out[idx + 1] = _clamp_u8((ny * inv_len * 0.5 + 0.5) * 255.0)
            out[idx + 2] = _clamp_u8((nz * inv_len * 0.5 + 0.5) * 255.0)
            idx += 3
    return bytes(out)


def _save_pbr_set(name, size, diffuse_bytes, heights, rough_bytes, normal_strength=3.2, emissive_bytes=None):
    from PIL import Image

    os.makedirs(TEX_DIR, exist_ok=True)
    d_img = Image.frombytes("RGB", (size, size), diffuse_bytes)
    n_img = Image.frombytes("RGB", (size, size), _height_to_normal_rgb(heights, size, normal_strength))
    r_img = Image.frombytes("L", (size, size), rough_bytes)

    d_path = os.path.join(TEX_DIR, f"{name}_D.png")
    n_path = os.path.join(TEX_DIR, f"{name}_N.png")
    r_path = os.path.join(TEX_DIR, f"{name}_R.png")
    d_img.save(d_path)
    n_img.save(n_path)
    r_img.save(r_path)
    paths = [d_path, n_path, r_path]

    if emissive_bytes is not None:
        e_img = Image.frombytes("RGB", (size, size), emissive_bytes)
        e_path = os.path.join(TEX_DIR, f"{name}_E.png")
        e_img.save(e_path)
        paths.append(e_path)
    return paths


def _torus_voronoi(size, count_x, count_y, jitter, seed):
    """Seamless Voronoi distance-to-center and distance-to-edge on [0, size)^2."""
    rng = random.Random(seed)
    pts = []
    cell_w = size / count_x
    cell_h = size / count_y
    for cy in range(count_y):
        for cx in range(count_x):
            px = (cx + 0.5 + (rng.random() - 0.5) * jitter) * cell_w
            py = (cy + 0.5 + (rng.random() - 0.5) * jitter) * cell_h
            tone = rng.random()
            pts.append((px % size, py % size, tone))

    # Build grid lookup for O(1) 3x3 neighborhood query
    grid = [[None] * count_x for _ in range(count_y)]
    for i, p in enumerate(pts):
        gx = int(p[0] / cell_w) % count_x
        gy = int(p[1] / cell_h) % count_y
        grid[gy][gx] = p

    edge_dist = [0.0] * (size * size)
    cell_tone = [0.0] * (size * size)
    norm_scale = 1.0 / max(cell_w, cell_h)

    idx = 0
    for y in range(size):
        gy = int(y / cell_h) % count_y
        for x in range(size):
            gx = int(x / cell_w) % count_x
            d1 = 1e9
            d2 = 1e9
            best_tone = 0.5
            for oy in (-1, 0, 1):
                ny = (gy + oy) % count_y
                row = grid[ny]
                for ox in (-1, 0, 1):
                    nx = (gx + ox) % count_x
                    px, py, tone = row[nx]
                    dx = abs(x - px)
                    if dx > size * 0.5:
                        dx = size - dx
                    dy = abs(y - py)
                    if dy > size * 0.5:
                        dy = size - dy
                    d = math.sqrt(dx * dx + dy * dy)
                    if d < d1:
                        d2 = d1
                        d1 = d
                        best_tone = tone
                    elif d < d2:
                        d2 = d
            edge_dist[idx] = min(1.0, (d2 - d1) * norm_scale * 2.2)
            cell_tone[idx] = best_tone
            idx += 1
    return edge_dist, cell_tone


def generate_pbr_textures(size=512):
    print("[Assets] Generating 512x512 seamless gothic PBR textures...")
    n_macro = _make_tileable_noise_grid(size, [(4, 0.5), (8, 0.3), (16, 0.2)], seed=101)
    n_micro = _make_tileable_noise_grid(size, [(16, 0.45), (32, 0.35), (64, 0.20)], seed=202)
    n_crag = _make_tileable_noise_grid(size, [(6, 0.4), (18, 0.35), (48, 0.25)], seed=303)

    # 1. T_Floor_Claimed (carved obsidian flagstones with subtle warm bronze/gold mortar inlay)
    edge_c, tone_c = _torus_voronoi(size, 6, 6, 0.55, seed=11)
    diff = bytearray(size * size * 3)
    rough = bytearray(size * size)
    heights = [0.0] * (size * size)
    for i in range(size * size):
        e = edge_c[i]
        mortar = max(0.0, 1.0 - e / 0.14)
        slab = min(1.0, e / 0.16)
        bevel = math.pow(slab, 0.45)
        h = bevel * (0.68 + 0.18 * tone_c[i] + 0.14 * n_micro[i]) - mortar * 0.42
        heights[i] = h

        base = 24.0 + 18.0 * tone_c[i] + 16.0 * n_micro[i] + 10.0 * n_macro[i]
        r_c = base * 0.92
        g_c = base * 0.95
        b_c = base * 1.12 + 4.0
        # Subtle worn bronze/gold rune glint inside mortar grooves
        if mortar > 0.15:
            gold_mix = mortar * (0.45 + 0.45 * n_macro[i])
            r_c = _lerp(r_c, 92.0, gold_mix)
            g_c = _lerp(g_c, 68.0, gold_mix)
            b_c = _lerp(b_c, 32.0, gold_mix)
        diff[i * 3] = _clamp_u8(r_c)
        diff[i * 3 + 1] = _clamp_u8(g_c)
        diff[i * 3 + 2] = _clamp_u8(b_c)
        rough[i] = _clamp_u8((0.46 + 0.28 * n_micro[i] + 0.20 * mortar) * 255.0)
    _save_pbr_set("T_Floor_Claimed", size, bytes(diff), heights, bytes(rough), normal_strength=4.2)

    # 2. T_Floor_Unclaimed (rough damp subterranean earth & shale gravel)
    edge_u, tone_u = _torus_voronoi(size, 10, 10, 0.85, seed=22)
    diff = bytearray(size * size * 3)
    rough = bytearray(size * size)
    heights = [0.0] * (size * size)
    for i in range(size * size):
        pebble = min(1.0, edge_u[i] * 1.5) * (0.5 + 0.5 * tone_u[i])
        h = 0.45 * n_macro[i] + 0.35 * n_micro[i] + 0.20 * pebble
        heights[i] = h
        c = _lerp_rgb((36, 28, 22), (78, 62, 47), min(1.0, h * 1.15))
        if n_crag[i] > 0.72:
            c = _lerp_rgb(c, (54, 58, 56), (n_crag[i] - 0.72) * 2.2)
        diff[i * 3] = c[0]
        diff[i * 3 + 1] = c[1]
        diff[i * 3 + 2] = c[2]
        rough[i] = _clamp_u8((0.76 + 0.20 * n_micro[i]) * 255.0)
    _save_pbr_set("T_Floor_Unclaimed", size, bytes(diff), heights, bytes(rough), normal_strength=4.5)

    # 3. T_Floor_Enemy (scorched crimson-violet obsidian tiles with ash veins)
    edge_e, tone_e = _torus_voronoi(size, 5, 5, 0.45, seed=33)
    diff = bytearray(size * size * 3)
    rough = bytearray(size * size)
    heights = [0.0] * (size * size)
    for i in range(size * size):
        e = edge_e[i]
        crack = max(0.0, 1.0 - e / 0.16)
        h = (1.0 - crack) * (0.62 + 0.20 * tone_e[i] + 0.18 * n_micro[i]) - crack * 0.4
        heights[i] = h
        base = _lerp_rgb((34, 16, 28), (68, 24, 46), 0.5 * tone_e[i] + 0.5 * n_macro[i])
        if crack > 0.1:
            base = _lerp_rgb(base, (124, 26, 36), crack * 0.85)
        diff[i * 3] = base[0]
        diff[i * 3 + 1] = base[1]
        diff[i * 3 + 2] = base[2]
        rough[i] = _clamp_u8((0.40 + 0.34 * n_micro[i] + 0.18 * crack) * 255.0)
    _save_pbr_set("T_Floor_Enemy", size, bytes(diff), heights, bytes(rough), normal_strength=4.0)

    # 4. T_Wall_Basalt (fractured stratified volcanic basalt rock)
    diff = bytearray(size * size * 3)
    rough = bytearray(size * size)
    heights = [0.0] * (size * size)
    for y in range(size):
        strata = 0.5 + 0.5 * math.sin((y / size) * 2.0 * math.pi * 6.0)
        row = y * size
        for x in range(size):
            i = row + x
            warp = 0.5 + 0.5 * math.sin(((y / size) * 6.0 + n_macro[i] * 1.4) * 2.0 * math.pi)
            ridge = abs(n_crag[i] - 0.5) * 2.0
            h = 0.42 * warp + 0.34 * (1.0 - ridge) + 0.24 * n_micro[i]
            heights[i] = h
            col = _lerp_rgb((18, 20, 26), (52, 56, 68), min(1.0, h * 1.1))
            if strata > 0.82 and n_micro[i] > 0.58:
                col = _lerp_rgb(col, (72, 68, 66), 0.35)
            diff[i * 3] = col[0]
            diff[i * 3 + 1] = col[1]
            diff[i * 3 + 2] = col[2]
            rough[i] = _clamp_u8((0.66 + 0.26 * n_micro[i]) * 255.0)
    _save_pbr_set("T_Wall_Basalt", size, bytes(diff), heights, bytes(rough), normal_strength=5.2)

    # 5. T_Wall_Fortified (dressed gothic ashlar stone blocks + wrought-iron straps + rivets)
    diff = bytearray(size * size * 3)
    rough = bytearray(size * size)
    heights = [0.0] * (size * size)
    rows = 4
    cols = 4
    row_h = size // rows
    col_w = size // cols
    for y in range(size):
        ry = y // row_h
        ly = y % row_h
        x_off = (col_w // 2) if (ry % 2 == 1) else 0
        # Horizontal wrought-iron strap bands at mid-course
        iron_band = (abs(ly - row_h // 2) < 9) and (ry in (1, 3))
        for x in range(size):
            i = y * size + x
            sx = (x + x_off) % size
            cx = sx // col_w
            lx = sx % col_w
            edge_dist = min(lx, col_w - 1 - lx, ly, row_h - 1 - ly)
            mortar = max(0.0, 1.0 - edge_dist / 6.0)
            block_hash = ((cx * 73 + ry * 139) % 17) / 16.0
            h = (1.0 - mortar) * (0.62 + 0.14 * block_hash + 0.20 * n_micro[i]) - mortar * 0.45

            # Rivet bosses along iron bands
            rivet = 0.0
            if iron_band:
                h = max(h, 0.86 + 0.08 * n_micro[i])
                rx_dist = min(abs(lx - 20), abs(lx - (col_w - 20)))
                ry_dist = abs(ly - row_h // 2)
                rd = math.sqrt(rx_dist * rx_dist + ry_dist * ry_dist)
                if rd < 5.5:
                    rivet = 1.0 - rd / 5.5
                    h = 0.96 + 0.12 * rivet

            heights[i] = h
            if iron_band:
                col = _lerp_rgb((40, 43, 50), (96, 86, 68), rivet * 0.8 + 0.15 * n_micro[i])
                r_val = 0.34 - 0.14 * rivet
            else:
                col = _lerp_rgb((44, 46, 54), (78, 82, 92), 0.45 * block_hash + 0.55 * n_micro[i])
                if mortar > 0.1:
                    col = _lerp_rgb(col, (18, 19, 24), mortar * 0.85)
                r_val = 0.62 + 0.24 * n_micro[i] + 0.12 * mortar
            diff[i * 3] = col[0]
            diff[i * 3 + 1] = col[1]
            diff[i * 3 + 2] = col[2]
            rough[i] = _clamp_u8(r_val * 255.0)
    _save_pbr_set("T_Wall_Fortified", size, bytes(diff), heights, bytes(rough), normal_strength=4.8)

    # 6. T_Heart_Flesh (dark pulsing myocardium fibers + glowing molten-crimson veins + E map)
    diff = bytearray(size * size * 3)
    emissive = bytearray(size * size * 3)
    rough = bytearray(size * size)
    heights = [0.0] * (size * size)
    for y in range(size):
        vy = y / size
        for x in range(size):
            i = y * size + x
            vx = x / size
            # Organic branching vein field via periodic sine interference + crag noise
            v1 = abs(math.sin((vx * 3.0 + n_macro[i] * 1.1) * 2.0 * math.pi))
            v2 = abs(math.sin((vy * 4.0 + n_crag[i] * 0.9) * 2.0 * math.pi))
            vein = max(0.0, 1.0 - min(v1, v2) / 0.13)
            vein = math.pow(vein, 1.4)
            fiber = 0.5 + 0.5 * math.sin((vy * 14.0 + n_micro[i] * 2.2) * 2.0 * math.pi)
            h = 0.42 * fiber + 0.28 * n_macro[i] + 0.35 * vein
            heights[i] = h

            flesh_col = _lerp_rgb((36, 8, 12), (96, 18, 22), 0.55 * fiber + 0.45 * n_macro[i])
            if vein > 0.05:
                flesh_col = _lerp_rgb(flesh_col, (195, 38, 18), vein * 0.85)
            diff[i * 3] = flesh_col[0]
            diff[i * 3 + 1] = flesh_col[1]
            diff[i * 3 + 2] = flesh_col[2]

            # Emissive map: glowing arterial veins (bright crimson-amber core)
            e_strength = math.pow(vein, 1.15)
            e_col = _lerp_rgb((0, 0, 0), (255, 92, 24), e_strength)
            if vein > 0.7:
                e_col = _lerp_rgb(e_col, (255, 195, 85), (vein - 0.7) / 0.3)
            emissive[i * 3] = e_col[0]
            emissive[i * 3 + 1] = e_col[1]
            emissive[i * 3 + 2] = e_col[2]

            rough[i] = _clamp_u8((0.26 + 0.32 * (1.0 - vein) + 0.15 * n_micro[i]) * 255.0)
    _save_pbr_set(
        "T_Heart_Flesh", size, bytes(diff), heights, bytes(rough),
        normal_strength=4.6, emissive_bytes=bytes(emissive)
    )


def _draw_bevel_box(draw, x0, y0, x1, y1, fill, hi, lo, trim=None, bevel=2):
    draw.rectangle([x0, y0, x1, y1], fill=fill)
    for b in range(bevel):
        draw.line([(x0 + b, y0 + b), (x1 - b, y0 + b)], fill=hi)
        draw.line([(x0 + b, y0 + b), (x0 + b, y1 - b)], fill=hi)
        draw.line([(x0 + b, y1 - b), (x1 - b, y1 - b)], fill=lo)
        draw.line([(x1 - b, y0 + b), (x1 - b, y1 - b)], fill=lo)
    if trim is not None:
        inset = bevel + 2
        draw.rectangle([x0 + inset, y0 + inset, x1 - inset, y1 - inset], outline=trim, width=1)


def _draw_rivet(draw, cx, cy, r=3, col=(195, 158, 78, 255)):
    draw.ellipse([cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1], fill=(12, 13, 18, 255))
    draw.ellipse([cx - r, cy - r, cx + r, cy + r], fill=col)
    draw.ellipse([cx - r + 1, cy - r + 1, cx, cy], fill=(245, 224, 150, 255))


def generate_ui_chrome():
    from PIL import Image, ImageDraw

    print("[Assets] Generating gothic UI chrome PNGs...")
    os.makedirs(UI_CHROME_DIR, exist_ok=True)

    # 1. UI_TopBar_Gothic.png (1920x64)
    w, h = 1920, 64
    img = Image.new("RGBA", (w, h), (10, 11, 15, 246))
    draw = ImageDraw.Draw(img)
    # Subtle stone gradient striations
    for y in range(h):
        t = y / (h - 1)
        shade = int(14 + 12 * (1.0 - abs(t - 0.38) * 1.8))
        draw.line([(0, y), (w, y)], fill=(shade, shade + 1, shade + 5, 246))
    # Top iron bevel & bottom forged brass/crimson rim
    draw.rectangle([0, 0, w - 1, 2], fill=(72, 74, 86, 255))
    draw.rectangle([0, 3, w - 1, 4], fill=(26, 28, 36, 255))
    draw.rectangle([0, h - 5, w - 1, h - 3], fill=(42, 44, 54, 255))
    draw.rectangle([0, h - 2, w - 1, h - 1], fill=(176, 128, 48, 255))
    # Ornate wrought-iron end brackets & subtle vertical niche ticks
    for bx in (0, w - 28):
        _draw_bevel_box(draw, bx, 2, bx + 27, h - 3, (28, 30, 38, 255), (95, 96, 112, 255), (8, 9, 12, 255), (156, 118, 46, 255), 2)
        _draw_rivet(draw, bx + 13, 14, 3)
        _draw_rivet(draw, bx + 13, h - 15, 3)
    for x in range(140, w - 120, 128):
        draw.line([(x, 8), (x, h - 9)], fill=(38, 40, 50, 160), width=1)
        draw.rectangle([x - 2, 5, x + 2, 8], fill=(142, 108, 44, 210))
    img.save(os.path.join(UI_CHROME_DIR, "UI_TopBar_Gothic.png"))

    # 2. UI_Panel_Frame.png (512x512)
    pw, ph = 512, 512
    img = Image.new("RGBA", (pw, ph), (12, 13, 18, 244))
    draw = ImageDraw.Draw(img)
    _draw_bevel_box(draw, 0, 0, pw - 1, ph - 1, (13, 14, 20, 244), (86, 86, 98, 255), (5, 6, 9, 255), (146, 110, 44, 220), 4)
    # Hammered iron corner brackets
    for cx, cy, sx, sy in ((0, 0, 1, 1), (pw - 1, 0, -1, 1), (0, ph - 1, 1, -1), (pw - 1, ph - 1, -1, -1)):
        pts = [
            (cx, cy),
            (cx + sx * 44, cy),
            (cx + sx * 44, cy + sy * 12),
            (cx + sx * 12, cy + sy * 12),
            (cx + sx * 12, cy + sy * 44),
            (cx, cy + sy * 44),
        ]
        draw.polygon(pts, fill=(44, 46, 56, 255), outline=(176, 136, 60, 255))
        _draw_rivet(draw, cx + sx * 22, cy + sy * 6, 2)
        _draw_rivet(draw, cx + sx * 6, cy + sy * 22, 2)
    img.save(os.path.join(UI_CHROME_DIR, "UI_Panel_Frame.png"))

    # 3. UI_Button_{Normal,Hover,Active}.png (256x64)
    btn_specs = [
        ("UI_Button_Normal.png", (18, 20, 27, 245), (78, 80, 92, 255), (6, 7, 10, 255), (66, 68, 80, 255), (138, 106, 46, 255)),
        ("UI_Button_Hover.png", (38, 27, 24, 248), (156, 116, 62, 255), (12, 8, 8, 255), (218, 132, 46, 255), (242, 199, 77, 255)),
        ("UI_Button_Active.png", (62, 22, 14, 250), (242, 115, 36, 255), (18, 7, 5, 255), (242, 199, 77, 255), (255, 220, 110, 255)),
    ]
    for fname, fill, hi, lo, trim, rivet_col in btn_specs:
        bimg = Image.new("RGBA", (256, 64), (0, 0, 0, 0))
        bd = ImageDraw.Draw(bimg)
        _draw_bevel_box(bd, 1, 1, 254, 62, fill, hi, lo, trim, 3)
        _draw_rivet(bd, 11, 11, 2, rivet_col)
        _draw_rivet(bd, 244, 11, 2, rivet_col)
        _draw_rivet(bd, 11, 52, 2, rivet_col)
        _draw_rivet(bd, 244, 52, 2, rivet_col)
        bimg.save(os.path.join(UI_CHROME_DIR, fname))

    # 4. UI_Sidebar_Clasp.png (64x128)
    cimg = Image.new("RGBA", (64, 128), (0, 0, 0, 0))
    cd = ImageDraw.Draw(cimg)
    cd.polygon([(12, 4), (62, 0), (62, 127), (12, 123), (2, 102), (2, 25)], fill=(24, 26, 34, 248), outline=(146, 112, 48, 255))
    cd.polygon([(16, 10), (58, 6), (58, 121), (16, 117), (8, 98), (8, 29)], fill=(16, 18, 24, 250), outline=(72, 74, 86, 255))
    # Center crimson gem in brass setting
    cd.polygon([(33, 44), (47, 64), (33, 84), (19, 64)], fill=(184, 29, 24, 255), outline=(242, 199, 77, 255))
    cd.polygon([(33, 50), (41, 64), (33, 78), (25, 64)], fill=(238, 68, 46, 255))
    _draw_rivet(cd, 33, 18, 3)
    _draw_rivet(cd, 33, 109, 3)
    cimg.save(os.path.join(UI_CHROME_DIR, "UI_Sidebar_Clasp.png"))

    # 5. UI_BloodPool_Divider.png (512x32)
    dp = Image.new("RGBA", (512, 32), (0, 0, 0, 0))
    dd = ImageDraw.Draw(dp)
    # Dark crimson pooling rim + hanging drips along lower edge
    dd.rectangle([0, 0, 511, 5], fill=(122, 14, 14, 235))
    dd.rectangle([0, 1, 511, 3], fill=(176, 24, 20, 245))
    rng = random.Random(77)
    for x in range(4, 508, 12):
        drop_h = rng.randint(5, 25)
        w_drop = rng.randint(3, 6)
        dd.rounded_rectangle([x - w_drop // 2, 3, x + w_drop // 2, 3 + drop_h], radius=w_drop // 2, fill=(148, 18, 16, 230))
        if drop_h > 14:
            dd.ellipse([x - w_drop // 2 - 1, 3 + drop_h - 4, x + w_drop // 2 + 1, 3 + drop_h + 2], fill=(188, 26, 22, 245))
            dd.ellipse([x - 1, 3 + drop_h - 2, x, 3 + drop_h], fill=(248, 140, 120, 220))
    dp.save(os.path.join(UI_CHROME_DIR, "UI_BloodPool_Divider.png"))

    # 6. UI_BloodDrip_Sheet.png (512x256, 4x2 grid of 128x128)
    bs = Image.new("RGBA", (512, 256), (0, 0, 0, 0))
    bd = ImageDraw.Draw(bs)
    for frame in range(8):
        col_i = frame % 4
        row_i = frame // 4
        ox = col_i * 128
        oy = row_i * 128
        t = frame / 7.0
        # Top viscous pool rim
        bd.rectangle([ox + 16, oy + 2, ox + 112, oy + 10], fill=(138, 16, 16, 235))
        # Primary central droplet forming, stretching, detaching, and falling
        for dx_off, phase, scale in ((-28, 0.25, 0.72), (0, 0.0, 1.0), (30, 0.55, 0.78)):
            p = (t + phase) % 1.0
            cx = ox + 64 + dx_off
            if p < 0.45:
                # Swelling & stretching neck attached to rim
                u = p / 0.45
                tip_y = oy + 12 + int(u * 42 * scale)
                r = int((5 + 7 * u) * scale)
                bd.polygon([(cx - r // 2 - 2, oy + 8), (cx + r // 2 + 2, oy + 8), (cx + 2, tip_y), (cx - 2, tip_y)], fill=(152, 20, 18, 240))
                bd.ellipse([cx - r, tip_y - r, cx + r, tip_y + r], fill=(184, 24, 20, 248))
                bd.ellipse([cx - r // 2, tip_y - r // 2, cx, tip_y], fill=(246, 128, 110, 220))
            else:
                # Detached falling droplet
                u = (p - 0.45) / 0.55
                cy = oy + 52 + int(u * 66)
                alpha = _clamp_u8((1.0 - max(0.0, (u - 0.75) / 0.25)) * 250)
                r = max(3, int(9 * scale))
                bd.polygon([(cx, cy - r * 2), (cx - r, cy), (cx + r, cy)], fill=(168, 22, 18, alpha))
                bd.ellipse([cx - r, cy - r + 2, cx + r, cy + r + 2], fill=(192, 28, 22, alpha))
                bd.ellipse([cx - r // 2, cy - 1, cx, cy + 3], fill=(248, 148, 125, alpha))
    bs.save(os.path.join(UI_CHROME_DIR, "UI_BloodDrip_Sheet.png"))


def _supersampled_icon(size, draw_fn):
    """Render at 4x (256x256) then downsample cleanly with LANCZOS to 64x64."""
    from PIL import Image, ImageDraw

    hi = size * 4
    img = Image.new("RGBA", (hi, hi), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    draw_fn(d, hi)
    return img.resize((size, size), Image.Resampling.LANCZOS)


def generate_resource_icons():
    print("[Assets] Generating 8 crisp 64x64 gothic resource icons...")
    os.makedirs(UI_ICONS_DIR, exist_ok=True)

    def draw_gold(d, s):
        # Stacked gleaming gold bars + coins
        d.polygon([(36, 176), (96, 126), (176, 126), (144, 176)], fill=(198, 140, 24, 255), outline=(64, 40, 8, 255))
        d.polygon([(144, 176), (176, 126), (200, 152), (168, 200)], fill=(142, 94, 14, 255))
        d.polygon([(36, 176), (144, 176), (168, 200), (60, 200)], fill=(244, 198, 66, 255), outline=(72, 46, 8, 255))
        d.polygon([(84, 128), (132, 82), (204, 82), (172, 128)], fill=(252, 214, 96, 255), outline=(72, 46, 8, 255))
        d.polygon([(84, 128), (172, 128), (190, 152), (102, 152)], fill=(224, 164, 34, 255), outline=(72, 46, 8, 255))
        d.ellipse([156, 160, 224, 224], fill=(242, 192, 54, 255), outline=(74, 46, 10, 255), width=5)
        d.ellipse([168, 172, 212, 212], outline=(255, 232, 130, 255), width=3)

    def draw_stone(d, s):
        # Chiseled dressed ashlar basalt block
        d.polygon([(40, 86), (136, 44), (218, 86), (126, 130)], fill=(138, 144, 158, 255), outline=(28, 30, 38, 255))
        d.polygon([(40, 86), (126, 130), (126, 214), (40, 170)], fill=(96, 100, 114, 255), outline=(28, 30, 38, 255))
        d.polygon([(126, 130), (218, 86), (218, 170), (126, 214)], fill=(66, 70, 82, 255), outline=(28, 30, 38, 255))
        d.line([(84, 108), (170, 66)], fill=(178, 184, 198, 200), width=4)
        d.line([(72, 146), (108, 168)], fill=(48, 52, 62, 220), width=4)

    def draw_ore(d, s):
        # Dark basalt rock chunk with glowing copper-amber ore seams
        d.polygon([(52, 188), (36, 116), (92, 52), (172, 46), (220, 108), (202, 196), (118, 216)], fill=(48, 52, 64, 255), outline=(18, 20, 26, 255))
        d.polygon([(92, 52), (172, 46), (146, 116), (76, 106)], fill=(74, 78, 92, 255))
        # Glowing ore veins
        for pts in (
            [(86, 84), (124, 118), (176, 104)],
            [(124, 118), (112, 178), (156, 194)],
            [(64, 146), (118, 146)],
        ):
            d.line(pts, fill=(242, 118, 34, 255), width=10)
            d.line(pts, fill=(255, 202, 92, 255), width=4)

    def draw_wood(d, s):
        # Subterranean fungal timber log & glowing cap
        d.polygon([(38, 168), (156, 82), (210, 128), (92, 214)], fill=(116, 74, 44, 255), outline=(38, 22, 12, 255))
        d.ellipse([150, 74, 218, 138], fill=(168, 120, 76, 255), outline=(42, 24, 14, 255), width=5)
        d.ellipse([166, 90, 202, 122], outline=(112, 74, 42, 220), width=4)
        # Bioluminescent cave-mushroom bracket growing from timber
        d.chord([44, 70, 128, 148], 180, 360, fill=(142, 212, 118, 255), outline=(34, 62, 30, 255), width=4)
        d.rectangle([78, 108, 94, 146], fill=(214, 224, 186, 255))

    def draw_food(d, s):
        # Roasted haunch on iron-rimmed trencher
        d.ellipse([36, 132, 220, 212], fill=(64, 68, 78, 255), outline=(22, 24, 30, 255), width=5)
        d.ellipse([54, 90, 178, 186], fill=(178, 76, 42, 255), outline=(64, 22, 12, 255), width=5)
        d.ellipse([76, 104, 144, 152], fill=(218, 118, 66, 255))
        # Bone protruding
        d.polygon([(164, 118), (214, 92), (222, 110), (172, 136)], fill=(236, 226, 204, 255), outline=(68, 56, 44, 255))
        d.ellipse([204, 80, 228, 104], fill=(236, 226, 204, 255))
        d.ellipse([212, 98, 234, 122], fill=(236, 226, 204, 255))

    def draw_water(d, s):
        # Crystalline azure drop inside wrought-iron crescent cradle
        d.polygon([(128, 30), (192, 126), (186, 182), (128, 220), (70, 182), (64, 126)], fill=(48, 146, 236, 255), outline=(14, 36, 68, 255))
        d.polygon([(128, 46), (168, 130), (128, 198), (94, 136)], fill=(96, 196, 255, 255))
        d.ellipse([94, 124, 122, 166], fill=(216, 246, 255, 220))

    def draw_essence(d, s):
        # Radiant arcane sapphire-violet crystal shard
        d.ellipse([48, 48, 208, 208], fill=(64, 42, 128, 70))
        d.polygon([(128, 24), (188, 96), (166, 212), (128, 234), (90, 212), (68, 96)], fill=(92, 122, 246, 255), outline=(22, 26, 62, 255))
        d.polygon([(128, 24), (188, 96), (128, 134)], fill=(154, 188, 255, 255))
        d.polygon([(128, 134), (188, 96), (166, 212), (128, 234)], fill=(64, 82, 214, 255))
        d.polygon([(128, 66), (150, 118), (128, 174), (106, 118)], fill=(214, 234, 255, 210))

    def draw_crew(d, s):
        # Horned iron war-helm with glowing ember eyes
        d.polygon([(40, 108), (24, 46), (68, 76)], fill=(196, 152, 66, 255), outline=(36, 26, 12, 255))
        d.polygon([(216, 108), (232, 46), (188, 76)], fill=(196, 152, 66, 255), outline=(36, 26, 12, 255))
        d.polygon([(64, 198), (58, 106), (92, 62), (164, 62), (198, 106), (192, 198), (128, 224)], fill=(76, 82, 96, 255), outline=(18, 20, 26, 255))
        d.polygon([(82, 126), (174, 126), (164, 166), (92, 166)], fill=(16, 14, 18, 255))
        d.ellipse([90, 134, 116, 152], fill=(248, 122, 36, 255))
        d.ellipse([140, 134, 166, 152], fill=(248, 122, 36, 255))
        d.line([(128, 64), (128, 218)], fill=(168, 130, 58, 255), width=6)

    mapping = {
        "ICO_Gold.png": draw_gold,
        "ICO_Stone.png": draw_stone,
        "ICO_Ore.png": draw_ore,
        "ICO_Wood.png": draw_wood,
        "ICO_Food.png": draw_food,
        "ICO_Water.png": draw_water,
        "ICO_Essence.png": draw_essence,
        "ICO_Crew.png": draw_crew,
    }
    for fname, fn in mapping.items():
        _supersampled_icon(64, fn).save(os.path.join(UI_ICONS_DIR, fname))


def _make_sprite_sheet(filename, draw_frame_fn):
    """Build a crisp 256x64 (4x1 of 64x64) animated sprite sheet via 4x supersampling."""
    from PIL import Image, ImageDraw

    sheet = Image.new("RGBA", (256, 64), (0, 0, 0, 0))
    for frame in range(4):
        hi = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
        d = ImageDraw.Draw(hi)
        # Subtle recessed circular gothic crest halo behind each animated icon
        d.ellipse([14, 14, 242, 242], fill=(16, 18, 24, 210), outline=(64, 66, 80, 220), width=5)
        draw_frame_fn(d, frame)
        lo = hi.resize((64, 64), Image.Resampling.LANCZOS)
        sheet.paste(lo, (frame * 64, 0))
    sheet.save(os.path.join(UI_ANIM_DIR, filename))


def generate_animated_icons():
    print("[Assets] Generating 6 Unit + 15 Room 2D animated sprite sheets (256x64, 4x1)...")
    os.makedirs(UI_ANIM_DIR, exist_ok=True)

    # ---- 6 UNIT SPRITE SHEETS ----
    def unit_delver(d, f):
        bob = (0, -6, 0, 6)[f]
        swing = (-32, -8, 28, 4)[f]
        # Hooded miner silhouette
        d.polygon([(78, 216 + bob), (90, 128 + bob), (166, 128 + bob), (178, 216 + bob)], fill=(78, 62, 48, 255), outline=(22, 18, 16, 255))
        d.polygon([(82, 124 + bob), (128, 54 + bob), (174, 124 + bob)], fill=(104, 78, 52, 255), outline=(22, 18, 16, 255))
        # Glowing brass headlamp/goggles
        glow = (255, 215, 90, 255) if f in (1, 2) else (242, 165, 50, 255)
        d.ellipse([106, 94 + bob, 124, 112 + bob], fill=glow)
        d.ellipse([132, 94 + bob, 150, 112 + bob], fill=glow)
        # Pickaxe swinging across frames
        hx0, hy0 = 158, 174 + bob
        hx1, hy1 = 196, 86 + bob + swing
        d.line([(hx0, hy0), (hx1, hy1)], fill=(154, 108, 62, 255), width=10)
        d.polygon([(hx1 - 36, hy1 + 12), (hx1 + 4, hy1 - 14), (hx1 + 30, hy1 + 26), (hx1 + 6, hy1 + 6)], fill=(186, 194, 210, 255), outline=(28, 30, 38, 255))

    def unit_brute(d, f):
        bob = (0, -8, 0, 5)[f]
        pulse = (0, 22, 38, 16)[f]
        # Massive horned juggernaut
        d.polygon([(52, 92 + bob), (36, 38 + bob), (82, 66 + bob)], fill=(214, 176, 86, 255), outline=(26, 22, 16, 255))
        d.polygon([(204, 92 + bob), (220, 38 + bob), (174, 66 + bob)], fill=(214, 176, 86, 255), outline=(26, 22, 16, 255))
        d.polygon([(48, 218), (62, 106 + bob), (194, 106 + bob), (208, 218)], fill=(64, 68, 80, 255), outline=(18, 20, 26, 255))
        # Spiked pauldrons
        d.ellipse([44, 106 + bob, 98, 162 + bob], fill=(92, 96, 110, 255), outline=(20, 22, 28, 255), width=5)
        d.ellipse([158, 106 + bob, 212, 162 + bob], fill=(92, 96, 110, 255), outline=(20, 22, 28, 255), width=5)
        # Helm & fiery eyes
        d.rectangle([94, 62 + bob, 162, 126 + bob], fill=(84, 88, 102, 255), outline=(18, 20, 26, 255), width=5)
        d.rectangle([104, 88 + bob, 122, 100 + bob], fill=(242 + min(13, pulse), 90 + pulse, 28, 255))
        d.rectangle([134, 88 + bob, 152, 100 + bob], fill=(242 + min(13, pulse), 90 + pulse, 28, 255))
        # Heavy cleaver raising on f==1,2
        dy = (-22 if f in (1, 2) else 6)
        d.rectangle([186, 94 + dy, 216, 176 + dy], fill=(182, 188, 202, 255), outline=(22, 24, 30, 255), width=4)

    def unit_stalker(d, f):
        lean = (-8, 6, 10, -2)[f]
        slash = (0, 24, -18, 8)[f]
        # Cloaked shadow assassin with billowing scarf & twin crimson blades
        d.polygon([(70, 216), (92 + lean, 96), (128 + lean, 48), (164 + lean, 96), (192, 216)], fill=(42, 34, 58, 255), outline=(16, 12, 24, 255))
        d.polygon([(98 + lean, 88), (158 + lean, 88), (146 + lean, 122), (110 + lean, 122)], fill=(18, 14, 22, 255))
        d.ellipse([108 + lean, 96, 122 + lean, 108], fill=(238, 42, 54, 255))
        d.ellipse([136 + lean, 96, 150 + lean, 108], fill=(238, 42, 54, 255))
        # Twin glowing curved daggers
        d.polygon([(54, 166 + slash), (92, 134 + slash), (80, 186 + slash)], fill=(186, 48, 72, 255), outline=(245, 198, 208, 255))
        d.polygon([(204, 150 - slash), (164, 128 - slash), (182, 178 - slash)], fill=(186, 48, 72, 255), outline=(245, 198, 208, 255))

    def unit_scribe(d, f):
        bob = (0, -6, 0, 6)[f]
        ang = f * (math.pi / 2.0)
        # Robed arcane archivist
        d.polygon([(76, 218), (94, 114 + bob), (162, 114 + bob), (180, 218)], fill=(38, 56, 108, 255), outline=(16, 22, 46, 255))
        d.polygon([(92, 114 + bob), (128, 46 + bob), (164, 114 + bob)], fill=(52, 78, 148, 255), outline=(16, 22, 46, 255))
        d.ellipse([112, 86 + bob, 144, 104 + bob], fill=(118, 196, 255, 255))
        # Open floating rune tome
        d.polygon([(82, 156 + bob), (126, 148 + bob), (126, 190 + bob), (82, 198 + bob)], fill=(232, 220, 192, 255), outline=(56, 42, 28, 255))
        d.polygon([(130, 148 + bob), (174, 156 + bob), (174, 198 + bob), (130, 190 + bob)], fill=(214, 200, 172, 255), outline=(56, 42, 28, 255))
        # Orbiting arcane sapphire glyphs
        for k in range(3):
            a = ang + k * 2.094
            gx = int(128 + math.cos(a) * 68)
            gy = int(106 + math.sin(a) * 32)
            d.polygon([(gx, gy - 12), (gx + 10, gy), (gx, gy + 12), (gx - 10, gy)], fill=(120, 204, 255, 255))

    def unit_arbalest(d, f):
        bob = (0, -4, 0, 4)[f]
        bolt_x = (0, 6, 14, 0)[f]
        # Iron-masked crossbow marksman
        d.polygon([(78, 218), (92, 112 + bob), (164, 112 + bob), (178, 218)], fill=(86, 44, 38, 255), outline=(24, 14, 14, 255))
        d.ellipse([96, 58 + bob, 160, 118 + bob], fill=(74, 78, 88, 255), outline=(20, 22, 28, 255), width=5)
        d.rectangle([108, 82 + bob, 148, 94 + bob], fill=(242, 115, 36, 255))
        # Heavy crossbow & glowing ember bolt
        d.line([(68, 154), (194, 154)], fill=(126, 86, 52, 255), width=12)
        d.arc([148, 108, 216, 200], 270, 90, fill=(176, 182, 196, 255), width=8)
        d.line([(134 + bolt_x, 154), (222 + bolt_x, 154)], fill=(255, 132, 38, 255), width=7)
        d.polygon([(226 + bolt_x, 154), (208 + bolt_x, 142), (208 + bolt_x, 166)], fill=(255, 216, 102, 255))

    def unit_marshal(d, f):
        bob = (0, -5, 0, 5)[f]
        wave = (0, 12, 4, -10)[f]
        # Gold-and-obsidian command banneret
        d.polygon([(70, 218), (86, 106 + bob), (170, 106 + bob), (186, 218)], fill=(66, 28, 28, 255), outline=(242, 199, 77, 255))
        d.polygon([(98, 62 + bob), (158, 62 + bob), (164, 112 + bob), (92, 112 + bob)], fill=(184, 142, 54, 255), outline=(36, 26, 10, 255))
        d.polygon([(128, 26 + bob), (144, 62 + bob), (112, 62 + bob)], fill=(216, 46, 36, 255))
        d.rectangle([108, 82 + bob, 148, 94 + bob], fill=(255, 224, 118, 255))
        # Fluttering war-banner
        d.line([(56, 38), (56, 218)], fill=(214, 174, 72, 255), width=8)
        d.polygon([(58, 42), (104, 52 + wave), (96, 104 + wave), (58, 96)], fill=(184, 29, 24, 255), outline=(242, 199, 77, 255))

    # ---- 15 ROOM SPRITE SHEETS ----
    def room_heart(d, f):
        s = (0, 10, 4, -4)[f]
        # Obsidian plinth + pulsing veined crimson heart crystal
        d.polygon([(56, 206), (82, 176), (174, 176), (200, 206)], fill=(48, 52, 64, 255), outline=(18, 20, 26, 255))
        d.ellipse([78 - s, 56 - s, 178 + s, 168 + s], fill=(212, 34, 28, 255), outline=(255, 166, 76, 255), width=5)
        d.polygon([(92 - s // 2, 118), (128, 190 + s // 2), (164 + s // 2, 118)], fill=(168, 22, 20, 255))
        d.line([(106, 86), (128, 128), (150, 92)], fill=(255, 206, 98, 255), width=5)

    def room_treasury(d, f):
        glint = f
        # Iron-bound treasure chest + glittering gold coins
        d.rectangle([50, 108, 206, 204], fill=(116, 72, 36, 255), outline=(28, 18, 10, 255), width=6)
        d.chord([50, 58, 206, 152], 180, 360, fill=(142, 92, 46, 255), outline=(28, 18, 10, 255), width=6)
        d.rectangle([48, 116, 208, 134], fill=(212, 168, 58, 255))
        d.rectangle([116, 104, 140, 148], fill=(242, 199, 77, 255), outline=(42, 28, 10, 255), width=3)
        sx, sy = [(74, 86), (128, 66), (182, 84), (150, 166)][glint]
        d.line([(sx - 16, sy), (sx + 16, sy)], fill=(255, 242, 150, 255), width=5)
        d.line([(sx, sy - 16), (sx, sy + 16)], fill=(255, 242, 150, 255), width=5)

    def room_stockpile(d, f):
        shimmer = (0, 1, 0, -1)[f]
        # Stacked stone crates & fungal timber beams + swaying lantern
        d.rectangle([44, 132, 128, 208], fill=(108, 76, 48, 255), outline=(28, 18, 12, 255), width=5)
        d.line([(44, 132), (128, 208)], fill=(72, 48, 28, 255), width=4)
        d.rectangle([128, 138, 212, 208], fill=(92, 96, 110, 255), outline=(24, 26, 32, 255), width=5)
        d.rectangle([74, 72, 174, 132], fill=(128, 92, 58, 255), outline=(28, 18, 12, 255), width=5)
        # Hanging lantern
        lx = 196 + shimmer * 8
        d.line([(196, 36), (lx, 74)], fill=(72, 74, 84, 255), width=4)
        d.ellipse([lx - 14, 74, lx + 14, 108], fill=(248, 184, 62, 255), outline=(42, 28, 12, 255), width=4)

    def room_lair(d, f):
        fl = (0, 12, -6, 8)[f]
        # Stone alcove bed + flickering ember brazier
        d.rectangle([40, 146, 166, 206], fill=(78, 82, 94, 255), outline=(22, 24, 30, 255), width=5)
        d.polygon([(46, 146), (160, 146), (150, 124), (56, 124)], fill=(142, 48, 38, 255), outline=(36, 16, 14, 255))
        d.rectangle([52, 110, 88, 132], fill=(214, 198, 172, 255))
        # Brazier flame
        d.polygon([(176, 152), (218, 152), (206, 206), (188, 206)], fill=(62, 66, 76, 255))
        d.polygon([(180, 150), (197, 88 - fl), (214, 150)], fill=(242, 115, 36, 255))
        d.polygon([(188, 150), (197, 108 - fl // 2), (206, 150)], fill=(255, 214, 88, 255))

    def room_animal_pen(d, f):
        blink = f in (1, 2)
        # Iron pen fence + glowing subterranean beast eyes
        d.rectangle([42, 168, 214, 204], fill=(82, 58, 40, 255), outline=(24, 16, 12, 255), width=4)
        for bx in (56, 92, 128, 164, 200):
            d.rectangle([bx - 5, 78, bx + 5, 196], fill=(76, 80, 92, 255), outline=(18, 20, 26, 255), width=3)
        d.rectangle([42, 110, 214, 124], fill=(64, 68, 78, 255))
        # Creature eyes peering between bars
        eye_h = 4 if f == 2 else 14
        d.ellipse([98, 138, 116, 138 + eye_h], fill=(116, 224, 92, 255) if blink else (168, 246, 112, 255))
        d.ellipse([140, 138, 158, 138 + eye_h], fill=(116, 224, 92, 255) if blink else (168, 246, 112, 255))

    def room_feed_hall(d, f):
        steam_y = f * 10
        # Stone banquet table + steaming iron cauldron
        d.rectangle([38, 158, 218, 182], fill=(92, 96, 108, 255), outline=(22, 24, 30, 255), width=4)
        d.rectangle([56, 182, 76, 212], fill=(64, 68, 78, 255))
        d.rectangle([180, 182, 200, 212], fill=(64, 68, 78, 255))
        d.chord([84, 96, 172, 166], 0, 180, fill=(48, 52, 60, 255), outline=(18, 20, 24, 255), width=5)
        d.ellipse([86, 116, 170, 134], fill=(214, 108, 42, 255))
        for sx in (106, 128, 150):
            cy = 96 - ((steam_y + sx) % 36)
            d.ellipse([sx - 8, cy - 8, sx + 8, cy + 8], fill=(224, 218, 206, 180))

    def room_training(d, f):
        tilt = (-12, 14, -6, 8)[f]
        # Combat training dummy & crossed sparks
        d.rectangle([118, 78, 138, 210], fill=(116, 78, 46, 255), outline=(26, 18, 12, 255), width=4)
        d.rectangle([68 + tilt, 106, 188 + tilt, 126], fill=(138, 92, 54, 255), outline=(26, 18, 12, 255), width=4)
        d.ellipse([104 + tilt // 2, 52, 152 + tilt // 2, 100], fill=(176, 134, 88, 255), outline=(36, 24, 16, 255), width=4)
        if f in (1, 3):
            d.line([(162, 74), (204, 48)], fill=(255, 212, 92, 255), width=6)
            d.line([(170, 96), (212, 92)], fill=(242, 115, 36, 255), width=6)

    def room_archive(d, f):
        bob = (0, -8, 0, 6)[f]
        # Lectern + floating glowing arcane tome
        d.polygon([(88, 212), (104, 136), (152, 136), (168, 212)], fill=(76, 56, 44, 255), outline=(22, 16, 14, 255))
        d.polygon([(64, 96 + bob), (126, 84 + bob), (126, 132 + bob), (64, 144 + bob)], fill=(232, 222, 198, 255), outline=(42, 58, 112, 255))
        d.polygon([(130, 84 + bob), (192, 96 + bob), (192, 144 + bob), (130, 132 + bob)], fill=(212, 202, 178, 255), outline=(42, 58, 112, 255))
        rx = 128 + (-36, 36, 0, -24)[f]
        d.ellipse([rx - 10, 50, rx + 10, 70], fill=(96, 178, 255, 245))

    def room_forge(d, f):
        glow = (0, 28, 48, 20)[f]
        # Glowing furnace mouth + heavy iron anvil
        d.polygon([(52, 204), (66, 58), (190, 58), (204, 204)], fill=(54, 58, 68, 255), outline=(18, 20, 26, 255))
        d.chord([86, 84, 170, 178], 180, 360, fill=(242, 98 + glow, 26, 255), outline=(22, 14, 12, 255), width=4)
        # Anvil silhouette
        d.polygon([(74, 152), (186, 152), (166, 176), (176, 210), (84, 210), (96, 176)], fill=(34, 36, 44, 255), outline=(168, 174, 188, 255))
        if f in (1, 2):
            d.ellipse([108, 64, 120, 76], fill=(255, 218, 96, 255))
            d.ellipse([142, 52, 154, 64], fill=(255, 162, 56, 255))

    def room_infirmary(d, f):
        lvl = f * 8
        # Alchemical alembic & pulsing emerald sigil cross
        d.ellipse([62, 118, 146, 204], fill=(42, 128, 96, 255), outline=(168, 214, 198, 255), width=5)
        d.rectangle([94, 72, 114, 124], fill=(142, 188, 176, 220), outline=(214, 236, 228, 255), width=3)
        d.ellipse([72, 148 - lvl // 2, 136, 194], fill=(88, 228, 136, 240))
        # Restorative cross
        c_col = (132, 255, 164, 255) if f % 2 == 0 else (76, 212, 116, 255)
        d.rectangle([170, 76, 188, 136], fill=c_col)
        d.rectangle([148, 98, 210, 116], fill=c_col)

    def room_guard_post(d, f):
        beam = (0, 1, 2, 1)[f]
        # Crenellated stone turret + burning watch brazier
        d.rectangle([62, 108, 194, 210], fill=(74, 78, 90, 255), outline=(20, 22, 28, 255), width=5)
        for bx in (56, 108, 160):
            d.rectangle([bx, 82, bx + 40, 110], fill=(92, 96, 110, 255), outline=(20, 22, 28, 255), width=4)
        # Burning sentinel beacon
        d.polygon([(108, 82), (128, 42 - beam * 6), (148, 82)], fill=(255, 162, 46, 255))
        d.polygon([(118, 82), (128, 56 - beam * 4), (138, 82)], fill=(255, 232, 132, 255))

    def room_ritual(d, f):
        rot = f * (math.pi / 6.0)
        # Obsidian summoning ring + rotating arcane crimson star
        d.ellipse([44, 62, 212, 214], fill=(28, 16, 34, 255), outline=(176, 42, 76, 255), width=6)
        d.ellipse([66, 84, 190, 192], outline=(232, 86, 128, 255), width=4)
        pts = []
        for k in range(5):
            a = rot + k * (4.0 * math.pi / 5.0)
            pts.append((128 + math.cos(a) * 56, 138 + math.sin(a) * 50))
        d.polygon(pts, outline=(255, 132, 168, 255), width=4)

    def room_gatehouse(d, f):
        lift = (0, -14, -26, -14)[f]
        # Heavy arch + animated iron portcullis gate
        d.polygon([(44, 212), (44, 84), (86, 44), (170, 44), (212, 84), (212, 212)], fill=(66, 70, 82, 255), outline=(20, 22, 28, 255))
        d.polygon([(76, 212), (76, 98), (104, 72), (152, 72), (180, 98), (180, 212)], fill=(14, 15, 20, 255))
        for gx in (92, 116, 140, 164):
            d.rectangle([gx - 4, 82 + lift, gx + 4, 196 + lift], fill=(138, 144, 158, 255))
        d.rectangle([76, 120 + lift, 180, 130 + lift], fill=(156, 162, 176, 255))

    def room_portal(d, f):
        swirl = f * 10
        # Twin carved basalt obelisks + swirling crimson-violet gateway vortex
        d.polygon([(44, 210), (54, 60), (86, 60), (92, 210)], fill=(54, 58, 70, 255), outline=(18, 20, 26, 255))
        d.polygon([(164, 210), (170, 60), (202, 60), (212, 210)], fill=(54, 58, 70, 255), outline=(18, 20, 26, 255))
        d.ellipse([86, 66, 170, 196], fill=(124, 28, 92, 255), outline=(242, 108, 162, 255), width=5)
        d.ellipse([102 + (swirl % 12) - 6, 92, 154, 172], fill=(224, 76, 146, 255))
        d.ellipse([116, 114, 140, 150], fill=(255, 204, 232, 255))

    def room_prison(d, f):
        sway = (0, 8, 0, -8)[f]
        # Iron cell bars + swaying dangling chains + eerie pale flicker
        d.rectangle([50, 56, 206, 206], fill=(22, 26, 28, 255), outline=(74, 78, 88, 255), width=6)
        for bx in (78, 110, 146, 178):
            d.rectangle([bx - 5, 58, bx + 5, 204], fill=(98, 104, 118, 255), outline=(20, 22, 28, 255), width=3)
        d.line([(128, 60), (128 + sway, 146)], fill=(176, 182, 196, 255), width=5)
        d.ellipse([118 + sway, 144, 138 + sway, 164], outline=(196, 204, 218, 255), width=4)
        if f in (0, 2):
            d.ellipse([118, 174, 138, 194], fill=(104, 216, 132, 180))

    unit_sheets = {
        "ICO_ANIM_Unit_Delver.png": unit_delver,
        "ICO_ANIM_Unit_Brute.png": unit_brute,
        "ICO_ANIM_Unit_VeinStalker.png": unit_stalker,
        "ICO_ANIM_Unit_GlyphScribe.png": unit_scribe,
        "ICO_ANIM_Unit_CinderArbalest.png": unit_arbalest,
        "ICO_ANIM_Unit_AshMarshal.png": unit_marshal,
    }
    room_sheets = {
        "ICO_ANIM_Room_DungeonHeart.png": room_heart,
        "ICO_ANIM_Room_Treasury.png": room_treasury,
        "ICO_ANIM_Room_Stockpile.png": room_stockpile,
        "ICO_ANIM_Room_Lair.png": room_lair,
        "ICO_ANIM_Room_AnimalPen.png": room_animal_pen,
        "ICO_ANIM_Room_FeedHall.png": room_feed_hall,
        "ICO_ANIM_Room_TrainingChamber.png": room_training,
        "ICO_ANIM_Room_Archive.png": room_archive,
        "ICO_ANIM_Room_Forge.png": room_forge,
        "ICO_ANIM_Room_Infirmary.png": room_infirmary,
        "ICO_ANIM_Room_GuardPost.png": room_guard_post,
        "ICO_ANIM_Room_RitualChamber.png": room_ritual,
        "ICO_ANIM_Room_Gatehouse.png": room_gatehouse,
        "ICO_ANIM_Room_RecruitmentPortal.png": room_portal,
        "ICO_ANIM_Room_Prison.png": room_prison,
    }

    for fname, fn in unit_sheets.items():
        _make_sprite_sheet(fname, fn)
    for fname, fn in room_sheets.items():
        _make_sprite_sheet(fname, fn)


def sync_design_assets():
    print("[Assets] Syncing web-ready UI PNGs into docs/design/assets/...")
    os.makedirs(DESIGN_ASSETS_DIR, exist_ok=True)
    copied = 0
    for src_dir in (UI_CHROME_DIR, UI_ICONS_DIR, UI_ANIM_DIR):
        for fname in os.listdir(src_dir):
            if fname.lower().endswith(".png"):
                shutil.copy2(os.path.join(src_dir, fname), os.path.join(DESIGN_ASSETS_DIR, fname))
                copied += 1
    print(f"[Assets] Synced {copied} PNGs to {DESIGN_ASSETS_DIR}")


# ==============================================================================
# PART 2: BLENDER 5.3.1 SCULPTED GOTHIC MESHES (--meshes-only)
# ==============================================================================


def _blender_clear_scene(bpy):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 1.0


def _blender_box_uv_and_smooth(bpy, obj, uv_scale=0.5):
    """Deterministic triplanar box UV projection in Blender without interactive view3d context."""
    mesh = obj.data
    uv_obj = mesh.uv_layers.active
    if uv_obj is None:
        uv_obj = mesh.uv_layers[0] if len(mesh.uv_layers) > 0 else mesh.uv_layers.new(name="UVMap")
        mesh.uv_layers.active = uv_obj
    uv_layer = uv_obj.data

    for poly in mesh.polygons:
        n = poly.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for loop_idx in poly.loop_indices:
            v = mesh.vertices[mesh.loops[loop_idx].vertex_index].co
            if az >= ax and az >= ay:
                uv = (v.x * uv_scale + 0.5, v.y * uv_scale + 0.5)
            elif ax >= ay:
                uv = (v.y * uv_scale + 0.5, v.z * uv_scale)
            else:
                uv = (v.x * uv_scale + 0.5, v.z * uv_scale)
            uv_layer[loop_idx].uv = uv


def _blender_export_glb(bpy, objs, out_path):
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    joined = bpy.context.active_object
    _blender_box_uv_and_smooth(bpy, joined, uv_scale=0.5)
    bpy.ops.export_scene.gltf(
        filepath=out_path,
        use_selection=True,
        export_format="GLB",
        export_yup=True,
        export_materials="EXPORT",
        export_normals=True,
        export_texcoords=True,
    )
    print(f"[Meshes] Exported {out_path} ({os.path.getsize(out_path)} bytes)")


def _make_blender_pbr_mat(bpy, name, base_rgba, metallic=0.1, roughness=0.65, emissive_rgba=None, emissive_strength=0.0):
    mat = bpy.data.materials.new(name=name)
    if mat.node_tree is None:
        mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = base_rgba
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emissive_rgba is not None and "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = emissive_rgba
            bsdf.inputs["Emission Strength"].default_value = emissive_strength
    return mat


def _build_wall_variant(bpy, variant_name, seed, out_path):
    """Build 2.0m x 2.0m x 2.20m craggy basalt wall (X/Y in [-1, 1], Z in [0, 2.20])."""
    import bmesh

    _blender_clear_scene(bpy)
    rng = random.Random(seed)
    mat = _make_blender_pbr_mat(bpy, f"M_{variant_name}", (0.08, 0.085, 0.10, 1.0), metallic=0.05, roughness=0.78)

    bm = bmesh.new()
    # Base 2.0 x 2.0 x 2.20 m block centered at X=0, Y=0, Z in [0.0, 2.20]
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=(2.0, 2.0, 2.20), verts=bm.verts)
    bmesh.ops.translate(bm, vec=(0.0, 0.0, 1.10), verts=bm.verts)
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=4, use_grid_fill=True)

    for v in bm.verts:
        # Keep bottom footprint flush at [-1, 1] and Z >= 0, sculpt upper bevels & organic rock strata
        z_norm = v.co.z / 2.20
        on_top_rim = z_norm > 0.86
        strata = math.sin(v.co.z * 5.2 + seed) * 0.035 + math.cos((v.co.x + v.co.y) * 3.1 + seed) * 0.025
        jitter = (rng.random() - 0.5) * 0.03
        radial = math.sqrt(v.co.x * v.co.x + v.co.y * v.co.y)
        if radial > 0.15 and z_norm > 0.08:
            # Slight inward chamfer at top crown for readable silhouette seams
            taper = 0.08 if on_top_rim else 0.0
            scale_xy = max(0.84, 1.0 - taper + (strata + jitter) * (0.45 if on_top_rim else 0.75))
            v.co.x = max(-1.0, min(1.0, v.co.x * scale_xy))
            v.co.y = max(-1.0, min(1.0, v.co.y * scale_xy))
        if z_norm > 0.94:
            v.co.z = min(2.20, max(2.05, v.co.z + strata * 0.7 + jitter * 0.5))

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(variant_name)
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(variant_name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    obj.data.materials.append(mat)

    # Add 2 deterministic craggy basalt outcrop fins on upper crown
    objs = [obj]
    for i in range(2):
        bpy.ops.mesh.primitive_cube_add(size=1.0)
        outcrop = bpy.context.active_object
        outcrop.name = f"{variant_name}_Outcrop_{i}"
        ang = rng.uniform(0.0, math.pi * 2.0)
        dist = rng.uniform(0.25, 0.55)
        outcrop.location = (math.cos(ang) * dist, math.sin(ang) * dist, rng.uniform(1.85, 2.06))
        outcrop.rotation_euler = (rng.uniform(-0.25, 0.25), rng.uniform(-0.25, 0.25), ang)
        outcrop.scale = (rng.uniform(0.45, 0.75), rng.uniform(0.35, 0.65), rng.uniform(0.22, 0.36))
        bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
        outcrop.data.materials.append(mat)
        objs.append(outcrop)

    _blender_export_glb(bpy, objs, out_path)


def _build_wall_fortified(bpy, out_path):
    """Build 2.0m x 2.0m x 2.20m dressed gothic bastion wall with pilasters & iron bands."""
    _blender_clear_scene(bpy)
    stone_mat = _make_blender_pbr_mat(bpy, "M_Fortified_Stone", (0.14, 0.145, 0.165, 1.0), metallic=0.08, roughness=0.62)
    iron_mat = _make_blender_pbr_mat(bpy, "M_Fortified_Iron", (0.09, 0.095, 0.11, 1.0), metallic=0.85, roughness=0.35)

    objs = []
    # Main battered core [1.92 x 1.92 x 2.04]
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, 1.05))
    core = bpy.context.active_object
    core.scale = (1.92, 1.92, 2.04)
    bpy.ops.object.transform_apply(scale=True)
    core.data.materials.append(stone_mat)
    objs.append(core)

    # Flush lower plinth [2.0 x 2.0 x 0.28]
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, 0.14))
    plinth = bpy.context.active_object
    plinth.scale = (2.00, 2.00, 0.28)
    bpy.ops.object.transform_apply(scale=True)
    plinth.data.materials.append(stone_mat)
    objs.append(plinth)

    # Upper chamfered cornice cap [1.98 x 1.98 x 0.16] reaching Z = 2.20
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, 2.12))
    cap = bpy.context.active_object
    cap.scale = (1.98, 1.98, 0.16)
    bpy.ops.object.transform_apply(scale=True)
    cap.data.materials.append(stone_mat)
    objs.append(cap)

    # Corner gothic pilasters (4)
    for sx in (-0.86, 0.86):
        for sy in (-0.86, 0.86):
            bpy.ops.mesh.primitive_cube_add(size=1.0, location=(sx, sy, 1.10))
            pil = bpy.context.active_object
            pil.scale = (0.28, 0.28, 2.18)
            bpy.ops.object.transform_apply(scale=True)
            pil.data.materials.append(stone_mat)
            objs.append(pil)

    # Two horizontal wrought-iron reinforcing bands with rivet studs
    for bz in (0.72, 1.54):
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, bz))
        band = bpy.context.active_object
        band.scale = (1.98, 1.98, 0.11)
        bpy.ops.object.transform_apply(scale=True)
        band.data.materials.append(iron_mat)
        objs.append(band)

    _blender_export_glb(bpy, objs, out_path)


def _build_sculpted_heart(bpy, out_path):
    """Sculpt an organic/crystalline dark-gothic Dungeon Heart (~1.4m tall, Z in [0, 1.4])."""
    import bmesh

    _blender_clear_scene(bpy)
    flesh_mat = _make_blender_pbr_mat(
        bpy, "M_Heart_Veined", (0.24, 0.03, 0.035, 1.0),
        metallic=0.12, roughness=0.30,
        emissive_rgba=(0.95, 0.14, 0.04, 1.0), emissive_strength=2.2,
    )
    collar_mat = _make_blender_pbr_mat(bpy, "M_Heart_Collar", (0.04, 0.042, 0.055, 1.0), metallic=0.82, roughness=0.36)

    objs = []
    # Main sculpted multi-chambered myocardium core
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=4, radius=0.48)
    for v in bm.verts:
        p = v.co
        # Elongate into tapered cardiac apex at bottom, dual chambers at top
        z_norm = (p.z + 0.48) / 0.96  # 0..1
        taper = 0.42 + 0.72 * math.sin(z_norm * math.pi * 0.72)
        rib = 1.0 + 0.085 * math.sin(math.atan2(p.y, p.x) * 6.0 + p.z * 8.0)
        # Dual upper auricle cleft along X
        lobe_lift = 0.14 * (abs(p.x) / 0.48) * max(0.0, z_norm - 0.55)
        v.co.x = p.x * taper * rib * 1.12
        v.co.y = p.y * taper * rib * 0.86
        v.co.z = 0.18 + z_norm * 1.12 + lobe_lift
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    core_mesh = bpy.data.meshes.new("ENV_HEART_Core")
    bm.to_mesh(core_mesh)
    bm.free()

    core_obj = bpy.data.objects.new("ENV_HEART_Core", core_mesh)
    bpy.context.scene.collection.objects.link(core_obj)
    core_obj.data.materials.append(flesh_mat)
    objs.append(core_obj)

    # Spiral arterial vein ribs hugging the myocardium
    for k in range(4):
        ang0 = k * (math.pi * 0.5)
        curve_data = bpy.data.curves.new(f"HeartVein_{k}", type="CURVE")
        curve_data.dimensions = "3D"
        curve_data.bevel_depth = 0.032
        curve_data.bevel_resolution = 3
        spline = curve_data.splines.new("POLY")
        steps = 12
        spline.points.add(steps - 1)
        for s in range(steps):
            t = s / (steps - 1)
            a = ang0 + t * 1.4
            r = 0.24 + 0.26 * math.sin(t * math.pi * 0.78)
            spline.points[s].co = (math.cos(a) * r * 1.05, math.sin(a) * r * 0.85, 0.20 + t * 1.05, 1.0)
        vein_obj = bpy.data.objects.new(f"HeartVein_{k}", curve_data)
        bpy.context.scene.collection.objects.link(vein_obj)
        bpy.ops.object.select_all(action="DESELECT")
        vein_obj.select_set(True)
        bpy.context.view_layer.objects.active = vein_obj
        bpy.ops.object.convert(target="MESH")
        vein_obj.data.materials.append(flesh_mat)
        objs.append(vein_obj)

    # Forged obsidian lathed vascular collar ring & 6 gothic claw prongs around base
    collar_bm = bmesh.new()
    collar_prof = [
        (0.38, 0.04), (0.50, 0.06), (0.54, 0.12), (0.50, 0.18), (0.40, 0.20), (0.36, 0.12),
    ]
    gak.add_lathed_profile(collar_bm, (0.0, 0.0, 0.0), collar_prof, segs=24, mat_idx=0, smooth=True)
    gak.apply_shading_and_uvs(collar_bm, uv_scale=1.0, smooth_angle_deg=42.0)
    collar_mesh = bpy.data.meshes.new("HeartCollar_Lathed")
    collar_bm.to_mesh(collar_mesh)
    collar_bm.free()
    collar = bpy.data.objects.new("HeartCollar_Lathed", collar_mesh)
    bpy.context.scene.collection.objects.link(collar)
    collar.data.materials.append(collar_mat)
    objs.append(collar)

    for k in range(6):
        a = k * (math.pi / 3.0)
        bpy.ops.mesh.primitive_cone_add(vertices=6, radius1=0.08, radius2=0.015, depth=0.44, location=(math.cos(a) * 0.45, math.sin(a) * 0.45, 0.24))
        claw = bpy.context.active_object
        claw.rotation_euler = (-math.sin(a) * 0.35, math.cos(a) * 0.35, a)
        bpy.ops.object.transform_apply(rotation=True)
        claw.data.materials.append(collar_mat)
        objs.append(claw)

    _blender_export_glb(bpy, objs, out_path)


def _build_heart_shrine_dais(bpy, out_path):
    """Build stepped gothic octagonal Dungeon Heart shrine dais (~4.5m diameter).

    UE5 placement: HeartWorld + (0, 0, 0), scale 1.0, NoCollision, CastShadow=false.
    Clearance & geometry invariants (1.0 BU = 100 cm):
      - Inner cutout r >= 1.18 m (118 cm >= 115 cm) clearing PlinthActor (corner r=109.6 cm).
      - Outer tiers max Z <= 0.315 m (31.5 cm <= 32.0 cm) below PlinthActor top (36 cm).
      - Outer octagonal skirt extends down to Z = -0.01 m (-1.0 cm) into Z = 0.0 cm floor slab.
      - 4 diagonal concave blood troughs (45/135/225/315 deg) + 4 cardinal under-arch sluices
        (0/90/180/270 deg) stepping channel exit lips cleanly to Z = +0.005 m (+0.5 cm) at r = 2.20 m.
      - 4 raised cardinal stone piers centered at r = 1.90 m (+/-190 cm X/Y) with flat Z = +0.28 m
        (+28 cm) decks seating ENV_BASALT_PILLAR_01 and PROP_GATE_COLOSSUS_BRAZIER_01 flush with
        zero blood-trough clipping.
      - 2 material slots: Slot 0 = M_Wall_Fortified (stone), Slot 1 = M_BloodChannel_Flow (blood).
    """
    import bmesh
    from mathutils import Matrix, Vector

    _blender_clear_scene(bpy)
    stone_mat = _make_blender_pbr_mat(
        bpy, "M_Wall_Fortified", (0.14, 0.145, 0.165, 1.0), metallic=0.14, roughness=0.62
    )
    blood_mat = _make_blender_pbr_mat(
        bpy,
        "M_BloodChannel_Flow",
        (0.26, 0.02, 0.025, 1.0),
        metallic=0.05,
        roughness=0.08,
        emissive_rgba=(0.88, 0.10, 0.04, 1.0),
        emissive_strength=1.8,
    )

    bm = bmesh.new()

    def add_oriented_box(cx, cy, z0, z1, len_r, wid_t, angle_rad, mat_idx):
        """Add an axis-aligned box rotated around Z by angle_rad at radial center (cx, cy)."""
        hx = len_r * 0.5
        hy = wid_t * 0.5
        ca = math.cos(angle_rad)
        sa = math.sin(angle_rad)
        pts_local = [
            (-hx, -hy, z0), (hx, -hy, z0), (hx, hy, z0), (-hx, hy, z0),
            (-hx, -hy, z1), (hx, -hy, z1), (hx, hy, z1), (-hx, hy, z1),
        ]
        verts = []
        for lx, ly, lz in pts_local:
            wx = cx + lx * ca - ly * sa
            wy = cy + lx * sa + ly * ca
            verts.append(bm.verts.new((wx, wy, lz)))
        faces_idx = [
            (0, 3, 2, 1),
            (4, 5, 6, 7),
            (0, 1, 5, 4),
            (1, 2, 6, 5),
            (2, 3, 7, 6),
            (3, 0, 4, 7),
        ]
        for f_idx in faces_idx:
            f = bm.faces.new([verts[i] for i in f_idx])
            f.material_index = mat_idx

    def add_polar_sector_prism(r_in, r_out, a0, a1, z_bot, z_top, sub_ang, mat_idx):
        """Add a radial annulus sector prism from r_in..r_out, a0..a1, z_bot..z_top."""
        step = (a1 - a0) / sub_ang
        bot_in, bot_out, top_in, top_out = [], [], [], []
        for i in range(sub_ang + 1):
            a = a0 + i * step
            ca, sa = math.cos(a), math.sin(a)
            bot_in.append(bm.verts.new((r_in * ca, r_in * sa, z_bot)))
            bot_out.append(bm.verts.new((r_out * ca, r_out * sa, z_bot)))
            top_in.append(bm.verts.new((r_in * ca, r_in * sa, z_top)))
            top_out.append(bm.verts.new((r_out * ca, r_out * sa, z_top)))

        def mk(vs):
            f = bm.faces.new(vs)
            f.material_index = mat_idx

        for i in range(sub_ang):
            mk([bot_in[i], bot_out[i], bot_out[i + 1], bot_in[i + 1]])
            mk([top_in[i], top_in[i + 1], top_out[i + 1], top_out[i]])
            mk([bot_in[i], bot_in[i + 1], top_in[i + 1], top_in[i]])
            mk([bot_out[i], top_out[i], top_out[i + 1], bot_out[i + 1]])
        # End caps
        mk([bot_in[0], top_in[0], top_out[0], bot_out[0]])
        mk([bot_in[-1], bot_out[-1], top_out[-1], top_in[-1]])

    def add_concave_channel(angle_rad, profile_rz, half_w_in, half_w_out, mat_idx):
        """Build a closed concave U-shaped blood trough along angle_rad."""
        # Cross-section U profile (5 points across width, concave dip in center)
        u_offsets = [-1.0, -0.62, 0.0, 0.62, 1.0]
        z_curve = [0.022, 0.004, 0.0, 0.004, 0.022]
        ca, sa = math.cos(angle_rad), math.sin(angle_rad)
        n_r = len(profile_rz)
        top_rings = []
        bot_rings = []
        for idx, (r, z_base) in enumerate(profile_rz):
            t = idx / max(1, n_r - 1)
            hw = _lerp(half_w_in, half_w_out, t)
            z_lip = z_base - 0.012
            t_row = []
            b_row = []
            for u, dz in zip(u_offsets, z_curve):
                lat = u * hw
                wx = r * ca - lat * sa
                wy = r * sa + lat * ca
                t_row.append(bm.verts.new((wx, wy, z_base + dz)))
                b_row.append(bm.verts.new((wx, wy, max(-0.008, z_lip))))
            top_rings.append(t_row)
            bot_rings.append(b_row)

        def mk(vs):
            f = bm.faces.new(vs)
            f.material_index = mat_idx

        for i in range(n_r - 1):
            for j in range(len(u_offsets) - 1):
                mk([top_rings[i][j], top_rings[i + 1][j], top_rings[i + 1][j + 1], top_rings[i][j + 1]])
                mk([bot_rings[i][j], bot_rings[i][j + 1], bot_rings[i + 1][j + 1], bot_rings[i + 1][j]])
            # Side walls of channel slab
            mk([bot_rings[i][0], top_rings[i][0], top_rings[i + 1][0], bot_rings[i + 1][0]])
            mk([bot_rings[i][-1], bot_rings[i + 1][-1], top_rings[i + 1][-1], top_rings[i][-1]])

        # Start and end caps
        for j in range(len(u_offsets) - 1):
            mk([bot_rings[0][j], top_rings[0][j], top_rings[0][j + 1], bot_rings[0][j + 1]])
            mk([bot_rings[-1][j], bot_rings[-1][j + 1], top_rings[-1][j + 1], top_rings[-1][j]])

    # 1. Continuous inner foundation & blood moat base (r = 1.18..1.48 m, Z = -0.01..0.215 m)
    #    16-gon ring guarantees minimum radial distance >= 1.18 * cos(pi/16) = 1.157 m > 1.15 m everywhere!
    add_polar_sector_prism(1.19, 1.48, 0.0, math.tau, -0.01, 0.215, sub_ang=32, mat_idx=0)
    # Inner concave blood moat ring (Slot 1) sitting cleanly on top of inner base (Z = 0.215..0.238 m)
    add_polar_sector_prism(1.20, 1.35, 0.0, math.tau, 0.212, 0.235, sub_ang=32, mat_idx=1)
    # Inner gothic bezel rim (r = 1.18..1.21 m, Z = -0.01..0.25 m) framing PlinthActor cleanly
    add_polar_sector_prism(1.18, 1.21, 0.0, math.tau, -0.01, 0.25, sub_ang=32, mat_idx=0)

    # 2. 8 stepped gothic wedge terraces between the 8 channel rays (k * 45 deg, gap +/- 0.145 rad at inner, narrowing angularly outward)
    for k in range(8):
        a_mid = (k + 0.5) * (math.pi * 0.25)
        # Leave +/- 8.5 deg at r=1.44..2.22 so the 8 radial channels have clean 0.26..0.34 m stone corridors
        a_start = k * (math.pi * 0.25) + 0.105
        a_end = (k + 1) * (math.pi * 0.25) - 0.105

        # Full-depth outer octagonal skirt apron (-0.01..0.06 m)
        add_polar_sector_prism(1.44, 2.24, a_start, a_end, -0.01, 0.075, sub_ang=3, mat_idx=0)
        # Tier 3 (r = 1.44..2.02, Z = 0.07..0.16)
        add_polar_sector_prism(1.44, 2.02, a_start, a_end, 0.065, 0.165, sub_ang=3, mat_idx=0)
        # Tier 2 (r = 1.44..1.74, Z = 0.16..0.24)
        add_polar_sector_prism(1.44, 1.74, a_start, a_end, 0.160, 0.245, sub_ang=3, mat_idx=0)
        # Inner parapet wall segment (r = 1.35..1.48, Z = 0.21..0.305) between channel portals
        add_polar_sector_prism(1.35, 1.48, a_start + 0.01, a_end - 0.01, 0.210, 0.305, sub_ang=2, mat_idx=0)

        # Decorative gothic buttress rib & finial cap centered on each wedge
        add_oriented_box(1.62 * math.cos(a_mid), 1.62 * math.sin(a_mid), 0.16, 0.295, 0.38, 0.12, a_mid, mat_idx=0)
        add_oriented_box(1.94 * math.cos(a_mid), 1.94 * math.sin(a_mid), 0.06, 0.195, 0.32, 0.11, a_mid, mat_idx=0)
        add_oriented_box(1.42 * math.cos(a_mid), 1.42 * math.sin(a_mid), 0.28, 0.315, 0.14, 0.14, a_mid, mat_idx=0)

    # 3. 4 Diagonal Blood Troughs (45, 135, 225, 315 deg): open-top stepped cascades + flanking curbs
    diag_profile = [
        (1.28, 0.222),
        (1.46, 0.205),
        (1.62, 0.145),
        (1.80, 0.085),
        (1.98, 0.032),
        (2.12, 0.005),
        (2.20, 0.005),
    ]
    for k in range(4):
        ang = (k * 2 + 1) * (math.pi * 0.25)  # 45, 135, 225, 315 deg
        ca, sa = math.cos(ang), math.sin(ang)

        # Solid stone bed underneath the trough down to Z = -0.01 m
        add_oriented_box(1.74 * ca, 1.74 * sa, -0.01, 0.004, 0.94, 0.44, ang, mat_idx=0)
        add_oriented_box(1.56 * ca, 1.56 * sa, 0.00, 0.075, 0.42, 0.36, ang, mat_idx=0)
        add_oriented_box(1.44 * ca, 1.44 * sa, 0.07, 0.155, 0.24, 0.34, ang, mat_idx=0)

        # Concave blood trough (Slot 1) exiting at r = 2.20 m, Z = +0.005 m
        add_concave_channel(ang, diag_profile, half_w_in=0.115, half_w_out=0.145, mat_idx=1)

        # Flanking carved stone curb rails & stepped posts (Slot 0)
        for side in (-1.0, 1.0):
            lat = side * 0.185
            for r_c, len_c, z1 in ((1.46, 0.26, 0.295), (1.74, 0.32, 0.205), (2.03, 0.30, 0.110)):
                wx = r_c * ca - lat * sa
                wy = r_c * sa + lat * ca
                add_oriented_box(wx, wy, -0.01, z1, len_c, 0.095, ang, mat_idx=0)
            # Lathed gothic terminal bollard beside exit lip (Z <= 0.14 m)
            wx_b = 2.16 * ca - (side * 0.20) * sa
            wy_b = 2.16 * sa + (side * 0.20) * ca
            bollard_prof = [(0.065, -0.01), (0.065, 0.03), (0.048, 0.09), (0.056, 0.115), (0.0, 0.14)]
            gak.add_lathed_profile(bm, (wx_b, wy_b, 0.0), bollard_prof, segs=8, mat_idx=0, smooth=False)

    # 4. 4 Cardinal Under-Arch Sluices & Raised Stone Piers (0, 90, 180, 270 deg)
    card_profile = [
        (1.28, 0.222),
        (1.42, 0.175),
        (1.52, 0.060),
        (1.60, 0.005),
        (2.20, 0.005),
    ]
    for k in range(4):
        ang = k * (math.pi * 0.5)  # 0, 90, 180, 270 deg
        ca, sa = math.cos(ang), math.sin(ang)

        # Stone floor apron under sluice (r = 1.44..2.22, Z = -0.01..0.004 m)
        add_oriented_box(1.83 * ca, 1.83 * sa, -0.01, 0.004, 0.80, 0.78, ang, mat_idx=0)

        # Concave blood sluice channel (Slot 1) descending under the cardinal pier to exit at r = 2.20 m, Z = +0.005 m
        add_concave_channel(ang, card_profile, half_w_in=0.110, half_w_out=0.130, mat_idx=1)

        # Raised Cardinal Stone Pier centered at r = 1.90 m (+/-190 cm X/Y)
        # Left & Right abutment walls framing the central 0.26 m sluice tunnel (arch clearance Z = 0.005..0.165 m)
        for side in (-1.0, 1.0):
            lat = side * 0.255  # inner face at +/- 0.140 m, outer face at +/- 0.370 m
            wx = 1.90 * ca - lat * sa
            wy = 1.90 * sa + lat * ca
            add_oriented_box(wx, wy, -0.01, 0.28, 0.66, 0.23, ang, mat_idx=0)

        # Arch spandrel lintel bridging over the sluice (Z = 0.165..0.280 m) -> flat deck at Z = +0.28 m (+28 cm)
        add_oriented_box(1.90 * ca, 1.90 * sa, 0.165, 0.28, 0.66, 0.74, ang, mat_idx=0)

        # Subtle gothic arch shoulders inside tunnel opening (staying outside +/-0.11 m blood width)
        for side in (-1.0, 1.0):
            lat = side * 0.145
            wx = 1.90 * ca - lat * sa
            wy = 1.90 * sa + lat * ca
            add_oriented_box(wx, wy, 0.125, 0.170, 0.64, 0.055, ang, mat_idx=0)

        # Subtle corner trim blocks on pier outer edges (keeping center 0.56 x 0.62 m clear & flat at Z = 0.28 m)
        for sr in (-0.30, 0.30):
            for sl in (-0.33, 0.33):
                rc = 1.90 + sr
                wx = rc * ca - sl * sa
                wy = rc * sa + sl * ca
                add_oriented_box(wx, wy, 0.275, 0.305, 0.08, 0.08, ang, mat_idx=0)

    gak.apply_shading_and_uvs(bm, uv_scale=0.5, smooth_angle_deg=35.0)
    dais_mesh = bpy.data.meshes.new("ENV_HEART_SHRINE_DAIS")
    bm.to_mesh(dais_mesh)
    bm.free()

    dais_obj = bpy.data.objects.new("ENV_HEART_SHRINE_DAIS", dais_mesh)
    bpy.context.scene.collection.objects.link(dais_obj)
    dais_obj.data.materials.append(stone_mat)  # Slot 0 -> M_Wall_Fortified
    dais_obj.data.materials.append(blood_mat)  # Slot 1 -> M_BloodChannel_Flow

    # Geometry & clearance validation right inside Blender
    xs = [v.co.x for v in dais_mesh.vertices]
    ys = [v.co.y for v in dais_mesh.vertices]
    zs = [v.co.z for v in dais_mesh.vertices]
    min_r = min(math.hypot(v.co.x, v.co.y) for v in dais_mesh.vertices)
    max_r = max(math.hypot(v.co.x, v.co.y) for v in dais_mesh.vertices)
    min_z, max_z = min(zs), max(zs)
    print(
        f"[Meshes] ENV_HEART_SHRINE_DAIS stats: verts={len(dais_mesh.vertices)}, "
        f"polys={len(dais_mesh.polygons)}, min_r={min_r*100:.1f}cm, max_r={max_r*100:.1f}cm, "
        f"Z=[{min_z*100:.2f}, {max_z*100:.2f}]cm, slots={[m.name for m in dais_obj.data.materials]}"
    )
    if min_r < 1.15:
        raise RuntimeError(f"ENV_HEART_SHRINE_DAIS inner cutout {min_r*100:.1f}cm < 115cm!")
    if max_z > 0.3201:
        raise RuntimeError(f"ENV_HEART_SHRINE_DAIS max Z {max_z*100:.2f}cm > 32.0cm!")
    if min_z > -0.008:
        raise RuntimeError(f"ENV_HEART_SHRINE_DAIS skirt min Z {min_z*100:.2f}cm does not embed to -1.0cm!")
    if len(dais_obj.data.materials) != 2:
        raise RuntimeError(f"ENV_HEART_SHRINE_DAIS expected 2 material slots, got {len(dais_obj.data.materials)}")

    _blender_export_glb(bpy, [dais_obj], out_path)


def run_blender_meshes():
    import bpy
    tools_dir = os.path.dirname(os.path.abspath(__file__))
    if tools_dir not in sys.path:
        sys.path.insert(0, tools_dir)
    global gak
    import gothic_arch_kit as gak

    os.makedirs(MESH_DIR, exist_ok=True)
    _build_wall_variant(bpy, "ENV_WALL_DIRT_VAR_A", seed=1001, out_path=os.path.join(MESH_DIR, "ENV_WALL_DIRT_VAR_A.glb"))
    _build_wall_variant(bpy, "ENV_WALL_DIRT_VAR_B", seed=2002, out_path=os.path.join(MESH_DIR, "ENV_WALL_DIRT_VAR_B.glb"))
    _build_wall_fortified(bpy, os.path.join(MESH_DIR, "ENV_WALL_FORTIFIED.glb"))
    _build_sculpted_heart(bpy, os.path.join(MESH_DIR, "ENV_HEART_SCULPTED.glb"))
    _build_heart_shrine_dais(bpy, os.path.join(MESH_DIR, "ENV_HEART_SHRINE_DAIS.glb"))
    print("[Meshes] All 5 gothic .glb meshes sculpted and exported.")


# ==============================================================================
# ENTRYPOINT
# ==============================================================================


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else sys.argv[1:]
    p = argparse.ArgumentParser(description="Generate Devil Approaches gothic PBR, UI, and 3D assets.")
    p.add_argument("--pil-only", action="store_true", help="Only run PIL asset generation & docs/design/assets sync.")
    p.add_argument("--meshes-only", action="store_true", help="Run Blender mesh sculpting/export (inside Blender).")
    return p.parse_args(argv)


def main():
    args = parse_args()
    if args.meshes_only:
        run_blender_meshes()
        return

    generate_pbr_textures(size=512)
    generate_ui_chrome()
    generate_resource_icons()
    generate_animated_icons()
    sync_design_assets()

    if not args.pil_only:
        if not os.path.isfile(BLENDER_EXE):
            raise FileNotFoundError(f"Blender executable not found: {BLENDER_EXE}")
        cmd = [
            BLENDER_EXE,
            "--background",
            "--python-exit-code",
            "1",
            "--python",
            SCRIPT_PATH,
            "--",
            "--meshes-only",
        ]
        print("[Assets] Launching Blender 5.3.1 subprocess for sculpted .glb generation...")
        res = subprocess.run(cmd, check=False)
        if res.returncode != 0:
            raise RuntimeError(f"Blender mesh generation failed with exit code {res.returncode}")

    print("[Assets] generate_gothic_assets.py completed successfully.")


if __name__ == "__main__":
    main()
