#!/usr/bin/env python3
"""Automated QA gate runner for the Devil Approaches First Playable release.

Checks:
  1. Manifest, cinematic, audio validators & Alfred batch unit tests
  2. Core C++20 deterministic simulation tests via WSL (tools/run_core_tests.sh)
  3. Presence & non-zero size of 8 SFX WAV masters (from audio_catalog.json)
  4. Presence & non-zero size of 4 cleared rigged FBXs (C02, C03, C04, C05)
  5. Explicit provenance check confirming CHR_C06_DEVIL_GATE_MASTER is NOT in
     the active GLB_FILES import list of tools/ue5_import_alfred_glbs.py

Writes structured JSON report to:
  unreal/DevilApproaches/Saved/QA/first_playable_qa_report.json
Exits 0 only if all checks pass.
"""
from __future__ import annotations

import ast
import datetime as dt
import json
import os
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parent.parent
REPORT_PATH = REPO_ROOT / "unreal" / "DevilApproaches" / "Saved" / "QA" / "first_playable_qa_report.json"

DEFAULT_AUDIO_ROOT = Path(os.environ.get("DEVIL_AUDIO_ROOT", r"M:\DevilApproaches_Masters\audio"))
DEFAULT_RIGGED_ROOT = Path(os.environ.get("DEVIL_RIGGED_ROOT", r"M:\DevilApproaches_Masters\rigged"))
AUDIO_CATALOG_PATH = REPO_ROOT / "data" / "manifests" / "audio_catalog.json"
IMPORT_SCRIPT_PATH = REPO_ROOT / "tools" / "ue5_import_alfred_glbs.py"

CLEARED_RIGGED_FBXS = [
    ("C02", "CHR_C02_COMMANDER_MASTER.fbx"),
    ("C03", "CHR_C03_ARCHIVIST_MASTER.fbx"),
    ("C04", "CHR_C04_OVERSEER_MASTER.fbx"),
    ("C05", "CHR_C05_ENVOY_MASTER.fbx"),
]

HELD_PROVENANCE_TOKEN = "CHR_C06_DEVIL_GATE_MASTER"


def _tail(text: str, max_lines: int = 25) -> str:
    lines = text.strip().splitlines()
    if len(lines) <= max_lines:
        return "\n".join(lines)
    return "\n".join(lines[-max_lines:])


def run_cmd_check(name: str, cmd: list[str], cwd: Path = REPO_ROOT, timeout_s: int = 300) -> dict[str, Any]:
    t0 = time.monotonic()
    try:
        proc = subprocess.run(
            cmd,
            cwd=str(cwd),
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout_s,
        )
        duration = round(time.monotonic() - t0, 3)
        passed = proc.returncode == 0
        return {
            "name": name,
            "passed": passed,
            "exit_code": proc.returncode,
            "duration_s": duration,
            "command": " ".join(cmd),
            "stdout_tail": _tail(proc.stdout),
            "stderr_tail": _tail(proc.stderr),
        }
    except FileNotFoundError as exc:
        return {
            "name": name,
            "passed": False,
            "exit_code": -1,
            "duration_s": round(time.monotonic() - t0, 3),
            "command": " ".join(cmd),
            "error": str(exc),
        }
    except subprocess.TimeoutExpired:
        return {
            "name": name,
            "passed": False,
            "exit_code": -1,
            "duration_s": round(time.monotonic() - t0, 3),
            "command": " ".join(cmd),
            "error": f"Timed out after {timeout_s}s",
        }


def check_sfx_wavs() -> dict[str, Any]:
    t0 = time.monotonic()
    items: list[dict[str, Any]] = []
    missing: list[str] = []
    empty: list[str] = []

    if not AUDIO_CATALOG_PATH.is_file():
        return {
            "name": "sfx_wavs_presence",
            "passed": False,
            "duration_s": round(time.monotonic() - t0, 3),
            "error": f"Missing audio catalog: {AUDIO_CATALOG_PATH}",
        }

    catalog = json.loads(AUDIO_CATALOG_PATH.read_text(encoding="utf-8"))
    sfx_entries = catalog.get("sfx", [])
    for entry in sfx_entries:
        sid = entry["id"]
        wav_path = DEFAULT_AUDIO_ROOT / entry["delivery_relpath"]
        exists = wav_path.is_file()
        size = wav_path.stat().st_size if exists else 0
        ok = exists and size > 0
        if not exists:
            missing.append(str(wav_path))
        elif size == 0:
            empty.append(str(wav_path))
        items.append({"id": sid, "path": str(wav_path), "exists": exists, "size_bytes": size, "passed": ok})

    passed = len(sfx_entries) == 8 and not missing and not empty
    return {
        "name": "sfx_wavs_presence",
        "passed": passed,
        "duration_s": round(time.monotonic() - t0, 3),
        "expected_count": 8,
        "found_count": sum(1 for i in items if i["passed"]),
        "audio_root": str(DEFAULT_AUDIO_ROOT),
        "missing": missing,
        "empty": empty,
        "items": items,
    }


def check_rigged_fbxs() -> dict[str, Any]:
    t0 = time.monotonic()
    items: list[dict[str, Any]] = []
    missing: list[str] = []
    empty: list[str] = []

    for cid, fname in CLEARED_RIGGED_FBXS:
        fbx_path = DEFAULT_RIGGED_ROOT / fname
        exists = fbx_path.is_file()
        size = fbx_path.stat().st_size if exists else 0
        ok = exists and size > 0
        if not exists:
            missing.append(str(fbx_path))
        elif size == 0:
            empty.append(str(fbx_path))
        items.append({"id": cid, "filename": fname, "path": str(fbx_path), "exists": exists, "size_bytes": size, "passed": ok})

    passed = len(CLEARED_RIGGED_FBXS) == 4 and not missing and not empty
    return {
        "name": "rigged_fbxs_presence",
        "passed": passed,
        "duration_s": round(time.monotonic() - t0, 3),
        "expected_count": 4,
        "found_count": sum(1 for i in items if i["passed"]),
        "rigged_root": str(DEFAULT_RIGGED_ROOT),
        "missing": missing,
        "empty": empty,
        "items": items,
    }


def check_c06_provenance_exclusion() -> dict[str, Any]:
    """Verify CHR_C06_DEVIL_GATE_MASTER is NOT in GLB_FILES active import list."""
    t0 = time.monotonic()
    if not IMPORT_SCRIPT_PATH.is_file():
        return {
            "name": "provenance_c06_excluded",
            "passed": False,
            "duration_s": round(time.monotonic() - t0, 3),
            "error": f"Missing import script: {IMPORT_SCRIPT_PATH}",
        }

    source = IMPORT_SCRIPT_PATH.read_text(encoding="utf-8")
    tree = ast.parse(source, filename=str(IMPORT_SCRIPT_PATH))

    glb_files: list[str] = []
    held_assets: list[str] = []
    found_glb_files_var = False

    for node in tree.body:
        if isinstance(node, ast.Assign):
            for target in node.targets:
                if isinstance(target, ast.Name) and target.id == "GLB_FILES":
                    found_glb_files_var = True
                    val = ast.literal_eval(node.value)
                    glb_files = [str(x) for x in val]
                elif isinstance(target, ast.Name) and target.id == "HELD_ASSETS":
                    val = ast.literal_eval(node.value)
                    held_assets = [str(x) for x in val]

    in_active_list = [f for f in glb_files if HELD_PROVENANCE_TOKEN in f]
    passed = found_glb_files_var and not in_active_list
    note = (
        f"{HELD_PROVENANCE_TOKEN} is excluded from active GLB_FILES import list"
        if passed
        else f"{HELD_PROVENANCE_TOKEN} FOUND in active GLB_FILES import list or GLB_FILES missing"
    )
    if passed and any(HELD_PROVENANCE_TOKEN in h for h in held_assets):
        note += " (explicitly listed in HELD_ASSETS guard set)"

    return {
        "name": "provenance_c06_excluded",
        "passed": passed,
        "duration_s": round(time.monotonic() - t0, 3),
        "script": str(IMPORT_SCRIPT_PATH),
        "glb_files_count": len(glb_files),
        "active_matches": in_active_list,
        "held_assets": held_assets,
        "note": note,
    }


def main() -> int:
    py = sys.executable
    checks: list[dict[str, Any]] = [
        run_cmd_check("validate_manifests", [py, "tools/validate_manifests.py"]),
        run_cmd_check("validate_cinematic", [py, "tools/validate_cinematic.py"]),
        run_cmd_check("validate_audio", [py, "tools/validate_audio.py"]),
        run_cmd_check("test_alfred_batch", [py, "tests/test_alfred_batch.py"]),
        run_cmd_check(
            "run_core_tests_wsl",
            ["wsl", "bash", "-lc", "cd /mnt/c/Dev/DevilApproaches && bash tools/run_core_tests.sh"],
            timeout_s=300,
        ),
        check_sfx_wavs(),
        check_rigged_fbxs(),
        check_c06_provenance_exclusion(),
    ]

    passed_count = sum(1 for c in checks if c["passed"])
    total_count = len(checks)
    all_passed = passed_count == total_count

    report: dict[str, Any] = {
        "suite": "first_playable_qa",
        "timestamp_utc": dt.datetime.now(dt.timezone.utc).isoformat(),
        "repo_root": str(REPO_ROOT),
        "overall_status": "PASS" if all_passed else "FAIL",
        "passed_count": passed_count,
        "total_count": total_count,
        "checks": checks,
    }

    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")

    print("=" * 72)
    print("Devil Approaches - First Playable QA Gate Summary")
    print("=" * 72)
    for c in checks:
        tag = "PASS" if c["passed"] else "FAIL"
        extra = ""
        if c["name"] in ("sfx_wavs_presence", "rigged_fbxs_presence"):
            extra = f" ({c.get('found_count', 0)}/{c.get('expected_count', 0)})"
        elif c["name"] == "provenance_c06_excluded":
            extra = f" ({c.get('note', '')})"
        print(f"  [{tag}] {c['name']:28s} {c.get('duration_s', 0):6.2f}s{extra}")
        if not c["passed"]:
            if c.get("missing"):
                for m in c["missing"]:
                    print(f"         missing: {m}")
            if c.get("error"):
                print(f"         error:   {c['error']}")
            if c.get("stderr_tail"):
                print(f"         stderr:  {c['stderr_tail'].splitlines()[-1]}")

    print("-" * 72)
    print(f"Overall: {report['overall_status']} ({passed_count}/{total_count} checks passed)")
    print(f"Report : {REPORT_PATH}")
    return 0 if all_passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
