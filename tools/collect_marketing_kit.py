#!/usr/bin/env python3
"""Collect provenance-cleared marketing assets into marketing/kit/ and emit manifest.json."""
from __future__ import annotations

import hashlib
import json
import os
import shutil
from datetime import datetime, timezone
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    Image = None

ROOT = Path(__file__).resolve().parents[1]
KIT_DIR = ROOT / "marketing" / "kit"
MASTERS_DIR = Path(r"M:\DevilApproaches_Masters")
DEVRUNS_DIR = Path(os.environ.get("LOCALAPPDATA", "")) / "DevilApproaches" / "DevRuns"

PROVENANCE_BLOCKLIST = (
    "chr_c06_devil_gate",
    "c06_devil_gate",
    "cin_intro_s39",
    "s39_kf",
    "visual_direction_gate_colossus",
)


def is_blocked(path: Path) -> bool:
    name = path.name.lower()
    return any(token in name for token in PROVENANCE_BLOCKLIST)


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def image_dimensions(path: Path) -> list[int] | None:
    if Image is None or path.suffix.lower() not in {".png", ".webp", ".jpg", ".jpeg"}:
        return None
    try:
        with Image.open(path) as im:
            return [int(im.width), int(im.height)]
    except Exception:
        return None


def copy_item(src: Path, category: str, entries: list[dict], skipped: list[dict]) -> None:
    if not src.exists() or not src.is_file():
        skipped.append({"source": str(src), "category": category, "reason": "missing"})
        return
    if is_blocked(src):
        skipped.append({"source": str(src), "category": category, "reason": "provenance_hold"})
        return

    dest_dir = KIT_DIR / category
    dest_dir.mkdir(parents=True, exist_ok=True)
    dest = dest_dir / src.name
    shutil.copy2(src, dest)

    record = {
        "category": category,
        "filename": src.name,
        "relative_path": f"{category}/{src.name}",
        "source": str(src),
        "bytes": dest.stat().st_size,
        "sha256": sha256_file(dest),
    }
    dims = image_dimensions(dest)
    if dims is not None:
        record["dimensions"] = dims
    entries.append(record)


def collect() -> int:
    if KIT_DIR.exists():
        shutil.rmtree(KIT_DIR)
    KIT_DIR.mkdir(parents=True, exist_ok=True)

    entries: list[dict] = []
    skipped: list[dict] = []

    # 1. screenshots_1440p (skip improved_features_end_1440p.png due to Windows volume OSD)
    screenshots = [
        DEVRUNS_DIR / "20261231T063929Z-3235d1" / "evidence" / "crew-anims-1440p.png",
        DEVRUNS_DIR / "20261231T063453Z-bf3abd" / "evidence" / "rts-readability-1440p.png",
        DEVRUNS_DIR / "20261229T072159Z-451402" / "evidence" / "polished_after_1440p.png",
        DEVRUNS_DIR / "20261228T105551Z-737bf3" / "evidence" / "live_approved_cast_1440p.png",
        DEVRUNS_DIR / "20261228T013405Z-deb7b1" / "evidence" / "deephold-victory.png",
        DEVRUNS_DIR / "20261228T013257Z-c77f67" / "evidence" / "chamber-m4-final.png",
    ]
    for p in screenshots:
        copy_item(p, "screenshots_1440p", entries, skipped)

    # 2. loops_webp & video_clips
    loops = [
        DEVRUNS_DIR / "20261231T063929Z-3235d1" / "evidence" / "crew-anims-live.webp",
        DEVRUNS_DIR / "20261231T063453Z-bf3abd" / "evidence" / "rts-readability-and-mist.webp",
        DEVRUNS_DIR / "20261228T013257Z-c77f67" / "evidence" / "heart-and-units-final.webp",
        DEVRUNS_DIR / "20261229T074957Z-ebe11d" / "evidence" / "improved_features_720p.webp",
    ]
    for p in loops:
        copy_item(p, "loops_webp", entries, skipped)
    copy_item(ROOT / "docs" / "design" / "assets" / "variant_c" / "archer_firing.mp4", "video_clips", entries, skipped)

    # 3. concepts
    concepts_dir = MASTERS_DIR / "concepts"
    if concepts_dir.exists():
        for p in sorted(concepts_dir.glob("*.png")):
            copy_item(p, "concepts", entries, skipped)

    # 4. keyframes
    keyframes_dir = MASTERS_DIR / "keyframes"
    if keyframes_dir.exists():
        for p in sorted(keyframes_dir.glob("*.png")):
            copy_item(p, "keyframes", entries, skipped)

    # 5. portraits_25d (45 split layers)
    design_assets = ROOT / "docs" / "design" / "assets"
    for pattern in ("PORTRAIT_BREAKOUT_*.png", "PORTRAIT_INNER_*.png", "PORTRAIT_RING_*.png"):
        for p in sorted(design_assets.glob(pattern)):
            copy_item(p, "portraits_25d", entries, skipped)

    # 6. icons (30 ICO_ANIM_* + 9 ICO_*)
    for p in sorted(design_assets.glob("ICO_*.png")):
        copy_item(p, "icons", entries, skipped)

    # 7. ui_chrome
    hud_ref_dir = design_assets / "hud_reference"
    for name in (
        "HUD_Full_Reference.png",
        "HUD_Reference_Nameplate.png",
        "HUD_Reference_Plaque.png",
        "HUD_Reference_PlaqueActive.png",
        "HUD_Reference_Drawer.png",
        "HUD_Reference_Objectives.png",
    ):
        copy_item(hud_ref_dir / name, "ui_chrome", entries, skipped)
    local_chrome = MASTERS_DIR / "generated_local" / "ui" / "chrome"
    if local_chrome.exists():
        for p in sorted(local_chrome.glob("*")):
            if p.is_file():
                copy_item(p, "ui_chrome", entries, skipped)

    # 8. fonts
    fonts_dir = design_assets / "fonts" / "crimson-text"
    if fonts_dir.exists():
        for p in sorted(fonts_dir.glob("*")):
            if p.is_file():
                copy_item(p, "fonts", entries, skipped)

    # 9. models_3d_glb
    for glb_dir in (MASTERS_DIR / "meshes", MASTERS_DIR / "generated_local" / "meshes"):
        if glb_dir.exists():
            for p in sorted(glb_dir.glob("*.glb")):
                copy_item(p, "models_3d_glb", entries, skipped)

    # 10. audio_sfx
    delivery_sfx = MASTERS_DIR / "audio" / "delivery" / "sfx"
    if delivery_sfx.exists():
        for p in sorted(delivery_sfx.glob("*.wav")):
            copy_item(p, "audio_sfx", entries, skipped)
    hd_sfx = MASTERS_DIR / "audio" / "sfx_hd_alfred"
    if hd_sfx.exists():
        for p in sorted(hd_sfx.glob("SFX_VO_UNDER_ATTACK_*.wav")):
            copy_item(p, "audio_sfx", entries, skipped)

    # 11. lore_data
    manifests_dir = ROOT / "data" / "manifests"
    for name in (
        "creatures.json",
        "rooms_0_to_10.json",
        "campaign_bosses.json",
        "campaign.json",
        "unit_portraits.json",
        "resources.json",
    ):
        copy_item(manifests_dir / name, "lore_data", entries, skipped)

    by_category: dict[str, int] = {}
    total_bytes = 0
    for e in entries:
        by_category[e["category"]] = by_category.get(e["category"], 0) + 1
        total_bytes += e["bytes"]

    manifest = {
        "generated_utc": datetime.now(timezone.utc).isoformat(),
        "total_files": len(entries),
        "total_mb": round(total_bytes / (1024 * 1024), 2),
        "by_category": by_category,
        "provenance_hold_verification": {
            "blocklist": list(PROVENANCE_BLOCKLIST),
            "blocked_or_skipped_count": len(skipped),
            "blocked_items": [s for s in skipped if s["reason"] == "provenance_hold"],
            "missing_items": [s for s in skipped if s["reason"] == "missing"],
        },
        "missing_for_launch_website": [
            "HUD-less 4K/1440p 60fps hero gameplay MP4/WebM captures",
            "360-degree Blender 5.3 turntable renders (WebM/MP4) of 10 bosses and 15 crew",
            "Orchestral music tracks (MUS_MAIN_MENU_01, MUS_COMBAT_01)",
            "60-90s reveal teaser trailer (requires ffmpeg in PATH)",
        ],
        "files": entries,
    }

    manifest_path = KIT_DIR / "manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2), encoding="utf-8")

    print(f"Collected {manifest['total_files']} files ({manifest['total_mb']} MB) into {KIT_DIR}")
    for cat, count in sorted(by_category.items()):
        print(f"  {cat}: {count}")
    print(f"Skipped/blocked: {len(skipped)} (provenance holds: {len(manifest['provenance_hold_verification']['blocked_items'])})")
    return 0


if __name__ == "__main__":
    raise SystemExit(collect())
