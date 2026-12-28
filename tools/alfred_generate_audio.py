#!/usr/bin/env python3
"""Resumable, hash-verified First Playable audio pipeline for Devil Approaches.

Lanes:
  sfx   - Original procedural/synthesized one-shot SFX (Python + FFmpeg -> 48 kHz / 24-bit WAV).
          100% original, zero third-party licensing risk.
  voice - Staged Kokoro-82M CPU audition jobs using role IDs (C02-C05) while ADR-009 is pending.
          (Stays staged/blocked until the pinned Kokoro CPU runner endpoint is provisioned.)
  score - Staged ACE-Step 1.5 (:7860) original score cues.
          (Stays staged/blocked until 72-param API contract + weight/terms approval are captured.)

Modes:
  --mode plan : zero writes, prints full staged job manifest & recipe hashes.
  --mode run  : executes cleared runnable jobs, skips unchanged hash-matched outputs,
                stores native + FFmpeg 48 kHz/24-bit delivery WAVs with SHA-256 ledger.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import random
import shutil
import struct
import subprocess
import wave
from pathlib import Path
from typing import Any

SAMPLE_RATE = 48000

SFX_RECIPES: list[dict[str, Any]] = [
    {"id": "SFX_DIG_STRIKE_01", "seed": 61001, "duration_s": 0.35, "synth": "pick_strike", "desc": "Iron pickaxe strike on damp limestone"},
    {"id": "SFX_ORE_DROP_01", "seed": 61002, "duration_s": 0.45, "synth": "ore_clink", "desc": "Extracted iron/amber ore crystal clink"},
    {"id": "SFX_CLAIM_CHIME_01", "seed": 61003, "duration_s": 0.85, "synth": "iron_chime", "desc": "Dark gothic tile claim harmonic chime"},
    {"id": "SFX_ROOM_BUILD_01", "seed": 61004, "duration_s": 0.55, "synth": "stone_thunk", "desc": "Heavy stone masonry placement thunk"},
    {"id": "SFX_COIN_DEPOSIT_01", "seed": 61005, "duration_s": 0.30, "synth": "coin_clink", "desc": "Treasury gold coin deposit"},
    {"id": "SFX_RAID_HORN_01", "seed": 61006, "duration_s": 2.60, "synth": "war_horn", "desc": "Brooding gothic raid telegraph horn swell"},
    {"id": "SFX_UI_CLICK_01", "seed": 61007, "duration_s": 0.09, "synth": "ui_click", "desc": "Crisp muted slate/iron UI click"},
    {"id": "SFX_ERROR_BUZZ_01", "seed": 61008, "duration_s": 0.28, "synth": "error_thud", "desc": "Low muted error feedback tone"},
]

VOICE_PILOT_JOBS: list[dict[str, Any]] = [
    {"id": "VO_PILOT_C02_01", "role_id": "C02", "provider": "kokoro_82m_cpu", "text": "The gate holds. Fortify the eastern shaft before the next horn sounds.", "status": "staged_pending_kokoro_cpu"},
    {"id": "VO_PILOT_C03_01", "role_id": "C03", "provider": "kokoro_82m_cpu", "text": "We dug deeper than the ledger permitted. Record the cost before the stone forgets.", "status": "staged_pending_kokoro_cpu"},
    {"id": "VO_PILOT_C04_01", "role_id": "C04", "provider": "kokoro_82m_cpu", "text": "Ore vein struck, boss. Give the crew bread and dry beds and they'll keep swinging.", "status": "staged_pending_kokoro_cpu"},
    {"id": "VO_PILOT_C05_01", "role_id": "C05", "provider": "kokoro_82m_cpu", "text": "The surface court counts your debts in iron, not promises.", "status": "staged_pending_kokoro_cpu"},
]

SCORE_PILOT_JOBS: list[dict[str, Any]] = [
    {"id": "MUS_PILOT_CALM_01", "provider": "ace_step_1_5_7860", "target_s": 60, "loop": True, "mood": "Sparse dark gothic cello, distant cathedral iron drone, slow hearth pulse", "status": "staged_pending_contract_and_terms"},
]


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def recipe_hash(recipe: dict[str, Any]) -> str:
    return sha256_bytes(json.dumps(recipe, sort_keys=True, separators=(",", ":")).encode("utf-8"))


def synth_samples(kind: str, duration_s: float, seed: int) -> list[float]:
    rng = random.Random(seed)
    n = int(SAMPLE_RATE * duration_s)
    out = [0.0] * n
    for i in range(n):
        t = i / SAMPLE_RATE
        env = 1.0
        val = 0.0
        if kind == "pick_strike":
            noise = (rng.random() * 2.0 - 1.0) * math.exp(-t * 28.0)
            ring = math.sin(2 * math.pi * 1950 * t) * math.exp(-t * 18.0) * 0.45
            thud = math.sin(2 * math.pi * 120 * t * math.exp(-t * 4.0)) * math.exp(-t * 14.0) * 0.7
            val = noise * 0.5 + ring + thud
        elif kind == "ore_clink":
            f1 = 2320.0
            f2 = 3480.0
            val = (math.sin(2 * math.pi * f1 * t) * 0.5 + math.sin(2 * math.pi * f2 * t) * 0.35) * math.exp(-t * 9.0)
            val += (rng.random() * 2.0 - 1.0) * math.exp(-t * 45.0) * 0.25
        elif kind == "iron_chime":
            val = (
                math.sin(2 * math.pi * 220 * t) * 0.45
                + math.sin(2 * math.pi * 330 * t) * 0.30
                + math.sin(2 * math.pi * 660 * t) * 0.18
                + math.sin(2 * math.pi * 110 * t) * 0.25
            ) * min(1.0, t / 0.015) * math.exp(-t * 3.1)
        elif kind == "stone_thunk":
            noise = (rng.random() * 2.0 - 1.0) * math.exp(-t * 22.0) * 0.4
            body = math.sin(2 * math.pi * (88.0 - 38.0 * t) * t) * math.exp(-t * 9.5) * 0.85
            val = noise + body
        elif kind == "coin_clink":
            val = (
                math.sin(2 * math.pi * 4186 * t) * 0.4
                + math.sin(2 * math.pi * 5274 * t) * 0.35
                + math.sin(2 * math.pi * 6645 * t) * 0.15
            ) * math.exp(-t * 16.0)
        elif kind == "war_horn":
            attack = min(1.0, t / 0.35)
            release = min(1.0, max(0.0, (duration_s - t) / 0.55))
            env = attack * release
            f = 73.42 + 1.2 * math.sin(2 * math.pi * 2.3 * t)
            val = (
                math.sin(2 * math.pi * f * t) * 0.5
                + math.sin(2 * math.pi * f * 2 * t) * 0.32
                + math.sin(2 * math.pi * f * 3 * t) * 0.18
                + (rng.random() * 2.0 - 1.0) * 0.04
            ) * env
        elif kind == "ui_click":
            val = (math.sin(2 * math.pi * 680 * t) * 0.55 + (rng.random() * 2.0 - 1.0) * 0.35) * math.exp(-t * 58.0)
        elif kind == "error_thud":
            val = (math.sin(2 * math.pi * 110 * t) * 0.6 + math.sin(2 * math.pi * 116.5 * t) * 0.4) * math.exp(-t * 8.0)
        out[i] = max(-0.98, min(0.98, val * 0.85))
    return out


def write_pcm16_wav(path: Path, samples: list[float]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for s in samples:
            frames.extend(struct.pack("<h", int(max(-32767, min(32767, s * 32767.0)))))
        wf.writeframes(bytes(frames))


def convert_to_24bit_wav(native_path: Path, delivery_path: Path) -> str:
    delivery_path.parent.mkdir(parents=True, exist_ok=True)
    ffmpeg = shutil.which("ffmpeg")
    if ffmpeg:
        subprocess.run(
            [ffmpeg, "-y", "-i", str(native_path), "-ar", str(SAMPLE_RATE), "-ac", "1", "-c:a", "pcm_s24le", str(delivery_path)],
            check=True,
            capture_output=True,
        )
        return "ffmpeg_pcm_s24le_48k"
    shutil.copy2(native_path, delivery_path)
    return "python_pcm_s16le_48k_fallback"


def run_sfx(out_root: Path, ledger: dict[str, Any]) -> tuple[int, int]:
    native_dir = out_root / "native" / "sfx"
    delivery_dir = out_root / "delivery" / "sfx"
    created = 0
    reused = 0
    for rec in SFX_RECIPES:
        rh = recipe_hash(rec)
        existing = ledger["jobs"].get(rec["id"])
        delivery_path = delivery_dir / f"{rec['id']}.wav"
        native_path = native_dir / f"{rec['id']}_native.wav"
        if existing and existing.get("recipe_hash") == rh and delivery_path.exists():
            if sha256_file(delivery_path) == existing.get("delivery_sha256"):
                print(f"[REUSE] {rec['id']} (recipe & file hash match)")
                reused += 1
                continue
        samples = synth_samples(rec["synth"], rec["duration_s"], rec["seed"])
        write_pcm16_wav(native_path, samples)
        codec = convert_to_24bit_wav(native_path, delivery_path)
        ledger["jobs"][rec["id"]] = {
            "id": rec["id"],
            "lane": "sfx",
            "status": "reviewing",
            "provider": "procedural_python_ffmpeg",
            "license": "original_procedural_cc0_internal",
            "recipe_hash": rh,
            "seed": rec["seed"],
            "codec": codec,
            "native_path": str(native_path),
            "native_sha256": sha256_file(native_path),
            "delivery_path": str(delivery_path),
            "delivery_sha256": sha256_file(delivery_path),
        }
        print(f"[GEN SFX] {rec['id']} -> {delivery_path.name} ({codec}, sha256={ledger['jobs'][rec['id']]['delivery_sha256'][:12]}...)")
        created += 1
    return created, reused


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--mode", choices=["plan", "run"], default="plan")
    parser.add_argument("--lane", choices=["sfx", "voice", "score", "all"], default="all")
    parser.add_argument("--out-root", default=os.environ.get("DEVIL_AUDIO_ROOT", r"M:\DevilApproaches_Masters\audio"))
    args = parser.parse_args()

    out_root = Path(args.out_root)
    ledger_path = out_root / "audio_ledger.json"

    if args.mode == "plan":
        plan = {
            "sfx_jobs": [{"id": r["id"], "recipe_hash": recipe_hash(r), "provider": "procedural_python_ffmpeg", "status": "ready"} for r in SFX_RECIPES],
            "voice_pilot_jobs": VOICE_PILOT_JOBS,
            "score_pilot_jobs": SCORE_PILOT_JOBS,
        }
        print(json.dumps(plan, indent=2))
        return 0

    out_root.mkdir(parents=True, exist_ok=True)
    ledger: dict[str, Any] = {"schema_version": "1.0.0", "jobs": {}}
    if ledger_path.exists():
        ledger = json.loads(ledger_path.read_text(encoding="utf-8"))

    created = reused = 0
    if args.lane in ("sfx", "all"):
        c, r = run_sfx(out_root, ledger)
        created += c
        reused += r
    if args.lane in ("voice", "all"):
        for vj in VOICE_PILOT_JOBS:
            print(f"[STAGED] {vj['id']} ({vj['status']})")
    if args.lane in ("score", "all"):
        for sj in SCORE_PILOT_JOBS:
            print(f"[STAGED] {sj['id']} ({sj['status']})")

    tmp = ledger_path.with_suffix(".tmp")
    tmp.write_text(json.dumps(ledger, indent=2) + "\n", encoding="utf-8")
    tmp.replace(ledger_path)
    print(f"\nAudio batch complete: created={created}, reused={reused}, ledger={ledger_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
