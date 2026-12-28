#!/usr/bin/env python3
"""Validate Devil Approaches audio catalog, ACE-Step contract, WAV masters, and SHA-256 ledger."""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import struct
import sys
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_CATALOG = REPO_ROOT / "data" / "manifests" / "audio_catalog.json"
DEFAULT_CONTRACT = REPO_ROOT / "data" / "manifests" / "ace_step_contract.json"
DEFAULT_AUDIO_ROOT = Path(os.environ.get("DEVIL_AUDIO_ROOT", r"M:\DevilApproaches_Masters\audio"))


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_wav(path: Path) -> dict[str, Any]:
    """Parse PCM WAV (including 24-bit PCM and WAVE_FORMAT_EXTENSIBLE) with stdlib only."""
    data = path.read_bytes()
    if len(data) < 44 or data[0:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError(f"{path}: not a valid RIFF/WAVE file")

    pos = 12
    fmt: dict[str, Any] | None = None
    pcm_data: bytes | None = None

    while pos + 8 <= len(data):
        chunk_id = data[pos : pos + 4]
        chunk_size = struct.unpack_from("<I", data, pos + 4)[0]
        chunk_start = pos + 8
        chunk_end = chunk_start + chunk_size
        if chunk_end > len(data):
            raise ValueError(f"{path}: truncated chunk {chunk_id!r}")

        if chunk_id == b"fmt ":
            if chunk_size < 16:
                raise ValueError(f"{path}: invalid fmt chunk size {chunk_size}")
            audio_format, channels, sample_rate, byte_rate, block_align, bits_per_sample = struct.unpack_from(
                "<HHIIHH", data, chunk_start
            )
            subformat_guid = None
            if audio_format == 0xFFFE and chunk_size >= 40:
                valid_bits = struct.unpack_from("<H", data, chunk_start + 18)[0]
                subformat_guid = data[chunk_start + 24 : chunk_start + 40]
                bits_per_sample = valid_bits or bits_per_sample
                # KSDATAFORMAT_SUBTYPE_PCM
                is_pcm = subformat_guid == b"\x01\x00\x00\x00\x00\x00\x10\x00\x80\x00\x00\xaa\x00\x38\x9b\x71"
            else:
                is_pcm = audio_format == 1
            fmt = {
                "audio_format": audio_format,
                "is_pcm": is_pcm,
                "channels": channels,
                "sample_rate": sample_rate,
                "byte_rate": byte_rate,
                "block_align": block_align,
                "bits_per_sample": bits_per_sample,
            }
        elif chunk_id == b"data":
            pcm_data = data[chunk_start:chunk_end]

        pos = chunk_end + (chunk_size & 1)

    if fmt is None or pcm_data is None:
        raise ValueError(f"{path}: missing fmt or data chunk")
    if not fmt["is_pcm"]:
        raise ValueError(f"{path}: unsupported non-PCM audio format {fmt['audio_format']}")

    bps = fmt["bits_per_sample"]
    ch = fmt["channels"]
    sr = fmt["sample_rate"]
    sample_width = bps // 8
    frame_size = sample_width * ch
    if frame_size <= 0 or sr <= 0:
        raise ValueError(f"{path}: invalid frame_size={frame_size} or sample_rate={sr}")
    num_frames = len(pcm_data) // frame_size
    duration_s = num_frames / sr

    peak = 0.0
    if bps == 24:
        full_scale = float(1 << 23)
        for i in range(0, num_frames * frame_size, 3):
            b0, b1, b2 = pcm_data[i], pcm_data[i + 1], pcm_data[i + 2]
            val = b0 | (b1 << 8) | (b2 << 16)
            if val & 0x800000:
                val -= 1 << 24
            mag = abs(val) / full_scale
            if mag > peak:
                peak = mag
    elif bps == 16:
        full_scale = float(1 << 15)
        for (val,) in struct.iter_unpack("<h", pcm_data[: num_frames * frame_size]):
            mag = abs(val) / full_scale
            if mag > peak:
                peak = mag
    else:
        raise ValueError(f"{path}: unsupported PCM bit depth {bps}")

    peak_dbfs = 20.0 * math.log10(peak) if peak > 0.0 else float("-inf")
    return {
        **fmt,
        "num_frames": num_frames,
        "duration_s": duration_s,
        "peak_linear": peak,
        "peak_dbfs": peak_dbfs,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--catalog", type=Path, default=DEFAULT_CATALOG)
    parser.add_argument("--contract", type=Path, default=DEFAULT_CONTRACT)
    parser.add_argument("--audio-root", type=Path, default=DEFAULT_AUDIO_ROOT)
    parser.add_argument("--duration-tolerance", type=float, default=0.05)
    args = parser.parse_args()

    errors: list[str] = []

    if not args.catalog.exists():
        errors.append(f"Missing audio catalog: {args.catalog}")
        catalog: dict[str, Any] = {}
    else:
        catalog = json.loads(args.catalog.read_text(encoding="utf-8"))

    target_fmt = catalog.get("target_master_format", {})
    exp_sr = int(target_fmt.get("sample_rate_hz", 48000))
    exp_bd = int(target_fmt.get("bit_depth", 24))

    sfx_list = catalog.get("sfx", [])
    vo_list = catalog.get("voice_pilots", [])
    music_list = catalog.get("music_states", [])

    if len(sfx_list) != 8:
        errors.append(f"Expected 8 SFX entries in catalog, found {len(sfx_list)}")
    if len(vo_list) != 4:
        errors.append(f"Expected 4 voice pilot entries in catalog, found {len(vo_list)}")
    vo_roles = [v.get("role_id") for v in vo_list]
    if vo_roles != ["C02", "C03", "C04", "C05"]:
        errors.append(f"Expected voice pilot roles ['C02', 'C03', 'C04', 'C05'], found {vo_roles}")
    expected_states = ["MainMenu", "Intro", "Calm", "Explore", "Tension", "Combat", "Victory", "Defeat"]
    music_states = [m.get("state") for m in music_list]
    if music_states != expected_states:
        errors.append(f"Expected music states {expected_states}, found {music_states}")

    # Validate ACE-Step contract
    contract_summary = "MISSING"
    if not args.contract.exists():
        errors.append(f"Missing ACE-Step contract: {args.contract}")
    else:
        contract = json.loads(args.contract.read_text(encoding="utf-8"))
        pcount = len(contract.get("parameters", []))
        if contract.get("endpoint") != "/generation_wrapper":
            errors.append(f"ACE-Step contract endpoint mismatch: {contract.get('endpoint')}")
        if pcount != 72:
            errors.append(f"ACE-Step contract expected 72 parameters, found {pcount}")
        contract_summary = f"{contract.get('endpoint')} ({pcount} params, {len(contract.get('returns', []))} returns)"

    # Validate ledger & SFX WAV masters
    ledger_path = args.audio_root / "audio_ledger.json"
    if not ledger_path.exists():
        errors.append(f"Missing audio ledger: {ledger_path}")
        ledger: dict[str, Any] = {"jobs": {}}
    else:
        ledger = json.loads(ledger_path.read_text(encoding="utf-8"))

    jobs = ledger.get("jobs", {})
    print(f"Validating audio root: {args.audio_root}")
    print(f"ACE-Step contract:     {contract_summary}")
    print(f"Catalog counts:        SFX={len(sfx_list)}, VO={len(vo_list)}, Music={len(music_list)}")
    print()

    for entry in sfx_list:
        sid = entry["id"]
        wav_path = args.audio_root / entry["delivery_relpath"]
        job = jobs.get(sid)
        if job is None:
            errors.append(f"{sid}: missing from audio_ledger.json")
            continue
        if job.get("codec") != "ffmpeg_pcm_s24le_48k":
            errors.append(f"{sid}: ledger codec is {job.get('codec')!r}, expected 'ffmpeg_pcm_s24le_48k'")
        if not wav_path.exists():
            errors.append(f"{sid}: missing delivery WAV {wav_path}")
            continue

        actual_sha = sha256_file(wav_path)
        expected_sha = job.get("delivery_sha256")
        if actual_sha != expected_sha:
            errors.append(f"{sid}: SHA-256 mismatch (actual={actual_sha[:12]}... ledger={str(expected_sha)[:12]}...)")

        try:
            info = parse_wav(wav_path)
        except Exception as exc:
            errors.append(f"{sid}: WAV parse error: {exc}")
            continue

        ok = True
        if info["sample_rate"] != exp_sr:
            errors.append(f"{sid}: sample rate {info['sample_rate']} Hz != {exp_sr} Hz")
            ok = False
        if info["bits_per_sample"] != exp_bd:
            errors.append(f"{sid}: bit depth {info['bits_per_sample']}-bit != {exp_bd}-bit")
            ok = False
        if info["channels"] != entry["channels"]:
            errors.append(f"{sid}: channels {info['channels']} != {entry['channels']}")
            ok = False
        if info["peak_linear"] <= 0.001 or info["peak_linear"] > 1.0:
            errors.append(f"{sid}: peak amplitude out of bounds ({info['peak_linear']:.4f} / {info['peak_dbfs']:.2f} dBFS)")
            ok = False
        if abs(info["duration_s"] - entry["duration_s"]) > args.duration_tolerance:
            errors.append(
                f"{sid}: duration {info['duration_s']:.3f}s differs from expected {entry['duration_s']:.3f}s"
            )
            ok = False

        status_tag = "OK" if ok else "FAIL"
        print(
            f"  [{status_tag}] {sid:20s} {info['sample_rate']} Hz / {info['bits_per_sample']}-bit / "
            f"{info['channels']}ch / {info['duration_s']:.3f}s / peak={info['peak_dbfs']:+.2f} dBFS / "
            f"sha256={actual_sha[:12]}"
        )

    print()
    if errors:
        print(f"VALIDATION FAILED ({len(errors)} error(s)):")
        for err in errors:
            print(f"  - {err}")
        return 1

    print(
        f"VALIDATION PASSED: {len(sfx_list)} SFX WAV masters (48 kHz / 24-bit pcm_s24le, SHA-256 verified), "
        f"{len(vo_list)} VO pilots staged, {len(music_list)} music states catalogued, ACE-Step 72-param contract verified."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
