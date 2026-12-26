#!/usr/bin/env python3
"""Validate Devil Approaches 10-minute cinematic shot manifest and SRT."""
from __future__ import annotations
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INTRO = ROOT / "cinematics" / "intro"
ASSETS = json.loads((ROOT / "data" / "manifests" / "assets.json").read_text())
ASSET_IDS = {a["asset_id"] for a in ASSETS["assets"]}


def fail(msg: str) -> None:
    print(f"CINEMATIC VALIDATION FAILED: {msg}", file=sys.stderr)
    sys.exit(1)


def main() -> None:
    doc = json.loads((INTRO / "shot_manifest.json").read_text())
    if doc["editorial_fps"] != 24:
        fail("editorial_fps must be 24")
    if doc["total_shots"] != 40 or len(doc["shots"]) != 40:
        fail("Must have exactly 40 shots")
    if doc["editorial_duration_sec"] != 600 or doc["total_editorial_frames"] != 14400:
        fail("Must be exactly 600s / 14,400 editorial frames")

    expected_frame = 0
    for idx, s in enumerate(doc["shots"]):
        sid = f"S{idx + 1:02d}"
        if s["shot_id"] != sid:
            fail(f"Expected shot_id {sid}, got {s['shot_id']}")
        if s["editorial_start_frame"] != expected_frame:
            fail(f"{sid} start frame {s['editorial_start_frame']} != {expected_frame}")
        dur_frames = s["editorial_end_frame_exclusive"] - s["editorial_start_frame"]
        if dur_frames != 360 or s["duration_sec"] != 15:
            fail(f"{sid} must be exactly 15s / 360 frames, got {dur_frames}")
        expected_frame = s["editorial_end_frame_exclusive"]

        prompt_low = s["positive_prompt"].lower()
        if "same as previous" in prompt_low or len(s["positive_prompt"]) < 200:
            fail(f"{sid} positive_prompt is too short or uses banned shorthand")
        for aid in s["approved_asset_ids"]:
            if aid not in ASSET_IDS:
                fail(f"{sid} references unknown asset_id {aid}")
        if s["delivery_spec"] if "delivery_spec" in s else False:
            pass

    if expected_frame != 14400:
        fail(f"Final frame {expected_frame} != 14400")
    if doc["delivery_spec"]["burned_in_captions"] is not False:
        fail("Master must not have burned-in captions")
    if not (INTRO / "intro_en.srt").exists() or (INTRO / "intro_en.srt").stat().st_size < 200:
        fail("Missing or empty intro_en.srt")

    # Verify culminating line in S39
    s39_lines = [d["text"] for d in doc["shots"][38]["dialogue_lines"]]
    if "The Devil approaches." not in s39_lines:
        fail("S39 must culminate with 'The Devil approaches.'")

    print("CINEMATIC VALIDATION PASS: 40/40 standalone shots, 600.0s, 14,400 exact frames @ 24 fps, valid asset refs, SRT present, S39 culminates with 'The Devil approaches.'")


if __name__ == "__main__":
    main()
