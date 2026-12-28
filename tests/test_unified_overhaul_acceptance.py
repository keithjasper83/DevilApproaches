#!/usr/bin/env python3
"""Black-box acceptance verification suite for Devil Approaches Unified Overhaul.

Grounded in SPEC.md (R1-R7) and the acceptance verification matrix.
Supports three independent execution modes:
  --static       Verify configs, provenance holds, local generated assets,
                 upright FBX rigs, and C++ shadow/material guardrails.
  --style-sheet  Verify docs/design/UI_STYLE_SHEET.html assets, required
                 sections, and headless Edge/Chrome DOM + screenshot render.
  --live-api     Verify live runtime HTTP/JSON API (/api/health, /api/state,
                 POST /api/command), initial defaults, pause/Options lock,
                 blood-drip toggle, sidebar/roster/inspector, and commands.

Example usage:
  python tests/test_unified_overhaul_acceptance.py --static
  python tests/test_unified_overhaul_acceptance.py --style-sheet
  python tests/test_unified_overhaul_acceptance.py --live-api --port 18765
  python tests/test_unified_overhaul_acceptance.py --all
"""
from __future__ import annotations

import argparse
import ast
import io
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import tokenize
import urllib.error
import urllib.request
from dataclasses import dataclass, field
from html.parser import HTMLParser
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_MASTERS_ROOT = Path(os.environ.get("DEVIL_MASTERS_ROOT", r"M:\DevilApproaches_Masters"))
DEFAULT_GENERATED_ROOT = Path(
    os.environ.get("DEVIL_GENERATED_ROOT", str(DEFAULT_MASTERS_ROOT / "generated_local"))
)
DEFAULT_RIGGED_ROOT = Path(
    os.environ.get("DEVIL_RIGGED_ROOT", str(DEFAULT_MASTERS_ROOT / "rigged"))
)
RUNTIME_API_INFO_PATH = (
    REPO_ROOT / "unreal" / "DevilApproaches" / "Saved" / "QA" / "runtime_api_info.json"
)
DEFAULT_ENGINE_INI_PATH = (
    REPO_ROOT / "unreal" / "DevilApproaches" / "Config" / "DefaultEngine.ini"
)
STYLE_SHEET_PATH = REPO_ROOT / "docs" / "design" / "UI_STYLE_SHEET.html"
STYLE_SHEET_C_PATH = REPO_ROOT / "docs" / "design" / "UI_STYLE_SHEET_C.html"
UNIT_PORTRAITS_MANIFEST_PATH = REPO_ROOT / "data" / "manifests" / "unit_portraits.json"
UNIT_PORTRAITS_UFS_PATH = (
    REPO_ROOT / "unreal" / "DevilApproaches" / "Content" / "DevilApproaches" / "Data" / "unit_portraits.json"
)
UE_MATERIALS_DIR = REPO_ROOT / "unreal" / "DevilApproaches" / "Content" / "DevilApproaches" / "Materials"
UE_DAIS_DIR = (
    REPO_ROOT / "unreal" / "DevilApproaches" / "Content" / "DevilApproaches" / "Meshes" / "Gothic" / "ENV_HEART_SHRINE_DAIS"
)

HELD_PROVENANCE_TOKENS = (
    "CHR_C06_DEVIL_GATE_MASTER",
    "CIN_INTRO_S39_KF",
)

EXPECTED_PBR_BASES = (
    "T_Floor_Claimed",
    "T_Floor_Unclaimed",
    "T_Floor_Enemy",
    "T_Wall_Basalt",
    "T_Wall_Fortified",
    "T_Heart_Flesh",
)

EXPECTED_UI_CHROME = (
    "UI_TopBar_Gothic.png",
    "UI_Panel_Frame.png",
    "UI_Button_Normal.png",
    "UI_Button_Hover.png",
    "UI_Button_Active.png",
    "UI_Sidebar_Clasp.png",
    "UI_BloodDrip_Sheet.png",
    "UI_BloodPool_Divider.png",
)

EXPECTED_RESOURCE_ICONS = (
    "ICO_Gold.png",
    "ICO_Stone.png",
    "ICO_Ore.png",
    "ICO_Wood.png",
    "ICO_Food.png",
    "ICO_Water.png",
    "ICO_Essence.png",
    "ICO_Crew.png",
)

EXPECTED_UNIT_PORTRAIT_BASES = (
    "Delver",
    "Brute",
    "VeinStalker",
    "GlyphScribe",
    "CinderArbalest",
    "AshMarshal",
    "DeepSapper",
    "Runesmith",
    "BlightAlchemist",
    "CryptWarden",
    "HoundMaster",
    "VeilWeaver",
    "IronPionier",
    "OmenSeer",
    "PyreExecutioner",
)

EXPECTED_UNIT_SPRITES = tuple(
    f"ICO_ANIM_Unit_{base}.png" for base in EXPECTED_UNIT_PORTRAIT_BASES
)

EXPECTED_UNIT_SPLIT_FILES = tuple(
    f"PORTRAIT_{layer}_{base}.png"
    for base in EXPECTED_UNIT_PORTRAIT_BASES
    for layer in ("INNER", "RING", "BREAKOUT")
)

EXPECTED_ROOM_SPRITES = (
    "ICO_ANIM_Room_DungeonHeart.png",
    "ICO_ANIM_Room_Treasury.png",
    "ICO_ANIM_Room_Stockpile.png",
    "ICO_ANIM_Room_Lair.png",
    "ICO_ANIM_Room_AnimalPen.png",
    "ICO_ANIM_Room_FeedHall.png",
    "ICO_ANIM_Room_TrainingChamber.png",
    "ICO_ANIM_Room_Archive.png",
    "ICO_ANIM_Room_Forge.png",
    "ICO_ANIM_Room_Infirmary.png",
    "ICO_ANIM_Room_GuardPost.png",
    "ICO_ANIM_Room_RitualChamber.png",
    "ICO_ANIM_Room_Gatehouse.png",
    "ICO_ANIM_Room_RecruitmentPortal.png",
    "ICO_ANIM_Room_Prison.png",
)

EXPECTED_GENERATED_GLBS = (
    "ENV_HEART_SCULPTED.glb",
    "ENV_HEART_SHRINE_DAIS.glb",
    "ENV_WALL_DIRT_VAR_A.glb",
    "ENV_WALL_DIRT_VAR_B.glb",
    "ENV_WALL_FORTIFIED.glb",
)

EXPECTED_RIGGED_FBXS = (
    "CHR_C02_COMMANDER_MASTER.fbx",
    "CHR_C03_ARCHIVIST_MASTER.fbx",
    "CHR_C04_OVERSEER_MASTER.fbx",
    "CHR_C05_ENVOY_MASTER.fbx",
)

SPAWN_SPECIES_BY_TOKEN = {
    "delver": "Delver",
    "ironclad_brute": "Ironclad Brute",
    "vein_stalker": "Vein Stalker",
    "glyph_scribe": "Glyph Scribe",
    "cinder_arbalest": "Cinder Arbalest",
    "ash_marshal": "Ash Marshal",
    "deep_sapper": "Deep Sapper",
    "runesmith": "Runesmith",
    "blight_alchemist": "Blight Alchemist",
    "crypt_warden": "Crypt Warden",
    "hound_master": "Hound Master",
    "veil_weaver": "Veil Weaver",
    "iron_pionier": "Iron Pionier",
    "omen_seer": "Omen Seer",
    "pyre_executioner": "Pyre Executioner",
}

VALID_SPECIES_NAMES = {
    "delver",
    "ironcladbrute",
    "ironclad_brute",
    "ironclad brute",
    "brute",
    "veinstalker",
    "vein_stalker",
    "vein stalker",
    "stalker",
    "glyphscribe",
    "glyph_scribe",
    "glyph scribe",
    "scribe",
    "cinderarbalest",
    "cinder_arbalest",
    "cinder arbalest",
    "arbalest",
    "ashmarshal",
    "ash_marshal",
    "ash marshal",
    "marshal",
    "deepsapper",
    "deep_sapper",
    "deep sapper",
    "sapper",
    "runesmith",
    "blightalchemist",
    "blight_alchemist",
    "blight alchemist",
    "alchemist",
    "cryptwarden",
    "crypt_warden",
    "crypt warden",
    "warden",
    "houndmaster",
    "hound_master",
    "hound master",
    "hound",
    "veilweaver",
    "veil_weaver",
    "veil weaver",
    "weaver",
    "ironpionier",
    "iron_pionier",
    "iron pionier",
    "pionier",
    "omenseer",
    "omen_seer",
    "omen seer",
    "seer",
    "pyreexecutioner",
    "pyre_executioner",
    "pyre executioner",
    "executioner",
}


@dataclass
class CheckResult:
    name: str
    passed: bool
    detail: str
    extra: dict[str, Any] = field(default_factory=dict)


class SuiteRunner:
    def __init__(self) -> None:
        self.results: list[CheckResult] = []

    def add(self, name: str, passed: bool, detail: str, **extra: Any) -> bool:
        self.results.append(CheckResult(name=name, passed=passed, detail=detail, extra=extra))
        tag = "PASS" if passed else "FAIL"
        print(f"[{tag}] {name}: {detail}")
        return passed

    def summary(self) -> int:
        total = len(self.results)
        passed = sum(1 for r in self.results if r.passed)
        failed = total - passed
        print(f"\n=== SUMMARY: {passed}/{total} checks passed ({failed} failed) ===")
        return 0 if failed == 0 else 1


def _strip_python_comments_and_docstrings(text: str) -> list[str]:
    """Return non-comment Python lines for conservative provenance scanning."""
    lines: list[str] = []
    for raw in text.splitlines():
        stripped = raw.strip()
        if not stripped or stripped.startswith("#"):
            continue
        lines.append(raw)
    return lines


def _strip_cpp_comments(text: str) -> str:
    no_block = re.sub(r"/\*.*?\*/", "", text, flags=re.DOTALL)
    no_line = re.sub(r"//.*", "", no_block)
    return no_line


def _is_explicit_hold_guard_line(line: str) -> bool:
    lower = line.lower()
    guard_markers = (
        "held_assets",
        "held_asset_ids",
        "held_provenance",
        "held",
        "blocked",
        "exclude",
        "excluded",
        "hold",
        "forbidden",
        "refusing",
        "refuses",
        "not in",
        "!=",
        "assert",
        "skip",
        "reject",
        "do not",
    )
    return any(marker in lower for marker in guard_markers)


def _check_python_importer_provenance(py_path: Path) -> list[str]:
    violations: list[str] = []
    src = py_path.read_text(encoding="utf-8", errors="replace")
    hold_lines: set[int] = set()

    # Use AST to distinguish hold lists (HELD_*, BLOCKED*) from active lists and docstrings.
    try:
        tree = ast.parse(src, filename=str(py_path))
        for node in ast.walk(tree):
            if isinstance(node, ast.Expr) and isinstance(node.value, ast.Constant) and isinstance(node.value.value, str):
                # Docstring / bare string literal
                for ln in range(node.lineno, (node.end_lineno or node.lineno) + 1):
                    hold_lines.add(ln)
            elif isinstance(node, ast.Assign):
                target_names = [t.id for t in node.targets if isinstance(t, ast.Name)]
                if any(any(k in n.upper() for k in ("HELD", "BLOCKED", "EXCLUD")) for n in target_names):
                    for ln in range(node.lineno, (node.end_lineno or node.lineno) + 1):
                        hold_lines.add(ln)
                elif any(n in {"GLB_FILES", "FBX_FILES", "RIG_FILES", "CLEARED_ASSETS", "ACTIVE_CHARACTERS", "CHARACTER_MESHES"} for n in target_names):
                    try:
                        val_text = repr(ast.literal_eval(node.value))
                    except Exception:
                        val_text = ast.get_source_segment(src, node.value) or ""
                    for tok in HELD_PROVENANCE_TOKENS:
                        if tok in val_text:
                            violations.append(f"{py_path.name}:{node.lineno}: active list {target_names} contains {tok}")
    except SyntaxError as exc:
        violations.append(f"{py_path.name}: SyntaxError {exc}")

    # Mark comment lines as non-active
    try:
        for tok_info in tokenize.generate_tokens(io.StringIO(src).readline):
            if tok_info.type == tokenize.COMMENT:
                hold_lines.add(tok_info.start[0])
    except tokenize.TokenError:
        pass

    for idx, line in enumerate(src.splitlines(), start=1):
        if idx in hold_lines:
            continue
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        for tok in HELD_PROVENANCE_TOKENS:
            if tok in stripped and not _is_explicit_hold_guard_line(stripped):
                violations.append(f"{py_path.name}:{idx}: {stripped}")
    return violations


def _check_static(suite: SuiteRunner) -> None:
    # 1. DefaultEngine.ini startup map, VSM and 5-point UIScaleCurve
    if not DEFAULT_ENGINE_INI_PATH.is_file():
        suite.add("static.empty_dungeon_startup_map", False, f"Missing {DEFAULT_ENGINE_INI_PATH}")
        suite.add("static.default_engine_vsm", False, f"Missing {DEFAULT_ENGINE_INI_PATH}")
        suite.add("static.default_engine_dpi_curve", False, f"Missing {DEFAULT_ENGINE_INI_PATH}")
    else:
        ini_text = DEFAULT_ENGINE_INI_PATH.read_text(encoding="utf-8", errors="replace")
        game_maps = re.search(r"^\[/Script/EngineSettings\.GameMapsSettings\][^\S\n]*\n([^\[]*)", ini_text, re.MULTILINE)
        startup_maps = re.findall(r"^\s*((?:GameDefault|EditorStartup)Map)\s*=\s*(\S+)\s*$",
                                  game_maps.group(1) if game_maps else "", re.MULTILINE)
        expected_startup_maps = [("EditorStartupMap", "/Engine/Maps/Entry"), ("GameDefaultMap", "/Engine/Maps/Entry")]
        suite.add("static.empty_dungeon_startup_map", sorted(startup_maps) == expected_startup_maps,
                  f"Expected both startup maps to avoid the template landscape. Actual: {startup_maps}")
        has_vsm_zero = bool(re.search(r"^\s*r\.Shadow\.Virtual\.Enable\s*=\s*0\s*$", ini_text, re.MULTILINE))
        has_vsm_one = bool(re.search(r"^\s*r\.Shadow\.Virtual\.Enable\s*=\s*1\s*$", ini_text, re.MULTILINE))
        suite.add(
            "static.default_engine_vsm",
            has_vsm_zero and not has_vsm_one,
            "r.Shadow.Virtual.Enable=0 preserved"
            if (has_vsm_zero and not has_vsm_one)
            else "Expected r.Shadow.Virtual.Enable=0 without =1 override",
        )

        expected_dpi_keys = (
            ("720.000000", "0.720000"),
            ("900.000000", "0.850000"),
            ("1080.000000", "1.000000"),
            ("1440.000000", "1.333333"),
            ("2160.000000", "2.000000"),
        )
        has_ui_sec = "[/Script/Engine.UserInterfaceSettings]" in ini_text
        has_focus_never = bool(re.search(r"^\s*RenderFocusRule\s*=\s*Never\s*$", ini_text, re.MULTILINE))
        has_shortest = bool(re.search(r"^\s*UIScaleRule\s*=\s*ShortestSide\s*$", ini_text, re.MULTILINE))
        curve_match = re.search(r"^\s*UIScaleCurve\s*=.*$", ini_text, re.MULTILINE)
        curve_line = curve_match.group(0) if curve_match else ""
        missing_curve_pts = [
            f"({t},{v})"
            for t, v in expected_dpi_keys
            if not re.search(rf"Time={re.escape(t)},Value={re.escape(v)}", curve_line)
        ]
        dpi_ok = has_ui_sec and has_focus_never and has_shortest and bool(curve_line) and not missing_curve_pts
        suite.add(
            "static.default_engine_dpi_curve",
            dpi_ok,
            "5-point UIScaleCurve (720->0.72, 900->0.85, 1080->1.00, 1440->1.333333, 2160->2.00) & RenderFocusRule=Never verified"
            if dpi_ok
            else f"has_ui_sec={has_ui_sec}, focus_never={has_focus_never}, shortest={has_shortest}, missing_pts={missing_curve_pts}",
        )

    # 2. Strict provenance holds in Content/, M:\...\rigged\, and active C++/Python spawners/importers
    content_dir = REPO_ROOT / "unreal" / "DevilApproaches" / "Content" / "DevilApproaches"
    bad_content_files: list[str] = []
    if content_dir.exists():
        for p in content_dir.rglob("*"):
            name_up = p.name.upper()
            if any(tok in name_up for tok in HELD_PROVENANCE_TOKENS):
                bad_content_files.append(str(p))

    bad_rigged_files: list[str] = []
    if DEFAULT_RIGGED_ROOT.exists():
        for p in DEFAULT_RIGGED_ROOT.rglob("*"):
            name_up = p.name.upper()
            if any(tok in name_up for tok in HELD_PROVENANCE_TOKENS):
                bad_rigged_files.append(str(p))

    bad_code_refs: list[str] = []
    # Check active Python spawners/importers/riggers in tools/
    tools_dir = REPO_ROOT / "tools"
    active_py_scripts = [
        p
        for p in sorted(tools_dir.glob("*.py"))
        if p.name.startswith(("ue5_", "blender_", "generate_gothic", "alfred_batch", "build_variant_c"))
    ]
    for py_path in active_py_scripts:
        bad_code_refs.extend(_check_python_importer_provenance(py_path))

    # Check active C++ source files (excluding Tests)
    cpp_src_root = REPO_ROOT / "unreal" / "DevilApproaches" / "Source"
    for cpp_path in sorted(cpp_src_root.rglob("*")):
        if cpp_path.suffix.lower() not in {".h", ".hpp", ".cpp"}:
            continue
        cleaned = _strip_cpp_comments(cpp_path.read_text(encoding="utf-8", errors="replace"))
        for idx, line in enumerate(cleaned.splitlines(), start=1):
            for tok in HELD_PROVENANCE_TOKENS:
                if tok in line and not _is_explicit_hold_guard_line(line):
                    bad_code_refs.append(f"{cpp_path.relative_to(REPO_ROOT)}:{idx}: {line.strip()}")

    prov_ok = not bad_content_files and not bad_rigged_files and not bad_code_refs
    suite.add(
        "static.provenance_holds",
        prov_ok,
        "CHR_C06_DEVIL_GATE_MASTER and CIN_INTRO_S39_KF strictly excluded"
        if prov_ok
        else f"Violations: content={bad_content_files}, rigged={bad_rigged_files}, code={bad_code_refs}",
    )

    # 2b. 15-unit portrait manifest (source + UFS stage copy)
    manifest_ok = False
    manifest_detail = ""
    if not UNIT_PORTRAITS_MANIFEST_PATH.is_file() or not UNIT_PORTRAITS_UFS_PATH.is_file():
        manifest_detail = f"Missing manifest={UNIT_PORTRAITS_MANIFEST_PATH.is_file()} or ufs={UNIT_PORTRAITS_UFS_PATH.is_file()}"
    else:
        raw_m = UNIT_PORTRAITS_MANIFEST_PATH.read_text(encoding="utf-8", errors="replace")
        raw_u = UNIT_PORTRAITS_UFS_PATH.read_text(encoding="utf-8", errors="replace")
        m_json = json.loads(raw_m)
        units_list = m_json.get("units", []) if isinstance(m_json, dict) else []
        held_hits = [tok for tok in HELD_PROVENANCE_TOKENS if tok in raw_m.upper() or tok in raw_u.upper()]
        manifest_ok = (len(units_list) >= 15) and (raw_m == raw_u) and (not held_hits)
        manifest_detail = (
            f"unit_portraits.json verified ({len(units_list)} units, UFS mirror in sync, 0 held refs)"
            if manifest_ok
            else f"count={len(units_list)}, synced={raw_m == raw_u}, held_hits={held_hits}"
        )
    suite.add("static.unit_portraits_manifest", manifest_ok, manifest_detail)

    # 3. Generated local assets in M:\DevilApproaches_Masters\generated_local\
    if not DEFAULT_GENERATED_ROOT.is_dir():
        suite.add("static.generated_local_assets", False, f"Directory missing: {DEFAULT_GENERATED_ROOT}")
    else:
        file_map: dict[str, Path] = {}
        for p in DEFAULT_GENERATED_ROOT.rglob("*"):
            if p.is_file():
                file_map[p.name] = p

        missing_assets: list[str] = []
        empty_assets: list[str] = []

        def check_expected(names: tuple[str, ...]) -> None:
            for name in names:
                p = file_map.get(name)
                if p is None:
                    missing_assets.append(name)
                elif p.stat().st_size == 0:
                    empty_assets.append(name)

        # 18 mandatory PBR textures (D, N, R for 6 material families; optional _E for Heart)
        pbr_names: list[str] = []
        for base in EXPECTED_PBR_BASES:
            for suffix in ("_D.png", "_N.png", "_R.png"):
                pbr_names.append(f"{base}{suffix}")
        check_expected(tuple(pbr_names))
        pbr_files = [p for name, p in file_map.items() if name.startswith("T_") and name.endswith(".png") and p.stat().st_size > 0]

        check_expected(EXPECTED_UI_CHROME)
        check_expected(EXPECTED_RESOURCE_ICONS)
        check_expected(EXPECTED_UNIT_SPRITES)
        check_expected(EXPECTED_UNIT_SPLIT_FILES)
        check_expected(EXPECTED_ROOM_SPRITES)
        check_expected(EXPECTED_GENERATED_GLBS)

        assets_ok = not missing_assets and not empty_assets and len(pbr_files) >= 18
        suite.add(
            "static.generated_local_assets",
            assets_ok,
            (
                f"Verified {len(pbr_files)} PBR textures, 8 UI chrome, 8 resource icons, "
                f"{len(EXPECTED_UNIT_SPRITES)} unit sprites, {len(EXPECTED_UNIT_SPLIT_FILES)} split layers, "
                f"{len(EXPECTED_ROOM_SPRITES)} room sprites, {len(EXPECTED_GENERATED_GLBS)} GLBs"
                if assets_ok
                else f"Missing={missing_assets}, Empty={empty_assets}, PBR_count={len(pbr_files)}"
            ),
        )

    # 3b. UE5 Heart blood-channel & dais .uasset artifacts
    expected_ue_mats = (
        "MPC_DungeonHeart.uasset",
        "M_Floor_HeartChannel.uasset",
        "M_BloodChannel_Flow.uasset",
        "M_Floor_Claimed.uasset",
    )
    missing_ue_mats = [m for m in expected_ue_mats if not (UE_MATERIALS_DIR / m).is_file()]
    dais_uassets = list(UE_DAIS_DIR.rglob("ENV_HEART_SHRINE_DAIS.uasset")) if UE_DAIS_DIR.is_dir() else []
    ue_heart_ok = (not missing_ue_mats) and (len(dais_uassets) >= 1)
    suite.add(
        "static.ue5_heart_and_dais_content",
        ue_heart_ok,
        "MPC_DungeonHeart, M_Floor_HeartChannel, M_BloodChannel_Flow, M_Floor_Claimed, and ENV_HEART_SHRINE_DAIS .uassets present"
        if ue_heart_ok
        else f"missing_mats={missing_ue_mats}, dais_uassets={len(dais_uassets)}",
    )

    # 4. Upright FBX rigs in M:\DevilApproaches_Masters\rigged\
    missing_fbx: list[str] = []
    empty_fbx: list[str] = []
    for fname in EXPECTED_RIGGED_FBXS:
        p = DEFAULT_RIGGED_ROOT / fname
        if not p.is_file():
            missing_fbx.append(fname)
        elif p.stat().st_size == 0:
            empty_fbx.append(fname)
    rig_ok = not missing_fbx and not empty_fbx
    suite.add(
        "static.rigged_fbxs",
        rig_ok,
        "All 4 cleared rigged FBXs (C02/C03/C04/C05) present and non-empty"
        if rig_ok
        else f"Missing={missing_fbx}, Empty={empty_fbx}",
    )

    # 5. Shadow & Material C++ guardrails
    gm_path = REPO_ROOT / "unreal" / "DevilApproaches" / "Source" / "DevilApproaches" / "Private" / "DevilApproachesGameMode.cpp"
    cvb_path = REPO_ROOT / "unreal" / "DevilApproaches" / "Source" / "DevilApproaches" / "Private" / "ChunkVisualBuilder.cpp"
    cvb_hdr_path = REPO_ROOT / "unreal" / "DevilApproaches" / "Source" / "DevilApproaches" / "Public" / "ChunkVisualBuilder.h"

    gm_ok = False
    gm_detail = ""
    if not gm_path.is_file():
        gm_detail = f"Missing {gm_path}"
    else:
        gm_code = _strip_cpp_comments(gm_path.read_text(encoding="utf-8", errors="replace"))
        has_shadow_disable = "SetCastShadows(false)" in gm_code and "SetCastShadow(false)" in gm_code
        shadow_true_count = gm_code.count("SetCastShadows(true)")
        has_mesh_shadow_enable = "SetCastShadow(true)" in gm_code
        brazier_match = re.search(
            r"SpawnBrazierLight\s*=\s*\[.*?\]\s*\([^\)]*\)[^{]*\{(.*?)\n\s*\};",
            gm_code,
            re.DOTALL,
        )
        brazier_body = brazier_match.group(1) if brazier_match else ""
        brazier_non_shadow = (
            bool(brazier_body)
            and "SetCastShadows(false)" in brazier_body
            and "SetCastVolumetricShadow(false)" in brazier_body
            and "SetCastShadows(true)" not in brazier_body
            and "SetCastVolumetricShadow(true)" not in brazier_body
        )
        has_heart_mpc = "MPC_DungeonHeart" in gm_code and "ENV_HEART_SHRINE_DAIS" in gm_code
        gm_ok = (
            has_shadow_disable
            and (not has_mesh_shadow_enable)
            and (shadow_true_count <= 2)
            and brazier_non_shadow
            and has_heart_mpc
        )
        gm_detail = (
            f"Point-light shadow budget enforced (SetCastShadows(true) count={shadow_true_count} <= 2, "
            "SpawnBrazierLight non-shadow-casting, dais/core SetCastShadow(false), MPC_DungeonHeart & ENV_HEART_SHRINE_DAIS wired)"
            if gm_ok
            else (
                f"has_shadow_disable={has_shadow_disable}, shadow_true_count={shadow_true_count}, "
                f"has_mesh_shadow_enable={has_mesh_shadow_enable}, brazier_non_shadow={brazier_non_shadow}, "
                f"has_heart_mpc={has_heart_mpc}"
            )
        )
    suite.add("static.gamemode_shadow_guards", gm_ok, gm_detail)

    cvb_ok = False
    cvb_detail = ""
    if not cvb_path.is_file() or not cvb_hdr_path.is_file():
        cvb_detail = f"Missing {cvb_path} or {cvb_hdr_path}"
    else:
        cvb_code = _strip_cpp_comments(cvb_path.read_text(encoding="utf-8", errors="replace"))
        cvb_hdr_code = _strip_cpp_comments(cvb_hdr_path.read_text(encoding="utf-8", errors="replace"))
        has_basic_shape = "BasicShapeMaterial" in cvb_code
        expected_pbr_mats = (
            "M_Floor_Claimed",
            "M_Floor_Unclaimed",
            "M_Floor_Enemy",
            "M_Floor_HeartChannel",
            "M_Wall_Basalt",
            "M_Wall_Fortified",
        )
        missing_pbr_refs = [m for m in expected_pbr_mats if m not in cvb_code]
        has_hazard_split = (
            "HazardFloorInstances" in cvb_hdr_code
            and "Set.HazardFloorInstances" in cvb_code
            and "Set.RoomHeartInstances" in cvb_code
        )
        has_room_heart_noshadow = bool(
            re.search(r'CreateChunkHISM\s*\(\s*TEXT\s*\(\s*"ChunkRoomHeart"\s*\)\s*,\s*true\s*,\s*false\s*\)', cvb_code)
        )
        cvb_ok = (not has_basic_shape) and (not missing_pbr_refs) and has_hazard_split and has_room_heart_noshadow
        cvb_detail = (
            "Zero BasicShapeMaterial; all 6 PBR terrain/heart materials, HazardFloorInstances split, and ChunkRoomHeart bCastShadow=false verified"
            if cvb_ok
            else f"has_BasicShape={has_basic_shape}, missing_PBR={missing_pbr_refs}, hazard_split={has_hazard_split}, room_heart_noshadow={has_room_heart_noshadow}"
        )
    suite.add("static.chunk_builder_pbr_no_basic_shape", cvb_ok, cvb_detail)


class _AssetRefHTMLParser(HTMLParser):
    def __init__(self) -> None:
        super().__init__()
        self.refs: list[str] = []
        self.text_parts: list[str] = []

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        for k, v in attrs:
            if not v:
                continue
            if k in {"src", "href"}:
                self.refs.append(v)
            elif k == "style":
                for m in re.findall(r"url\((['\"]?)([^)'\"]+)\1\)", v):
                    self.refs.append(m[1])

    def handle_data(self, data: str) -> None:
        self.text_parts.append(data)


def _find_headless_browser() -> Path | None:
    candidates = [
        Path(r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"),
        Path(r"C:\Program Files\Microsoft\Edge\Application\msedge.exe"),
        Path(r"C:\Program Files\Google\Chrome\Application\chrome.exe"),
        Path(r"C:\Program Files (x86)\Google\Chrome\Application\chrome.exe"),
    ]
    for name in ("msedge", "chrome", "chromium"):
        found = shutil.which(name)
        if found:
            candidates.insert(0, Path(found))
    for c in candidates:
        if c.is_file():
            return c
    return None


def _check_style_sheet(suite: SuiteRunner) -> None:
    if not STYLE_SHEET_PATH.is_file():
        suite.add("style_sheet.exists", False, f"Missing {STYLE_SHEET_PATH}")
        return

    html_text = STYLE_SHEET_PATH.read_text(encoding="utf-8", errors="replace")
    suite.add(
        "style_sheet.exists",
        len(html_text) > 1000,
        f"Found {STYLE_SHEET_PATH} ({len(html_text)} bytes)",
    )

    parser = _AssetRefHTMLParser()
    parser.feed(html_text)

    # Collect CSS url(...) and JS string asset paths referencing ./assets/ or assets/
    raw_refs = set(parser.refs)
    for m in re.findall(r"url\((['\"]?)([^)'\"]+)\1\)", html_text):
        raw_refs.add(m[1])
    for m in re.findall(r"['\"](\.?/assets/[^'\"\s]+|assets/[^'\"\s]+)['\"]", html_text):
        raw_refs.add(m)
    # Extract literal sprite filenames from JS UNITS/ROOMS/CREW entries (sprite: '...' / ICO_ANIM_*.png)
    js_sprites = set(re.findall(r"""sprite\s*:\s*["']([^"']+)["']""", html_text))
    js_sprites.update(re.findall(r"""["'](ICO_ANIM_[^"'\s]+\.png)["']""", html_text))
    for sprite_name in js_sprites:
        if "${" in sprite_name:
            continue
        if sprite_name.startswith(("./assets/", "assets/", "/assets/")):
            raw_refs.add(sprite_name.lstrip("/"))
        else:
            raw_refs.add(f"./assets/{sprite_name}")

    broken_links: list[str] = []
    checked_local = 0
    base_dir = STYLE_SHEET_PATH.parent
    for ref in sorted(raw_refs):
        if "${" in ref:
            continue
        if ref.startswith(("http://", "https://", "data:", "#", "javascript:")):
            continue
        clean_ref = ref.split("?", 1)[0].split("#", 1)[0]
        if not clean_ref:
            continue
        target = (base_dir / clean_ref).resolve()
        checked_local += 1
        if not target.is_file() or target.stat().st_size == 0:
            broken_links.append(ref)

    # Also ensure every required sprite/icon asset exists under docs/design/assets/
    assets_dir = base_dir / "assets"
    required_web_assets = (
        EXPECTED_UI_CHROME
        + EXPECTED_RESOURCE_ICONS
        + EXPECTED_UNIT_SPRITES
        + EXPECTED_UNIT_SPLIT_FILES
        + EXPECTED_ROOM_SPRITES
    )
    missing_web_assets = [
        f for f in required_web_assets if not (assets_dir / f).is_file() or (assets_dir / f).stat().st_size == 0
    ]

    links_ok = checked_local > 0 and len(js_sprites) > 0 and not broken_links and not missing_web_assets
    suite.add(
        "style_sheet.asset_links",
        links_ok,
        f"Checked {checked_local} relative refs ({len(js_sprites)} JS sprites), 0 broken, all {len(required_web_assets)} web UI/sprite assets present"
        if links_ok
        else f"checked={checked_local}, js_sprites={len(js_sprites)}, broken={broken_links}, missing_web_assets={missing_web_assets}",
    )

    # Required semantic sections and entries
    flat_norm = re.sub(r"[\s_\-]+", " ", html_text).lower()
    required_sections = {
        "palette": ("palette", "#08090c", "#f2c74d"),
        "typography": ("typography",),
        "gothic_chrome": ("clasp", "button"),
        "top_bar": ("top bar", "gold", "essence"),
        "blood_drips_toggle": ("blood drips", "on", "off"),
        "options_modal": ("options", "modal"),
        "debug_panel": ("debug panel",),
        "roster_inspector": ("roster", "inspector"),
    }
    missing_sections: list[str] = []
    for sec, tokens in required_sections.items():
        if not all(tok in flat_norm for tok in tokens):
            missing_sections.append(sec)

    required_units = (
        "delver",
        "ironclad brute",
        "vein stalker",
        "glyph scribe",
        "cinder arbalest",
        "ash marshal",
    )
    missing_units = [u for u in required_units if u not in flat_norm]

    required_rooms = (
        "dungeon heart",
        "treasury",
        "stockpile",
        "lair",
        "animal pen",
        "feed hall",
        "training chamber",
        "archive",
        "forge",
        "infirmary",
        "guard post",
        "ritual chamber",
        "gatehouse",
        "recruitment portal",
        "prison",
    )
    missing_rooms = [r for r in required_rooms if r not in flat_norm]

    sections_ok = not missing_sections and not missing_units and not missing_rooms
    suite.add(
        "style_sheet.required_sections",
        sections_ok,
        "All required sections, 6 hireable units, and 15 room types documented"
        if sections_ok
        else f"missing_sections={missing_sections}, missing_units={missing_units}, missing_rooms={missing_rooms}",
    )

    # Optional headless browser verification
    browser = _find_headless_browser()
    if browser is None:
        suite.add(
            "style_sheet.headless_render",
            True,
            "SKIPPED: No Edge/Chrome executable found for headless render",
        )
        return

    file_uri = STYLE_SHEET_PATH.resolve().as_uri()
    with tempfile.TemporaryDirectory(prefix="da_style_check_") as tmpdir:
        tmp_path = Path(tmpdir)
        user_data_dir = tmp_path / "profile"
        shot_path = tmp_path / "style_sheet_render.png"

        # 1. Dump DOM & check runtime stderr
        dom_cmd = [
            str(browser),
            "--headless=new",
            "--disable-gpu",
            "--no-first-run",
            "--no-default-browser-check",
            f"--user-data-dir={user_data_dir}",
            "--virtual-time-budget=2000",
            "--dump-dom",
            file_uri,
        ]
        dom_proc = subprocess.run(
            dom_cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=30
        )

        # 2. Capture screenshot
        shot_cmd = [
            str(browser),
            "--headless=new",
            "--disable-gpu",
            "--no-first-run",
            "--no-default-browser-check",
            f"--user-data-dir={user_data_dir}",
            "--window-size=1600,1200",
            "--virtual-time-budget=2000",
            f"--screenshot={shot_path}",
            file_uri,
        ]
        shot_proc = subprocess.run(
            shot_cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=30
        )

        shot_ok = (
            shot_proc.returncode == 0
            and shot_path.is_file()
            and shot_path.stat().st_size > 10_000
            and shot_path.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"
        )
        dom_ok = dom_proc.returncode == 0 and "<html" in dom_proc.stdout.lower() and "delver" in dom_proc.stdout.lower()
        err_text = (dom_proc.stderr + "\n" + shot_proc.stderr).lower()
        has_404 = "err_file_not_found" in err_text or "failed to load resource" in err_text
        suite.add(
            "style_sheet.headless_render",
            dom_ok and shot_ok and not has_404,
            (
                f"Rendered via {browser.name}: DOM ok, screenshot {shot_path.stat().st_size} bytes PNG, 0 missing-file errors"
                if (dom_ok and shot_ok and not has_404)
                else f"dom_ok={dom_ok}, shot_ok={shot_ok}, has_404={has_404}, rc=({dom_proc.returncode},{shot_proc.returncode})"
            ),
        )

    # Validate Variant C 15-unit style sheet (docs/design/UI_STYLE_SHEET_C.html)
    if not STYLE_SHEET_C_PATH.is_file():
        suite.add("style_sheet_c.exists", False, f"Missing {STYLE_SHEET_C_PATH}")
        return

    c_html = STYLE_SHEET_C_PATH.read_text(encoding="utf-8", errors="replace")
    suite.add(
        "style_sheet_c.exists",
        len(c_html) > 1000,
        f"Found {STYLE_SHEET_C_PATH} ({len(c_html)} bytes)",
    )

    c_parser = _AssetRefHTMLParser()
    c_parser.feed(c_html)
    c_refs = set(c_parser.refs)
    for m in re.findall(r"url\((['\"]?)([^)'\"]+)\1\)", c_html):
        c_refs.add(m[1])
    for m in re.findall(r"['\"](\.?/assets/[^'\"\s]+|assets/[^'\"\s]+)['\"]", c_html):
        c_refs.add(m)
    c_js_sprites = set(re.findall(r"""sprite\s*:\s*["']([^"']+)["']""", c_html))
    c_js_sprites.update(re.findall(r"""["'](\.?/assets/ICO_ANIM_[^"'\s]+\.png)["']""", c_html))
    for sprite_name in c_js_sprites:
        if "${" in sprite_name:
            continue
        if sprite_name.startswith(("./assets/", "assets/", "/assets/")):
            c_refs.add(sprite_name.lstrip("/"))
        else:
            c_refs.add(f"./assets/{sprite_name}")

    c_base_dir = STYLE_SHEET_C_PATH.parent
    c_broken: list[str] = []
    c_checked = 0
    for ref in sorted(c_refs):
        if "${" in ref:
            continue
        if ref.startswith(("http://", "https://", "data:", "#", "javascript:")):
            continue
        clean_ref = ref.split("?", 1)[0].split("#", 1)[0]
        if not clean_ref:
            continue
        target = (c_base_dir / clean_ref).resolve()
        c_checked += 1
        if not target.is_file() or target.stat().st_size == 0:
            c_broken.append(ref)

    c_links_ok = c_checked > 0 and len(c_js_sprites) >= 30 and not c_broken
    suite.add(
        "style_sheet_c.asset_links",
        c_links_ok,
        f"Checked {c_checked} relative refs ({len(c_js_sprites)} JS unit+room sprites), 0 broken"
        if c_links_ok
        else f"checked={c_checked}, js_sprites={len(c_js_sprites)}, broken={c_broken}",
    )

    portrait_card_count = len(re.findall(r'class=["\'][^"\']*portrait-card[^"\']*["\']', c_html))
    c_flat = re.sub(r"[\s_\-]+", " ", c_html).lower()
    expected_15_units = (
        "delver",
        "ironclad brute",
        "vein stalker",
        "glyph scribe",
        "cinder arbalest",
        "ash marshal",
        "deep sapper",
        "runesmith",
        "blight alchemist",
        "crypt warden",
        "hound master",
        "veil weaver",
        "iron pionier",
        "omen seer",
        "pyre executioner",
    )
    missing_c_units = [u for u in expected_15_units if u not in c_flat]
    missing_c_sprites = [s for s in EXPECTED_UNIT_SPRITES if s not in c_html]
    c_cards_ok = portrait_card_count >= 15 and not missing_c_units and not missing_c_sprites
    suite.add(
        "style_sheet_c.portrait_cards_and_units",
        c_cards_ok,
        f"Found {portrait_card_count} portrait cards (>= 15) and all 15 unit names & flipbooks"
        if c_cards_ok
        else f"portrait_cards={portrait_card_count}, missing_units={missing_c_units}, missing_sprites={missing_c_sprites}",
    )

    c_browser = _find_headless_browser()
    if c_browser is None:
        suite.add(
            "style_sheet_c.headless_render",
            True,
            "SKIPPED: No Edge/Chrome executable found for headless render",
        )
    else:
        c_uri = STYLE_SHEET_C_PATH.resolve().as_uri()
        with tempfile.TemporaryDirectory(prefix="da_style_c_check_") as tmpdir:
            tmp_path = Path(tmpdir)
            user_data_dir = tmp_path / "profile"
            shot_path = tmp_path / "style_sheet_c_render.png"

            dom_proc = subprocess.run(
                [
                    str(c_browser),
                    "--headless=new",
                    "--disable-gpu",
                    "--no-first-run",
                    "--no-default-browser-check",
                    f"--user-data-dir={user_data_dir}",
                    "--virtual-time-budget=2000",
                    "--dump-dom",
                    c_uri,
                ],
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=30,
            )
            shot_proc = subprocess.run(
                [
                    str(c_browser),
                    "--headless=new",
                    "--disable-gpu",
                    "--no-first-run",
                    "--no-default-browser-check",
                    f"--user-data-dir={user_data_dir}",
                    "--window-size=1600,1200",
                    "--virtual-time-budget=2000",
                    f"--screenshot={shot_path}",
                    c_uri,
                ],
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=30,
            )
            shot_ok = (
                shot_proc.returncode == 0
                and shot_path.is_file()
                and shot_path.stat().st_size > 10_000
                and shot_path.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"
            )
            dom_cards = len(re.findall(r'class=["\'][^"\']*portrait-card[^"\']*["\']', dom_proc.stdout))
            dom_ok = (
                dom_proc.returncode == 0
                and "<html" in dom_proc.stdout.lower()
                and dom_cards >= 15
                and "pyre executioner" in dom_proc.stdout.lower()
            )
            err_text = (dom_proc.stderr + "\n" + shot_proc.stderr).lower()
            has_404 = "err_file_not_found" in err_text or "failed to load resource" in err_text
            suite.add(
                "style_sheet_c.headless_render",
                dom_ok and shot_ok and not has_404,
                (
                    f"Rendered via {c_browser.name}: DOM ok ({dom_cards} portrait cards), screenshot {shot_path.stat().st_size} bytes PNG, 0 missing-file errors"
                    if (dom_ok and shot_ok and not has_404)
                    else f"dom_ok={dom_ok} (cards={dom_cards}), shot_ok={shot_ok}, has_404={has_404}, rc=({dom_proc.returncode},{shot_proc.returncode})"
                ),
            )


def _resolve_api_port(explicit_port: int | None) -> int:
    if explicit_port is not None:
        return explicit_port
    if RUNTIME_API_INFO_PATH.is_file():
        try:
            info = json.loads(RUNTIME_API_INFO_PATH.read_text(encoding="utf-8"))
            if isinstance(info, dict) and isinstance(info.get("port"), int):
                return info["port"]
        except Exception:
            pass
    return 18765


def _http_json(method: str, url: str, payload: dict[str, Any] | None = None, timeout: float = 5.0) -> tuple[int, dict[str, Any]]:
    body = None if payload is None else json.dumps(payload).encode("utf-8")
    headers = {"Content-Type": "application/json"} if payload is not None else {}
    req = urllib.request.Request(url, data=body, headers=headers, method=method)
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        raw = resp.read().decode("utf-8", errors="replace")
        return resp.status, json.loads(raw)


def _post_command(base_url: str, command: str) -> dict[str, Any]:
    status, data = _http_json("POST", f"{base_url}/api/command", {"command": command})
    if status != 200:
        raise RuntimeError(f"POST /api/command '{command}' returned HTTP {status}")
    return data


def _check_live_api(suite: SuiteRunner, port: int, timeout_s: float) -> None:
    base_url = f"http://127.0.0.1:{port}"
    deadline = time.monotonic() + timeout_s
    health_data: dict[str, Any] | None = None
    last_err = ""

    while time.monotonic() < deadline:
        # Re-read runtime_api_info.json in case the game just bound a fallback port
        cur_port = _resolve_api_port(None if port == 18765 else port)
        base_url = f"http://127.0.0.1:{cur_port}"
        try:
            status, data = _http_json("GET", f"{base_url}/api/health", timeout=2.0)
            if status == 200 and data.get("ok") is True:
                health_data = data
                break
        except Exception as exc:
            last_err = str(exc)
            time.sleep(0.5)

    if health_data is None:
        suite.add(
            "live_api.health",
            False,
            f"Timed out waiting for {base_url}/api/health after {timeout_s:.1f}s ({last_err})",
        )
        return

    suite.add("live_api.health", True, f"GET {base_url}/api/health ok=True, tick={health_data.get('tick')}")

    # Initial state defaults
    _, state = _http_json("GET", f"{base_url}/api/state")
    blood_ok = state.get("bloodDripsEnabled") is True
    sidebar_ok = state.get("sidebarCollapsed") is False
    crew_count = state.get("crewCount", 0)
    creatures = state.get("creatures", [])
    crew_ok = isinstance(crew_count, int) and crew_count >= 4 and isinstance(creatures, list) and len(creatures) >= 4

    invalid_creatures: list[str] = []
    for c in creatures if isinstance(creatures, list) else []:
        cname = str(c.get("name", "")).strip()
        cspecies = str(c.get("species", "")).strip().lower()
        crole = str(c.get("role", "")).strip()
        if not cname:
            invalid_creatures.append(f"id={c.get('id')}: empty name")
        if cspecies not in VALID_SPECIES_NAMES:
            invalid_creatures.append(f"id={c.get('id')}: invalid species '{c.get('species')}'")
        if not crole:
            invalid_creatures.append(f"id={c.get('id')}: empty role")
        if not isinstance(c.get("level"), int) or c.get("level", 0) < 1:
            invalid_creatures.append(f"id={c.get('id')}: invalid level {c.get('level')}")

    defaults_ok = blood_ok and sidebar_ok and crew_ok and not invalid_creatures
    suite.add(
        "live_api.initial_defaults",
        defaults_ok,
        f"bloodDripsEnabled={state.get('bloodDripsEnabled')}, sidebarCollapsed={state.get('sidebarCollapsed')}, crewCount={crew_count}, valid_creatures={len(creatures)}"
        if defaults_ok
        else f"blood_ok={blood_ok}, sidebar_ok={sidebar_ok}, crew_ok={crew_ok}, invalid_creatures={invalid_creatures}",
    )

    # Catalog & uiLayout telemetry assertions
    catalog_count = state.get("crewCatalogCount", 0)
    ui_layout = state.get("uiLayout", {})
    top_rect = ui_layout.get("topBarRect", {}) if isinstance(ui_layout, dict) else {}
    side_rect = ui_layout.get("sidebarRect", {}) if isinstance(ui_layout, dict) else {}
    obj_rect = ui_layout.get("objectivesRect", {}) if isinstance(ui_layout, dict) else {}
    clipped_cnt = ui_layout.get("clippedLabelCount", -1) if isinstance(ui_layout, dict) else -1
    overlap_cnt = ui_layout.get("overlapCount", -1) if isinstance(ui_layout, dict) else -1
    layout_ok = (
        isinstance(catalog_count, int)
        and catalog_count >= 15
        and isinstance(ui_layout, dict)
        and ui_layout.get("crewScrollRect", {}).get("h", 0) > 0
        and ui_layout.get("viewportWidth", 0) > 0
        and ui_layout.get("viewportHeight", 0) > 0
        and float(ui_layout.get("dpiScale", 0.0)) > 0.0
        and float(top_rect.get("w", 0.0)) > 0.0
        and float(side_rect.get("w", 0.0)) > 0.0
        and float(obj_rect.get("w", 0.0)) > 0.0
        and clipped_cnt == 0
        and overlap_cnt == 0
    )
    suite.add(
        "live_api.catalog_and_ui_layout",
        layout_ok,
        f"crewCatalogCount={catalog_count}, viewport={ui_layout.get('viewportWidth')}x{ui_layout.get('viewportHeight')}, dpiScale={ui_layout.get('dpiScale')}, clipped={clipped_cnt}, overlaps={overlap_cnt}"
        if layout_ok
        else f"catalog={catalog_count}, uiLayout={ui_layout}",
    )

    # Command: status & help
    res_status = _post_command(base_url, "status")
    res_help = _post_command(base_url, "help")
    help_out = str(res_help.get("output", "")).lower()
    cmd_basic_ok = (
        res_status.get("ok") is True
        and bool(str(res_status.get("output", "")).strip())
        and res_help.get("ok") is True
        and all(tok in help_out for tok in ("blood", "speed", "options", "sidebar", "roster", "inspect", "fortify"))
    )
    suite.add(
        "live_api.status_and_help",
        cmd_basic_ok,
        "status and help commands returned expected output"
        if cmd_basic_ok
        else f"status_ok={res_status.get('ok')}, help_ok={res_help.get('ok')}",
    )

    # Blood drip toggles
    b_off = _post_command(base_url, "blood off")
    _, st_off = _http_json("GET", f"{base_url}/api/state")
    b_on = _post_command(base_url, "blood on")
    _, st_on = _http_json("GET", f"{base_url}/api/state")
    b_tog1 = _post_command(base_url, "blood toggle")
    b_tog2 = _post_command(base_url, "blood toggle")

    blood_cmd_ok = (
        b_off.get("ok") is True
        and st_off.get("bloodDripsEnabled") is False
        and b_on.get("ok") is True
        and st_on.get("bloodDripsEnabled") is True
        and b_tog1.get("ok") is True
        and b_tog1.get("state", {}).get("bloodDripsEnabled") is False
        and b_tog2.get("ok") is True
        and b_tog2.get("state", {}).get("bloodDripsEnabled") is True
    )
    suite.add(
        "live_api.blood_drips_toggle",
        blood_cmd_ok,
        "blood off -> False, blood on -> True, blood toggle round-trip verified"
        if blood_cmd_ok
        else f"off={st_off.get('bloodDripsEnabled')}, on={st_on.get('bloodDripsEnabled')}, tog1={b_tog1.get('state', {}).get('bloodDripsEnabled')}, tog2={b_tog2.get('state', {}).get('bloodDripsEnabled')}",
    )

    # Speed 0 freeze test (wait 1.0s and verify simTimeSeconds & tickCount do not advance)
    sp0 = _post_command(base_url, "speed 0")
    _, st_p0 = _http_json("GET", f"{base_url}/api/state")
    time.sleep(1.05)
    _, st_p1 = _http_json("GET", f"{base_url}/api/state")
    freeze_ok = (
        sp0.get("ok") is True
        and st_p0.get("speedMultiplier") == 0
        and st_p1.get("simTimeSeconds") == st_p0.get("simTimeSeconds")
        and st_p1.get("tickCount") == st_p0.get("tickCount")
    )
    suite.add(
        "live_api.speed_zero_freeze",
        freeze_ok,
        f"simTimeSeconds={st_p0.get('simTimeSeconds')}->{st_p1.get('simTimeSeconds')}, tickCount={st_p0.get('tickCount')}->{st_p1.get('tickCount')}"
        if freeze_ok
        else f"Expected frozen sim over 1s; before={st_p0.get('simTimeSeconds')}/{st_p0.get('tickCount')}, after={st_p1.get('simTimeSeconds')}/{st_p1.get('tickCount')}",
    )
    _post_command(base_url, "speed 1")

    # Options modal pause-lock & restore
    opt_open = _post_command(base_url, "options open")
    st_opt = opt_open.get("state", {})
    unpause_attempt = _post_command(base_url, "speed 1")
    st_locked = unpause_attempt.get("state", {})
    time.sleep(0.55)
    _, st_locked_after = _http_json("GET", f"{base_url}/api/state")
    opt_close = _post_command(base_url, "options close")
    st_resumed = opt_close.get("state", {})

    options_ok = (
        opt_open.get("ok") is True
        and st_opt.get("optionsOpen") is True
        and st_opt.get("pausedByOptions") is True
        and st_opt.get("effectivePaused") is True
        and st_locked.get("effectivePaused") is True
        and st_locked.get("pausedByOptions") is True
        and st_locked_after.get("tickCount") == st_locked.get("tickCount")
        and opt_close.get("ok") is True
        and st_resumed.get("optionsOpen") is False
        and st_resumed.get("pausedByOptions") is False
        and st_resumed.get("effectivePaused") is False
    )
    suite.add(
        "live_api.options_pause_lock",
        options_ok,
        "options open pauses sim, blocks speed 1 unpause, options close restores active gameplay"
        if options_ok
        else f"opt={st_opt.get('optionsOpen')}/{st_opt.get('pausedByOptions')}/{st_opt.get('effectivePaused')}, locked={st_locked.get('effectivePaused')}, resumed={st_resumed.get('effectivePaused')}",
    )

    # Sidebar, Roster, Inspect, Fortify
    sb_close = _post_command(base_url, "sidebar close")
    sb_open = _post_command(base_url, "sidebar open")
    rs_open = _post_command(base_url, "roster open")
    rs_close = _post_command(base_url, "roster close")
    first_id = creatures[0]["id"] if creatures else 1
    insp = _post_command(base_url, f"inspect {first_id}")
    fort = _post_command(base_url, "fortify")

    ui_cmds_ok = (
        sb_close.get("ok") is True
        and sb_close.get("state", {}).get("sidebarCollapsed") is True
        and sb_open.get("ok") is True
        and sb_open.get("state", {}).get("sidebarCollapsed") is False
        and rs_open.get("ok") is True
        and rs_open.get("state", {}).get("crewRosterOpen") is True
        and rs_close.get("ok") is True
        and rs_close.get("state", {}).get("crewRosterOpen") is False
        and insp.get("ok") is True
        and insp.get("state", {}).get("inspectedUnitId") == first_id
        and fort.get("ok") is True
    )
    suite.add(
        "live_api.sidebar_roster_inspect_fortify",
        ui_cmds_ok,
        f"sidebar/roster toggle, inspect {first_id}, and fortify commands verified"
        if ui_cmds_ok
        else f"sb=({sb_close.get('state',{}).get('sidebarCollapsed')},{sb_open.get('state',{}).get('sidebarCollapsed')}), rs=({rs_open.get('state',{}).get('crewRosterOpen')},{rs_close.get('state',{}).get('crewRosterOpen')}), insp={insp.get('state',{}).get('inspectedUnitId')}, fort={fort.get('ok')}",
    )

    # Check the new creature by ID because the API does not promise array order.
    spawn_failures: list[str] = []
    _, before_spawn = _http_json("GET", f"{base_url}/api/state")
    creature_ids = {c["id"] for c in before_spawn["creatures"]}
    for tok, expected in SPAWN_SPECIES_BY_TOKEN.items():
        sp_resp = _post_command(base_url, f"spawn {tok} free")
        sp_creatures = sp_resp.get("state", {}).get("creatures", [])
        added = [c["species"] for c in sp_creatures if c["id"] not in creature_ids]
        creature_ids.update(c["id"] for c in sp_creatures)
        if sp_resp.get("ok") is not True:
            spawn_failures.append(f"{tok}: {sp_resp.get('output')}")
        elif added != [expected]:
            spawn_failures.append(f"{tok}: expected one new {expected!r}, got {added}")

    suite.add(
        "live_api.spawn_species",
        not spawn_failures,
        f"All {len(SPAWN_SPECIES_BY_TOKEN)} tokens added exactly the expected species"
        if not spawn_failures
        else f"Spawn failures: {spawn_failures}",
    )
    unknown = _post_command(base_url, "spawn ws4_unknown_species free")
    unknown_ids = {c["id"] for c in unknown.get("state", {}).get("creatures", [])}
    suite.add(
        "live_api.reject_unknown_species",
        unknown.get("ok") is False and unknown_ids == creature_ids,
        f"{unknown.get('output')}; creature IDs unchanged={unknown_ids == creature_ids}",
    )


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Devil Approaches Unified Overhaul black-box acceptance suite")
    parser.add_argument("--static", action="store_true", help="Run static config, provenance, asset, and C++ guard checks")
    parser.add_argument("--style-sheet", action="store_true", help="Run UI_STYLE_SHEET.html asset, content, and headless render checks")
    parser.add_argument("--live-api", action="store_true", help="Run live HTTP runtime API verification checks")
    parser.add_argument("--all", action="store_true", help="Run all three modes (--static, --style-sheet, --live-api)")
    parser.add_argument("--port", type=int, default=None, help="Explicit HTTP runtime API port (default: runtime_api_info.json or 18765)")
    parser.add_argument("--timeout", type=float, default=15.0, help="Timeout in seconds waiting for /api/health in --live-api mode")
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(sys.argv[1:] if argv is None else argv)
    run_static = args.static or args.all
    run_style = args.style_sheet or args.all
    run_live = args.live_api or args.all

    if not (run_static or run_style or run_live):
        run_static = True
        run_style = True

    suite = SuiteRunner()
    if run_static:
        _check_static(suite)
    if run_style:
        _check_style_sheet(suite)
    if run_live:
        port = _resolve_api_port(args.port)
        _check_live_api(suite, port=port, timeout_s=args.timeout)

    return suite.summary()


if __name__ == "__main__":
    raise SystemExit(main())
