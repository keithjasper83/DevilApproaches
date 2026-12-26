#!/usr/bin/env python3
"""Generate deterministic machine-readable data manifests for Devil Approaches."""
from __future__ import annotations
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MANIFESTS = ROOT / "data" / "manifests"
MANIFESTS.mkdir(parents=True, exist_ok=True)

LEVEL_FACTORS = [0.0, 1.0, 1.35, 1.75, 2.20, 2.75, 3.40, 4.15, 5.00, 6.00, 7.20]
THROUGHPUT = [0.0, 1.0, 1.20, 1.42, 1.66, 1.92, 2.20, 2.50, 2.82, 3.16, 3.55]
LEVEL_RESEARCH = {
    3: "res_masonry_i",
    5: "res_ironwork_ii",
    7: "res_ritual_engraving",
    9: "res_sovereign_architecture",
    10: "res_apex_engineering",
}
MATERIAL_TIERS = [
    "cleared_earth_chalk_stakes",
    "primitive_dressed_limestone",
    "organized_ashlar_slate",
    "reinforced_banded_masonry",
    "iron_trimmed_basalt",
    "monumental_gothic_ribbed",
    "pitted_black_iron_conduits",
    "rune_engraved_obsidian",
    "rare_brass_obsidian_composite",
    "ornate_vaulted_iron_brass",
    "apex_monolithic_infernal_alloy",
]

COMMON_STAGE_LABELS = [
    "Designated footprint only",
    "Basic single operation",
    "Organized storage & capacity",
    "Reinforced lighting & 2nd role",
    "Dedicated apparatus & waste reduction",
    "Specialization choice & new ability",
    "Integrated conduits & staff resilience",
    "Specialist automation & ritual engraving",
    "Cross-room synergy & defensive framing",
    "Elite vaulted operations",
    "Apex centerpiece with upkeep tradeoffs",
]

ROOM_DEFS = [
    ("dungeon_heart", "Dungeon Heart / Throne", "Command seat, territory influence anchor, core defeat condition", 9, True, 400, 0,
     ["Chalk sigil dais", "Rough stone plinth", "Brazier-lit dais", "Guarded iron seat", "Conduit-fed throne", "Vaulted command spire", "Chained heart-cage", "Rune-ringed sanctum", "Obsidian gallery", "Sovereign war-throne", "Colossal iron-gated abyssal dais"]),
    ("treasury", "Treasury", "Gold storage, payroll distribution, and vault security", 4, False, 160, 1,
     ["Staked vault floor", "Iron-banded coin bins", "Ledger table & chests", "Barred coin cages", "Weighing scales & safes", "Double-locked bullion arch", "Chain-hoist vault lifts", "Ward-etched vault doors", "Obsidian reserve alcove", "Ornate sovereign vault", "Mechanized citadel bank-core"]),
    ("stockpile", "Stockpile", "Bulk stone, ore, fungal timber logistics and haul slots", 4, False, 120, 1,
     ["Cleared staging pads", "Timber pallets & crates", "Labeled ore bays", "Timber-braced shelves", "Rail-cart sorting frame", "Overhead chain gantry", "Iron chute network", "Sealed humidity vaults", "Automated rail spurs", "Multi-tier crane gallery", "Apex logistic nexus"]),
    ("lair", "Lair / Barracks", "Beds, recovery, habitat comfort, and species preferences", 4, False, 140, 0,
     ["Bedroll chalk slots", "Rough stone bunks", "Locker racks & hearths", "Partitioned alcoves", "Ventilated stone quarters", "Species-wing arches", "Heated iron floor pipes", "Quiet rune-warded cells", "Officer brass galleries", "Vaulted citadel dorm", "Apex war-barracks hall"]),
    ("animal_pen", "Animal Pen / Breeding Grotto", "Subterranean livestock lifecycle: birth, feed, water, sanitation, harvest", 6, False, 180, 1,
     ["Fenced gravel pen", "Iron hurdle enclosure", "Water trough & hay bins", "Drainage grate stalls", "Breeding nests & scales", "Split herd gating", "Wash-chute sanitation", "Climate spore lamps", "Automated feed augers", "Multi-pen abattoir ring", "Apex subterranean brood-hall"]),
    ("feed_hall", "Feed Hall / Kitchen", "Convert harvested livestock and fungi into rations, diets, and distribution", 4, False, 170, 1,
     ["Firepit chalk zone", "Butcher slab & cauldron", "Salting racks & tables", "Brick hearth & chimneys", "Diet-prep iron counters", "Smoke-cure chamber", "Boiler pipe kettles", "Preservation rune coldbox", "Twin-hearth banquet hall", "Brass steam refectory", "Apex imperial commissary"]),
    ("training_chamber", "Training Chamber", "Skill drills, sparring, weapons racks, and instructor progression", 6, False, 210, 1,
     ["Sparring ring marks", "Wooden dummies & sand", "Weapon racks & weights", "Reinforced pit walls", "Mechanical swing rigs", "Tactical sandbox floor", "Iron-armored automaton", "Hazard ward obstacle pit", "Dual-tier drill gallery", "Grand iron colosseum", "Apex war-doctrine arena"]),
    ("archive", "Archive / Research Sanctum", "Discovery, teaching, relic deciphering, and tech tree progression", 4, False, 220, 1,
     ["Lectern footprint", "Stone slate shelves", "Scroll racks & oil lamps", "Brass drafting table", "Optical caliper rig", "Vaulted folio stacks", "Iron pulley archive", "Glowing rune astrolabe", "Sealed relic vault", "Grand scholar rotunda", "Apex forbidden library"]),
    ("forge", "Forge / Workshop", "Tools, weapons, armor, traps, and room upgrade components", 6, False, 260, 2,
     ["Anvil pit outline", "Hand forge & bellows", "Quench trough & racks", "Brick flue & hearth", "Trip-hammer axle", "Dual smelting crucibles", "Molten slag conduits", "Inscribed runic anvil", "Brass press & molds", "Grand foundry gantry", "Apex infernal blast-works"]),
    ("infirmary", "Infirmary", "Treatment, recovery, disease quarantine, and casualty management", 4, False, 190, 1,
     ["Cot grid chalk marks", "Stone slabs & linen", "Apothecary shelves", "Wash basins & curtains", "Surgical iron table", "Quarantine iron screens", "Distillation copper pipes", "Ward-lit stasis beds", "Triage gallery & lamps", "Grand surgical theater", "Apex flesh-mend sanctum"]),
    ("guard_post", "Guard Post", "Patrol staging, alert readiness, and defensive choke supply", 4, False, 170, 1,
     ["Watch post markers", "Brazier & spear rack", "Signal bell & bench", "Arrow-slit parapet", "Alarm chain pull", "Raised iron walkway", "Integrated trap levers", "Scrying warning mirror", "Armored bastion hub", "Multi-arc watchtower", "Apex command citadel-post"]),
    ("ritual_chamber", "Ritual Chamber", "Arcane essence channeling, wards, risky pacts, and buffs", 6, False, 280, 1,
     ["Chalk ring outline", "Basalt altar slab", "Censer tripod ring", "Etched floor channel", "Brass blood-conduits", "Hanging iron sigil cage", "Suspended pendulum focus", "Deep-carved glyph well", "Obsidian resonance ring", "Towering choir-ring altar", "Apex breach-crown sanctum"]),
    ("gatehouse", "Barricade / Gatehouse", "Harden chokepoints, doors, traps, and access control", 3, False, 200, 1,
     ["Threshold stake line", "Timber-iron barricade", "Reinforced hinged door", "Portcullis frame", "Murder-hole arch", "Double airlock gates", "Counterweight chain drop", "Warded iron portcullis", "Spiked kill-corridor", "Triple-lock bastion gate", "Apex colossal spiked gatehouse"]),
    ("recruitment_portal", "Recruitment Portal", "Attract and admit creature species matching empire reputation", 6, False, 250, 1,
     ["Floor ring markings", "Cracked threshold arch", "Signal braziers", "Chiseled summoning frame", "Iron tuning pylons", "Twin beacon obelisks", "Chained conduit arch", "Etched planar seal", "Obsidian stabilizer fins", "Monumental pact gateway", "Apex rift-lock monolith"]),
    ("prison", "Prison / Containment", "Hold captured enemies, security, interrogation, and story flags", 4, False, 210, 1,
     ["Shackle ring marks", "Iron-barred pit cell", "Chain post & guard chair", "Reinforced stone cells", "Heavy locking corridors", "Observation catwalk", "Weighted dampener chains", "Anti-arcane rune bars", "Interrogation iron bay", "Layered dungeon keep", "Apex sovereign oubliette"]),
]


def build_rooms():
    rooms = []
    for rid, name, purpose, min_tiles, protected, base_gold, base_staff, kits in ROOM_DEFS:
        levels = []
        for lv in range(11):
            factor = LEVEL_FACTORS[lv]
            cost_gold = int(round(base_gold * factor)) * 1000
            cost_stone = int(round(base_gold * 0.5 * factor)) * 1000
            cost_ore = int(round(base_gold * 0.25 * max(0.0, factor - 0.8))) * 1000 if lv >= 3 else 0
            cost_essence = int(round(base_gold * 0.12 * (lv - 5))) * 1000 if lv >= 6 else 0
            req_res = LEVEL_RESEARCH.get(lv)
            if rid == "ritual_chamber" and lv >= 5:
                req_res = "res_forbidden_seals"
            levels.append({
                "level": lv,
                "visual_stage": COMMON_STAGE_LABELS[lv],
                "silhouette_kit": f"{rid}_kit_lv{lv:02d}: {kits[lv]}",
                "material_tier": MATERIAL_TIERS[lv],
                "prerequisite_research": req_res,
                "upgrade_cost_milli": {
                    "gold": cost_gold,
                    "stone": cost_stone,
                    "ore": cost_ore,
                    "arcane_essence": cost_essence,
                },
                "upgrade_duration_sec": 0 if lv == 0 else int(round(12 + lv * lv * 3.5)),
                "staff_required": 0 if lv == 0 else base_staff + (lv // 3),
                "capacity_per_tile": 0 if lv == 0 else 1 + (lv // 2),
                "throughput_multiplier": THROUGHPUT[lv],
                "maintenance_gold_per_cycle": 0 if lv == 0 else int(round((base_gold * 0.04) * (1.0 + lv * 0.55))) * 1000,
                "functional_unlock": f"{rid}_tier_{lv}_{'designated' if lv == 0 else 'active'}",
                "damage_behavior": "Retains level and partial upgrade progress; reduced efficiency proportional to missing structural condition; repairable without reset",
                "sfx_vfx_profile": f"sfx_{rid}_lv{lv:02d}_bed / vfx_{rid}_lv{lv:02d}_ambient",
            })
        rooms.append({
            "room_id": rid,
            "display_name": name,
            "purpose": purpose,
            "min_tiles": min_tiles,
            "protected": protected,
            "levels": levels,
        })
    return {
        "schema_version": "1.0.0",
        "tile_size_cm": 200,
        "max_level": 10,
        "rooms": rooms,
    }


def build_resources():
    return {
        "schema_version": "1.0.0",
        "scale": "milli_units_1000",
        "resources": [
            {"id": "gold", "category": "currency", "default_cap_milli": 5000000, "storable_in": ["treasury"]},
            {"id": "stone", "category": "construction", "default_cap_milli": 2000000, "storable_in": ["stockpile"]},
            {"id": "ore", "category": "industrial", "default_cap_milli": 1000000, "storable_in": ["stockpile", "forge"]},
            {"id": "fungal_timber", "category": "organic", "default_cap_milli": 1000000, "storable_in": ["stockpile"]},
            {"id": "food", "category": "sustenance", "default_cap_milli": 800000, "storable_in": ["feed_hall", "stockpile"]},
            {"id": "water", "category": "sustenance", "default_cap_milli": 800000, "storable_in": ["feed_hall", "animal_pen"]},
            {"id": "arcane_essence", "category": "arcane", "default_cap_milli": 400000, "storable_in": ["ritual_chamber", "archive"]},
            {"id": "knowledge", "category": "research", "default_cap_milli": -1, "storable_in": ["archive"]},
        ],
    }


def build_creatures():
    recruitable = [
        ("sp_delver", "Delver Caste", "worker", 145, "fungal_omnivore", "res_deep_excavation",
         {"hp": 80, "strength": 10, "endurance": 12, "agility": 10, "perception": 11, "intellect": 8, "resilience": 10, "digging": 18, "hauling": 16, "crafting": 10, "research": 4, "combat": 6},
         {"hp": 180, "digging": 40, "hauling": 36, "crafting": 26, "research": 16, "combat": 18}, 45),
        ("sp_ironclad", "Ironclad Brute", "heavy_defender", 225, "meat_ration", "res_shield_doctrine",
         {"hp": 210, "strength": 18, "endurance": 19, "agility": 6, "perception": 8, "intellect": 7, "resilience": 18, "digging": 4, "hauling": 12, "crafting": 8, "research": 2, "combat": 18},
         {"hp": 460, "strength": 42, "endurance": 44, "resilience": 40, "combat": 42, "research": 10}, 110),
        ("sp_nightrunner", "Vein Stalker", "scout", 175, "meat_fungal", "res_tunnel_optics",
         {"hp": 105, "strength": 11, "endurance": 12, "agility": 19, "perception": 18, "intellect": 10, "resilience": 10, "digging": 8, "hauling": 10, "crafting": 6, "research": 6, "combat": 14},
         {"hp": 230, "agility": 44, "perception": 42, "combat": 34, "research": 18}, 85),
        ("sp_scourge_scribe", "Glyph Scribe", "research_support", 240, "fungal_delicacy", "res_ritual_engraving",
         {"hp": 90, "strength": 6, "endurance": 9, "agility": 9, "perception": 14, "intellect": 20, "resilience": 14, "digging": 2, "hauling": 4, "crafting": 12, "research": 20, "combat": 8},
         {"hp": 195, "intellect": 46, "research": 46, "crafting": 28, "combat": 24}, 130),
        ("sp_bolt_hunter", "Cinder Arbalest", "ranged_hunter", 185, "meat_ration", "res_ironwork_ii",
         {"hp": 115, "strength": 12, "endurance": 11, "agility": 15, "perception": 17, "intellect": 10, "resilience": 11, "digging": 4, "hauling": 8, "crafting": 12, "research": 5, "combat": 17},
         {"hp": 250, "perception": 40, "agility": 34, "crafting": 26, "combat": 40}, 100),
        ("sp_war_marshal", "Ash Marshal", "elite_leader", 230, "prime_meat", "res_sovereign_architecture",
         {"hp": 250, "strength": 20, "endurance": 20, "agility": 12, "perception": 15, "intellect": 15, "resilience": 20, "digging": 4, "hauling": 10, "crafting": 10, "research": 12, "combat": 22},
         {"hp": 520, "strength": 45, "intellect": 35, "resilience": 44, "combat": 46, "research": 28}, 180),
    ]
    species = []
    for sid, name, role, h, diet, req_res, base, ceil, wage in recruitable:
        species.append({
            "species_id": sid,
            "display_name": name,
            "role": role,
            "recruitable": True,
            "height_cm": h,
            "diet": diet,
            "wage_gold_per_cycle_milli": wage * 1000,
            "progression_routes": {
                "xp_sources": ["meaningful_work", "combat", "discovery", "study"],
                "training_room": "training_chamber",
                "education_room": "archive",
                "research_unlock": req_res,
                "individual_stat_growth": True,
            },
            "base_stats": base,
            "stat_ceilings": ceil,
        })
    # Non-recruitable livestock & hostile archetypes
    species.extend([
        {"species_id": "lv_blind_hog", "display_name": "Chasm Shote", "role": "livestock", "recruitable": False, "height_cm": 75, "diet": "fungal_slurry", "maturation_sec": 300, "yield_food_milli": 65000},
        {"species_id": "lv_shell_grub", "display_name": "Basalt Husk-Mite", "role": "livestock", "recruitable": False, "height_cm": 45, "diet": "fungal_waste", "maturation_sec": 180, "yield_food_milli": 32000},
        {"species_id": "en_rift_hound", "display_name": "Rift Hound", "role": "hostile_raider", "recruitable": False, "height_cm": 135, "diet": "carnivore"},
        {"species_id": "en_ash_sapper", "display_name": "Cold-Seam Sapper", "role": "hostile_sapper", "recruitable": False, "height_cm": 165, "diet": "none"},
        {"species_id": "en_c06_vanguard", "display_name": "Creditor Vanguard", "role": "hostile_siege", "recruitable": False, "height_cm": 290, "diet": "none"},
    ])
    return {"schema_version": "1.0.0", "species": species}


def build_research():
    nodes = [
        ("res_deep_excavation", "excavation", 120, []),
        ("res_masonry_i", "fortification", 160, []),
        ("res_fungal_husbandry", "agriculture", 140, []),
        ("res_ledger_accounting", "economy", 130, []),
        ("res_tunnel_optics", "excavation", 200, ["res_deep_excavation"]),
        ("res_shield_doctrine", "tactical_doctrine", 210, ["res_masonry_i"]),
        ("res_ironwork_ii", "economy", 260, ["res_ledger_accounting", "res_deep_excavation"]),
        ("res_creature_curricula", "creature_development", 240, ["res_fungal_husbandry", "res_ledger_accounting"]),
        ("res_ritual_engraving", "forbidden_knowledge", 320, ["res_masonry_i"]),
        ("res_forbidden_seals", "forbidden_knowledge", 420, ["res_ritual_engraving"]),
        ("res_sovereign_architecture", "fortification", 520, ["res_ironwork_ii", "res_ritual_engraving"]),
        ("res_apex_engineering", "economy", 680, ["res_sovereign_architecture", "res_creature_curricula"]),
    ]
    return {
        "schema_version": "1.0.0",
        "branches": [
            "excavation", "agriculture", "economy", "fortification",
            "tactical_doctrine", "forbidden_knowledge", "creature_development"
        ],
        "nodes": [
            {"id": nid, "branch": br, "knowledge_cost": cost, "prerequisites": prereqs}
            for nid, br, cost, prereqs in nodes
        ],
    }


def build_encounters():
    return {
        "schema_version": "1.0.0",
        "early_grace_period_sec": 900,
        "minor_probe_earliest_sec": 480,
        "max_concurrent_threats": 2,
        "min_recovery_window_sec": 240,
        "telegraph_lead_time_sec": 60,
        "forbid_unbreached_interior_spawns": True,
        "encounter_types": [
            {"id": "enc_scout_probe", "min_act": 1, "threat_cost": 10, "target_priority": "perimeter"},
            {"id": "enc_treasury_raid", "min_act": 2, "threat_cost": 25, "target_priority": "treasury"},
            {"id": "enc_food_raid", "min_act": 2, "threat_cost": 22, "target_priority": "feed_hall"},
            {"id": "enc_tunnel_sapper", "min_act": 3, "threat_cost": 35, "target_priority": "fortified_wall"},
            {"id": "enc_nether_breach", "min_act": 3, "threat_cost": 45, "target_priority": "nearest_chamber"},
            {"id": "enc_rival_column", "min_act": 4, "threat_cost": 60, "target_priority": "dungeon_heart"},
            {"id": "enc_siege_boss", "min_act": 5, "threat_cost": 100, "target_priority": "gatehouse"},
        ],
    }


def build_campaign():
    return {
        "schema_version": "1.0.0",
        "acts": [
            {"act": 1, "title": "Survival", "objectives": ["Restore Dungeon Heart", "Build Treasury & Animal Pen", "Feed and pay 5 creatures", "Repel scout probe"]},
            {"act": 2, "title": "Expansion", "objectives": ["Excavate ore vein stratum", "Build Forge & Archive", "Respond to rival tribute demand"]},
            {"act": 3, "title": "The Fracture", "objectives": ["Contain first major Nether breach", "Capture Envoy C05", "Decipher ancient ownership glyph"]},
            {"act": 4, "title": "Infernal Civil War", "objectives": ["Choose rival alliance/betrayal", "Reach room level 7+", "Unlock Forbidden Seals"]},
            {"act": 5, "title": "The Approach", "objectives": ["Weather escalating milestone breaches", "Execute resolution path (Submit/Deceive/Oppose/Usurp)"]},
        ],
        "endings": ["submit", "deceive", "oppose", "usurp"],
    }


def build_assets():
    return {
        "schema_version": "1.0.0",
        "art_bible_version": "1.0.0",
        "assets": [
            {
                "asset_id": "REF_VISUAL_DIR_GATE_COLOSSUS",
                "family": "reference",
                "origin": "visual_direction_reference_do_not_ship",
                "status": "reference_only",
                "provider": "user_supplied",
                "model_version": "n/a",
                "seed": None,
                "license": "internal_reference_only_not_for_distribution",
                "source_sha256": "39432b31a38fe352b8079eadd1d0efb01edfba9c008bbb3963a5a9d8574c8025",
                "runtime_format": "none",
                "target_resolution": "reference",
                "dependencies": [],
            },
            {
                "asset_id": "ENV_LIMESTONE_WALL_MOD_01",
                "family": "terrain_modular",
                "origin": "inference",
                "status": "blocked",
                "provider": "alfred_pending",
                "model_version": "tbd_after_benchmark",
                "seed": None,
                "license": "original_inferred_pending_review",
                "source_sha256": None,
                "runtime_format": "glb_or_fbx_nanite_static",
                "target_resolution": "4k_source_2k_runtime",
                "dependencies": [],
            },
            {
                "asset_id": "CHR_C04_OVERSEER_MASTER",
                "family": "character_skeletal",
                "origin": "inference",
                "status": "blocked",
                "provider": "alfred_pending",
                "model_version": "tbd_after_benchmark",
                "seed": None,
                "license": "original_inferred_pending_review",
                "source_sha256": None,
                "runtime_format": "fbx_skeletal_lod0_3",
                "target_resolution": "4k_source_2k_4k_runtime",
                "dependencies": [],
            },
            {
                "asset_id": "CHR_C02_COMMANDER_MASTER",
                "family": "character_skeletal",
                "origin": "inference",
                "status": "blocked",
                "provider": "alfred_pending",
                "model_version": "tbd_after_benchmark",
                "seed": None,
                "license": "original_inferred_pending_review",
                "source_sha256": None,
                "runtime_format": "fbx_skeletal_lod0_3",
                "target_resolution": "4k_source_2k_4k_runtime",
                "dependencies": [],
            },
            {
                "asset_id": "CHR_C03_ARCHIVIST_MASTER",
                "family": "character_skeletal",
                "origin": "inference",
                "status": "blocked",
                "provider": "alfred_pending",
                "model_version": "tbd_after_benchmark",
                "seed": None,
                "license": "original_inferred_pending_review",
                "source_sha256": None,
                "runtime_format": "fbx_skeletal_lod0_3",
                "target_resolution": "4k_source_2k_4k_runtime",
                "dependencies": [],
            },
            {
                "asset_id": "CHR_C05_ENVOY_MASTER",
                "family": "character_skeletal",
                "origin": "inference",
                "status": "blocked",
                "provider": "alfred_pending",
                "model_version": "tbd_after_benchmark",
                "seed": None,
                "license": "original_inferred_pending_review",
                "source_sha256": None,
                "runtime_format": "fbx_skeletal_lod0_3",
                "target_resolution": "4k_source_2k_4k_runtime",
                "dependencies": [],
            },
            {
                "asset_id": "CHR_C06_DEVIL_GATE_MASTER",
                "family": "character_hero_cinematic",
                "origin": "inference",
                "status": "blocked",
                "provider": "alfred_pending",
                "model_version": "tbd_after_benchmark",
                "seed": None,
                "license": "original_inferred_pending_review",
                "source_sha256": None,
                "runtime_format": "fbx_skeletal_cinematic",
                "target_resolution": "8k_source_4k_runtime",
                "dependencies": ["REF_VISUAL_DIR_GATE_COLOSSUS"],
            },
        ],
    }


def main():
    files = {
        "rooms_0_to_10.json": build_rooms(),
        "resources.json": build_resources(),
        "creatures.json": build_creatures(),
        "research_tree.json": build_research(),
        "encounters.json": build_encounters(),
        "campaign.json": build_campaign(),
        "assets.json": build_assets(),
    }
    for fname, data in files.items():
        path = MANIFESTS / fname
        path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
        print(f"Wrote {path.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
