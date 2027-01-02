#!/usr/bin/env python3
"""Generate sinister dark-gothic voiceover alerts ("Your dungeon is under attack!",
walls, doors, creatures, heart) plus procedural water-sloshing, iron door clang,
and trap trigger SFX as 48 kHz / 16-bit PCM WAVs ready for UE 5.9 import.
"""
from __future__ import annotations

import array
import math
import os
from pathlib import Path
import random
import subprocess
import tempfile
import wave

OUT_DIR = Path(r"M:\DevilApproaches_Masters\audio\sfx_extra")
SAMPLE_RATE = 48000

VO_LINES = {
    "SFX_VO_UNDER_ATTACK_DUNGEON": "Your dungeon is under attack.",
    "SFX_VO_UNDER_ATTACK_WALLS": "Your walls are being breached.",
    "SFX_VO_UNDER_ATTACK_DOORS": "Your doors are under attack.",
    "SFX_VO_UNDER_ATTACK_UNITS": "Your creatures are under attack.",
    "SFX_VO_UNDER_ATTACK_HEART": "Your dungeon heart is under attack!",
}


def read_wav_mono_float(path: Path) -> tuple[list[float], int]:
    with wave.open(str(path), "rb") as wf:
        ch = wf.getnchannels()
        sw = wf.getsampwidth()
        sr = wf.getframerate()
        raw = wf.readframes(wf.getnframes())
    if sw != 2:
        raise RuntimeError(f"Expected 16-bit WAV from SAPI, got {sw * 8}-bit")
    samples = array.array("h")
    samples.frombytes(raw)
    if ch == 1:
        return [s / 32768.0 for s in samples], sr
    mono = []
    for i in range(0, len(samples), ch):
        mono.append(sum(samples[i : i + ch]) / (ch * 32768.0))
    return mono, sr


def resample_linear(sig: list[float], ratio: float) -> list[float]:
    """Resample by ratio (>1 stretches/lowers pitch; <1 speeds up/raises pitch)."""
    n_in = len(sig)
    if n_in < 2:
        return list(sig)
    n_out = max(1, int(n_in * ratio))
    out = [0.0] * n_out
    inv = 1.0 / ratio
    for i in range(n_out):
        pos = i * inv
        idx = int(pos)
        frac = pos - idx
        if idx + 1 < n_in:
            out[i] = sig[idx] * (1.0 - frac) + sig[idx + 1] * frac
        else:
            out[i] = sig[-1]
    return out


def sinister_demon_dsp(raw_sig: list[float], in_sr: int) -> list[float]:
    """Transform dry TTS speech into a deep, sinister subterranean demon narrator."""
    # First bring to 48 kHz * pitch_factor (1.34 -> 0.746x pitch, deeper & slower)
    base_ratio = (SAMPLE_RATE / float(in_sr)) * 1.34
    main_v = resample_linear(raw_sig, base_ratio)

    # Sub-octave demonic growl layer (1.78 -> ~0.56x pitch, darker)
    sub_ratio = (SAMPLE_RATE / float(in_sr)) * 1.78
    sub_v = resample_linear(raw_sig, sub_ratio)

    # Pad to longest + 0.65s catacomb reverb tail
    tail = int(SAMPLE_RATE * 0.65)
    n = max(len(main_v), len(sub_v)) + tail
    mixed = [0.0] * n

    # One-pole lowpass on sub layer for ominous chest resonance
    lp = 0.0
    for i in range(len(sub_v)):
        lp = lp * 0.88 + sub_v[i] * 0.12
        mixed[i] += lp * 0.42
    for i in range(len(main_v)):
        # Subtle warm dark saturation
        s = math.tanh(main_v[i] * 1.65)
        mixed[i] += s * 0.82

    # Multi-tap subterranean stone cathedral reverb
    taps = [(0.052, 0.32), (0.118, 0.24), (0.195, 0.17), (0.295, 0.12), (0.410, 0.07)]
    wet = list(mixed)
    for delay_s, gain in taps:
        d = int(delay_s * SAMPLE_RATE)
        for i in range(d, n):
            wet[i] += mixed[i - d] * gain

    # Normalize to -1.5 dBFS (~0.84)
    peak = max((abs(x) for x in wet), default=1.0)
    scale = 0.84 / max(peak, 1e-6)
    return [max(-0.98, min(0.98, x * scale)) for x in wet]


def save_wav_48k(path: Path, sig: list[float]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    pcm = array.array("h", (int(max(-32767, min(32767, round(x * 32767.0)))) for x in sig))
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(pcm.tobytes())


def synth_sapi_vo(text: str, tmp_wav: Path) -> None:
    ps = (
        "Add-Type -AssemblyName System.Speech; "
        "$s = New-Object System.Speech.Synthesis.SpeechSynthesizer; "
        "$s.Rate = -2; "
        f"$s.SetOutputToWaveFile('{str(tmp_wav)}'); "
        f"$s.Speak('{text}'); "
        "$s.Dispose();"
    )
    subprocess.run(["powershell.exe", "-NoProfile", "-Command", ps], check=True)


def synth_water_slosh() -> list[float]:
    """Synthesize a crisp 0.42s wading/sloshing footstep in 6 inches of dungeon water."""
    rng = random.Random(20261229)
    n = int(SAMPLE_RATE * 0.42)
    out = [0.0] * n
    bp1, bp2 = 0.0, 0.0
    for i in range(n):
        t = i / SAMPLE_RATE
        # Two-phase foot entry splash + water slosh wake
        env = math.exp(-((t - 0.06) / 0.045) ** 2) * 0.85 + math.exp(-((t - 0.20) / 0.095) ** 2) * 0.55
        white = rng.uniform(-1.0, 1.0)
        # Liquid bandpass modulation
        bp1 = bp1 * 0.82 + white * 0.18
        bp2 = bp2 * 0.94 + bp1 * 0.06
        slosh = (bp1 - bp2) * 3.2
        bubble = 0.25 * math.sin(math.tau * (420.0 + 380.0 * math.sin(t * 28.0)) * t) * math.exp(-t * 9.0)
        out[i] = (slosh + bubble) * env
    peak = max((abs(x) for x in out), default=1.0)
    return [x * (0.78 / max(peak, 1e-6)) for x in out]


def synth_door_clang() -> list[float]:
    """Synthesize heavy iron-bound dungeon door lock/slam clang."""
    n = int(SAMPLE_RATE * 0.55)
    out = [0.0] * n
    for i in range(n):
        t = i / SAMPLE_RATE
        thud = math.sin(math.tau * 78.0 * t) * math.exp(-t * 14.0) * 0.85
        metal = (
            0.45 * math.sin(math.tau * 312.0 * t)
            + 0.30 * math.sin(math.tau * 587.0 * t)
            + 0.18 * math.sin(math.tau * 940.0 * t)
        ) * math.exp(-t * 8.5)
        out[i] = math.tanh((thud + metal) * 1.4)
    peak = max((abs(x) for x in out), default=1.0)
    return [x * (0.82 / max(peak, 1e-6)) for x in out]


def synth_trap_trigger() -> list[float]:
    """Synthesize metallic spring snap + spike impact."""
    rng = random.Random(9001)
    n = int(SAMPLE_RATE * 0.36)
    out = [0.0] * n
    for i in range(n):
        t = i / SAMPLE_RATE
        snap = math.sin(math.tau * (1450.0 * math.exp(-t * 18.0) + 180.0) * t) * math.exp(-t * 18.0)
        noise_burst = rng.uniform(-1.0, 1.0) * math.exp(-t * 24.0) * 0.55
        out[i] = math.tanh((snap + noise_burst) * 1.6)
    peak = max((abs(x) for x in out), default=1.0)
    return [x * (0.82 / max(peak, 1e-6)) for x in out]


def main() -> int:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        for cue, line in VO_LINES.items():
            tmp = Path(td) / f"{cue}_dry.wav"
            synth_sapi_vo(line, tmp)
            dry, sr = read_wav_mono_float(tmp)
            sinister = sinister_demon_dsp(dry, sr)
            dst = OUT_DIR / f"{cue}.wav"
            save_wav_48k(dst, sinister)
            print(f"[VO] Generated {dst.name} ({len(sinister)/SAMPLE_RATE:.2f}s) -> '{line}'")

    for name, fn in (
        ("SFX_WATER_SLOSH_01", synth_water_slosh),
        ("SFX_DOOR_CLANG_01", synth_door_clang),
        ("SFX_TRAP_TRIGGER_01", synth_trap_trigger),
    ):
        sig = fn()
        dst = OUT_DIR / f"{name}.wav"
        save_wav_48k(dst, sig)
        print(f"[SFX] Generated {dst.name} ({len(sig)/SAMPLE_RATE:.2f}s)")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
