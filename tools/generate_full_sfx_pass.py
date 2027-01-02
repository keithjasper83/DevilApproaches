#!/usr/bin/env python3
"""Generate the complete Devil Approaches SFX pass:
  - 150 unique character click/reaction WAVs (5 per character x 30 characters)
  - 36 world, foley, door, water, mining, gold, combat, trap, heart, and UI WAVs

All output as 48 kHz / 16-bit mono PCM WAVs in M:/DevilApproaches_Masters/audio/sfx_full_pass.
"""
from __future__ import annotations

import array
import math
import os
from pathlib import Path
import random
import wave

OUT_DIR = Path(r"M:\DevilApproaches_Masters\audio\sfx_full_pass")
SR = 48000

# All 30 character folders in Content/DevilApproaches/Characters/
# (cid, base_freq_hz, timbre: "demon"|"imp"|"brute"|"stalker"|"scribe"|"arbalest"|"marshal"|"sapper"|"smith"|"alchemist"|"warden"|"hound"|"weaver"|"pionier"|"seer"|"pyre"|"soldier"|"archer"|"caster"|"tank"|"boss_bell"|"boss_root"|"boss_cinder"|"boss_choir"|"boss_salt"|"boss_maw"|"boss_ossuary"|"boss_moth"|"boss_saint"|"boss_sovereign")
CHARACTER_PROFILES = [
    ("DEVIL_OVERLORD", 78.0, "demon"),
    ("CHR_C02_COMMANDER_MASTER", 115.0, "marshal"),
    ("CHR_C03_ARCHIVIST_MASTER", 165.0, "scribe"),
    ("CHR_C04_OVERSEER_MASTER", 105.0, "warden"),
    ("CHR_C05_ENVOY_MASTER", 190.0, "weaver"),
    ("CREW_01_DELVER", 240.0, "imp"),
    ("CREW_02_IRONCLAD", 96.0, "brute"),
    ("CREW_03_VEIN_STALKER", 210.0, "stalker"),
    ("CREW_04_GLYPH_SCRIBE", 175.0, "scribe"),
    ("CREW_05_CINDER_ARBALEST", 155.0, "arbalest"),
    ("CREW_06_ASH_MARSHAL", 118.0, "marshal"),
    ("CREW_07_DEEP_SAPPER", 145.0, "sapper"),
    ("CREW_08_RUNESMITH", 108.0, "smith"),
    ("CREW_09_BLIGHT_ALCHEMIST", 198.0, "alchemist"),
    ("CREW_10_CRYPT_WARDEN", 112.0, "warden"),
    ("CREW_11_HOUND_MASTER", 136.0, "hound"),
    ("CREW_12_VEIL_WEAVER", 225.0, "weaver"),
    ("CREW_13_IRON_PIONIER", 128.0, "pionier"),
    ("CREW_14_OMEN_SEER", 205.0, "seer"),
    ("CREW_15_PYRE_EXECUTIONER", 92.0, "pyre"),
    ("ENEMY_SOLDIER", 142.0, "soldier"),
    ("ENEMY_ARCHER", 185.0, "archer"),
    ("ENEMY_SPELLCASTER", 168.0, "caster"),
    ("ENEMY_TANK", 88.0, "tank"),
    ("BOSS_10_BELLBACK", 72.0, "boss_bell"),
    ("BOSS_20_ROOT_WIDOW", 130.0, "boss_root"),
    ("BOSS_30_CINDER_GRAZER", 82.0, "boss_cinder"),
    ("BOSS_40_CHOIR_OF_TEETH", 260.0, "boss_choir"),
    ("BOSS_50_SALT_REGENT", 104.0, "boss_salt"),
    ("BOSS_60_LANTERN_MAW", 94.0, "boss_maw"),
    ("BOSS_70_OSSUARY_ENGINE", 116.0, "boss_ossuary"),
    ("BOSS_80_CROWN_OF_MOTHS", 245.0, "boss_moth"),
    ("BOSS_90_UNDERTOW_SAINT", 80.0, "boss_saint"),
    ("BOSS_100_HOLLOW_SOVEREIGN", 66.0, "boss_sovereign"),
]


def save_wav(path: Path, sig: list[float]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    peak = max((abs(x) for x in sig), default=1.0)
    if peak < 1e-5:
        raise RuntimeError(f"Generated silent WAV: {path}")
    scale = 0.84 / peak
    pcm = array.array("h", (int(max(-32767, min(32767, round(x * scale * 32767.0)))) for x in sig))
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm.tobytes())


def add_reverb(sig: list[float], wet_mix: float = 0.25) -> list[float]:
    n = len(sig)
    out = list(sig)
    taps = [(0.028, 0.35), (0.067, 0.24), (0.115, 0.16), (0.185, 0.09)]
    for d_s, g in taps:
        d = int(d_s * SR)
        for i in range(d, n):
            out[i] += sig[i - d] * g * wet_mix
    return out


def synth_character_variant(cid: str, base_hz: float, timbre: str, variant_idx: int) -> list[float]:
    rng = random.Random(hash((cid, variant_idx)) & 0xFFFFFFFF)
    dur = 0.34 + 0.06 * (variant_idx % 3)
    n = int(SR * dur)
    out = [0.0] * n

    # Pitch contour per variant (1=alert rise, 2=affirmative drop, 3=growl/hiss, 4=gear-accent, 5=eager double-tap)
    pitch_mults = [1.00, 0.92, 1.08, 0.86, 1.14]
    f0 = base_hz * pitch_mults[variant_idx]

    # Gear/foley accent parameters
    metallic_timbres = {"brute", "smith", "pionier", "soldier", "tank", "boss_bell", "boss_ossuary", "arbalest", "warden"}
    airy_timbres = {"stalker", "weaver", "archer", "boss_moth", "boss_root", "alchemist", "pyre"}
    chime_timbres = {"scribe", "seer", "caster", "boss_choir", "boss_salt", "boss_sovereign"}

    phase = 0.0
    sub_phase = 0.0
    lp = 0.0
    for i in range(n):
        t = i / SR
        u = t / dur

        # Envelope
        if variant_idx == 4:
            # Double-pulse gesture
            env = math.exp(-((t - 0.07) / 0.04) ** 2) + 0.85 * math.exp(-((t - 0.21) / 0.05) ** 2)
        else:
            env = min(1.0, t / 0.018) * math.exp(-max(0.0, t - 0.04) * (4.8 + variant_idx * 0.4))

        # Pitch glide
        glide = 1.0 + (0.14 if variant_idx in (0, 4) else -0.16) * u
        inst_f = f0 * glide * (1.0 + 0.025 * math.sin(2.0 * math.pi * 6.5 * t))
        phase += 2.0 * math.pi * inst_f / SR
        sub_phase += 2.0 * math.pi * (inst_f * 0.5) / SR

        # Core vocal/creature body
        body = math.tanh(1.8 * math.sin(phase) + 0.65 * math.sin(2.0 * phase) + 0.35 * math.sin(sub_phase))
        noise = rng.uniform(-1.0, 1.0)
        lp = lp * 0.82 + noise * 0.18

        gear = 0.0
        if timbre in metallic_timbres:
            ring_f = 620.0 + 180.0 * variant_idx
            gear = math.sin(2.0 * math.pi * ring_f * t) * math.exp(-t * 14.0) * 0.55
            gear += math.sin(2.0 * math.pi * ring_f * 1.47 * t) * math.exp(-t * 18.0) * 0.35
        elif timbre in airy_timbres:
            gear = (noise - lp) * math.exp(-t * 8.0) * 0.65
        elif timbre in chime_timbres:
            chime_f = 520.0 + 95.0 * variant_idx
            gear = (math.sin(2.0 * math.pi * chime_f * t) + 0.5 * math.sin(2.0 * math.pi * chime_f * 1.5 * t)) * math.exp(-t * 7.5) * 0.50
        else:
            gear = lp * math.exp(-t * 10.0) * 0.45

        out[i] = (body * 0.68 + gear * 0.52) * env

    return add_reverb(out, 0.22)


def synth_noise_burst(dur: float, seed: int, lp_coeff: float, decay: float, tone_hz: float = 0.0, tone_gain: float = 0.0) -> list[float]:
    rng = random.Random(seed)
    n = int(SR * dur)
    out = [0.0] * n
    lp = 0.0
    for i in range(n):
        t = i / SR
        env = min(1.0, t / 0.004) * math.exp(-t * decay)
        w = rng.uniform(-1.0, 1.0)
        lp = lp * lp_coeff + w * (1.0 - lp_coeff)
        s = lp
        if tone_hz > 0.0:
            s += math.sin(2.0 * math.pi * tone_hz * t) * tone_gain
        out[i] = s * env
    return add_reverb(out, 0.20)


def synth_metal_ping(dur: float, freqs: list[float], decays: list[float], seed: int = 1) -> list[float]:
    rng = random.Random(seed)
    n = int(SR * dur)
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        att = min(1.0, t / 0.002)
        s = 0.0
        for f, d in zip(freqs, decays):
            s += math.sin(2.0 * math.pi * f * t) * math.exp(-t * d)
        s += rng.uniform(-0.15, 0.15) * math.exp(-t * 45.0)
        out[i] = s * att
    return add_reverb(out, 0.18)


def synth_water_slosh(idx: int) -> list[float]:
    rng = random.Random(900 + idx)
    dur = 0.40
    n = int(SR * dur)
    out = [0.0] * n
    bp1 = bp2 = 0.0
    for i in range(n):
        t = i / SR
        env = math.exp(-((t - 0.06) / 0.04) ** 2) * 0.9 + math.exp(-((t - 0.20) / 0.085) ** 2) * 0.55
        w = rng.uniform(-1.0, 1.0)
        bp1 = bp1 * (0.80 + 0.02 * idx) + w * (0.20 - 0.02 * idx)
        bp2 = bp2 * 0.93 + bp1 * 0.07
        bubble = math.sin(2.0 * math.pi * (380.0 + 90.0 * idx + 220.0 * math.sin(t * 28.0)) * t) * 0.18
        out[i] = (bp1 - bp2 + bubble) * env
    return add_reverb(out, 0.22)


def synth_dig_strike(idx: int) -> list[float]:
    base = 920.0 + idx * 110.0
    hit = synth_metal_ping(0.28, [base, base * 1.62, 145.0], [22.0, 28.0, 16.0], seed=100 + idx)
    chips = synth_noise_burst(0.28, 200 + idx, 0.45, 18.0)
    return [h * 0.75 + c * 0.45 for h, c in zip(hit, chips)]


def synth_gold_jingle(idx: int, pickup: bool) -> list[float]:
    dur = 0.34
    n = int(SR * dur)
    out = [0.0] * n
    offsets = [0.0, 0.055, 0.11] if pickup else [0.0, 0.045, 0.095, 0.15]
    freqs = [2150.0, 2780.0, 3420.0, 2480.0]
    for k, off in enumerate(offsets):
        f = freqs[(k + idx) % len(freqs)] * (1.0 + 0.04 * idx)
        start = int(off * SR)
        for i in range(start, n):
            dt = (i - start) / SR
            out[i] += (math.sin(2.0 * math.pi * f * dt) + 0.5 * math.sin(2.0 * math.pi * f * 1.51 * dt)) * math.exp(-dt * 24.0) * 0.45
    return add_reverb(out, 0.15)


def synth_heart_pulse() -> list[float]:
    dur = 0.75
    n = int(SR * dur)
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        lub = math.exp(-((t - 0.12) / 0.055) ** 2) * math.sin(2.0 * math.pi * 48.0 * t)
        dub = 0.72 * math.exp(-((t - 0.34) / 0.050) ** 2) * math.sin(2.0 * math.pi * 42.0 * t)
        out[i] = lub + dub
    return add_reverb(out, 0.30)


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    count = 0

    # 1. 150 Character Click/Reaction WAVs (5 per character x 30 characters)
    for cid, f0, timbre in CHARACTER_PROFILES:
        for v in range(5):
            sig = synth_character_variant(cid, f0, timbre, v)
            save_wav(OUT_DIR / f"SFX_CHAR_{cid}_0{v + 1}.wav", sig)
            count += 1

    # 2. UI SFX
    for i in range(3):
        save_wav(OUT_DIR / f"SFX_UI_CLICK_0{i + 1}.wav", synth_metal_ping(0.12, [680.0 + i * 70.0, 1240.0], [45.0, 55.0], seed=10 + i))
        count += 1
    save_wav(OUT_DIR / "SFX_UI_HOVER_01.wav", synth_metal_ping(0.06, [920.0], [70.0], seed=19))
    save_wav(OUT_DIR / "SFX_UI_OPEN_01.wav", synth_metal_ping(0.22, [340.0, 510.0], [16.0, 18.0], seed=20))
    save_wav(OUT_DIR / "SFX_UI_CLOSE_01.wav", synth_metal_ping(0.18, [440.0, 290.0], [20.0, 18.0], seed=21))
    save_wav(OUT_DIR / "SFX_UI_SAVE_01.wav", synth_metal_ping(0.32, [420.0, 630.0, 840.0], [12.0, 14.0, 16.0], seed=22))
    save_wav(OUT_DIR / "SFX_UI_LOAD_01.wav", synth_metal_ping(0.32, [320.0, 480.0, 720.0], [12.0, 14.0, 16.0], seed=23))
    count += 5

    # 3. Doors
    save_wav(OUT_DIR / "SFX_DOOR_PLACE_01.wav", synth_noise_burst(0.36, 301, 0.85, 11.0, 110.0, 0.8))
    save_wav(OUT_DIR / "SFX_DOOR_LOCK_01.wav", synth_metal_ping(0.26, [280.0, 540.0, 890.0], [20.0, 24.0, 30.0], seed=302))
    save_wav(OUT_DIR / "SFX_DOOR_UNLOCK_01.wav", synth_metal_ping(0.22, [520.0, 780.0], [24.0, 28.0], seed=303))
    save_wav(OUT_DIR / "SFX_DOOR_OPEN_01.wav", synth_noise_burst(0.38, 304, 0.72, 7.5, 195.0, 0.6))
    save_wav(OUT_DIR / "SFX_DOOR_HIT_01.wav", synth_noise_burst(0.30, 305, 0.88, 13.0, 95.0, 0.9))
    save_wav(OUT_DIR / "SFX_DOOR_BREAK_01.wav", synth_noise_burst(0.55, 306, 0.65, 6.5, 130.0, 0.5))
    count += 6

    # 4. Water
    for i in range(3):
        save_wav(OUT_DIR / f"SFX_WATER_SLOSH_0{i + 1}.wav", synth_water_slosh(i))
        count += 1

    # 5. Mining & Walls
    for i in range(4):
        save_wav(OUT_DIR / f"SFX_DIG_STRIKE_0{i + 1}.wav", synth_dig_strike(i))
        count += 1
    for i in range(2):
        save_wav(OUT_DIR / f"SFX_WALL_CRUMBLE_0{i + 1}.wav", synth_noise_burst(0.60, 410 + i, 0.86, 5.5, 75.0, 0.6))
        count += 1
    save_wav(OUT_DIR / "SFX_WALL_FORTIFY_01.wav", synth_noise_burst(0.34, 415, 0.82, 12.0, 150.0, 0.7))
    count += 1

    # 6. Gold
    for i in range(3):
        save_wav(OUT_DIR / f"SFX_GOLD_PICKUP_0{i + 1}.wav", synth_gold_jingle(i, pickup=True))
        save_wav(OUT_DIR / f"SFX_GOLD_DROP_0{i + 1}.wav", synth_gold_jingle(i, pickup=False))
        count += 2
    for i in range(2):
        save_wav(OUT_DIR / f"SFX_COIN_DEPOSIT_0{i + 1}.wav", synth_gold_jingle(i + 3, pickup=False))
        count += 1

    # 7. Combat, Traps, Rooms, Creature Drop, Heart
    for i in range(3):
        save_wav(OUT_DIR / f"SFX_COMBAT_HIT_0{i + 1}.wav", synth_metal_ping(0.24, [760.0 + i * 90.0, 1480.0], [26.0, 32.0], seed=500 + i))
        count += 1
    save_wav(OUT_DIR / "SFX_TRAP_PLACE_01.wav", synth_metal_ping(0.26, [440.0, 880.0, 1320.0], [22.0, 26.0, 30.0], seed=510))
    save_wav(OUT_DIR / "SFX_TRAP_TRIGGER_01.wav", synth_metal_ping(0.24, [1120.0, 1840.0], [32.0, 38.0], seed=511))
    save_wav(OUT_DIR / "SFX_ROOM_SELECT_01.wav", synth_metal_ping(0.28, [180.0, 270.0], [12.0, 14.0], seed=512))
    save_wav(OUT_DIR / "SFX_CREATURE_DROP_01.wav", synth_noise_burst(0.22, 513, 0.90, 18.0, 85.0, 0.8))
    save_wav(OUT_DIR / "SFX_HEART_PULSE_01.wav", synth_heart_pulse())
    count += 5

    print(f"Generated {count} WAV files in {OUT_DIR}")


if __name__ == "__main__":
    main()
