#!/usr/bin/env python3
"""Resumable HD Neural Audio Generator for Devil Approaches via Alfred (192.168.0.50:8890).

Uses Windows Ethernet source interface 192.168.0.249 to bypass Tailscale.
- POST /generate/voice (Kokoro-82M) for speaking characters & bosses
- POST /generate/sfx (MOSS-SoundEffect v2.0) for monstrous bosses, doors, water, mining, gold, combat, traps, UI
"""
from __future__ import annotations

import http.client
import json
import os
import time
from pathlib import Path

OUT_DIR = Path(r"M:\DevilApproaches_Masters\audio\sfx_hd_alfred")
SERVER_IP = "192.168.0.50"
SERVER_PORT = 8890
SOURCE_IP = "192.168.0.249"
NEG_PROMPT = "music, speech, 8-bit, chiptune, synth beep, low quality"

VOICE_PROFILES = [
    ("DEVIL_OVERLORD", "bm_george", 0.86, -5.5, "gothic_cavern", [
        "Your sovereign commands.",
        "Serve, or burn.",
        "The Deephold awakens.",
        "Bring me their gold.",
        "Kneel before the Heart.",
    ]),
    ("CHR_C02_COMMANDER_MASTER", "bm_george", 0.92, -3.5, "gothic_cavern", [
        "The gate holds.",
        "Hold the line!",
        "Fortify the eastern shaft.",
        "Steel and stone, crew.",
        "Stand ready for the horn.",
    ]),
    ("CHR_C03_ARCHIVIST_MASTER", "bm_lewis", 0.94, -1.5, "gothic_cavern", [
        "The ledger remembers.",
        "Record the cost.",
        "Ancient ink, deep stone.",
        "Every vein has its price.",
        "Let the archive speak.",
    ]),
    ("CHR_C04_OVERSEER_MASTER", "am_michael", 0.96, -2.5, "gothic_cavern", [
        "Keep swinging, crew.",
        "Back to the rock!",
        "Ore vein ahead.",
        "No slacking in my hold.",
        "Haul it to the Heart.",
    ]),
    ("CHR_C05_ENVOY_MASTER", "bf_isabella", 0.95, -1.0, "gothic_cavern", [
        "The surface court watches.",
        "Debts are paid in iron.",
        "A dark bargain, well struck.",
        "Speak softly in the Deephold.",
        "Your tribute awaits.",
    ]),
    ("CREW_01_DELVER", "bm_fable", 1.06, 2.5, "creature", [
        "Dig, dig, dig!",
        "Shiny gold, yes!",
        "Pickaxe is ready, boss!",
        "Soft rock, easy work!",
        "Off to the vein!",
    ]),
    ("CREW_02_IRONCLAD", "am_onyx", 0.88, -4.5, "gothic_cavern", [
        "Iron holds.",
        "Point me at the breach.",
        "Heavy plate, steady step.",
        "None shall pass.",
        "Ready to crush.",
    ]),
    ("CREW_03_VEIN_STALKER", "bf_emma", 1.02, -1.5, "gothic_cavern", [
        "From the shadows.",
        "Silent as stone.",
        "A clean strike.",
        "They will not hear me.",
        "The dark is mine.",
    ]),
    ("CREW_04_GLYPH_SCRIBE", "bm_daniel", 0.94, -1.0, "gothic_cavern", [
        "Runes aligned.",
        "The sigil burns.",
        "Knowledge is power.",
        "Inscribe the ward.",
        "Arcane ink flows.",
    ]),
    ("CREW_05_CINDER_ARBALEST", "am_adam", 0.98, -1.5, "gothic_cavern", [
        "Bolt loaded.",
        "Aiming down the shaft.",
        "Cinder-tipped and ready.",
        "Say the word, boss.",
        "One shot, one ash pile.",
    ]),
    ("CREW_06_ASH_MARSHAL", "bm_george", 0.90, -3.0, "gothic_cavern", [
        "Banner raised!",
        "Forward, Deephold!",
        "Hold formation!",
        "To the Heart's defense!",
        "No retreat!",
    ]),
    ("CREW_07_DEEP_SAPPER", "am_fenrir", 1.00, -2.0, "creature", [
        "Fuse is lit!",
        "Watch your ears!",
        "Black powder ready.",
        "Gonna blow this wall wide!",
        "Boom incoming!",
    ]),
    ("CREW_08_RUNESMITH", "am_michael", 0.90, -3.5, "gothic_cavern", [
        "Hammer and anvil.",
        "Forged in the deep.",
        "Iron obeys the rune.",
        "Tempered in blood and fire.",
        "Bring me more ore.",
    ]),
    ("CREW_09_BLIGHT_ALCHEMIST", "af_bella", 1.02, -1.0, "creature", [
        "Careful, it bubbles.",
        "A potent brew.",
        "Acid and blight!",
        "Let's test this vial.",
        "Sweet, toxic fumes.",
    ]),
    ("CREW_10_CRYPT_WARDEN", "am_onyx", 0.86, -4.0, "gothic_cavern", [
        "The crypts are sealed.",
        "Bone and iron.",
        "I guard the threshold.",
        "Restless dead obey.",
        "Stand fast.",
    ]),
    ("CREW_11_HOUND_MASTER", "bm_lewis", 0.96, -2.0, "gothic_cavern", [
        "Sic 'em, boys!",
        "Track their scent.",
        "The pack is hungry.",
        "Loose the hounds!",
        "Stay close, beast.",
    ]),
    ("CREW_12_VEIL_WEAVER", "af_nova", 0.94, -1.5, "gothic_cavern", [
        "Threads of shadow.",
        "The veil parts.",
        "I see their fate.",
        "Woven in darkness.",
        "Softly, now.",
    ]),
    ("CREW_13_IRON_PIONIER", "am_adam", 0.94, -2.5, "gothic_cavern", [
        "Gears turning.",
        "Fortify the perimeter.",
        "Doors locked tight.",
        "Engineering the deep.",
        "Traps armed.",
    ]),
    ("CREW_14_OMEN_SEER", "bf_isabella", 0.90, -2.0, "gothic_cavern", [
        "I saw this in the embers.",
        "The omen is clear.",
        "Blood approaches.",
        "Heed the warning.",
        "The Heart beats faster.",
    ]),
    ("CREW_15_PYRE_EXECUTIONER", "bm_george", 0.86, -5.0, "gothic_cavern", [
        "Judgment by fire.",
        "None survive the pyre.",
        "Ashes to ashes.",
        "The blade thirsts.",
        "Burn them all.",
    ]),
    ("ENEMY_SOLDIER", "bm_daniel", 0.98, -1.0, "gothic_cavern", [
        "For the surface!",
        "Breach the gate!",
        "Hold shields!",
        "Find the Dungeon Heart!",
        "Steel ready!",
    ]),
    ("ENEMY_ARCHER", "bf_emma", 1.02, 0.0, "gothic_cavern", [
        "Nock and loose!",
        "Target in the dark!",
        "Watch the flanks!",
        "Arrows ready!",
        "Clear the corridor!",
    ]),
    ("ENEMY_SPELLCASTER", "bm_lewis", 0.94, -1.5, "gothic_cavern", [
        "Purge this darkness!",
        "By the light!",
        "Arcane wards up!",
        "Break their sorcery!",
        "Light shall prevail!",
    ]),
    ("ENEMY_TANK", "am_onyx", 0.86, -3.5, "gothic_cavern", [
        "Shield wall!",
        "Push through!",
        "Heavy armor, advance!",
        "Break down that door!",
        "Hold the breach!",
    ]),
    ("BOSS_50_SALT_REGENT", "bm_george", 0.86, -4.0, "gothic_cavern", [
        "Kneel in the salt.",
        "My realm is crystalline.",
        "Drown in brine.",
        "You trespass in my catacombs.",
        "Shatter before me.",
    ]),
    ("BOSS_90_UNDERTOW_SAINT", "am_onyx", 0.84, -5.0, "gothic_cavern", [
        "The tide claims all.",
        "Sink into the abyss.",
        "Pray to the drowned bell.",
        "No breath remains.",
        "The undertow pulls.",
    ]),
    ("BOSS_100_HOLLOW_SOVEREIGN", "bm_george", 0.82, -6.0, "gothic_cavern", [
        "I am the Hollow Sovereign.",
        "Your Heart belongs to me.",
        "All realms decay.",
        "Witness true oblivion.",
        "Bow to the void.",
    ]),
]

SFX_BOSS_PROFILES = {
    "BOSS_10_BELLBACK": [
        ("Deep bronze cathedral bell tolling once, heavy metallic resonance in a stone cavern, studio foley", 1.6),
        ("Massive armored beast stomping heavily on stone floor, deep bass thud, studio foley", 1.1),
        ("Heavy forged iron chains rattling and clanking, dark dungeon foley", 1.2),
        ("Giant subterranean horned beast snorting aggressively, deep guttural breath", 1.1),
        ("Heavy bronze shell scraping against stone wall with deep rumble", 1.3),
    ],
    "BOSS_20_ROOT_WIDOW": [
        ("Thick wooden roots snapping and cracking violently, organic horror foley", 1.2),
        ("Giant subterranean spider hissing sharply, wet chitinous rasp", 1.0),
        ("Rapid clicking spider mandibles chittering in a damp cave", 1.1),
        ("Heavy thorny vine whipping through air and slapping stone", 1.0),
        ("Subterranean earth tremor with snapping tree roots", 1.3),
    ],
    "BOSS_30_CINDER_GRAZER": [
        ("High-pressure furnace blast hiss with roaring fire embers", 1.3),
        ("Deep molten magma beast roar with crackling lava", 1.4),
        ("Heavy fiery hooves stomping on volcanic slag rock", 1.1),
        ("Intense crackling embers and burning coal burst", 1.2),
        ("Superheated steam venting from an iron kiln", 1.2),
    ],
    "BOSS_40_CHOIR_OF_TEETH": [
        ("Creepy chattering bone jaws and teeth snapping rapidly", 1.1),
        ("Eerie echoing subterranean monster shriek, non-musical horror foley", 1.3),
        ("Hollow raspy breath with rattling dry bones", 1.2),
        ("Sharp bone teeth snapping shut in a stone cavern", 1.0),
        ("Unsettling whispering wind through hollow skulls", 1.3),
    ],
    "BOSS_60_LANTERN_MAW": [
        ("Predatory cave monster clicking and chittering in darkness", 1.1),
        ("Massive wet monster jaws snapping shut violently", 1.0),
        ("Brass lantern cage clinking softly against stone", 1.0),
        ("Deep guttural cave predator growl, close mic", 1.3),
        ("Sudden lunging monster hiss and claw scrape on rock", 1.1),
    ],
    "BOSS_70_OSSUARY_ENGINE": [
        ("Rattling bone gears and heavy clockwork mechanism turning", 1.3),
        ("Pressurized steam hiss from a brass boiler valve", 1.2),
        ("Heavy iron piston slamming down on stone", 1.1),
        ("Grinding stone and skull cogs in a dark workshop", 1.3),
        ("Loud metallic furnace door clanging shut", 1.1),
    ],
    "BOSS_80_CROWN_OF_MOTHS": [
        ("Rapid papery moth wings fluttering close to microphone", 1.1),
        ("Eerie delicate crystalline chime ringing in a dark hall", 1.3),
        ("Swarm of large moths fluttering wings in a cavern", 1.2),
        ("Soft ghostly wind gust with dry wing rustle", 1.2),
        ("Delicate chitinous clicking and wingbeat", 1.0),
    ],
}

WORLD_SFX = [
    ("SFX_UI_CLICK_01", "Crisp muted iron and slate UI button click, dry studio foley", 0.3),
    ("SFX_UI_CLICK_02", "Short subtle gothic stone tap UI click, dry studio foley", 0.3),
    ("SFX_UI_CLICK_03", "Crisp small brass latch UI click, dry studio foley", 0.3),
    ("SFX_UI_HOVER_01", "Very subtle soft parchment and slate UI hover tick", 0.2),
    ("SFX_UI_OPEN_01", "Heavy leather tome opening with subtle stone slide", 0.5),
    ("SFX_UI_CLOSE_01", "Heavy leather tome closing with crisp thud", 0.4),
    ("SFX_UI_SAVE_01", "Wax seal stamp pressing onto parchment with warm chime", 0.6),
    ("SFX_UI_LOAD_01", "Heavy iron lock turning and opening smoothly", 0.6),
    ("SFX_DOOR_PLACE_01", "Heavy oak and iron dungeon door slamming into stone frame, studio foley", 1.0),
    ("SFX_DOOR_LOCK_01", "Heavy iron deadbolt sliding and locking into stone door frame", 0.7),
    ("SFX_DOOR_UNLOCK_01", "Iron latch clicking open and releasing heavy door bolt", 0.6),
    ("SFX_DOOR_OPEN_01", "Heavy iron dungeon door hinges creaking open in stone corridor", 0.9),
    ("SFX_DOOR_HIT_01", "Heavy battering ram thud against reinforced iron-bound oak door", 0.8),
    ("SFX_DOOR_BREAK_01", "Heavy wooden dungeon door splintering and collapsing with iron clatter", 1.2),
    ("SFX_WATER_SLOSH_01", "Boot stepping and splashing through shallow underground cavern water", 0.6),
    ("SFX_WATER_SLOSH_02", "Wet footsteps wading through 6 inches of dungeon water puddle", 0.6),
    ("SFX_WATER_SLOSH_03", "Heavy boot sloshing in shallow subterranean water", 0.6),
    ("SFX_DIG_STRIKE_01", "Iron pickaxe striking damp limestone rock wall with stone chips", 0.6),
    ("SFX_DIG_STRIKE_02", "Sharp metal pickaxe impact on hard cavern rock, studio foley", 0.6),
    ("SFX_DIG_STRIKE_03", "Heavy mining pickaxe hit cracking underground stone", 0.6),
    ("SFX_DIG_STRIKE_04", "Pickaxe ringing off hard ore vein in stone tunnel", 0.6),
    ("SFX_WALL_CRUMBLE_01", "Stone wall collapsing into falling rocks and gravel rubble", 1.1),
    ("SFX_WALL_CRUMBLE_02", "Heavy rock wall breaking apart and tumbling onto stone floor", 1.1),
    ("SFX_WALL_FORTIFY_01", "Heavy cut stone block sliding into place with iron brace lock", 0.8),
    ("SFX_GOLD_PICKUP_01", "Handful of heavy gold coins scooped up clinking crisply", 0.6),
    ("SFX_GOLD_PICKUP_02", "Metal gold coins jingling together as picked up", 0.6),
    ("SFX_GOLD_PICKUP_03", "Crisp metallic gold coin pouch scoop", 0.6),
    ("SFX_GOLD_DROP_01", "Gold coins spilling and clinking onto stone dungeon floor", 0.7),
    ("SFX_GOLD_DROP_02", "Heavy pile of gold coins dropping onto stone", 0.7),
    ("SFX_GOLD_DROP_03", "Scattered gold coins bouncing on stone floor", 0.7),
    ("SFX_COIN_DEPOSIT_01", "Heavy cascade of gold coins poured into wooden treasury chest", 0.8),
    ("SFX_COIN_DEPOSIT_02", "Metallic gold coins clinking into treasure pile", 0.8),
    ("SFX_COMBAT_HIT_01", "Heavy steel sword clashing against iron armor plate", 0.6),
    ("SFX_COMBAT_HIT_02", "Sharp melee blade impact with dull armor thud", 0.6),
    ("SFX_COMBAT_HIT_03", "Heavy mace impact on iron shield in stone hall", 0.6),
    ("SFX_TRAP_PLACE_01", "Heavy iron spring trap ratcheting and arming on stone floor", 0.7),
    ("SFX_TRAP_TRIGGER_01", "Sharp iron floor spike trap snapping shut violently", 0.6),
    ("SFX_ROOM_SELECT_01", "Low resonant stone tile chime, subtle dark gothic", 0.5),
    ("SFX_CREATURE_DROP_01", "Heavy leather boots landing on stone dungeon floor", 0.4),
    ("SFX_HEART_PULSE_01", "Deep organic subterranean heartbeat lub-dub thump, low bass", 1.0),
]


def post_json(path: str, payload: dict) -> bytes:
    body = json.dumps(payload).encode("utf-8")
    for attempt in range(12):
        conn = http.client.HTTPConnection(SERVER_IP, SERVER_PORT, source_address=(SOURCE_IP, 0), timeout=180)
        try:
            conn.request("POST", path, body=body, headers={"Content-Type": "application/json"})
            resp = conn.getresponse()
            data = resp.read()
            if resp.status == 200:
                return data
            if resp.status == 503:
                retry_after = float(resp.getheader("Retry-After", "1.0"))
                time.sleep(max(0.5, retry_after))
                continue
            if resp.status == 502 and "seed" in payload:
                payload["seed"] = int(payload["seed"]) + 1
                body = json.dumps(payload).encode("utf-8")
                time.sleep(0.3)
                continue
            raise RuntimeError(f"HTTP {resp.status} on {path}: {data.decode('utf-8', errors='replace')}")
        finally:
            conn.close()
    raise RuntimeError(f"Exceeded retries on {path}")


def is_valid_wav(p: Path) -> bool:
    return p.is_file() and p.stat().st_size > 2000 and p.read_bytes()[:4] == b"RIFF"


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    jobs: list[tuple[str, str, dict]] = []

    for cid, voice_id, speed, pitch, fx, lines in VOICE_PROFILES:
        for idx, line in enumerate(lines, start=1):
            jobs.append((
                f"SFX_CHAR_{cid}_0{idx}.wav",
                "/generate/voice",
                {
                    "text": line,
                    "voice_id": voice_id,
                    "speed": speed,
                    "pitch_semitones": pitch,
                    "fx_preset": fx,
                },
            ))

    for cid, specs in SFX_BOSS_PROFILES.items():
        for idx, (prompt, dur) in enumerate(specs, start=1):
            jobs.append((
                f"SFX_CHAR_{cid}_0{idx}.wav",
                "/generate/sfx",
                {
                    "prompt": prompt,
                    "duration_seconds": dur,
                    "seed": 1000 + hash((cid, idx)) % 90000,
                    "negative_prompt": NEG_PROMPT,
                },
            ))

    for idx, (cue, prompt, dur) in enumerate(WORLD_SFX):
        jobs.append((
            f"{cue}.wav",
            "/generate/sfx",
            {
                "prompt": prompt,
                "duration_seconds": dur,
                "seed": 5000 + idx,
                "negative_prompt": NEG_PROMPT,
            },
        ))

    total = len(jobs)
    done = 0
    skipped = 0
    for fname, endpoint, payload in jobs:
        out_path = OUT_DIR / fname
        if is_valid_wav(out_path):
            skipped += 1
            done += 1
            continue
        wav_bytes = post_json(endpoint, payload)
        if wav_bytes[:4] != b"RIFF":
            raise RuntimeError(f"Non-WAV response for {fname}")
        out_path.write_bytes(wav_bytes)
        done += 1
        if done % 10 == 0 or done == total:
            print(f"[{done}/{total}] Generated {fname} ({len(wav_bytes)} bytes, skipped={skipped})", flush=True)

    print(f"Completed all {total} HD WAVs in {OUT_DIR} (skipped={skipped})")


if __name__ == "__main__":
    main()
