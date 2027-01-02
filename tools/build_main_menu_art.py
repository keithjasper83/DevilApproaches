"""Generate high-DPI gothic Main Menu crest panel and hover ribbon PNGs matching the user's mockup."""
import os
from PIL import Image, ImageDraw, ImageFilter

OUT_DIR = r"c:\Dev\DevilApproaches\unreal\DevilApproaches\Content\DevilApproaches\UI\MainMenu"
os.makedirs(OUT_DIR, exist_ok=True)


def build_crest_panel():
    w, h = 900, 1260
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))

    # Chamfered octagonal body with top/bottom diamond finials
    pad_x = 56
    top_y = 96
    bot_y = h - 96
    ch = 36

    body_poly = [
        (pad_x + ch, top_y),
        (w // 2 - 48, top_y),
        (w // 2, top_y - 46),
        (w // 2 + 48, top_y),
        (w - pad_x - ch, top_y),
        (w - pad_x, top_y + ch),
        (w - pad_x, bot_y - ch),
        (w - pad_x - ch, bot_y),
        (w // 2 + 34, bot_y),
        (w // 2, bot_y + 34),
        (w // 2 - 34, bot_y),
        (pad_x + ch, bot_y),
        (pad_x, bot_y - ch),
        (pad_x, top_y + ch),
    ]

    # Soft outer drop shadow
    shadow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    sd = ImageDraw.Draw(shadow)
    sd.polygon(body_poly, fill=(0, 0, 0, 210))
    shadow = shadow.filter(ImageFilter.GaussianBlur(18))
    img = Image.alpha_composite(img, shadow)

    d = ImageDraw.Draw(img)
    # Dark burgundy-charcoal fill
    d.polygon(body_poly, fill=(27, 14, 19, 232))

    # Double antique rose-gold hairline border
    rose_gold = (165, 126, 119, 235)
    inner_gold = (130, 96, 92, 165)
    d.line(body_poly + [body_poly[0]], fill=rose_gold, width=3)

    in_off = 10
    inner_poly = [
        (pad_x + ch + in_off, top_y + in_off),
        (w - pad_x - ch - in_off, top_y + in_off),
        (w - pad_x - in_off, top_y + ch + in_off),
        (w - pad_x - in_off, bot_y - ch - in_off),
        (w - pad_x - ch - in_off, bot_y - in_off),
        (pad_x + ch + in_off, bot_y - in_off),
        (pad_x + in_off, bot_y - ch - in_off),
        (pad_x + in_off, top_y + ch + in_off),
    ]
    d.line(inner_poly + [inner_poly[0]], fill=inner_gold, width=2)

    # Top faceted crimson-rose gem
    cx, cy = w // 2, top_y - 6
    gem_top = [(cx, cy - 30), (cx + 18, cy), (cx, cy + 30), (cx - 18, cy)]
    d.polygon(gem_top, fill=(168, 56, 66, 255), outline=rose_gold)
    d.polygon([(cx, cy - 22), (cx + 10, cy), (cx, cy + 4), (cx - 10, cy)], fill=(214, 98, 106, 220))

    # Bottom smaller crimson gem
    bx, by = w // 2, bot_y + 4
    gem_bot = [(bx, by - 16), (bx + 11, by), (bx, by + 16), (bx - 11, by)]
    d.polygon(gem_bot, fill=(158, 52, 62, 255), outline=rose_gold)

    # 4 corner diamond pips
    for px, py in (
        (pad_x + 26, top_y + 26),
        (w - pad_x - 26, top_y + 26),
        (pad_x + 26, bot_y - 26),
        (w - pad_x - 26, bot_y - 26),
    ):
        d.polygon([(px, py - 6), (px + 5, py), (px, py + 6), (px - 5, py)], fill=rose_gold)

    out_path = os.path.join(OUT_DIR, "UI_MainMenu_CrestPanel.png")
    img.save(out_path)
    print(f"Saved {out_path}")


def build_hover_ribbon():
    w, h = 720, 112
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    pad_x = 24
    pad_y = 14
    tip = 34
    poly = [
        (pad_x + tip, pad_y),
        (w - pad_x - tip, pad_y),
        (w - pad_x, h // 2),
        (w - pad_x - tip, h - pad_y),
        (pad_x + tip, h - pad_y),
        (pad_x, h // 2),
    ]
    d.polygon(poly, fill=(82, 28, 36, 235))
    rose_gold = (182, 134, 126, 240)
    d.line(poly + [poly[0]], fill=rose_gold, width=2)

    # Left & right diamond pips
    for px in (pad_x + tip + 20, w - pad_x - tip - 20):
        py = h // 2
        d.polygon([(px, py - 7), (px + 6, py), (px, py + 7), (px - 6, py)], fill=(235, 195, 180, 255))

    out_path = os.path.join(OUT_DIR, "UI_MainMenu_HoverRibbon.png")
    img.save(out_path)
    print(f"Saved {out_path}")


if __name__ == "__main__":
    build_crest_panel()
    build_hover_ribbon()
